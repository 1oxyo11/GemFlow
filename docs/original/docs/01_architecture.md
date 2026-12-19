# 01 架构规划

## 1. 总体原则
本项目是离线单机 C++ 游戏，所谓前后端指 GUI 表现层与本地游戏逻辑，不需要 HTTP、服务器或数据库。规则只有一份，GUI 不自行算分、匹配或判定胜负。

```mermaid
flowchart TD
  V[GameView / Qt Widgets] --> C[GameController]
  C --> E[MatchEngine]
  C --> B[BoardModel / Session]
  E --> B
  C --> H[History / Replay]
  C --> S[SaveStore / LevelLoader]
  C -->|ActionResult: events + snapshot| V
```

| 模块 | 职责 | 不负责 |
|---|---|---|
| BoardModel | 64 格、坐标访问、冰层、随机状态 | UI、计时 |
| MatchEngine | 横纵扫描、匹配合并、特殊效果、重力补充、可行交换、洗牌、消除得分 | 模式结算、动画 |
| GameController | 输入校验、步数、时间、状态机、结算、历史、保存协调 | 绘图 |
| History/Replay | 完整快照栈、已接受操作与事件批次 | 修改回放中的真实会话 |
| SaveStore/LevelLoader | 配置读取、版本校验、原子存档 | 游戏规则 |
| GameView | 页面、选择高亮、动画队列、按钮状态、计时驱动 | 修改模型 |

## 2. 推荐仓库结构
```text
CMakeLists.txt
include/gem/contract.hpp         # 双方共享契约
src/core/board.cpp
src/core/match_engine.cpp
src/core/controller.cpp
src/core/history.cpp
src/storage/save_store.cpp
src/storage/level_loader.cpp
src/ui/main_window.cpp
src/ui/board_widget.cpp
src/ui/animation_player.cpp
src/ui/pages/                   # 主菜单、模式、关卡、结算
assets/                         # 宝石、音效、图标
config/levels.json
tests/                          # 单元、集成、回归
 docs/                          # 契约与管理文档
```
CMake 目标建议 gem_core（纯 C++）、gem_ui（Qt + gem_core）、gem_tests（仅核心），GUI 可单独关闭。当前骨架仅有契约检查目标。

## 3. 关键数据结构及算法
- 二维数组 `board[y][x]`：棋盘定位 O(1)，扫描 O(WH)。
- 线性表保存横纵连续段；只有长度≥3 的段有效；用共享方格建立段交叠图，BFS 合并匹配组。不能对任意同色连通块直接判定 L/T。
- 队列处理特殊棋子连锁；64 位掩码记录本轮覆盖和触发过的格，避免重复消除、扣冰和奖励。重力按冻结格分段稳定压缩。
- 栈保存有效操作前的完整快照（含分数、步数、随机引擎状态等）；撤销同时截断对应回放记录。固定棋盘时拷贝成本小，推广到 W×H 为 O(WH)。
- 线性表保存操作事件批次；回放使用已记录快照与事件，不重新调用随机数。若日志超限，应明确限制回放范围，不静默丢弃。
- 可行交换枚举横纵相邻对，8×8 共 112 对；使用临时棋盘调用相同合法性规则；提示与自动洗牌共享此方法。一般朴素复杂度 O((WH)^2)。

## 4. 一次操作的事务边界
校验状态及坐标 → 保存临时快照 → 尝试交换/直接特殊触发 → 无效则恢复并返回回弹事件 → 有效则扣步 → 匹配合并、特殊触发、破冰与消除、补充、级联 → 死盘检查 → 结算判断 → 提交历史和最终快照。每轮先确定覆盖集合再修改棋盘。最多 20 轮，达到上限按决策表稳定化。

逻辑同步执行，动画异步播放；返回事件和最终快照后，界面仍使用旧画面按事件顺序播放，结束时对齐最终快照并调用 finishPresentation。动画期间禁止再次发出棋盘命令，但计时继续。

## 5. 状态机
```mermaid
stateDiagram-v2
 [*] --> Menu
 Menu --> Idle: start/load
 Idle --> Presenting: accepted or bounced command
 Presenting --> Idle: finishPresentation
 Presenting --> Ended: finishPresentation + pending result
 Idle --> Paused: pause
 Paused --> Idle: resume
 Idle --> Replay: enterReplay
 Replay --> Idle: leaveReplay
 Idle --> Ended: time expires / casual finish
 Idle --> Menu: save and exit
 Paused --> Menu: save and exit
 Ended --> Idle: restart / next level
```
仅 Idle 接受棋盘命令；暂停和回放不计时；Presenting 中计时归零时不再接受新输入，待本次表现结束按约定结算。结果由核心记录，结算弹窗由界面呈现。页面导航不等于棋盘状态机。
