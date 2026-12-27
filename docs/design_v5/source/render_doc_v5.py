# -*- coding: utf-8 -*-
import os
HERE = os.path.dirname(os.path.abspath(__file__))
BASE = os.path.dirname(HERE)
exec(open(os.path.join(HERE, "build_doc.py"), encoding="utf-8").read())

OUT = os.path.join(BASE, "宝石消消乐_设计文稿与项目架构_v5.0.docx")
DIAG = os.path.join(BASE, "diagrams")

doc.core_properties.title = "宝石消消乐 · 设计文稿与项目架构 v5.0"
doc.core_properties.author = "GemFlow 项目组"
doc.core_properties.subject = "数据结构综合实训 · 专题 06"
doc.core_properties.comments = "v5.0，代码基线 GemFlow main@aefc44b"

# ===================== 封面 =====================
for _ in range(3):
    doc.add_paragraph()

p = doc.add_paragraph()
r = p.add_run("宝石消消乐")
set_font(r, name="微软雅黑", size=30, bold=True, color=INK)

p = doc.add_paragraph()
p.paragraph_format.space_after = Pt(3)
r = p.add_run("设计文稿与项目架构")
set_font(r, name="微软雅黑", size=15, color=ACC)

p = doc.add_paragraph()
r = p.add_run("数据结构综合实训 · 专题 06")
set_font(r, size=10, color=GRAY)

p = doc.add_paragraph()
p.paragraph_format.space_before = Pt(2)
pPr = p._element.get_or_add_pPr()
pbdr = OxmlElement("w:pBdr")
bottom = OxmlElement("w:bottom")
bottom.set(qn("w:val"), "single"); bottom.set(qn("w:sz"), "12")
bottom.set(qn("w:space"), "6"); bottom.set(qn("w:color"), "1D4ED8")
pbdr.append(bottom); pPr.append(pbdr)

doc.add_paragraph()
for i, txt in enumerate(["版本  v5.0（定稿）", "日期  2026-12", "基线  GemFlow main@aefc44b", "范围  三种模式 · 六关 · 图形界面"]):
    p = doc.add_paragraph()
    p.paragraph_format.space_after = Pt(2)
    if i == 0:
        p.paragraph_format.space_before = Pt(250)
    r = p.add_run(txt)
    set_font(r, size=10, color=GRAY)

doc.add_page_break()

# ===================== 修订说明 =====================
h1("修订说明")
body("v4.0 写于实现之前，描述的是提案：GameView / GameController / MatchEngine / BoardModel 四层架构、匹配队列与事件日志、撤销栈、BFS 连通块、特殊棋子、冰块、拖拽和提示等。v5.0 以 GemFlow 仓库 main 分支 aefc44b（2026-12-22）的源码、配置与已合入文档为基线完成定稿：统一全文的类名、模块边界、规则与数值，重画架构图并新增核心类图、时序图、状态机图和数据结构对应图。")
body("本稿不再把未实装的设计写成现行规则：尚未进入实现的条目在范围表中列入「后续规划」，并在 7.7 节逐项对照。数值均以 config/scoring.json 的默认值为准。")
bullet("类与模块：GameView / GameController / BoardModel 的职责由 pages 的页面类、BoardWidget 与 GemBoard 承担；MatchEngine、ScoreManager、ProgressStore 为静态逻辑类。")
bullet("规则数值：改为实际的 300 / 500 / 800 等基础分表、1.0 / 1.2 / 1.5 星级、20 分/秒时间奖励、六关均为 120 秒。")
bullet("新增图：图 1 数据结构对应、图 2 架构图、图 3 类图、图 4 时序图、图 5 状态机。")
bullet("删除/降级：v4.0 的队列、事件日志、撤销栈、BFS、特殊棋子、冰块、拖拽、提示与主动洗牌等列为「后续规划」。")
body("阅读约定：文中代码为源码节选（省略函数体与注释），文件路径相对仓库根目录；「当前实现」均指上述 commit 的 GemFlow。")

# ===================== 1 项目概述 =====================
h1("项目概述", "1")

h2("定位", "1.1")
body("GemFlow（宝石消消乐）是一款 8 列 × 8 行的单机三消游戏，用 C++17 与 Qt 6 Widgets 编写，在 Windows 桌面运行。玩家交换相邻的两颗宝石，使三颗及以上同色宝石在横、纵方向连成一线即可消除；消除后宝石下落、顶部补充，若又形成匹配则继续级联。")
body("游戏提供步数、限时两种闯关模式，以及当前作为测试版的休闲模式；前六关的步数、目标分和计分规则来自 config/scoring.json，通关成绩写入本地 progress.json。整局离线，没有账号体系。")

h2("目标用户", "1.2")
body("在通勤、午休、睡前用碎片时间游玩的休闲玩家。8×8 棋盘固定在一屏内，无需缩放或拖动；关卡目标分、当前分数与剩余步数（或剩余时间）都在棋盘上方同屏可见。")

h2("范围", "1.3")
table(["当前实现（v5.0 基线）", "不在本版范围（后续规划）"],
      [["三种模式：步数、限时、休闲（测试版）", "联网、排行榜、账号体系"],
       ["六关数值配置；关卡页 12 个关卡入口", "关卡编辑器"],
       ["普通三消、交叉合并、级联（≤20 轮）、死局检测、自动洗牌", "特殊棋子（直线 / 炸弹 / 彩虹）及组合"],
       ["计分、连击倍率、星级、步数 / 限时奖励", "冰块（单层 / 双层）与第二类障碍物"],
       ["本地进度 progress.json（两模式独立解锁）", "提示、主动洗牌、撤销、回放、断点续玩"],
       ["图形界面、暂停 / 退出确认、规则说明页", "音效、完整设置页、剧情与角色养成"]],
      [8.2, 7.2], cap="表 1  项目范围",
      align=[WD_ALIGN_PARAGRAPH.LEFT, WD_ALIGN_PARAGRAPH.LEFT])
