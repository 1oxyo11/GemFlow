# 03 类图与交互时序

实际核心类关系，省略私有动画、绘图细节与普通菜单页面。初始类图见[原始方案](original/docs/03_class_diagram.md)。

```mermaid
classDiagram
 class Widget
 class BasicLayout
 class MovesPage
 class TimedPage
 class CasualPage
 class GemBoard {
   -GemType cells[8][8]
   +generate()
   +at(row,col)
   +setCell(row,col,gem)
   +swapCells(r1,c1,r2,c2)
 }
 class MatchEngine {
   +findGroups(board)$
   +hasPossibleMove(board)$
   +shuffle(board,maxAttempts)$
   +clearCells(board,cells)$
   +dropAndRefill(board)$
 }
 class BoardWidget {
   -Phase phase
   +resetForNewGame()
   +setInputEnabled(enabled)
   +isBusy()
   +validSwap()
   +scored(points)
   +turnFinished()
   +boardIdle()
 }
 class ScoreManager
 class ProgressStore
 Widget --> MovesPage
 Widget --> TimedPage
 Widget --> CasualPage
 BasicLayout <|-- MovesPage
 BasicLayout <|-- TimedPage
 BasicLayout <|-- CasualPage
 MovesPage *-- GemBoard
 TimedPage *-- GemBoard
 CasualPage *-- GemBoard
 MovesPage --> BoardWidget
 TimedPage --> BoardWidget
 CasualPage --> BoardWidget
 BoardWidget --> GemBoard
 BoardWidget ..> MatchEngine
 MatchEngine ..> GemBoard
 BoardWidget ..> ScoreManager
 MovesPage ..> ScoreManager
 TimedPage ..> ScoreManager
 MovesPage ..> ProgressStore
 TimedPage ..> ProgressStore
```

```mermaid
sequenceDiagram
 participant U as 玩家
 participant W as BoardWidget
 participant B as GemBoard
 participant E as MatchEngine
 participant S as ScoreManager
 participant P as 模式页面
 U->>W: 点击相邻宝石
 W->>B: swapCells
 W->>W: 交换动画
 W->>E: hasMatch
 alt 无效交换
  W->>B: swapCells 恢复
  W->>W: 回弹动画
  W-->>P: boardIdle
 else 有效交换
  W-->>P: validSwap
  loop 消除与级联（最多20轮）
   W->>E: findGroups
   W->>S: 组得分与连击分
   W-->>P: scored
   W->>W: 消除动画
   W->>E: clearCells / dropAndRefill
   E->>B: 更新棋盘
   W->>W: 下落动画
  end
  W-->>P: turnFinished
  P->>P: 判断结算
  opt 可继续且死局
   W->>E: shuffle
   W->>W: 洗牌动画
   W-->>P: boardShuffled
  end
  W-->>P: boardIdle
 end
```

图示为正常路径，级联保护上限、洗牌失败、限时超时与页面切换的边界仍需测试。
