# 02 前后端接口契约

以 `include/gem/contract.hpp` 为签名真源。坐标从 0 开始，x 列、y 行；分数为整数，时间以毫秒存储。调用均在 GUI 主线程串行进行，核心不操作控件、不 sleep、不启动 GUI 定时器。

| 方法 | 调用场景 | 返回/约束 |
|---|---|---|
| start(level,mode,seed) | 新关、重开 | 初始化稳定盘面；清历史 |
| snapshot() | 绘制、状态查询 | 值拷贝；不暴露可写模型 |
| swap(a,b) | 点击或拖拽 | 有效扣步，返回完整事件；无效回弹且不扣步 |
| hint() | 手动或空闲6秒 | 可行交换坐标对；不改状态/RNG |
| shuffle() | 主动洗牌 | 步数模式扣一步；冻结格不移动 |
| undo() | 撤销 | 恢复棋盘、分数、步数与 RNG；限时禁用（暂定） |
| tick(ms) | GUI 单调时钟差值 | 更新剩余时间，不产生宝石动画；返回快照 |
| finishPresentation() | 动画播完或跳过 | 解除输入锁，必要时进入 Ended |
| pause()/resume() | 暂停菜单 | 暂停计时；仅稳定状态允许暂停（暂定） |
| finishCasual() | 主动结束 | 仅休闲模式 |
| replay() | 回放按钮 | 历史事件批次副本，GUI 独立播放 |
| enterReplay()/leaveReplay() | 开关回放 | 暂停实局计时，不改实局棋盘 |
| save(path)/load(path) | 保存/继续 | 返回错误信息；失败不污染当前状态 |

`ActionResult.status`：Accepted 表示事务有效；Bounced 表示合法尝试但未匹配，需播放回弹；Rejected 表示状态、坐标、冰块等非法，不进入动画。`after` 是权威最终快照；事件中的 `changes` 是该事件结束后发生变化的格子，GUI 不推算消除结果。

## 事件协议
每批从 `before` 快照开始，按 events 顺序更新显示。每个事件携带相应坐标及格子变更、分数增量、轮数和必要的移动路径；动画结束后应用 after 校准。事件种类：Swap、Bounce、Clear、IceHit、SpawnSpecial、Activate、Drop、Fill、Score、Shuffle。事件中的移动列表用于视觉位移，changes 是权威数据；分数增量仅 Score 事件使用。无须让 GUI 重新判定棋子颜色和匹配。

例：一次三连（无级联）返回 Swap → Clear → Score(+180) → Drop → Fill，`after.movesLeft` 比 before 少 1。若补充后又三连，继续返回下一轮事件及 Score(+270)。失败返回 Swap → Bounce，最终棋盘与分数不变。自动洗牌事件放在本次批次末尾，主动洗牌另成批次。动画结束调用 finishPresentation，再取 snapshot 刷新结果。

## 存档与配置
`levels.json` 由测试合并负责人维护，后端提供加载校验；编号唯一、冰块坐标合法且不重复、层数 1/2。建议本地 JSON 存档含 schemaVersion、mode、levelId、棋盘、score、movesLeft、remainingMs、RNG 完整状态、历史快照/事件及各模式关卡成绩。只在 Idle/Paused 保存；临时文件写完后原子替换。损坏或未知版本拒绝读取，界面提示。存档实际格式与 JSON 库选型由后端与测试负责人确认。

## 联调约束
前端负责点击选择和半格拖动阈值；后端只接收两个格坐标并再次校验。按钮可用性由 snapshot.state/mode 和历史状态决定。动画时禁止 swap/hint/shuffle/undo；窗口关闭时若正在表现，先完成或跳过表现再保存。定时器每次传真实经过毫秒，不传固定帧时间。任何契约改动先提交 PR，由前后端共同审核。