body("「当前实现」一栏以 main@aefc44b 的代码与 config/scoring.json 为准。v4.0 中作为设计提出的特殊棋子、冰块、撤销回放、提示等未进入本版实现；它们只在「后续规划」中保留。")

h2("代码基线", "1.4")
body("本稿的源码依据为 1oxyo11/GemFlow 的 main 分支，commit aefc44b（2026-12-22）。核心实现在 game/、core/、pages/ 三个目录；配置在 config/scoring.json；棋盘、宝石与字体等素材在 assets/，由 resources.qrc 编进 Qt 资源。")
body("文中代码是源码节选，统一省略函数体与注释；与实现存在差异的 v4.0 内容集中在 7.7 节说明。")

# ===================== 2 三种模式 =====================
h1("三种模式", "2")

h2("步数模式", "2.1")
body("每关的初始步数来自 config/scoring.json 的 levels[].moves：前六关依次为 20、20、22、22、24、25 步。只有有效交换会扣 1 步；无效交换会被换回原位，不扣步，也不计分。")
body("一次交换引发的全部级联播完后，BoardWidget 发出 turnFinished()，MovesPage::onTurnFinished() 再判定：实际消除得分达到本关目标分即通关；未达标且还有步数则继续；未达标且步数用尽则失败。也就是说，是否结束看的是「一个完整回合结束」，不是扣步的瞬间。")
body("通关时剩余步数 ×100 计入最终得分；按最终得分达到目标分的 1.0 / 1.2 / 1.5 倍分别得 1 / 2 / 3 星。失败不评星、不计奖励。结算结果写入 progress.json 的 levels 节，并保留最高星数与最高分。")

h2("限时模式", "2.2")
body("每局 120 秒，六关相同（timed.seconds）。交换不消耗次数；无效交换只是白费时间。")
body("限时目标分 = 同关步数目标分 × 0.85（timed.targetScale），六关依次为 2550、3400、4250、5100、6800、8500。")
body("计时由 QElapsedTimer 记真实经过时间，QTimer(100ms) 只负责刷新 HUD。暂停弹窗、退出确认弹窗与页面隐藏期间会停表，恢复后从冻结的剩余毫秒继续，暂停时间不计入。")
body("倒计时归零时停表并锁输入（setInputEnabled(false)）。若棋盘正在播交换 / 消除 / 级联 / 洗牌动画，则先让已确认的这一回合播完，再由 turnFinished() 或 boardIdle() 统一结算；棋盘空闲则立即结算。实际消除得分 ≥ 限时目标分即通关，否则失败。通关奖励 = 剩余秒数 ×20；失败不计奖励。")
body("限时模式进度写入 progress.json 的 timedLevels 节，与步数模式独立解锁。")

h2("休闲模式（当前为测试版）", "2.3")
body("从模式选择页直接进入，不经过关卡选择。无步数、无时间限制：只把每轮 scored 的分数累加显示在信息栏，不判胜负、不写进度。")
body("死局自动洗牌照常；没有暂停按钮，左上角返回需确认，确认后回到模式选择页。")
body("v4.0 所写「达到目标后可手动结束、记录最高分、不评三星」的正式版休闲模式尚未实现，列入后续规划。")

h2("模式边界", "2.4")
body("模式差异不进入棋盘和匹配算法：GemBoard 与 MatchEngine 没有模式字段，BoardWidget 也不认识当前模式。三个对局页面分别 connect BoardWidget 的通用信号，各自维护步数 / 计时 / 分数 / 结算，并在需要时调用 ScoreManager 与 ProgressStore。")
body("因此，匹配、级联、洗牌三种模式共用同一套实现；扣步、倒计时、结算与存档由页面负责。")
table(["模式", "进入方式", "限制", "目标分", "通关奖励", "进度存档"],
      [["步数模式", "模式选择 → 选关", "20~25 步；有效交换 −1 步", "levels[].targetScore", "剩余步数 ×100", "levels"],
       ["限时模式", "模式选择 → 选关", "120 秒；暂停停表", "步数目标 ×0.85", "剩余秒数 ×20", "timedLevels"],
       ["休闲模式（测试）", "模式选择 → 直接进入", "无步数 / 时间限制", "—", "—", "不写"]],
      [2.4, 2.9, 3.3, 2.3, 2.3, 1.9], cap="表 2  三种模式对照", size=8.8,
      align=[WD_ALIGN_PARAGRAPH.LEFT, WD_ALIGN_PARAGRAPH.LEFT, WD_ALIGN_PARAGRAPH.LEFT,
             WD_ALIGN_PARAGRAPH.CENTER, WD_ALIGN_PARAGRAPH.CENTER, WD_ALIGN_PARAGRAPH.CENTER])

# ===================== 3 核心玩法 =====================
h1("核心玩法", "3")

h2("棋盘与初始化", "3.1")
body("8 行 × 8 列。代码坐标用 (row, col)：row 自上而下、col 自左向右，都从 0 开始；数据结构为 GemType m_cells[8][8]，取值 Red、Orange、Yellow、Green、Blue、Purple 和 Empty。")
body("GemBoard::generate() 按行优先随机填充六种宝石：如果新宝石会和左边两颗或上边两颗同色凑成三连，就重摇。故开局满足「无现成三连」。接着页面用 MatchEngine::hasPossibleMove() 检查是否有可行交换；若开局即死局，调用 shuffle() 重排。")
body("随机数来自 QRandomGenerator::global()；当前没有可注入的随机种子，测试通过固定盘面注入。")

