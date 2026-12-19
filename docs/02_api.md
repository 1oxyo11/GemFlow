# 02 模块接口与联调

以当前 `game/*.h`、`pages/*.h` 的声明和实现为准。旧 `IGameController` 仅保留为[初始接口草案](original/include/gem/contract.hpp)，不是当前生产接口。

## 数据与算法

| 类/函数 | 职责与约定 |
|---|---|
| `GemBoard::generate()` | 随机填充无初始三连的棋盘；页面另外检查可行交换 |
| `at(row,col)` / `setCell(row,col,gem)` | 行列从0开始，调用方保证合法坐标；普通颜色0～5，Empty为6 |
| `swapCells(r1,c1,r2,c2)` | 仅交换数据，不检查邻接或有效性 |
| `MatchEngine::findGroups(const GemBoard&)` | 返回 `QVector<QVector<CellPos>>`，每组坐标去重，组间不重叠 |
| `hasMatch(board)` / `hasPossibleMove(board)` | 判断匹配与可行交换；后一项以稳定满盘为主要使用场景，不修改原棋盘 |
| `clearCells(board,cells)` | 指定格置 Empty |
| `dropAndRefill(board)` | 原地压缩并补充，返回 `FallMove{row,col,fromRow}`；负起始行代表新增宝石 |
| `shuffle(board,maxAttempts=50)` | 有限次重排及重新生成；返回成功/失败，失败时不能假定棋盘稳定 |
| `ScoreManager::calculateMatchScore(group)` / `calculateComboScore(base,combo)` | 计算单组基础分与整轮连击分 |
| `settle(actualScore,remainingMoves,level)` / `settleTimed(actualScore,remainingSeconds,level)` | 返回 `SettleResult`，奖励在实际得分达到目标后才计入 |
| `ProgressStore::markCleared(mode,level,stars,finalScore)` | 保存对应模式关卡进度；`isCleared`、`isUnlocked` 查询 |

## 棋盘控件与页面

`BoardWidget(GemBoard*, QWidget*)` 使用页面持有的棋盘。`resetForNewGame()` 重置动画/选择，`setInputEnabled(bool)` 控制输入，`isBusy()` 查询动画阶段。

| 信号 | 用途 |
|---|---|
| `validSwap()` | 页面确认有效交换，步数模式扣一步 |
| `scored(int points)` | 每轮消除计分，页面累加 |
| `turnFinished()` | 一次交换的级联结束；页面据此结算，发生在自动洗牌之前 |
| `boardShuffled()` | 洗牌动画结束 |
| `boardIdle()` | 回到空闲，限时模式可在超时后补做结算 |

`MovesPage::startLevel(int)`、`TimedPage::startLevel(int)`、`CasualPage::startGame()` 初始化各自对局。限时页通过 QElapsedTimer 与 QTimer 管理时间。当前没有独立的同步整回合 API，不能用历史契约的 snapshot/events 假定正式代码提供此能力。

## 测试与配置接口

参考侧棋盘 `0=空，1..6=颜色`，游戏侧 `0..5=颜色，6=Empty`；参考坐标 `(x,y)` 转为游戏 `(row=y,col=x)`。比较 `findGroups` 时既核对坐标并集，也检查原始分组和重复坐标；`dropAndRefill` 可用位移表和补充后的棋盘核对保序，纯下落测试不能直接比较含随机补充的整盘。固定随机源当前缺失，后续共同确定最小测试接入方式。

计分配置以程序目录同名文件覆盖内置资源，关卡进度存 `progress.json`；这与完整对局存档不同。测试计分或进度时隔离外部配置和真实用户进度文件，避免污染正常存档。
