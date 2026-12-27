# 类图与交互

```mermaid
classDiagram
    Widget --> MovesPage
    Widget --> TimedPage
    Widget --> CasualPage
    MovesPage --|> BasicLayout
    TimedPage --|> BasicLayout
    CasualPage --|> BasicLayout
    MovesPage *-- GemBoard
    TimedPage *-- GemBoard
    CasualPage *-- GemBoard
    MovesPage --> BoardArea
    TimedPage --> BoardArea
    CasualPage --> BoardArea
    BoardArea *-- BoardWidget
    BoardWidget --> GemBoard
    BoardWidget --> MatchEngine
    BoardWidget --> Art
    MatchEngine --> Wave
    MatchEngine --> ScoreManager
    Wave *-- GemBoard
    PlayTools --> BoardWidget
    PlayTools *-- History
    History o-- Snapshot
    Snapshot *-- GemBoard
    Session --> Snapshot
    PlayTools --> Session
    MovesPage --> ProgressStore
    TimedPage --> ProgressStore
```

```mermaid
sequenceDiagram
    participant B as BoardWidget
    participant M as MatchEngine
    participant P as 当前页面
    participant T as PlayTools
    B->>M: resolve(交换后的盘, 源, 目标)
    M-->>B: Wave
    alt 未命中
        B->>B: 交换还原并回弹
    else 有效
        B->>P: validSwap
        loop 每轮
            B->>P: waveEffects 与 scored
            B->>M: 提交 after 并 dropAndRefill
            B->>M: 有级联时再 resolve
        end
        B->>P: turnFinished
        B->>M: 必要时 shuffle
    end
    B->>T: boardIdle
    T->>P: 若有效则读取稳定快照
```