h2("输入与交换", "3.2")
body("只支持鼠标左键点选：首次点击选中并高亮；再点上下左右相邻的一格就交换；重复点同一颗或点网格外取消选中；点不相邻的格改为选中新格。当前没有 v4.0 所写的拖拽。")
body("选中后先调用 GemBoard::swapCells() 改数据，再播 200ms 交换动画。动画结束后用 MatchEngine::hasMatch() 检查：有匹配则发 validSwap() 并进入消除；无匹配则把数据换回、播 200ms 回弹，再发 boardIdle()。")
body("当 m_inputEnabled == false 或 m_phase != Phase::Idle 时，mousePressEvent 直接返回，不接受点击。")

h2("匹配与合并", "3.3")
body("横向或纵向连续 3 颗及以上同色宝石记为一个 Run。横段与纵段只要有共享格，就用并查集并成同一组：L 形、T 形、十字形因此算一组；组内格坐标去重，组与组不重叠，一轮中同一格只消一次。Empty 不参与匹配。")
body("四连、五连及更长的直线都按普通匹配整组消除，不生成特殊棋子。")

h2("消除、下落与级联", "3.4")
body("一轮的顺序固定：findGroups() 找组并计分 → 消除动画 180ms → clearCells() 置空 → dropAndRefill() 压缩并补新 → 下落动画 → 仍有匹配则隔 80ms 进下一轮。")
body("下落按列从底向上用双指针：非空宝石向下压紧并保持相对顺序，顶部空位填入随机六色宝石。FallMove 记录动画需要的位移：row、col 是落点，fromRow 是起点；fromRow < 0 表示从棋盘上方补入的新宝石。")
body("一次玩家交换引发的连续消除称为级联。BoardWidget 用 m_cascade 记轮数：第 k 轮计分取 combo = k，单次交换最多 kMaxCascade = 20 轮；下一次玩家主动交换时 m_cascade 清零，连击倍率从 ×1.0 重新起算。")
body("所有级联播完、盘面稳定后，BoardWidget 先发 turnFinished() 让页面判定胜负；若未结算、输入仍允许且盘面无可行交换，则进入自动洗牌。")
body("边界：达到 20 轮上限时源码不再续播下一轮，并照常发 turnFinished()；此时盘面可能仍有匹配。shuffle() 的返回值也没有被调用方检查。这两处需要实测确认，本稿不作为已验收保证。")

h2("死局检测与自动洗牌", "3.5")
body("hasPossibleMove() 在棋盘副本上枚举所有向右、向下的相邻对（8×8 最多 112 对），跳过同色与含空格的交换；每对交换后调 hasMatch() 再换回。它不修改原盘。")
body("检测到死局时调用 MatchEngine::shuffle()：把 64 颗宝石收进一维数组，用 Fisher–Yates 打乱并写回，要求同时满足 !hasMatch 且 hasPossibleMove；最多 50 次。仍不满足就 generate() 重新发盘，再试 50 次；最后返回 false。")
body("当前只有死局自动洗牌：没有空闲 6 秒提示，也没有玩家主动洗牌入口。自动洗牌不扣步、不扣分；完成后在棋盘中央提示「棋盘已重新排列」约 1.2 秒（QTimer）。")

h2("计分与星级", "3.6")
body("分数组件是 ScoreManager（全部为 static 成员），配置来自 config/scoring.json；程序同目录的同名 scoring.json 可覆盖内置资源。")
table(["项目", "取值", "说明"],
      [["直线 3 连", "300", "matchScores.triple"],
       ["直线 4 连", "500", "matchScores.four"],
       ["直线 5 连", "800", "matchScores.five"],
       ["非直线交叉组（不足 6 颗）", "700", "matchScores.lt；L / T / 十字形"],
       ["6 颗及以上", "1000 + (n−6) × 200", "sixPlusBase / sixPlusStep"],
       ["连击倍率", "第 1~5+ 轮：×1.0 / 1.5 / 2.0 / 2.5 / 3.0（封顶）", "comboMultipliers，第 k 轮取下标 k−1"],
       ["步数模式奖励", "每剩 1 步 +100", "仅通关后计入"],
       ["限时模式奖励", "每剩 1 秒 +20", "仅通关后计入"],
       ["星级阈值", "目标分 ×1.0 / ×1.2 / ×1.5 → 1 / 2 / 3 星", "按最终得分比较"],
       ["特殊棋子预留", "每额外 +50；组合 +300", "接口未接入，不计分"]],
      [3.6, 6.6, 4.6], cap="表 3  计分规则（默认配置）", size=8.8,
      align=[WD_ALIGN_PARAGRAPH.LEFT, WD_ALIGN_PARAGRAPH.LEFT, WD_ALIGN_PARAGRAPH.LEFT])
body("每轮得分 = 本轮各组基础分之和 × 该轮连击倍率，qRound 取整。实际消除得分由每轮的 scored 信号累加。")
body("通关门槛只看实际消除得分（不含奖励）：actualScore ≥ target 才通关，否则失败、0 星、无奖励。通关后最终得分 = 实际得分 + 对应模式的奖励，再用最终得分相对目标分评星。")
body("例：一次交换首轮普通三连得 300 分；若它引发第二轮三连，第二轮得 300 × 1.5 = 450，两轮合计 750。")

h2("局内回合流程", "3.7")
body("① 点击相邻格 → swapCells() → 200ms 动画 → hasMatch()；")
body("② 无匹配 → 换回 + 200ms 回弹 → boardIdle()；")
body("③ 有匹配 → emit validSwap()（步数模式扣 1 步）→ m_cascade = 0 → 找组计分发 scored → 消除 → 下落 → 若仍有匹配则下一轮；")
body("④ 全部结束后 emit turnFinished() → 页面结算或继续；若未结束且无可行交换，自动洗牌 → emit boardShuffled() / boardIdle()。")
body("更完整的调用时序见 7.4 的图 4。")

