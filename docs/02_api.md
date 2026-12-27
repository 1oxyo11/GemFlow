# 接口与协作

| 调用 | 契约 |
|---|---|
| GemBoard::generate(seed) | 非零种子可复现，0 从系统随机源取种子。setCell 会清特殊属性，put 可同时指定属性 |
| ScoreManager::setup(board,level,seed) | 生成稳定盘再应用配置，关卡从 1 计 |
| MatchEngine::resolve(board,from,to) | 传入交换后的盘和扁平端点，级联省略端点。Wave 含命中、生成、触发、效果、未乘倍率分和重力前盘 |
| MatchEngine::hint(board,first) | 返回 Move，from 为 -1 表示无解。first 只找第一步 |
| MatchEngine::shuffle(board) | 返回成功标记，失败保留原盘与随机状态 |
| Session::save / load | 返回 bool / optional。版本 1，校验模式、预算、等级、分数、随机状态、64 格范围与可玩性 |
| PlayTools::reset / load | 新局或读档时建立历史起点，限时恢复剩余毫秒 |
| Art::pix / styleAction | 按明度蒙版对 UI 灰度原稿分色并缓存；统一主次操作按钮样式 |
| BoardArea | 外层布局容器，缩放与跨屏时保持内部 BoardWidget 居中正方形 |
| ProgressStore::result | 读取指定模式与关卡的历史最高分及星数 |
| StarDialog::setFinal / returnRequested | 末关隐藏“返回选关”并将主按钮改为返回；前五关提供双按钮直达下一关或选关 |
| ConfirmDialog::useRetryActions | 失败弹窗复用主次操作按钮（再试一次 / 返回选关）并与正文拉开间距 |

## 音效同学接入点

在各页面创建真实 BoardWidget 时连接一次，使用接收对象作为 Qt 连接上下文。回放临时棋盘无需接入。

- validSwap 和 rejectedSwap 表示确认有效和开始回弹。manualShuffle 表示主动洗牌已成功。
- waveEffects(created, triggered, iceHits) 给出本轮生成、触发、破冰格数。scored(points) 每轮一次，已乘倍率。不要从绘制事件触发播放。
- turnFinished 表示整步结束，boardShuffled 表示洗牌动画完成，boardIdle 也会在无效交换后发出，不能作为有效步计数。
- 通关失败可从 MovesPage / TimedPage 的 showSettlement 读取 SettleResult::passed。暂未增加独立选中、通关、失败音频接口。设置页可在非音频选项后加入真实音频控件。本轮未改音频实现、资源或音量存储。

关卡进度沿用程序目录 progress.json，需写权限。当前局另存到 Qt AppLocalDataLocation 下 game-0/1/2.json，分别为步数、限时、休闲。检查点使用 QSaveFile 原子替换，损坏槽不可继续。QSettings 存放 fast、autoHint、contrast 与 best。
