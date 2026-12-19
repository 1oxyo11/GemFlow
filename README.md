# GemFlow · 宝石消消乐

基于 **Qt 6 Widgets** 的桌面三消游戏，纯 C++ 代码构建（不使用 `.ui` / QML / 设计器），无边框半透明圆角卡片窗口，手绘风格素材。8×8 棋盘、六种宝石，已实现**步数模式**与**限时模式**、本地 JSON 关卡进度、星级结算，全部分值规则由配置表驱动。

> 本文档综合《宝石消消乐_设计文稿与项目架构 v4.0》以及开发过程中的系列参考文档（匹配引擎、交换动画、步数模式、限时模式、计分体系）整理。规则与数值以当前代码和 [config/scoring.json](config/scoring.json) 为准。
>
> 仓库名 **GemFlow**；CMake 工程名沿用 `Expirence_06`（项目目录名）。

## 目录

- [功能状态](#功能状态)
- [玩法规则](#玩法规则)
- [计分与星级](#计分与星级)
- [关卡进度存档](#关卡进度存档)
- [界面与页面流程](#界面与页面流程)
- [项目结构](#项目结构)
- [核心架构与数据流](#核心架构与数据流)
- [构建与运行](#构建与运行)
- [后续规划](#后续规划)
- [设计文档与参考](#设计文档与参考)

## 功能状态

**已实现**

- 8×8 棋盘、六种普通宝石；横向 / 纵向 3 颗及以上同色匹配；横竖共享格合并为 L 形 / T 形 / 十字形同一匹配组，同格只消除一次
- 队列式连续级联（单步最多 20 层），消除 → 下落 → 顶部补充 → 再扫描
- 死局检测与自动洗牌（不扣步数、不扣时间），棋盘中央提示"棋盘已重新排列"
- 步数模式：20~25 步、有效交换扣 1 步、无效交换不扣、达标即通关、步数耗尽判负
- 限时模式：每局 120 秒、交换不限次数、达标即通关、时间归零结算；暂停 / 退出弹窗冻结计时
- 计分系统 `ScoreManager`：基础分 × 连击倍率、通关奖励（步数奖励 / 时间奖励）、星级评定，全部数值可配置
- 本地进度 `progress.json`：步数模式与限时模式各自独立记录通关、最高星数、最高分，逐关解锁
- 结算界面：竖版 1/2/3 星结算弹窗、横向失败弹窗、退出确认与暂停弹窗
- 无边框圆角卡片窗口（Win32 DWM 去除系统边框与阴影）、3 倍 DPR 手绘素材、ClawdMono 字体、规则说明页（FAQ）

**规划中（设计文稿 v4.0 已有设计，尚未实装）**

- 特殊宝石：四连直线消除器、五连彩虹宝石、L/T 形炸弹，以及特殊宝石组合（直线+直线、直线+炸弹、彩虹+特殊）；`scoring.json` 中已预留 `specialGemPerExtra`、`specialComboBonus`
- 冰块障碍（单层 / 双层，冰块下宝石不参与下落）
- 休闲模式（模式选择页已放按钮图片，尚未接线）
- 空闲置提示、主动洗牌（步数模式扣 1 步）
- 撤销与回放、断点续玩 `current_save.json`、对局统计 `statistics.json`、设置页内容

## 玩法规则

### 基本操作与消除

- 点击一颗宝石选中，再点上下左右相邻的一颗即交换；重复点同一颗、点不相邻格或格线外取消选中
- 只有能形成匹配的交换才成立（有效交换）；不成立的交换滑回原位，不扣步数（限时模式只消耗时间）
- 交换有效后播放交换动画 → 消除 → 下落补充 → 级联，直到盘面稳定
- 每次玩家主动交换后连击轮数重置，倍率回到 ×1.0
- 一次交换的级联全部播完且棋盘空闲后，才判定通关 / 失败
- 死局（棋盘上不存在任何能形成匹配的相邻交换）时自动洗牌并重排到"无直接三连且有可行交换"的盘面

动画时长：交换 200ms、消除 180ms、单格下落 220ms、级联间隔 80ms、死局洗牌 640ms。

### 步数模式

- 每关初始 20~25 步（来自 `scoring.json` 的 `levels` 表）
- 有效交换扣 1 步，无效交换、自动洗牌、级联均不扣步
- 一次交换结算后：**实际得分 ≥ 目标分即通关**（剩余步数 × 100 计入最终得分）；未达标且还有步数则继续；步数用尽仍未达标判负
- 通关后写入 `progress.json` 并解锁同模式下一关
- 失败弹窗："步数用尽，挑战失败 / 得分 X / 目标 Y"

### 限时模式

- 每局限时 120 秒（`timed.seconds`，当前各关统一），交换不消耗次数
- 时间归零立即结算：未达标判负；归零时若棋盘正在播交换 / 消除 / 级联 / 洗牌动画，先锁输入让已经确认的这轮结算播完再判胜负
- **实际得分 ≥ 限时目标分（步数目标 × 0.85）即通关**，剩余秒数 × 20 计入最终得分
- 计时采用 `QElapsedTimer`（真实经过时间）+ `QTimer(100ms)`（刷新 HUD 倒计时）分离；暂停弹窗、退出确认弹窗、切走页面期间冻结计时，恢复后从冻结的剩余毫秒继续
- 失败弹窗："时间耗尽，挑战失败 / 得分 X / 目标 Y"

### 暂停 / 退出 / 结算

- 左上角返回：弹出退出确认（"是否要退出游戏？直接退出会导致当前记录丢失。"），取消后继续；确认后弃局返回关卡选择
- 左上角暂停：暂停计时 / 暂停界面，图标变为播放，弹"游戏暂停中"，点"继续"恢复
- 结算弹窗显示期间棋盘锁定输入；点"确定"返回关卡选择页

## 计分与星级

### 消除得分

每一轮消除的得分 = 本轮所有匹配组的基础分之和 × 连击倍率（四舍五入取整）。

| 匹配组 | 基础分 |
| --- | --- |
| 三消（直线 3 颗） | 300 |
| 四消（直线 4 颗） | 500 |
| 五消（直线 5 颗） | 800 |
| L 形 / T 形 / 十字形（非直线） | 700 |
| 6 颗及以上 | 1000 + (颗数 − 6) × 200 |

连击倍率按"同一次交换引发的第几轮消除"取值：第 1 / 2 / 3 / 4 / 5+ 轮 = ×1.0 / ×1.5 / ×2.0 / ×2.5 / ×3.0，封顶 ×3.0。

> 注：设计文稿 v4.0 中写的是"每颗 60 分 × 规模倍率"的方案；本项目按后续《得分机制参考文档》实现为上面的基础分表，两处数值不同时以本表为准。特殊宝石附加分（每颗额外 +50、特殊组合 +300）接口已预留，待特殊宝石实装后接入。

### 结算与星级

- **通关门槛**：实际消除得分（不含任何奖励）必须 ≥ 目标分，否则失败、0 星、无奖励
- **步数模式**：最终得分 = 实际消除得分 + 剩余步数 × 100
- **限时模式**：最终得分 = 实际消除得分 + 剩余秒数 × 20
- **星级只看最终得分 ÷ 目标分**：≥ ×1.0 一星、≥ ×1.2 二星、≥ ×1.5 三星（限时模式用限时目标分作分母）
- 达标那一回合结束即结算，因此最终得分通常只比目标分高一点：想拿二星 / 三星需要在最后一步打出大级联，并（限时模式）尽早完成

### 关卡与星级阈值表

前 6 关数值来自配置表；第 7~12 关（关卡页共 12 个圆盘）沿用第 6 关数值，可在 `scoring.json` 的 `levels` 中继续追加。

| 关卡 | 初始步数 | 目标分（步数 / 限时 ×0.85） | 二星线 ×1.2（步数 / 限时） | 三星线 ×1.5（步数 / 限时） |
| --- | --- | --- | --- | --- |
| 1 | 20 | 3000 / 2550 | 3600 / 3060 | 4500 / 3825 |
| 2 | 20 | 4000 / 3400 | 4800 / 4080 | 6000 / 5100 |
| 3 | 22 | 5000 / 4250 | 6000 / 5100 | 7500 / 6375 |
| 4 | 22 | 6000 / 5100 | 7200 / 6120 | 9000 / 7650 |
| 5 | 24 | 8000 / 6800 | 9600 / 8160 | 12000 / 10200 |
| 6 | 25 | 10000 / 8500 | 12000 / 10200 | 15000 / 12750 |

### 计分配置 `config/scoring.json`

| 字段 | 说明 | 当前值 |
| --- | --- | --- |
| `matchScores` | 各类匹配组基础分 `triple` / `four` / `five` / `lt` / `sixPlusBase` / `sixPlusStep` | 300 / 500 / 800 / 700 / 1000 / 200 |
| `comboMultipliers` | 连击倍率表，超出取最后一档 | `[1.0, 1.5, 2.0, 2.5, 3.0]` |
| `specialGemPerExtra` / `specialComboBonus` | 特殊宝石预留加分（暂未调用） | 50 / 300 |
| `moveBonusPerMove` | 步数模式每剩余 1 步奖励 | 100 |
| `timed.seconds` | 限时模式每局秒数 | 120 |
| `timed.targetScale` | 限时目标分 = 步数目标分 × 该系数 | 0.85 |
| `timed.bonusPerSecond` | 限时模式每剩余 1 秒奖励 | 20 |
| `starMultipliers` | 一 / 二 / 三星倍率 | `[1.0, 1.2, 1.5]` |
| `levels` | 每关 `targetScore` 与 `moves` | 见上表 |

加载顺序（`ScoreManager::loadConfig`）：

1. **exe 同目录**的 `scoring.json`（外部覆盖：调数值、改难度**不用重新编译**）
2. 编进资源的 `:/config/scoring.json`（即工程内 `config/scoring.json`，通过 `resources.qrc` 嵌入，**修改后需要重新构建**）
3. 代码内置默认值（与 JSON 当前值一致）

JSON 中缺失或类型错误的字段会保留默认值，不会崩溃。

## 关卡进度存档

- 位置：**exe 同目录**的 `progress.json`（明文 JSON，运行中可直接查看 / 修改）
- 两种模式各记各的进度，互不影响；只记录已通关的关卡，同一关保留历史最高星级与最高分

```json
{
    "levels": {
        "1": { "cleared": true, "stars": 2, "bestScore": 4200 }
    },
    "timedLevels": {
        "1": { "cleared": true, "stars": 3, "bestScore": 4800 }
    }
}
```

- `levels` = 步数模式，`timedLevels` = 限时模式；仅含 `levels` 的旧文件照常读取
- 解锁规则：第 1 关恒可玩；第 N 关（N > 1）需要**同模式**第 N−1 关已通关；每次进入关卡选择页重新读取文件
- 文件缺失、内容损坏或字段非法时退回默认值（一关未过）
- 星级记录不会因调低星级阈值而重算，重打刷新（保留最高星）

## 界面与页面流程

```
StartPage ──开始游戏──▶ ModePage ──步数模式──▶ LevelPage(Moves) ──选关──▶ MovesPage
    │                      │  └──限时模式──▶ LevelPage(Timed) ──选关──▶ TimedPage
    └──设置──▶ SettingsPage └──?──▶ FnqPage（规则说明）
```

- 顶层 `Widget` 用 `QStackedWidget` 管理 7 个页面，负责无边框 / 透明窗口外壳与页面切换
- 所有页面继承 `BasicLayout`：四周透明阴影边距 + 圆角卡片（`CardWidget` 铺 `card_bg.png` 背景插画）+ 顶栏红黄圆点 + 30px 拖动条 + 内容区 + `makeArtButton` 美术字按钮工厂
- 弹窗：`ConfirmDialog` 横向确认框（退出 / 暂停 / 失败，可隐藏取消键）、`StarDialog` 竖版星级结算框（按 1/2/3 星切换边框图，明细为"消除得分 X / 剩余步数奖励 +Y"或"消除得分 X / 剩余时间奖励 +Y"）
- 素材为 3 倍 DPR 手绘简笔画（`setDevicePixelRatio(3.0)`）；全局字体 `ClawdMono`（`assets/fonts`，启动时注册并设为应用默认字体）

## 项目结构

```
Expirence_06/
├── main.cpp                 # 入口：注册字体、设置图标、显示 Widget
├── CMakeLists.txt           # CMake 构建脚本（Qt6 Core/Widgets、AUTORCC、dwmapi、exe 图标）
├── app.rc.in                # Windows exe 图标资源模板
├── resources.qrc            # 资源清单（config、fonts、gems、icons、ui）
├── config/
│   └── scoring.json         # 计分与关卡配置（编进资源，可被 exe 同目录同名文件覆盖）
├── core/                    # 窗口外壳与公共控件
│   ├── widget.*             #   顶层窗口：无边框 / 透明 / QStackedWidget 页面切换
│   ├── basiclayout.*        #   页面基类：圆角卡片、顶栏、拖动条、美术字按钮、DWM 去边框 / 阴影
│   ├── confirmdialog.*      #   通用横向确认弹窗
│   └── stardialog.*         #   竖版星级结算弹窗
├── pages/                   # 各个页面（负责对局规则、结算、弹窗）
│   ├── startpage.*          #   开始页
│   ├── modepage.*           #   模式选择页（步数 / 限时 / 休闲占位 + 规则入口）
│   ├── levelpage.*          #   关卡选择页（3×4 圆盘，按当前模式读进度）
│   ├── movespage.*          #   步数模式页（步数、结算、进度写入）
│   ├── timedpage.*          #   限时模式页（倒计时、暂停冻结、时间结算）
│   ├── fnqpage.*            #   规则说明页
│   └── settingspage.*       #   设置页（占位）
├── game/                    # 游戏逻辑与棋盘控件
│   ├── gemboard.*           #   8×8 棋盘数据模型（纯数据，无控件依赖）
│   ├── matchengine.*        #   匹配检测、死局检测、洗牌、清空、下落补充（纯静态算法）
│   ├── boardwidget.*        #   棋盘绘制、鼠标输入、QTimeLine 动画状态机、对外信号
│   ├── scoremanager.*       #   计分配置加载、消除计分、结算与星级（纯静态逻辑）
│   └── progressstore.*      #   progress.json 关卡进度读写（纯静态）
└── assets/
    ├── fonts/               #   ClawdMono 字体
    ├── gems/                #   六种宝石贴图
    ├── icons/               #   应用 / 返回 / 暂停 / 播放 / 设置 / 规则图标
    └── ui/                  #   卡片、棋盘、弹窗边框、按钮、模式图、星级图等手绘素材
```

## 核心架构与数据流

遵循"**逻辑计算与动画表现分离**"：

- `GemBoard` 只存 64 格宝石类型；`MatchEngine` 只做纯算法（不依赖 QWidget / 绘制 / 动画）
- `BoardWidget` 是唯一持有绘制与动画状态机的控件，通过信号对外汇报：`validSwap`、`scored(int)`、`turnFinished`、`boardShuffled`、`boardIdle`
- 页面（`MovesPage` / `TimedPage`）扮演设计文稿中 `GameController` 的角色：维护步数 / 时间 / 分数 / 目标分、处理弹窗、在 `turnFinished` 时调用 `ScoreManager::settle / settleTimed` 判定胜负并调 `ProgressStore::markCleared` 存档
- `ScoreManager` 与 `ProgressStore` 为纯静态类，不依赖控件，可脱离界面测试

```
玩家点击/交换
   └▶ BoardWidget：交换动画(200ms) → MatchEngine::hasMatch 判定
         ├─ 无效：滑回原位 → boardIdle
         └─ 有效：validSwap
               └▶ 消除(180ms) → 下落补充(220ms/格) → 级联间隔(80ms) → 再扫描
                     每轮结束：scored(基础分之和 × 连击倍率) → 页面累加分数并刷新 HUD
               └▶ 全部级联播完：turnFinished
                     └▶ 页面判定：达标即通关；步数用尽 / 时间归零判负
                           └▶ ScoreManager::settle / settleTimed → ProgressStore::markCleared
                           └▶ StarDialog（通关） / ConfirmDialog（失败）
               └▶ 棋盘无可行交换：自动洗牌动画(640ms) → boardShuffled → 提示浮层 → boardIdle
               └▶ 限时模式：时间归零时若棋盘忙碌，锁输入等待 boardIdle 后补做结算
```

**与设计文稿 v4.0 的类映射**

| 设计文稿 | 本项目实现 |
| --- | --- |
| `BoardModel` | `GemBoard`（数据）+ `BoardWidget`（绘制 / 动画 / 输入） |
| `MatchEngine` | `game/matchengine.*`（不含特殊宝石与冰块） |
| `GameController` | `pages/movespage.*`、`pages/timedpage.*` |
| `GameView` | `BoardWidget` + 各页面控件 |
| `SaveManager` | `game/progressstore.*`（`progress.json`） |
| `LevelManager` | `ScoreManager::targetForLevel / movesForLevel` + `scoring.json` 的 `levels` |

## 构建与运行

**环境要求**

- Qt 6.5+（开发与验证环境：Qt 6.11.0 MinGW 64-bit），模块 `Core`、`Widgets`
- CMake ≥ 3.19
- Windows（`dwmapi` 去系统边框 / 阴影、`app.rc.in` 嵌入 exe 图标）

**Qt Creator**：打开项目根目录的 `CMakeLists.txt`，选择 Qt 6 Kit，配置后构建运行即可。

**命令行**

```bash
cmake -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="<Qt安装路径>/6.11.0/mingw_64" -S . -B build
cmake --build build
./build/Expirence_06.exe
```

- `build/` 下直接运行即可（资源全部内嵌；`progress.json` 也会生成在 exe 同目录）
- 想调整计分数值：把 `config/scoring.json` 复制到 exe 同目录修改即可，**无需重新编译**；改工程内 `config/scoring.json` 则需要重新构建（AUTORCC 会重新嵌入资源）
- `CMakeLists.txt` 里必须保持 `set(CMAKE_AUTORCC ON)`，否则 `resources.qrc` 会被静默忽略

## 后续规划

按设计文稿 v4.0 的路线，后续计划：

1. 特殊宝石：四连生成直线消除器、五连生成彩虹、L/T 形生成炸弹，以及特殊宝石交换组合
2. 冰块障碍：单层 / 双层，覆盖在宝石上，按列划分可移动区间做分段下落
3. 休闲模式：不限步数与时间，达成目标后手动结束，记录最高分
4. 提示与主动洗牌、撤销与回放
5. `current_save.json` 断点续玩、`statistics.json` 统计、设置页选项

## 设计文档与参考

本项目综合《宝石消消乐_设计文稿与项目架构 v4.0》与下列参考文档实现。各文档的核心要点及在当前代码中的落地方式如下。

### 《宝石消消乐_设计文稿与项目架构 v4.0》

- 整体模块划分：`BoardModel` / `MatchEngine` / `GameController` / `GameView` / `SaveManager` / `LevelManager`
- 关卡表（初始步数、目标分）、特殊宝石与冰块规则、动画时长、存档结构（`settings.json` / `progress.json` / `statistics.json` / `current_save.json`）
- 特殊宝石、冰块、休闲模式、提示与主动洗牌、撤销与回放、断点续玩等属于后续规划，见上文[功能状态](#功能状态)，类映射见[核心架构与数据流](#核心架构与数据流)

### 匹配引擎参考

- **职责边界**：`MatchEngine` 只做纯逻辑（匹配检测、消除、级联、死局检测），不依赖 `QWidget` / `QPainter` / 动画；页面只负责接收输入和播放动画
  - 实现：`game/matchengine.*` 全部是静态函数，入参只有 `GemBoard`，可脱离界面单独测试
- **匹配段合并（L / T / 十字）**：先分别扫描横向、纵向长度 ≥ 3 的同色匹配段（Run），共享格子的横段与纵段合并为同一个匹配组，组内坐标去重，同一格一轮只消除一次
  - 实现：`MatchEngine::findGroups` 用并查集（带路径压缩）把相交的 Run 合并成组，组与组互不重叠，交叉点只保留一份；四连、五连也按普通匹配组处理
- **64 位去重掩码**：8×8 棋盘共 64 格，参考方案用 `uint64_t clearMask` 每格 1 bit 标记本轮待消除格来去重
  - 实现：`findGroups` 已保证组内、组间没有重复格子，`BoardWidget::startClearPhase` 直接把各组格子拼接成 `m_clearCells` 逐格清空，天然去重；目前没有特殊宝石的大范围清除，暂不需要额外掩码
- **分段下落**：出现冰块后，应按冰块把每列划分成独立的可移动区间分别压缩下落，宝石不能穿过冰块
  - 实现：冰块尚未实装，`MatchEngine::dropAndRefill` 按整列从底向上双指针压缩非空宝石、顶部随机补新宝石，并返回每颗宝石的 `FallMove`（落点行、列、起始行）供下落动画使用；实装冰块时在此按区间扩展
- **级联队列**：扫描棋盘 → 找出匹配组 → 消除并计分 → 下落补充 → 再扫描，循环到盘面稳定；单步最多 20 轮级联，不使用递归
  - 实现：由 `BoardWidget` 的阶段状态机驱动：`startClearPhase`（扫描匹配、累加基础分并发出 `scored`）→ 消除动画 → `onClearFinished`（清空 + 下落补充）→ `onFallFinished`（未到 `kMaxCascade` 且 `hasMatch` 则 80ms 后进入下一轮，否则发出 `turnFinished`）
- **死局处理**：没有可行交换时自动洗牌，洗完既不能自带三连，也不能仍是死局
  - 实现：`MatchEngine::hasPossibleMove` 在棋盘副本上枚举最多 112 对相邻格、复用 `hasMatch` 判定；`MatchEngine::shuffle` 用 Fisher-Yates 重排现有宝石（数量守恒），以 `!hasMatch && hasPossibleMove` 验收，多次失败则兜底重新生成整盘

### 交换动画参考

- **方案**：不用 `QPropertyAnimation` 移动控件，棋盘继续由 `QPainter` 绘制，用 `QTimeLine` 驱动帧更新，在 `paintEvent` 里对宝石绘制坐标做线性插值 `P(t) = P0 + (P1 − P0) × t`；先改逻辑数据，动画只负责把过程演出来
- **交换 / 回弹**：点击相邻两颗 → 先交换数组数据 → 播放滑动动画 → 判定能否形成匹配；无效则反向播回原位
- **实现**：`BoardWidget` 用 4 条 `QTimeLine`——交换 200ms（InOutCubic 缓动）、消除 180ms、下落 220ms/格、死局洗牌 640ms；Qt 6 的 `valueChanged` 直接给出缓动后的 0~1 进度驱动重绘。无效交换用 `m_swapRevert` 标记，同一条时间轴反向插值滑回；下落动画中每颗宝石按自己的下落格数提前落定；级联间隔 80ms 用单次 `QTimer`；洗牌动画额外叠加缩小（最多 35%）、弧线偏移（0.22 格距）和 180° 旋转
- 设计文稿写的是交换 140ms / 回弹 160ms，实际统一为同一条 200ms 时间轴完成正反两个方向

### 步数模式参考

- **步数管理**：每关初始 20~25 步；有效交换扣 1 步，无效交换、自动洗牌、级联不扣步；步数属于对局规则，不放进棋盘数据模型
- **胜负判定顺序**：先判是否达标，再判步数是否耗尽（`score >= target` 优先于 `remainingMoves <= 0`），最后一次交换恰好达标且步数归零仍算胜利；判定必须等整轮消除与级联全部结束
- **剩余步数奖励**：最终得分 = 实际消除得分 + 剩余步数 × 100，再用最终得分对目标分评星（参考文档为 1.0 / 1.4 / 1.8 倍，当前以 `config/scoring.json` 的 1.0 / 1.2 / 1.5 为准）；奖励不重复计入实际游戏分数
- **`progress.json`**：按模式分组保存（各模式互不覆盖）；同一关保留历史最高分与最高星级（分别取最大值，不因后续低分降级）；通关解锁同模式下一关
- **实现**：步数 / 分数 / 目标分由 `MovesPage` 维护，顺序为 `validSwap` 扣步 → 级联中 `scored` 累加 → `turnFinished` 调 `ScoreManager::settle` → `ProgressStore::markCleared` 写盘；`progress.json` 分 `levels`（步数）与 `timedLevels`（限时）两节，只记录已通关关卡（`cleared` / `stars` / `bestScore`），不单独存 `unlocked_level`（由"第 N−1 关是否已通关"推导）

### 限时模式参考

- **规则**：每局限时 120 秒、交换不限次数（无效交换只浪费时间）；时间归零立即结算；目标分 = 步数目标分 × 0.85（下调 15%）；提前完成按剩余秒数给时间奖励（参考文档为 5 分/秒，当前配置为 20 分/秒）；时间奖励与步数奖励互斥、仅通关发放；星级以限时目标分为分母
- **计时方案**：`QElapsedTimer` 记录真实经过时间（不受定时器调度延迟影响）+ `QTimer` 定期刷新 UI 倒计时，计时逻辑与界面刷新分离
- **暂停与动画竞态**：暂停 / 退出确认期间冻结计时，恢复后不把暂停时间算进去；倒计时归零时若正在播放消除动画，先完成已经确认的逻辑结算再判定胜负
- **实现**：`TimedPage` 使用 `QElapsedTimer m_clock` + `QTimer(100ms)`，剩余时间按 `qMax(0, base − elapsed)` 向上取整到秒；`pauseClock / resumeClock / stopClock` 在暂停、退出确认、页面切走时冻结；`onTimeUp` 锁输入，若 `BoardWidget::isBusy()` 则等 `boardIdle`（无效交换回弹、洗牌播完）或 `turnFinished`（整轮级联播完）后调 `ScoreManager::settleTimed`；进度写入 `progress.json` 的 `timedLevels`
- 与参考文档的差异：`timed.bonusPerSecond = 20`、`starMultipliers = [1.0, 1.2, 1.5]`，均以 `config/scoring.json` 为准

### 得分机制参考

- **基础分表**：按匹配组颗数与形状给分——三消 300、四消 500、五消 800、L/T 形 700、6 颗及以上 1000 起每多 1 颗 +200（替代设计文稿的"每颗 60 分 × 规模倍率"方案）；每轮得分 = 本轮所有匹配组基础分之和 × 连击倍率（四舍五入取整）
- **连击倍率表**：同一次交换引发的第 1 ~ 5+ 轮消除分别 ×1.0 / ×1.5 / ×2.0 / ×2.5 / ×3.0，超出取最后一档；每次玩家主动交换重置
- **特殊宝石加分（预留）**：每额外消除一颗 +50、两颗特殊宝石组合 +300，对应 `ScoreManager::calculateSpecialScore / calculateSpecialComboBonus`，待特殊宝石实装后接入
- **结算与星级倍率**：先过通关门槛（实际消除得分 ≥ 目标分，否则失败、0 星、不发奖励），再加对应模式奖励得到最终得分，最后按最终得分 ÷ 目标分评星；步数模式奖励 = 剩余步数 × 100，限时模式奖励 = 剩余秒数 × 20
- **计分配置 JSON 化**：基础分、连击倍率、奖励系数、限时秒数、目标缩放、星级倍率、关卡表全部放在 `config/scoring.json`；加载优先级为 exe 同目录 `scoring.json`（免重编译覆盖）→ 资源内 `:/config/scoring.json` → 代码默认值，缺字段或类型错误自动回退
- **实现**：`ScoreManager` 全静态；每轮计分在 `BoardWidget::startClearPhase` 中完成并发出 `scored`，页面在 `turnFinished` 时调用 `settle / settleTimed` 完成奖励与星级结算