# ===================== 4 关卡与数值 =====================
h1("关卡与数值", "4")

h2("前六关参数", "4.1")
body("config/scoring.json 的 levels 表给出六关，限时目标 = qRound(targetScore × timed.targetScale)。")
table(["关卡", "步数", "步数目标分", "限时目标分", "限时秒数"],
      [["1", "20", "3000", "2550", "120"],
       ["2", "20", "4000", "3400", "120"],
       ["3", "22", "5000", "4250", "120"],
       ["4", "22", "6000", "5100", "120"],
       ["5", "24", "8000", "6800", "120"],
       ["6", "25", "10000", "8500", "120"]],
      [1.8, 2.2, 3.2, 3.2, 2.6], cap="表 4  前六关参数",
      align=[WD_ALIGN_PARAGRAPH.CENTER]*5)
body("所有关卡限时统一 120 秒；当前没有冰块、特殊棋子等按关解锁的机制。")
body("关卡页固定显示 12 个关卡圆盘。levels 只有 6 行时，第 7–12 关用 levelIndex 的 qBound 沿用最后一行数值；要继续扩关，在 levels 数组追加即可。")

h2("解锁与进度", "4.2")
body("ProgressStore 在 exe 同目录读写 progress.json：levels 是步数模式，timedLevels 是限时模式，两节独立。第 1 关恒解锁；第 N 关（N>1）需要同模式第 N−1 关已通关（isUnlocked）。")
body("通关时 markCleared 记录 cleared、最高星数与最高分 finalScore（只升不降），并立即落盘（QSaveFile 原子写入）。")
body("当前没有对局断点：中途退出只确认退出，不回存本局盘面与分数；progress.json 存的只是已通关成绩与最高分，不是存档。")

h2("难度曲线", "4.3")
body("前六关步数由 20 增加到 25，步数目标分由 3000 增加到 10000，限时目标随之增加（时间固定 120 秒）。当前难度只由目标分、步数两个数值控制，没有每关新增机制。")
body("v4.0 规划过「每关引入一种新机制」（四连、五连、冰块、炸弹、组合）的曲线；本版实现未包含这些机制。")

# ===================== 5 界面与交互 =====================
h1("界面与交互", "5")

h2("页面导航", "5.1")
body("Widget 是顶层无边框窗口，内部用 QStackedWidget 管理 8 个页面（页面均继承 BasicLayout）；Widget 构造时创建全部页面并 connect 页面信号完成切页。")
body("StartPage →（开始）→ ModePage → 步数 / 限时 → LevelPage →（选关）→ MovesPage / TimedPage；ModePage →（休闲）→ CasualPage 直接开局；ModePage 的「?」→ FnqPage（规则说明）；StartPage 的设置 → SettingsPage。各页的 backClicked() 返回上一级。")
body("LevelPage 由 setMode(ProgressStore::Mode) 决定读哪一份进度、选关后进哪个对局页：步数 / 限时共用同一页，各自独立进度。设置页目前只有返回按钮；规则说明页是静态文字。")

h2("输入", "5.2")
body("对局输入全部在 BoardWidget::mousePressEvent 处理（左键）：无选中时选中点击格并高亮；点同一格取消选中；点上下左右相邻格则 swapCells() 进入 200ms 交换动画；点不相邻格把选中改到新格；点网格外取消选中。")
body("只在 m_inputEnabled 且 m_phase == Phase::Idle 时接受；结算 / 暂停时页面调 setInputEnabled(false)。当前不支持拖拽或触控，仅鼠标左键。")

h2("动画与刷新", "5.3")
table(["环节", "时长", "实现与表现"],
      [["交换 / 回弹", "200 ms", "QTimeLine，InOutCubic；无效交换还原数据后同一时间轴反向播回"],
       ["消除", "180 ms", "QTimeLine，OutQuad；尺寸缩小、淡出"],
       ["单格下落", "220 ms", "总时长 = 220ms × 本轮最大下落格数；各宝石按距离分别落定"],
       ["级联间隔", "80 ms", "QTimer::singleShot；间隔期间 Phase 为 CascadeDelay，不接受输入"],
       ["洗牌", "640 ms", "QTimeLine，InOutCubic；缩放、旋转、弧线移位"],
       ["洗牌提示", "1200 ms", "棋盘中央「棋盘已重新排列」浮层显示时长"],
       ["结算弹窗", "立即显示", "直接 show()；没有 v4.0 写的 400ms 淡入 / 可跳过"],
       ["HUD 刷新", "100 ms", "QTimer；剩余秒数变化才更新（remainingSeconds 向上取整）"]],
      [2.4, 1.8, 10.6], cap="表 5  动画与刷新时间", size=8.7,
      align=[WD_ALIGN_PARAGRAPH.LEFT, WD_ALIGN_PARAGRAPH.CENTER, WD_ALIGN_PARAGRAPH.LEFT])
body("动画不改判定顺序：交换先改数据，动画结束才查 hasMatch；消除动画结束才 clearCells 并 dropAndRefill。")

