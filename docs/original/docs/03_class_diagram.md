# 03 类图与交互时序
类图有必要：课程考察面向对象，且三人并行开发需要明确所有权。但只绘核心类，不为每个按钮建类。以下 Mermaid 源可在 GitHub 直接渲染，内部类名为建议，公共签名以头文件为准。

```mermaid
classDiagram
 class IGameController {
  <<interface>>
  +start(level, mode, seed)
  +snapshot() Snapshot
  +swap(a,b) ActionResult
  +hint() optional
  +shuffle() ActionResult
  +undo() ActionResult
  +tick(ms) Snapshot
  +finishPresentation() Snapshot
 }
 class GameController
 class BoardModel {
  -cells : Board
  +at(pos) Cell
 }
 class MatchEngine {
  +scan(board)
  +resolve(board)
  +findMove(board)
 }
 class History {
  -snapshots : stack
  -batches : vector
 }
 class SaveStore
 class LevelLoader
 class GameView
 class AnimationPlayer
 IGameController <|.. GameController
 GameView --> IGameController
 GameView *-- AnimationPlayer
 GameController *-- BoardModel
 GameController *-- MatchEngine
 GameController *-- History
 GameController --> SaveStore
 GameController --> LevelLoader
 MatchEngine ..> BoardModel
```

```mermaid
sequenceDiagram
 participant P as 玩家
 participant V as GameView
 participant C as IGameController
 participant E as MatchEngine
 P->>V: 点击或拖拽
 V->>C: swap(a,b)
 C->>E: 校验并解析
 E-->>C: 盘面、分数及事件
 C-->>V: ActionResult
 V->>V: 播放事件队列
 V->>C: finishPresentation()
 C-->>V: 最终状态
 V->>V: 更新信息栏或显示结算
```
