# 01 软件架构

## 当前模块与工程结构

本项目是本地 C++ / Qt Widgets 游戏。保留开发者现有的 `core/`、`game/`、`pages/`，不将其强行迁移到早期 `src/` 空骨架。Qt Core 数据结构与 GUI 可分开测试，但完整对局目前通过动画与信号槽驱动，并非早期设计的同步控制器。

```mermaid
flowchart TD
 M[main.cpp] --> W[Widget / QStackedWidget]
 W --> P[各页面 / BasicLayout]
 P --> B[BoardWidget]
 P --> D[GemBoard]
 B --> D
 B --> E[MatchEngine]
 E --> D
 B --> S[ScoreManager]
 P --> S
 P --> T[ProgressStore]
 S --> J[scoring.json]
 T --> F[progress.json]
```

| 目录/类 | 当前职责 |
|---|---|
| `core/` | Widget 管理页面切换；BasicLayout 公共窗口布局；ConfirmDialog、StarDialog 弹窗 |
| `pages/` | 菜单、模式、选关及三种对局；各对局页持有 GemBoard、计分/时间/步数等状态并响应棋盘信号 |
| `game/GemBoard` | 8×8 二维数组、随机初始化、坐标读写及交换 |
| `game/MatchEngine` | 横纵段扫描、并查集合并、去重、死局检测、洗牌、清空及下落补充 |
| `game/BoardWidget` | 棋盘绘制、输入、交换有效性检查、回弹、消除/下落/级联/洗牌动画状态机和得分信号 |
| `game/ScoreManager` | 读取计分配置、组得分、连击倍率、通关奖励及星级 |
| `game/ProgressStore` | 按模式保存和读取关卡进度 |
| `assets/`、`config/` | 图片、字体、图标与计分配置；`resources.qrc` 编入 Qt 资源 |
| `tests/` | 独立参考算法、自检、正式算法接入与测试证据 |
| `docs/` | 设计、架构、接口、类图、协作、测试口径及历史资料 |

## 主要数据结构与算法

- 二维 `GemType[8][8]`：O(1) 坐标访问；逐行逐列扫描最长连续同色段。
- `QVector<Run>` 保存横纵有效匹配段，`QVector<int>` 保存并查集父节点；相交段合并后按根分组，并用坐标比较去重。路径压缩不代表整个算法为 O(1)：若段数为 R、最大段长为 L，现有两两相交检查上界 O(R²L²)，收集阶段还有线性去重开销。
- 双指针按列从底到顶压缩，保持非空宝石相对顺序，随后随机补齐；`FallMove` 记录动画位移。扫描与下落补充为 O(WH)。
- 死局检测在棋盘副本中枚举 112 对相邻格，每次复用完整匹配检测；最多调用 112 次匹配判断，不能将其复杂度简单视为一次扫描。洗牌采用 Fisher–Yates，有限次尝试并可重新生成棋盘兜底。
- `BoardWidget::Phase` 配合 Qt 时间轴和定时器完成级联状态机。当前没有独立的历史栈、回放事件队列或统一 GameController；这些属于历史设计或后续扩展，不作为当前实现描述。

## 回合与表现层

```mermaid
stateDiagram-v2
 [*] --> Idle
 Idle --> Swapping: 相邻交换
 Swapping --> Idle: 无效交换回弹结束
 Swapping --> Clearing: 有效交换
 Clearing --> Falling: 清空和下落补充
 Falling --> CascadeDelay: 仍匹配且未到上限
 CascadeDelay --> Clearing
 Falling --> Shuffling: 未结算且死局
 Falling --> Idle: 回合结束
 Shuffling --> Idle
```

现有流程在动画回调中逐步更新棋盘，并通过 Qt 信号通知页面扣步、计分和结算。输入锁由动画阶段与页面的 `setInputEnabled` 共同决定。达到20轮上限或洗牌失败的行为需后续测试，不把正常稳定性假设当成已证明的性质。

## 集成方向

优先复用独立的 GemBoard、MatchEngine、ScoreManager；测试目标后续可链接 Qt Core 而不启动 QWidget。固定盘面通过 `setCell` 注入；随机源、纯下落与补充边界以及完整回合可测试入口按需要协商。暂不要求全面解耦或重构。根 CMake 保留现有游戏目标并注册参考测试，独立测试配置不依赖 Qt。当前 GUI 使用 Windows API 与 `dwmapi`，未验证其他平台。