h2("信息栏与弹窗", "5.4")
body("顶部横幅显示「第 N 关」或「休闲模式」。信息板（HudPlate）按模式显示：步数模式「步数 / 分数 / 目标分」，限时模式「时间 / 分数 / 目标分」，休闲模式只显示「分数」。")
body("暂停与退出：步数 / 限时页有暂停按钮，暂停弹窗期间锁输入；限时页同时冻结计时。返回弹退出确认，确认退出则本局作废（不存盘），回关卡选择页；休闲模式无暂停按钮，确认退出后回模式选择页。")
body("结算：通关弹 StarDialog（按结算星数切换 1/2/3 星边框，显示最终得分、消除得分与奖励明细）；失败弹 ConfirmDialog（「步数用尽，挑战失败」或「时间耗尽，挑战失败」）。结算期间 setInputEnabled(false)。")
body("未实现：音效、可改设置、动画速度、提示、撤销、重开一局入口等。")

# ===================== 6 数据结构 =====================
h1("数据结构与算法", "6")
body("当前实现的重点是「二维数组 + 线性表 + 并查集 + 双指针 + Fisher–Yates」，没有照搬 v4.0 的队列 / 栈 / BFS / 事件日志设计。核心逻辑在 game/ 的静态函数里，可脱离 QWidget 单独调用。")
figure(os.path.join(DIAG, "01_datastructures.png"), "图 1  数据结构与算法对应（当前实现）", 15.4)

h2("二维数组：棋盘状态", "6.1")
body("GemBoard 用 GemType m_cells[8][8] 存整个棋盘，并用默认拷贝构造备份（hasPossibleMove 的 probe）。at(row,col) 返回 const 引用，setCell 直接改写，swapCells 仅做 std::swap、不检查邻接。定位 O(1)，行优先连续存储。")
body("未采用哈希表（只有 64 格，指针与哈希开销大）或「一维数组 + 下标函数」；二维下标直接对应行、列。")

h2("线性表：匹配段与位移表", "6.2")
body("findGroups 先构造 QVector<Run> runs（Run 内含 QVector<CellPos>），再返回 QVector<QVector<CellPos>> groups。清除用 QVector<CellPos> m_clearCells，下落的动画位移用 QVector<FallMove> m_fallMoves，洗牌用 QVector<ShuffleMove>。这些 Qt 顺序容器用于收集 / 遍历 / push_back；本实现不存储事件日志。")

h2("并查集：合并交叉匹配", "6.3")
body("每个 Run 是一个结点，parent 的长度为 runs.size()。findRoot 沿 parent 向上并路径压缩（parent[i] = parent[parent[i]]），unite 把两个根挂到一起。两两调用 shareCell 比较，共享格则 union。最后按根归入 groups，逐格做一次线性去重后追加。")
body("8×8 棋盘水平、垂直方向各最多产生 8 个 Run，实际 R 很少。复杂度：扫描 O(W·H)；两两比较最坏 O(R²·L²)；并查集单次查询近似 O(1)（路径压缩）。整体不能简写为 O(W·H)。")

h2("双指针：下落压缩", "6.4")
body("dropAndRefill 对每列从底向上扫：write 从 ROWS−1 开始，指向下一颗宝石的落点；row 从底扫到顶，遇 Empty 跳过；遇非空就写到 write 行并清空原 row，记录 FallMove{write, col, row}，然后 write--。扫完后 [0, write] 是空位，从下往上 randomGem 填入，并让 FallMove.fromRow = row − newCount（负数 → 从棋盘上方滑入）。")
body("单次 O(W·H)；非空宝石的相对上下顺序不变。动画时长 = 220ms × 本轮最大下落格数（m.row − m.fromRow 的最大值）。")

h2("随机与洗牌", "6.5")
body("GemBoard::generate 在每格重摇直到不与左侧两颗 / 上方两颗形成三连；shuffle 用 Fisher–Yates 原地打乱一维 gems 数组，按行写回后验收 !hasMatch && hasPossibleMove；最多 maxAttempts = 50 次，否则用 generate() 重发并再验 50 次。都失败返回 false（此时盘面停在最后一次尝试）。随机源是 QRandomGenerator::global()，无种子注入。")
body("洗牌不扣步、不扣分，由 BoardWidget 在稳定且无可行交换时自动触发。")

h2("状态与计时", "6.6")
body("BoardWidget::Phase 有 6 个值：Idle、Swapping、Clearing、Falling、CascadeDelay、Shuffling。m_phase == Idle 且 m_inputEnabled 才接鼠标。QTimeLine 驱动四种动画，QTimer::singleShot 负责 80ms 级联间隔；TimedPage 用 QElapsedTimer（真实经过）+ QTimer(100ms)（刷新 HUD）分离计时。详见 7.5 的状态图。")

h2("复杂度汇总", "6.7")
table(["操作", "主要结构", "复杂度 / 上界", "8×8 量级"],
      [["定位一格", "二维数组", "O(1)", "常数"],
       ["扫描匹配 findGroups", "线性表 + 并查集", "O(W·H) + O(R²·L²)", "64 格；R ≤ 16"],
       ["下落补充 dropAndRefill", "列内双指针 + FallMove 表", "O(W·H)", "64 格"],
       ["死局检测 hasPossibleMove", "棋盘副本 + 相邻交换枚举", "最多 112 次 hasMatch", "112 对"],
       ["洗牌 shuffle", "Fisher–Yates", "≤ 50 次重排 + 50 次 generate，可能失败", "最多 128 次尝试"],
       ["交换 swapCells", "二维数组", "O(1)", "一次 std::swap"],
       ["整步解析（含级联）", "上式循环 ≤ 20 轮", "每轮 findGroups / 下落 / 计分", "取决于级联"]],
      [3.2, 3.6, 5.2, 3.4], cap="表 6  关键操作的复杂度上界", size=8.6,
      align=[WD_ALIGN_PARAGRAPH.LEFT, WD_ALIGN_PARAGRAPH.LEFT, WD_ALIGN_PARAGRAPH.LEFT, WD_ALIGN_PARAGRAPH.LEFT])
body("注：R 为段数，L 为段长。扫描是线性的，但两两相交检查与多次 hasMatch 不能省略。")

h2("结构定义", "6.8")
code("""enum GemType { Red, Orange, Yellow, Green, Blue, Purple, Empty };

class GemBoard {
public:
    static constexpr int ROWS = 8;
    static constexpr int COLS = 8;
    void generate();
    GemType at(int row, int col) const { return m_cells[row][col]; }
    void setCell(int row, int col, GemType gem) { m_cells[row][col] = gem; }
    void swapCells(int r1, int c1, int r2, int c2);
private:
    GemType m_cells[ROWS][COLS] = {};
};

struct CellPos { int row = 0; int col = 0; };
struct FallMove { int row = 0; int col = 0; int fromRow = 0; };

class MatchEngine {
public:
    static constexpr int kMaxCascade = 20;
    static QVector<QVector<CellPos>> findGroups(const GemBoard &board);
    static bool hasMatch(const GemBoard &board);
    static bool hasPossibleMove(const GemBoard &board);
    static bool shuffle(GemBoard &board, int maxAttempts = 50);
    static void clearCells(GemBoard &board, const QVector<CellPos> &cells);
    static QVector<FallMove> dropAndRefill(GemBoard &board);
};""", cap="代码 1  棋盘与匹配引擎的核心声明（节选）")

# ===================== 7 软件架构 =====================
h1("软件架构", "7")

h2("模块划分", "7.1")
body("代码按职责分 core、pages、game 三个源码目录，加上入口 main.cpp、配置与资源：")
table(["目录", "职责", "主要类 / 文件"],
      [["core/", "窗口外壳、公共卡片布局、对话框", "Widget、BasicLayout、CardWidget、ConfirmDialog、StarDialog"],
       ["pages/", "8 个页面与各自业务状态；对局页就是模式控制器", "StartPage、ModePage、LevelPage、MovesPage、TimedPage、CasualPage、FnqPage、SettingsPage"],
       ["game/", "棋盘模型、匹配算法、棋盘控件、计分、进度", "GemBoard、MatchEngine、BoardWidget、ScoreManager、ProgressStore"],
       ["config/ · assets/ · resources.qrc", "计分与关卡 JSON、图片字体资源、Qt 资源清单", "scoring.json、board.png、gem_*.png"],
       ["tests/", "参考算法与真实接入测试；不参与游戏运行", "tests/README.md、tests/integration/"]],
      [2.5, 5.0, 7.9], cap="表 7  源码目录与职责", size=8.7,
      align=[WD_ALIGN_PARAGRAPH.LEFT, WD_ALIGN_PARAGRAPH.LEFT, WD_ALIGN_PARAGRAPH.LEFT])

h2("整体架构", "7.2")
body("图 2 按「入口 → 页面 → 交互控件 → 逻辑 → 数据」画出实际依赖。BoardWidget 是连接页面与纯逻辑层的枢纽：页面持有它、订阅它的信号；它持有 GemBoard* 并静态调用 MatchEngine / ScoreManager。页面还直接调用 ScoreManager 结算与 ProgressStore 写进度（图中以页面框内的调用文字表示）。")
body("这个分层与 v4.0 的 GameView / GameController / MatchEngine / BoardModel 四层方案不同：没有独立的 GameController 或 GameView 类，状态与模式判定放在对局页，绘制和动画在 BoardWidget。")
figure(os.path.join(DIAG, "02_architecture.png"), "图 2  软件架构与模块依赖（main@aefc44b）", 15.4)

h2("核心类图", "7.3")
body("图 3 列出与对局直接相关的核心类。读图：空心三角加左侧汇流线表示继承，◆ 表示页面持有 BoardWidget 的组合关系（每个对局页同时以值成员持有 GemBoard m_board）；实线箭头表示静态调用 / 依赖。页面到 ScoreManager / ProgressStore 的调用写在对应页面的成员列表里。")
body("确切的类间调用：MovesPage 和 TimedPage 的 onTurnFinished() 调用 ScoreManager::settle / settleTimed 并调用 ProgressStore::markCleared；LevelPage 用 ProgressStore::isUnlocked 决定哪个关卡可点。StartPage、ModePage、FnqPage、SettingsPage 同继承 BasicLayout；Widget 用 QStackedWidget 切页。")
figure(os.path.join(DIAG, "03_class_diagram.png"), "图 3  核心类图（省略 Widget、部分页面与私有绘图细节）", 15.4)

h2("回合时序", "7.4")
body("主路径见 图 4。要点：① 页面必须等 turnFinished() 后才判定胜负；② 无效交换也走 boardIdle()；③ 时限耗尽不立即判负：如果棋盘还忙，要等它空闲。时序图中的 BoardWidget ↔ 模式页面消息就是 Qt 的 connect 信号槽。")
figure(os.path.join(DIAG, "04_sequence.png"), "图 4  一次有效交换的时序（正常路径）", 15.4)

h2("状态机", "7.5")
body("BoardWidget::Phase 共六个状态：Idle、Swapping、Clearing、Falling、CascadeDelay、Shuffling。只有 Idle 且 m_inputEnabled 才响应鼠标点击；任何非 Idle 状态都相当于输入锁。状态机由 BoardWidget 的 m_phase 驱动，修改发生在 QTimeLine::finished 回调、startClearPhase() 与 startShufflePhase() 中。图 5 用编号对应迁移条件；达到 20 轮上限时直接走 turnFinished → Idle 分支，属于待确认边界。")
figure(os.path.join(DIAG, "05_state_machine.png"), "图 5  BoardWidget 动画状态机（Phase）", 15.4)

h2("依赖规则", "7.6")
bullet("game/ 不包含 pages/ 或 core/ 的头文件：MatchEngine 只依赖 GemBoard；ScoreManager 只依赖 matchengine.h 中的 CellPos；ProgressStore 只依赖 Qt。")
bullet("BoardWidget 通过构造函数接收 GemBoard *model（不拥有模型）；页面以值成员 GemBoard m_board 持盘并传 &m_board。")
bullet("pages/ 通过 Qt 信号槽订阅 BoardWidget；BoardWidget 不知道页面的具体类型，也不 include 页面头文件。")
bullet("页面之间不直接 include：切换页面由 core/widget.cpp 的 Widget 集中 connect。")
bullet("不使用全局变量保存对局状态；配置缓存、进度缓存为各自 cpp 中的函数内 static。main.cpp 只构造 QApplication、设置字体 / 图标并显示 Widget。")

h2("与 v4.0 设计的对照", "7.7")
table(["v4.0 草案", "v5.0 当前实现（main@aefc44b）"],
      [["四层：GameView / GameController / MatchEngine / BoardModel",
        "没有独立控制器与 View 类：对局页面承担模式控制，BoardWidget 负责绘制、输入与动画，MatchEngine 静态算法，棋盘用 GemBoard"],
       ["匹配队列 MatchQueue + 事件日志 EventLog + 撤销栈 SnapshotStack → 解析流水线",
        "无这些对象；BoardWidget::Phase + QTimeLine 状态机驱动回合；计分经 scored(int) 信号上报"],
       ["图 + BFS 识别连通块；跨行列统计 L / T / 十字",
        "横纵线性扫描 + 并查集合并共享格；四连、五连只作普通匹配，不生成特殊棋子"],
       ["特殊棋子（直线 / 炸弹 / 彩虹）组合；冰块单 / 双层",
        "未实现；ScoreManager 留有 calculateSpecialScore / calculateSpecialComboBonus 两个预留函数，无调用路径"],
       ["每颗 60 × 规模倍率；星级 1.0 / 1.4 / 1.8；时间奖励 5 分/秒；限时关卡 100~120 秒",
        "300 / 500 / 800 等基础分表；星级 1.0 / 1.2 / 1.5；时间奖励 20 分/秒；六关均 120 秒"],
       ["拖拽、空闲 6 秒提示、主动洗牌扣 1 步、撤销回放、断点续玩",
        "未实现；只有鼠标点击与死局自动洗牌（不扣步、不扣分）"]],
      [6.8, 8.6], cap="表 8  v4.0 设计 → 当前实现对照", size=8.4,
      align=[WD_ALIGN_PARAGRAPH.LEFT, WD_ALIGN_PARAGRAPH.LEFT])
body("v4.0 作为历史草案保留；本稿所有描述以当前实现为准。")

# ===================== 8 接口设计 =====================
h1("接口设计", "8")

h2("约定", "8.1")
body("坐标用 (row, col)，row 为行、col 为列，从 0 开始。逻辑层 MatchEngine / ScoreManager / ProgressStore 全为静态成员，没有实例状态；BoardWidget 通过构造注入 GemBoard*（不拥有）。对局页持有 GemBoard 值成员和 BoardWidget* 子控件；控件通过信号把事件回传页面。")
body("所有接口都不弹窗、不读 UI：页面把信号转成扣步、计分、结算和弹窗。")

h2("核心接口", "8.2")
code("""class GemBoard {
public:
    static constexpr int ROWS = 8, COLS = 8;
    void generate();
    GemType at(int row, int col) const;
    void setCell(int row, int col, GemType gem);
    void swapCells(int r1, int c1, int r2, int c2);
private:
    GemType m_cells[ROWS][COLS] = {};
};

class MatchEngine {
public:
    static constexpr int kMaxCascade = 20;
    static QVector<QVector<CellPos>> findGroups(const GemBoard &board);
    static bool hasMatch(const GemBoard &board);
    static bool hasPossibleMove(const GemBoard &board);
    static bool shuffle(GemBoard &board, int maxAttempts = 50);
    static void clearCells(GemBoard &board, const QVector<CellPos> &cells);
    static QVector<FallMove> dropAndRefill(GemBoard &board);
};

class BoardWidget : public QWidget {
    Q_OBJECT
public:
    explicit BoardWidget(GemBoard *model, QWidget *parent = nullptr);
    void resetForNewGame();
    void setInputEnabled(bool enabled);
    bool isBusy() const;
signals:
    void validSwap();
    void scored(int points);
    void turnFinished();
    void boardShuffled();
    void boardIdle();
};""", cap="代码 2  棋盘、匹配引擎与棋盘的信号接口（节选）")

code("""struct SettleResult {
    int level = 1, targetScore = 0, actualScore = 0;
    bool passed = false;
    int moveBonus = 0, timeBonus = 0, finalScore = 0, stars = 0;
};

class ScoreManager {                       // 全部为 static
public:
    static int calculateMatchScore(const QVector<CellPos> &group);
    static int calculateComboScore(int baseScore, int combo);
    static int calculateStars(int finalScore, int targetScore);
    static SettleResult settle(int actualScore, int remainingMoves, int level);
    static SettleResult settleTimed(int actualScore, int remainingSeconds, int level);
    static int targetForLevel(int level);
    static int movesForLevel(int level);
    static int timedSeconds();
    static int timedTargetForLevel(int level);
};

class ProgressStore {
public:
    enum class Mode { Moves, Timed };
    static bool isCleared(Mode mode, int level);
    static bool isUnlocked(Mode mode, int level);
    static void markCleared(Mode mode, int level, int stars, int finalScore);
    static void reload();
    static QString filePath();
};""", cap="代码 3  结算与进度接口（节选）")

h2("BoardWidget 信号", "8.3")
table(["信号", "发出时机", "connect 方", "页面动作"],
      [["validSwap()", "交换动画结束且 hasMatch() 为真", "MovesPage", "--m_moves；updateHud()"],
       ["scored(int points)", "startClearPhase() 算得本轮连击分后、消除动画前", "三个对局页", "m_score += points；updateHud()"],
       ["turnFinished()", "本轮所有级联播完、盘面稳定、死局洗牌之前", "MovesPage、TimedPage", "onTurnFinished() 判断通关 / 失败"],
       ["boardShuffled()", "洗牌动画 640ms 结束", "三个对局页", "showShuffleToast() 显示 1.2 秒提示"],
       ["boardIdle()", "Phase 回到 Idle（回弹结束、常规结束、洗牌结束）", "TimedPage", "m_timeUp 且未结算时 → settleTimedNow()"]],
      [2.3, 4.5, 2.6, 5.4], cap="表 9  BoardWidget 的信号与订阅者", size=8.0,
      align=[WD_ALIGN_PARAGRAPH.LEFT, WD_ALIGN_PARAGRAPH.LEFT, WD_ALIGN_PARAGRAPH.LEFT, WD_ALIGN_PARAGRAPH.LEFT])

h2("配置与存档", "8.4")
code("""{
  "matchScores": { "triple": 300, "four": 500, "five": 800, "lt": 700,
                   "sixPlusBase": 1000, "sixPlusStep": 200 },
  "comboMultipliers": [1.0, 1.5, 2.0, 2.5, 3.0],
  "specialGemPerExtra": 50, "specialComboBonus": 300,
  "moveBonusPerMove": 100,
  "timed": { "seconds": 120, "targetScale": 0.85, "bonusPerSecond": 20 },
  "starMultipliers": [1.0, 1.2, 1.5],
  "levels": [
    { "targetScore": 3000, "moves": 20 }, { "targetScore": 4000, "moves": 20 },
    { "targetScore": 5000, "moves": 22 }, { "targetScore": 6000, "moves": 22 },
    { "targetScore": 8000, "moves": 24 }, { "targetScore": 10000, "moves": 25 }
  ]
}""", cap="代码 4  config/scoring.json 默认配置（节选，字段完整）")
body("progress.json 位于 exe 同目录；只保存已通关的关卡。示例：")
code("""{
  "levels":     { "1": { "cleared": true, "stars": 2, "bestScore": 4200 } },
  "timedLevels": { "1": { "cleared": true, "stars": 3, "bestScore": 4800 } }
}""", cap="代码 5  progress.json 示例")

h2("典型调用顺序", "8.5")
code("""MovesPage::startLevel(level);
  m_board.generate();
  if (!MatchEngine::hasPossibleMove(m_board)) MatchEngine::shuffle(m_board);
  m_boardWidget->resetForNewGame();

// 玩家点选相邻格后（由 BoardWidget::mousePressEvent 进入）
GemBoard::swapCells(r1, c1, r2, c2) → startSwapAnimation()
  → onSwapFinished() → MatchEngine::hasMatch(*m_model)
  → emit validSwap() → MovesPage: --m_moves
  → startClearPhase() → emit scored(points) → ... → emit turnFinished()
  → MovesPage::onTurnFinished() → ScoreManager::settle(m_score, m_moves, m_level)
  → ProgressStore::markCleared(...)（通关）→ StarDialog::showResult(...)""",
     cap="代码 6  一次有效交换的调用顺序（与图 4 对应）")

# ===================== A 术语表 =====================
h1("术语表", "A")
table(["术语", "含义"],
      [["匹配", "横向或纵向连续 ≥3 颗同色；共享格的段合并为一组（含 L / T / 十字）"],
       ["级联", "一次交换引发的第二轮及之后的消除"],
       ["有效交换", "交换后能形成匹配的相邻格交换（发 validSwap）"],
       ["死局", "不存在任何可行交换的稳定盘面"],
       ["洗牌", "把当前 64 颗宝石重新排列；验证无三连且可行交换"],
       ["级联上限", "单步允许的最大级联轮数，取 20（kMaxCascade）"]],
      [2.8, 12.4], cap="表 10  术语表", size=8.8)

# ===================== B 资料依据 =====================
h1("资料依据", "B")
body("本稿与下列仓库资料交叉核对：docs/01_architecture.md（实际模块与复杂度）、docs/02_api.md（接口约定）、docs/03_class_diagram.md（原始类图与时序）、docs/06_decisions.md（设计与实现差异）、docs/game_design.md（现行玩法）、docs/implementation.md（实现说明）、tests/REVIEW_AND_NEXT_STEPS.md（实测边界与设计差距）。")
body("图表源文件：diagrams/ 目录下的 SVG / HTML 与生成脚本 gen_diagrams_v5.py；各 PNG 宽度 1900 像素，可直接单独引用。文档重新生成脚本为 render_doc_v5.py。")

# ===================== 页脚页码 =====================
footer = doc.sections[0].footer
fp = footer.paragraphs[0]
fp.alignment = WD_ALIGN_PARAGRAPH.CENTER
run = fp.add_run()
fldChar = OxmlElement("w:fldChar"); fldChar.set(qn("w:fldCharType"), "begin")
instr = OxmlElement("w:instrText"); instr.set(qn("xml:space"), "preserve"); instr.text = "PAGE"
fldEnd = OxmlElement("w:fldChar"); fldEnd.set(qn("w:fldCharType"), "end")
run._r.append(fldChar); run._r.append(instr); run._r.append(fldEnd)
set_font(run, size=9, color=GRAY)

doc.save(OUT)
print("saved", OUT, os.path.getsize(OUT))
