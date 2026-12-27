# -*- coding: utf-8 -*-
"""GemFlow v5.0 设计文稿：图表生成源码（SVG → PNG via Edge headless）。"""
import os, subprocess, sys
from pathlib import Path

BASE = Path(__file__).resolve().parent
OUT = BASE.parent / "diagrams"
OUT.mkdir(parents=True, exist_ok=True)

INK="#1f2937"; MUT="#5b6675"; ACC="#1d4ed8"; WARN="#b45309"; GREEN="#15803d"
PURPLE="#6d28d9"; RED="#b91c1c"; LINE="#b9c3cf"; BORDER="#cbd5e1"
FILL_A="#eef4ff"; FILL_B="#f4f6f8"; FILL_C="#fff7ed"; FILL_D="#f0fdf4"; FILL_E="#f8fafc"
FONT="'Microsoft YaHei','Segoe UI',sans-serif"
MONO="Consolas,'Microsoft YaHei',monospace"

from PIL import ImageFont
_FONT_REG = r"C:\\Windows\\Fonts\\msyh.ttc"
_FONT_BOLD = r"C:\\Windows\\Fonts\\msyhbd.ttc"

def textwidth(s, size, bold=False):
    f = ImageFont.truetype(_FONT_BOLD if bold else _FONT_REG, size)
    return f.getlength(s)

def fit(s, size, maxw, tag=""):
    w = textwidth(s, size)
    if w > maxw:
        print("OVERFLOW", tag, int(w), ">", int(maxw), "|", s[:80])
    return w

def esc(s):
    return (s.replace("&","&amp;").replace("<","&lt;").replace(">","&gt;")
             .replace('"',"&quot;"))

def T(x,y,s,size=26,weight=400,fill=INK,anchor="start",family=FONT,opacity=None,italic=False):
    extra = f' font-style="italic"' if italic else ''
    op = f' opacity="{opacity}"' if opacity is not None else ''
    return (f'<text x="{x}" y="{y}" text-anchor="{anchor}" font-family="{family}" '
            f'font-size="{size}" font-weight="{weight}" fill="{fill}"{extra}{op}>{esc(s)}</text>')

def R(x,y,w,h,fill="#ffffff",stroke=LINE,sw=2,rx=14,dash=None):
    d = f' stroke-dasharray="{dash}"' if dash else ''
    return (f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}" '
            f'stroke="{stroke}" stroke-width="{sw}"{d}/>')

def L(x1,y1,x2,y2,color=LINE,sw=2,dash=None):
    d = f' stroke-dasharray="{dash}"' if dash else ''
    return f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{color}" stroke-width="{sw}"{d}/>'

def P(d,color=ACC,sw=3,dash=None,fill="none",marker_end=None,marker_start=None):
    dd = f' stroke-dasharray="{dash}"' if dash else ''
    me = f' marker-end="url(#{marker_end})"' if marker_end else ''
    ms = f' marker-start="url(#{marker_start})"' if marker_start else ''
    return f'<path d="{d}" fill="{fill}" stroke="{color}" stroke-width="{sw}"{dd}{me}{ms}/>'

def A(x1,y1,x2,y2,color=ACC,sw=3,dash=None,start=False):
    d = f' stroke-dasharray="{dash}"' if dash else ''
    cid = color.lstrip("#")
    ms = f' marker-start="url(#dia-{cid})"' if start else ''
    return (f'<path d="M{x1},{y1} L{x2},{y2}" fill="none" stroke="{color}" stroke-width="{sw}"{d} '
            f'marker-end="url(#arr-{cid})"{ms}/>')

def DEFS():
    out = []
    for c in (ACC,WARN,GREEN,MUT,PURPLE,RED):
        cid = c.lstrip("#")
        out.append(f'<marker id="arr-{cid}" viewBox="0 0 12 12" refX="10.5" refY="6" '
                   f'markerWidth="6.5" markerHeight="6.5" orient="auto-start-reverse">'
                   f'<path d="M0,0 L12,6 L0,12 z" fill="{c}"/></marker>')
        out.append(f'<marker id="dia-{cid}" viewBox="0 0 14 12" refX="0" refY="6" '
                   f'markerWidth="8" markerHeight="8" orient="auto-start-reverse">'
                   f'<path d="M0,6 L6,0 L12,6 L6,12 z" fill="{c}"/></marker>')
    out.append('<marker id="gen" viewBox="0 0 16 14" refX="14" refY="7" markerWidth="10" markerHeight="10" '
               'orient="auto-start-reverse"><path d="M1,1 L15,7 L1,13 z" fill="#ffffff" stroke="#5b6675" '
               'stroke-width="2"/></marker>')
    return '<defs>' + ''.join(out) + '</defs>'

def svg(w,h,body):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">'
            f'{DEFS()}<rect width="{w}" height="{h}" fill="#ffffff"/>{body}</svg>')

def wrap(title, svgbody):
    return ('<!doctype html><html><head><meta charset="utf-8"><title>' + esc(title) + '</title>'
            '<style>html,body{margin:0;padding:0;overflow:hidden;background:#fff}svg{display:block}</style>'
            '</head><body>' + svgbody + '</body></html>')

# ---------------------------------------------------------------- architecture
def build_arch():
    W,H = 1900,1352
    b = []
    b.append(T(40,46,"GemFlow · 软件架构总览",30,700,INK))
    b.append(T(1860,46,"C++17 · Qt 6 Widgets · Windows 桌面",22,400,MUT,"end"))

    b.append(R(760,72,380,68,FILL_A,ACC,2,14))
    b.append(T(950,102,"main.cpp",29,700,INK,"middle"))
    b.append(T(950,128,"QApplication · 字体 · 应用图标",20,400,MUT,"middle"))
    b.append(A(950,140,950,162,ACC,3))
    b.append(R(680,162,540,85,FILL_E,ACC,2,14))
    b.append(T(950,196,"Widget : QWidget",29,700,INK,"middle"))
    b.append(T(950,228,"QStackedWidget m_stack —— 8 个页面，信号槽切换",21,400,MUT,"middle"))
    b.append(A(950,247,950,272,ACC,3))

    # page layer
    b.append(R(40,272,1820,392,"#f8faff",ACC,2,22,dash="9 7"))
    b.append(T(70,314,"pages/ · 页面层（对局页同时承担各模式的控制器）",30,700,ACC))
    b.append(T(1840,314,"三个对局页均继承 BasicLayout",21,400,MUT,"end"))
    b.append(T(70,348,"导航：StartPage → ModePage → LevelPage → MovesPage / TimedPage ｜ ModePage → CasualPage ｜ FnqPage · SettingsPage",21,400,MUT))
    px = [60, 660, 1260]; pw=580; py=364; ph=278
    names = ["MovesPage", "TimedPage", "CasualPage"]
    subt = ["步数模式 · 页面控制器", "限时模式 · 页面控制器", "休闲模式 · 测试版"]
    lines = [
        ["m_board : GemBoard · m_boardWidget : BoardWidget*",
         "- m_moves · m_score · m_targetScore · m_level : int",
         "validSwap → 扣 1 步　·　scored → 累计分数",
         "turnFinished → onTurnFinished() → settle()",
         "通关 → ProgressStore::markCleared → StarDialog"],
        ["m_board : GemBoard · m_boardWidget : BoardWidget*",
         "- m_clock : QElapsedTimer　·　m_tickTimer : QTimer",
         "scored → 累计分数　·　turnFinished → settleTimed()",
         "超时 → 锁输入 → 等 boardIdle 后统一结算",
         "通关 → ProgressStore::markCleared → StarDialog"],
        ["m_board : GemBoard · m_boardWidget : BoardWidget*",
         "- m_score : int",
         "scored → 累计分数",
         "不接 validSwap / turnFinished，不写进度",
         "无步数、无时间，不判胜负"],
    ]
    for i in range(3):
        x = px[i]
        b.append(R(x,py,pw,ph,FILL_A,ACC,2,14))
        b.append(T(x+22,py+42,names[i],29,700,INK))
        b.append(T(x+pw-20,py+42,subt[i],20,400,MUT,"end"))
        b.append(L(x+20,py+55,x+pw-20,py+55,"#c7d7ff",1.5))
        for j,ln in enumerate(lines[i]):
            fit(ln,20,pw-44,"page%d line%d"%(i,j))
            b.append(T(x+22,py+93+j*36,ln,20,400,INK,family=FONT))

    # gap: arrows and labels (between y=664 and y=700)
    b.append(A(890,666,890,698,ACC,3))
    b.append(A(955,698,955,666,WARN,3))
    fit("↑ Qt 信号回边：validSwap() · scored(int) · turnFinished() · boardShuffled() · boardIdle()",19,800,"signalgap")
    b.append(T(70,687,"↑ Qt 信号回边：validSwap() · scored(int) · turnFinished() · boardShuffled() · boardIdle()",19,400,WARN))
    fit("↓ 调用：resetForNewGame() · setInputEnabled() · isBusy()",19,520,"callgap")
    b.append(T(1840,687,"↓ 调用：resetForNewGame() · setInputEnabled() · isBusy()",19,400,ACC,"end"))

    bx,by,bw,bh = 40,700,1820,212
    b.append(R(bx,by,bw,bh,FILL_C,WARN,2,16))
    b.append(T(bx+26,by+40,"BoardWidget : QWidget —— 视图 + 输入 + 动画状态机",29,700,INK))
    b.append(T(bx+bw-24,by+40,"QTimeLine ×4 · Phase 状态 · 输入锁",22,400,MUT,"end"))
    b.append(L(bx+22,by+53,bx+bw-22,by+53,"#f2d7b5",1.5))
    for j,s in enumerate([
        "m_model : GemBoard*　·　m_phase : Phase　·　m_cascade : int　·　m_inputEnabled : bool",
        "QTimeLine：交换 200ms · 消除 180ms · 下落 220ms/格 · 洗牌 640ms　｜　QTimer::singleShot 80ms 级联间隔",
        "resetForNewGame() · setInputEnabled(bool) · isBusy() · mousePressEvent() · paintEvent() · onSwapFinished() …",
    ]):
        fit(s,22,1772,"boardwidget line%d"%j)
        b.append(T(bx+26,by+84+j*36,s,22,400,INK))
    b.append(T(bx+26,by+188,"信号：validSwap() · scored(int) · turnFinished() · boardShuffled() · boardIdle()",22,700,WARN))
    b.append(T(bx+1030,by+188,"enum class Phase { Idle, Swapping, Clearing, Falling, CascadeDelay, Shuffling }",20,400,PURPLE))
    fit("enum class Phase { Idle, Swapping, Clearing, Falling, CascadeDelay, Shuffling }",20,806,"phase")

    ly=958; lh=260
    boxes = [
        (40, 570, "MatchEngine 「static」", FILL_D, GREEN, [
            "findGroups(board) · hasMatch(board)",
            "hasPossibleMove(board) · shuffle(board, maxAttempts=50)",
            "clearCells(board, cells) · dropAndRefill(board)",
            "static constexpr int kMaxCascade = 20",
            "→ QVector<QVector<CellPos>> · QVector<FallMove>"], 18),
        (630, 330, "GemBoard", FILL_E, LINE, [
            "GemType m_cells[8][8]",
            "generate() · at(row, col)",
            "setCell(row, col, gem)",
            "swapCells(r1, c1, r2, c2)"], 18),
        (980, 430, "ScoreManager 「static」", FILL_E, LINE, [
            "calculateMatchScore(group) : int",
            "calculateComboScore(base, combo) : int",
            "calculateStars(final, target) : int",
            "calculateMoveBonus(moves) : int",
            "calculateTimeBonus(seconds) : int",
            "settle(...) · settleTimed(...) → SettleResult",
            "targetForLevel · movesForLevel",
            "timedSeconds · timedTargetForLevel"], 18),
        (1430, 420, "ProgressStore 「static」", FILL_E, LINE, [
            "isCleared(mode, level) : bool",
            "isUnlocked(mode, level) : bool",
            "markCleared(mode, level, stars, finalScore)",
            "reload() · filePath() : QString",
            "enum class Mode { Moves, Timed }",
            "progress.json（exe 同目录）"], 18),
    ]
    for (x,w,name,fill,stroke,lns,fsz) in boxes:
        b.append(R(x,ly,w,lh,fill,stroke,2,14))
        fit(name,27,w-40,"boxtitle")
        b.append(T(x+20,ly+38,name,27,700,INK))
        for j,ln in enumerate(lns):
            fit(ln,fsz,w-40,"box %s line%d"%(name[:12],j))
            b.append(T(x+20,ly+70+j*25,ln,fsz,400,INK))
    # Note: line 0 of GemBoard is the data member; show it emphasised (already normal).
    # BoardWidget -> logic arrows
    for cx,lbl in [(325,"static 调用"), (795,"m_model"), (1195,"本轮计分")]:
        b.append(A(cx,912,cx,ly,ACC,3))
        b.append(T(cx+15,940,lbl,18,400,ACC))
    # MatchEngine -> GemBoard
    b.append(A(610,ly+105,630,ly+105,GREEN,2.5))
    # ScoreManager / ProgressStore sub-notes headings right edges are inside text lines.
    # bottom struct notes
    b.append(T(40,ly+lh+34,"struct CellPos { int row = 0; int col = 0; };",22,400,MUT,family=MONO))
    b.append(T(40,ly+lh+66,"struct FallMove { int row = 0; int col = 0; int fromRow = 0; };",22,400,MUT,family=MONO))
    b.append(T(900,ly+lh+34,"enum GemType { Red, Orange, Yellow,",20,400,MUT,family=MONO))
    b.append(T(900,ly+lh+66,"Green, Blue, Purple, Empty };",20,400,MUT,family=MONO))
    b.append(T(40,1330,"图例：实线箭头 = 调用 / 依赖　·　菱形端点 = 持有（组合）　·　橙色 = Qt 信号回边　·　配置与资源：config/scoring.json、assets/ · resources.qrc",20,400,MUT))
    return svg(W,H,''.join(b))


# ---------------------------------------------------------------- class diagram
def cls_box(b, x, y, w, h, title, rows, fill=FILL_E, stroke=LINE, title_color=INK, title_size=27, fs=19):
    """rows: list of (kind, text) where kind in {'line','sep','note'}"""
    b.append(R(x, y, w, h, fill, stroke, 2, 14))
    b.append(T(x + 18, y + 35, title, title_size, 700, title_color))
    yy = y + 66
    for kind, text in rows:
        if kind == "sep":
            b.append(L(x + 16, yy - 10, x + w - 16, yy - 10, "#cbd5e1", 1.3))
            yy += 12
        elif kind == "note":
            b.append(T(x + 18, yy, text, fs - 2, 400, MUT))
            yy += 25
        else:
            fit(text, fs, w - 36, "cls " + title[:16])
            b.append(T(x + 18, yy, text, fs, 400, INK))
            yy += 26
    # return next y and assert inside
    if yy > y + h + 10:
        print("BOX OVERFLOW", title, yy, ">", y + h)
    return yy

def build_class_diagram():
    W, H = 1900, 1480
    b = []
    b.append(T(40, 42, "GemFlow · 核心类图（main@aefc44b）", 30, 700, INK))
    b.append(T(1860, 42, "只列与对局直接相关的类；省略 Widget、部分页面、对话框私有细节", 20, 400, MUT, "end"))

    # ---------------- left column: pages
    xl, wl = 40, 520
    b.append(R(xl, 64, wl, 130, FILL_A, ACC, 2, 14))
    b.append(T(xl + 18, 100, "BasicLayout : QWidget", 27, 700, INK))
    b.append(T(xl + 18, 128, "# m_contentLayout : QVBoxLayout*", 19, 400, INK))
    b.append(T(xl + 18, 156, "+ uiFontFamily() : QString  ·  + makeArtButton(...)", 19, 400, INK))

    cls_box(b, xl, 210, wl, 280, "MovesPage : BasicLayout", [
        ("line", "- m_board : GemBoard"),
        ("line", "- m_boardWidget : BoardWidget*"),
        ("line", "- m_level · m_moves · m_score · m_targetScore : int"),
        ("line", "- m_settled : bool  ·  - m_starDialog : StarDialog*"),
        ("line", "+ startLevel(level : int)  ·  + onTurnFinished()"),
        ("line", "+ 槽 validSwap / scored / turnFinished"),
        ("line", "+ backClicked()"),
    ], FILL_A, ACC)
    cls_box(b, xl, 505, wl, 274, "TimedPage : BasicLayout", [
        ("line", "- m_board : GemBoard"),
        ("line", "- m_boardWidget : BoardWidget*"),
        ("line", "- m_clock : QElapsedTimer  ·  m_tickTimer : QTimer*"),
        ("line", "- m_baseRemainingMs : qint64  ·  m_timeUp : bool"),
        ("line", "- m_settled : bool"),
        ("line", "+ startLevel(level) · onTimeUp() · onBoardIdle()"),
        ("line", "+ settleTimedNow() → ScoreManager::settleTimed()"),
        ("line", "+ 槽 scored / turnFinished  ·  + backClicked()"),
    ], FILL_A, ACC)
    cls_box(b, xl, 785, wl, 175, "CasualPage : BasicLayout", [
        ("line", "- m_board : GemBoard"),
        ("line", "- m_boardWidget : BoardWidget*  ·  - m_score : int"),
        ("line", "+ startGame()  ·  + scored 槽  ·  + backClicked()"),
        ("line", "无步数 / 计时 / 结算；不写进度"),
    ], FILL_A, ACC)
    cls_box(b, xl, 976, wl, 200, "LevelPage : BasicLayout", [
        ("line", "- m_mode : ProgressStore::Mode"),
        ("line", "- m_levelButtons : QVector<LevelButton*>"),
        ("line", "+ setMode(mode)  ·  + refreshLevels()"),
        ("line", "+ levelSelected(level : int)  ·  + backClicked()"),
        ("note", "解锁查询：ProgressStore::isUnlocked(mode, level)"),
    ], FILL_A, ACC)

    b.append(T(xl, 1204, "其他页面：StartPage · ModePage · FnqPage · SettingsPage", 17, 400, MUT))
    b.append(T(xl, 1232, "Widget：QStackedWidget 切页 · 页面均继承 BasicLayout", 17, 400, MUT))

    b.append(R(xl, 1256, wl, 150, FILL_E, LINE, 1.6, 12))
    b.append(T(xl + 18, 1288, "ConfirmDialog : QWidget   ·   StarDialog : QWidget", 22, 700, INK))
    b.append(T(xl + 18, 1310, "ConfirmDialog：showMessage → confirmed() / canceled()", 16, 400, INK))
    b.append(T(xl + 18, 1340, "StarDialog：showResult(title, stars, finalScore, actualScore,", 16, 400, INK))
    b.append(T(xl + 18, 1366, "            bonus, bonusLabel) → signal confirmed()", 16, 400, INK))

    # ---------------- center column
    xc, wc = 610, 650
    y0 = 64
    bh = 548
    b.append(R(xc, y0, wc, bh, FILL_C, WARN, 2, 16))
    b.append(T(xc + 20, y0 + 40, "BoardWidget : QWidget", 29, 700, INK))
    b.append(T(xc + wc - 20, y0 + 40, "«视图 · 输入 · 动画状态机»", 20, 400, MUT, "end"))
    b.append(L(xc + 16, y0 + 55, xc + wc - 16, y0 + 55, "#f2d7b5", 1.5))
    yy = y0 + 82
    attrs = [
        "- m_model : GemBoard*",
        "- m_phase : Phase · m_cascade : int · m_inputEnabled : bool",
        "- m_*Timeline : QTimeLine*（交换 / 消除 / 下落 / 洗牌 4 条）",
        "- m_clearCells : QVector<CellPos>",
        "- m_fallMoves : QVector<FallMove>",
        "- m_shuffleMoves : QVector<ShuffleMove>",
    ]
    for s in attrs:
        fit(s, 19, wc - 40, "bw attr"); b.append(T(xc + 20, yy, s, 19, 400, INK)); yy += 26
    yy += 4; b.append(L(xc + 16, yy - 8, xc + wc - 16, yy - 8, "#e5c9a8", 1.3)); yy += 22
    methods = [
        "+ resetForNewGame() · + setInputEnabled(bool) · + isBusy() : bool",
        "- mousePressEvent(event) · - paintEvent(event)",
        "- onSwapFinished() · - startClearPhase() · - onFallFinished()",
        "- startShufflePhase() · - onShuffleFinished()",
    ]
    for s in methods:
        fit(s, 19, wc - 40, "bw meth"); b.append(T(xc + 20, yy, s, 19, 400, INK)); yy += 26
    yy += 4; b.append(L(xc + 16, yy - 8, xc + wc - 16, yy - 8, "#e5c9a8", 1.3)); yy += 22
    b.append(T(xc + 20, yy, "signals", 18, 700, WARN)); yy += 24
    for s in ["+ validSwap() · + scored(points : int) · + turnFinished()",
              "+ boardShuffled() · + boardIdle()"]:
        fit(s, 19, wc - 40, "bw sig"); b.append(T(xc + 20, yy, s, 19, 400, WARN)); yy += 26
    yy += 4; b.append(L(xc + 16, yy - 8, xc + wc - 16, yy - 8, "#e5c9a8", 1.3)); yy += 22
    b.append(T(xc + 20, yy, "enum class Phase { Idle, Swapping, Clearing,", 19, 400, PURPLE)); yy += 26
    b.append(T(xc + 20, yy, "    Falling, CascadeDelay, Shuffling };", 19, 400, PURPLE)); yy += 26
    if yy > y0 + bh: print("BW heights wrong", yy, y0 + bh)

    # GemBoard (wider)
    yg = 628; gw = 360
    b.append(R(xc, yg, gw, 198, FILL_D, GREEN, 2, 14))
    b.append(T(xc + 18, yg + 35, "GemBoard", 27, 700, INK))
    for s, yy2 in [("- m_cells : GemType[8][8]", yg + 68), ("+ generate()", yg + 96),
                   ("+ at(row, col) : GemType", yg + 124), ("+ setCell(row, col, gem)", yg + 152),
                   ("+ swapCells(r1, c1, r2, c2)", yg + 180)]:
        fit(s, 19, gw - 36, "gemboard"); b.append(T(xc + 18, yy2, s, 19, 400, INK))

    # enum GemType note right of GemBoard
    xg2 = xc + gw + 18
    b.append(T(xg2, yg + 58, "enum GemType {", 18, 400, MUT, family=MONO))
    b.append(T(xg2, yg + 88, "  Red, Orange, Yellow,", 18, 400, MUT, family=MONO))
    b.append(T(xg2, yg + 118, "  Green, Blue, Purple,", 18, 400, MUT, family=MONO))
    b.append(T(xg2, yg + 148, "  Empty", 18, 400, MUT, family=MONO))
    b.append(T(xg2, yg + 176, "};", 18, 400, MUT, family=MONO))

    # MatchEngine
    ye = 852
    b.append(R(xc, ye, wc, 244, FILL_D, GREEN, 2, 14))
    b.append(T(xc + 20, ye + 36, "MatchEngine 「static」", 27, 700, INK))
    b.append(T(xc + wc - 20, ye + 36, "纯逻辑，不依赖控件", 19, 400, MUT, "end"))
    mel = [
        "+ static constexpr int kMaxCascade = 20",
        "+ findGroups(board) : QVector<QVector<CellPos>>",
        "+ hasMatch(board) : bool   ·   + hasPossibleMove(board) : bool",
        "+ shuffle(board, maxAttempts = 50) : bool",
        "+ clearCells(board, cells : QVector<CellPos>)",
        "+ dropAndRefill(board) : QVector<FallMove>",
    ]
    for i, s in enumerate(mel):
        fit(s, 19, wc - 40, "me line")
        b.append(T(xc + 20, ye + 68 + i * 27, s, 19, 400, INK))

    ys = 1112
    b.append(R(xc, ys, wc, 128, FILL_B, LINE, 1.6, 12))
    b.append(T(xc + 16, ys + 28, "struct CellPos { int row = 0; int col = 0; };", 20, 400, INK, family=MONO))
    b.append(T(xc + 16, ys + 58, "struct FallMove { int row = 0; int col = 0; int fromRow = 0; };", 20, 400, INK, family=MONO))
    b.append(T(xc + 16, ys + 88, "ScoreManager 还用到 SettleResult（右侧）；", 18, 400, MUT))
    b.append(T(xc + 16, ys + 114, "QVector<Run>（Run 内含 QVector<CellPos>）仅存在于 findGroups 内部。", 18, 400, MUT))

    # ---------------- right column
    xr, wr = 1310, 550
    b.append(R(xr, 64, wr, 400, FILL_E, LINE, 2, 14))
    b.append(T(xr + 18, 100, "ScoreManager 「static」", 27, 700, INK))
    b.append(T(xr + 18, 130, "配置来自 config/scoring.json（程序同目录同名文件可覆盖）", 17, 400, MUT))
    b.append(L(xr + 16, 142, xr + wr - 16, 142, "#cbd5e1", 1.3))
    sm = [
        "+ calculateMatchScore(group) : int",
        "+ calculateComboScore(base, combo) : int",
        "+ calculateStars(finalScore, targetScore) : int",
        "+ calculateMoveBonus(remainingMoves) : int",
        "+ calculateTimeBonus(remainingSeconds) : int",
        "+ settle(actualScore, remainingMoves, level) : SettleResult",
        "+ settleTimed(actualScore, secs, level) : SettleResult",
        "+ targetForLevel(level) · + movesForLevel(level) : int",
        "+ timedSeconds() · + timedTargetForLevel(level) : int",
    ]
    for i, s in enumerate(sm):
        fit(s, 18, wr - 36, "sm line")
        b.append(T(xr + 18, 170 + i * 25, s, 18, 400, INK))
    b.append(T(xr + 18, 170 + 9 * 25 + 3, "预留：calculateSpecialScore / calculateSpecialComboBonus", 16, 400, MUT))

    ysr = 478
    b.append(R(xr, ysr, wr, 152, FILL_B, LINE, 1.6, 12))
    b.append(T(xr + 18, ysr + 32, "«struct» SettleResult", 24, 700, INK))
    for i, s in enumerate(["int level · targetScore · actualScore", "bool passed",
                           "int moveBonus · timeBonus · finalScore · stars"]):
        b.append(T(xr + 18, ysr + 62 + i * 25, s, 18, 400, INK))

    yp = 648
    b.append(R(xr, yp, wr, 232, FILL_E, LINE, 2, 14))
    b.append(T(xr + 18, yp + 34, "ProgressStore 「static」", 27, 700, INK))
    pl = [
        "+ isCleared(mode, level) : bool",
        "+ isUnlocked(mode, level) : bool",
        "+ markCleared(mode, level, stars, finalScore)",
        "+ reload()   ·   + filePath() : QString",
        "enum class Mode { Moves, Timed }",
    ]
    for i, s in enumerate(pl):
        fit(s, 19, wr - 36, "ps line")
        b.append(T(xr + 18, yp + 66 + i * 27, s, 19, 400, INK))
    b.append(T(xr + 18, yp + 66 + 5 * 27 + 4, "写入 exe 同目录 progress.json：levels / timedLevels 两节", 17, 400, MUT))

    # ---------------- arrows
    b.append(L(20, 129, 20, 1076, MUT, 2))
    for ymid in (350, 642, 872, 1076):
        b.append(L(20, ymid, xl, ymid, MUT, 2))
    b.append(A(20, 129, xl, 129, MUT, 2))
    b.append(T(8, 120, "继承", 16, 400, MUT, "start"))

    b.append(A(xl + wl, 330, xc, 330, ACC, 2.5, start=True))
    b.append(A(xl + wl, 560, xc, 560, ACC, 2.5, start=True))
    b.append(P("M560,850 H585 V600 H608", ACC, 2.5, marker_end="arr-1d4ed8", marker_start="dia-1d4ed8"))
    b.append(T(566, 322, "1", 16, 400, ACC))
    b.append(T(566, 552, "1", 16, 400, ACC))

    b.append(A(920, 612, 920, 628, ACC, 2.5))
    b.append(T(930, 624, "m_model", 17, 400, ACC))
    b.append(P("M640,612 V630 H590 V930 H608", ACC, 2.5, marker_end="arr-1d4ed8"))
    b.append(A(1260, 270, 1310, 270, ACC, 2.5))
    b.append(T(1285, 262, "计分", 16, 400, ACC, "middle"))
    b.append(A(760, 852, 760, 826, GREEN, 2.5))
    b.append(T(770, 844, "读 / 改", 16, 400, GREEN))
    b.append(A(1585, 464, 1585, 478, LINE, 2.2))
    b.append(P("M560,1060 H585 V1340 H1290 V880 H1308", MUT, 2.0, dash="6 5", marker_end="arr-5b6675"))
    b.append(T(590, 1332, "LevelPage → ProgressStore", 16, 400, MUT))

    b.append(T(40, 1458, "图例：空心三角 = 继承（左侧汇流线）　·　◆ = 组合：页面持有 BoardWidget（并各持有 GemBoard m_board 值成员）　·　→ = 依赖 / 静态调用　·　虚线 = 页面读进度", 19, 400, MUT))
    return svg(W, H, ''.join(b))


# ---------------------------------------------------------------- sequence
def build_sequence():
    W, H = 1900, 1300
    b = []
    b.append(T(30, 30, "GemFlow · 一次有效交换的时序（BoardWidget ↔ 页面 ↔ 引擎）", 26, 700, INK))
    parts = [
        (95, 150, "玩家", None),
        (360, 250, "BoardWidget", "输入 · 动画状态机"),
        (590, 180, "GemBoard", "棋盘数据"),
        (840, 250, "MatchEngine", "static"),
        (1100, 230, "ScoreManager", "static"),
        (1400, 320, "模式页面", "MovesPage / TimedPage"),
        (1720, 240, "ProgressStore", "static"),
    ]
    for cx,w,name,sub in parts:
        b.append(R(cx-w//2, 52, w, 64, FILL_A, ACC, 2, 12))
        if sub:
            b.append(T(cx, 82, name, 22, 700, INK, "middle"))
            b.append(T(cx, 104, sub, 15, 400, MUT, "middle"))
        else:
            b.append(T(cx, 92, name, 22, 700, INK, "middle"))
    bottom = 1190
    for cx,_,_,_ in parts:
        b.append(L(cx, 116, cx, bottom, "#c9d3e0", 1.6, "7 6"))

    def msg(y, a, c, text, color=ACC, dashed=False, ret=False):
        x1 = a + (8 if c>a else -8)
        x2 = c + (-8 if c>a else 8)
        d = "6 5" if dashed else None
        b.append(A(x1, y, x2, y, color, 2.6, dash=d))
        mid = (a+c)/2
        w = textwidth(text, 18)
        if w > abs(c-a)+120:
            print("SEQ label may clash", int(w), abs(int(c-a)), text[:70])
        b.append(T(mid, y-7, text, 18, 400 if not ret else 400, MUT if ret else color, "middle"))

    def selfmsg(y, cx, text, color=ACC, anchor="start"):
        x0 = cx+22 if anchor=="start" else cx-22
        x1 = cx+70 if anchor=="start" else cx-70
        d = f"M{x0},{y-10} H{x1} V{y+16} H{cx+5 if anchor=='start' else cx-5}"
        b.append(P(d, color, 2.4, marker_end=f"arr-{color.lstrip('#')}"))
        tx = cx+78 if anchor=="start" else cx-78
        b.append(T(tx, y+8, text, 18, 400, color, "start" if anchor=="start" else "end"))
        if textwidth(text, 18) > (W-tx-20 if anchor=="start" else tx-20):
            print("SEQ self label may overflow", text)

    msg(150, 95, 360, "左键点选相邻格 (row, col)")
    msg(194, 360, 590, "swapCells(...)  ① 先改数据")
    selfmsg(231, 360, "200ms 交换动画（QTimeLine）")
    msg(287, 360, 840, "hasMatch(*m_model)")
    msg(316, 840, 360, "true / false", MUT, True, True)

    # alt frame
    b.append(R(25, 336, 1575, 700, "none", "#94a3b8", 2, 10, dash="7 5"))
    b.append(T(36, 362, "alt", 20, 700, "#475569"))
    b.append(T(80, 362, "[hasMatch == false]  无匹配", 18, 400, MUT))
    msg(398, 360, 590, "swapCells(...)  还原")
    selfmsg(434, 360, "200ms 回弹 → emit boardIdle()")
    b.append(L(25, 470, 1600, 470, "#94a3b8", 1.5, "6 5"))
    b.append(T(36, 494, "else", 20, 700, "#475569"))
    b.append(T(98, 494, "[hasMatch == true]  有效交换", 18, 400, MUT))
    msg(520, 360, 1400, "emit validSwap()")
    selfmsg(552, 1400, "m_moves -= 1（仅 MovesPage）", anchor="start")

    # loop frame
    b.append(R(25, 575, 1575, 262, "none", GREEN, 2, 10, dash="7 5"))
    b.append(T(36, 600, "loop", 20, 700, GREEN))
    b.append(T(90, 600, "[每轮级联，m_cascade ≤ 20]", 18, 400, GREEN))
    msg(632, 360, 840, "findGroups(board) → QVector<QVector<CellPos>>")
    msg(668, 360, 1100, "calculateMatchScore(group) → 本轮基础分")
    msg(704, 360, 1400, "emit scored(points)")
    msg(740, 360, 590, "clearCells(board, cells)")
    msg(776, 360, 840, "dropAndRefill(board) → QVector<FallMove>")
    selfmsg(808, 360, "仍有匹配 → 80ms 后下一轮")

    msg(872, 360, 1400, "emit turnFinished()")
    msg(910, 1400, 1100, "settle(...) / settleTimed(...)")
    msg(940, 1100, 1400, "SettleResult", MUT, True, True)
    msg(973, 1400, 1720, "markCleared(...)  [通关]")
    selfmsg(1005, 1400, "StarDialog / ConfirmDialog 显示结算", anchor="start")

    msg(1052, 360, 840, "hasPossibleMove(*m_model)  [尚未结算]")
    msg(1092, 360, 840, "shuffle(*m_model, 50)  [无可行交换]")
    msg(1128, 360, 1400, "emit boardShuffled() → showShuffleToast()")
    msg(1162, 360, 1400, "emit boardIdle()")

    # bottom notes
    b.append(R(30, 1200, 1840, 86, FILL_C, "#f1d6ae", 1.5, 10))
    b.append(T(46, 1226, "限时模式（TimedPage）：QTimer(100ms) → remainingSeconds() == 0 → onTimeUp() → setInputEnabled(false)；", 18, 400, INK))
    b.append(T(46, 1252, "isBusy() 则等 turnFinished() / boardIdle() 后 settleTimedNow()；否则立即结算。非 Idle 状态或 m_inputEnabled == false 时，鼠标事件直接 return。", 18, 400, INK))
    b.append(T(46, 1278, "本图只画正常路径；20 轮上限、洗牌失败等边界见正文 7.4。", 17, 400, MUT))
    return svg(W, H, ''.join(b))


# ---------------------------------------------------------------- state machine
def badge(b, x, y, num, color=ACC):
    b.append(f'<circle cx="{x}" cy="{y}" r="18" fill="#ffffff" stroke="{color}" stroke-width="2.2"/>')
    b.append(T(x, y+6, str(num), 17, 700, color, "middle"))

def build_state():
    W, H = 1900, 1110
    b = []
    b.append(T(30, 34, "GemFlow · BoardWidget 动画状态机（Phase）", 26, 700, INK))
    b.append(T(1870, 34, "每个非 Idle 状态都阻挡鼠标输入；m_inputEnabled = false 时 Idle 也不接输入", 18, 400, MUT, "end"))

    def state(x,y,w,h,name,sub,fill=FILL_A,stroke=ACC):
        b.append(R(x,y,w,h,fill,stroke,2.4,18))
        b.append(T(x+w/2, y+42, name, 29, 700, INK, "middle"))
        b.append(T(x+w/2, y+76, sub, 18, 400, MUT, "middle"))

    # six states
    state(60,380,250,110,"Idle","等待输入，可接受点击")
    state(400,380,290,110,"Swapping","交换 / 回弹 200ms")
    state(770,380,260,110,"Clearing","消除 180ms")
    state(1110,380,270,110,"Falling","下落 220ms × 最大距离")
    state(1050,150,330,100,"CascadeDelay","级联间隔 80ms")
    state(1470,380,320,110,"Shuffling","洗牌动画 640ms")

    # arrows
    b.append(A(310,440,400,440,ACC,2.8)); badge(b,355,415,1)
    b.append(A(690,440,770,440,ACC,2.8)); badge(b,730,415,2)
    b.append(P("M545,380 V330 H185 V376", MUT, 2.8, marker_end="arr-5b6675")); badge(b,365,318,3,MUT)
    b.append(A(1030,440,1110,440,ACC,2.8)); badge(b,1070,415,4)
    b.append(A(1245,380,1245,250,ACC,2.8)); badge(b,1275,316,5)
    b.append(P("M1050,200 H900 V376", ACC, 2.8, marker_end="arr-1d4ed8")); badge(b,965,186,6)
    b.append(A(1380,440,1470,440,ACC,2.8)); badge(b,1425,415,7)
    b.append(P("M1245,490 V700 H185 V494", ACC, 2.8, marker_end="arr-1d4ed8")); badge(b,700,880 if False else 684,8)
    b.append(P("M1630,490 V800 H185 V494", ACC, 2.8, marker_end="arr-1d4ed8")); badge(b,1150,784,9)

    # initial state tag
    b.append(T(60, 350, "构造时 m_phase = Idle", 17, 400, MUT))

    # legend
    ly = 840
    b.append(L(30, ly-14, 1870, ly-14, "#d7dee8", 1.5))
    left = [
        "① Idle → Swapping：左键点相邻格 → GemBoard::swapCells() → startSwapAnimation()（200ms）",
        "② Swapping → Clearing：hasMatch() 为真 → emit validSwap() → m_cascade = 0 → startClearPhase()",
        "③ Swapping → Idle：hasMatch() 为假 → swapCells() 还原 → 回弹 200ms → emit boardIdle()",
        "④ Clearing → Falling：180ms → clearCells() → dropAndRefill() → 下落动画开始",
        "⑤ Falling → CascadeDelay：hasMatch() 且 m_cascade < 20 → 等 80ms 后转 ⑥",
    ]
    right = [
        "⑥ CascadeDelay → Clearing：startClearPhase()，进入下一轮消除及计分",
        "⑦ Falling → Shuffling：turnFinished() 后，m_inputEnabled · m_cascade<20 · !hasPossibleMove() → 洗牌",
        "⑧ Falling → Idle：不洗牌时 emit boardIdle()；20 轮上限时也直接走这条（待确认）",
        "⑨ Shuffling → Idle：640ms → emit boardShuffled() → emit boardIdle()",
        "⑩ 输入门：m_inputEnabled == false 或 Phase != Idle 时，mousePressEvent 直接 return",
    ]
    for i,s in enumerate(left):
        b.append(T(40, ly + 16 + i*34, s, 17, 400, INK))
    for i,s in enumerate(right):
        b.append(T(950, ly + 16 + i*34, s, 17, 400, INK))
        if textwidth(s,17) > 920: print("STATE legend too wide", int(textwidth(s,17)), s[:60])
    b.append(T(40, ly + 16 + 5*34, "⑪ resetForNewGame() 会停止全部 QTimeLine 并清空选择、动画状态，m_phase 回到 Idle。", 17, 400, MUT))
    b.append(T(950, ly + 16 + 5*34, "说明：级联轮数 m_cascade 在每次有效交换时清零；第 k 轮得分用 combo = k。", 17, 400, MUT))
    return svg(W, H, ''.join(b))


# ---------------------------------------------------------------- data structures
def build_datastruct():
    W, H = 1900, 910
    b = []
    b.append(T(30, 34, "GemFlow · 数据结构与算法对应（当前实现）", 26, 700, INK))
    b.append(T(60, 92, "游戏里的问题", 23, 700, MUT))
    b.append(T(990, 92, "实际采用的结构 / 算法（文件：game/）", 23, 700, MUT))
    rows = [
        ("棋盘状态 · 定位一格",
         "二维数组  GemType m_cells[8][8]",
         "at(row, col) O(1) · 行优先连续 · 整盘按值拷贝（hasPossibleMove 的 probe）"),
        ("收集全部匹配段",
         "线性表  QVector<Run>，Run 内含 QVector<CellPos>",
         "逐行、逐列各扫一遍 O(W·H)；连续同色且非空、长度 ≥ 3 的段记一个 Run"),
        ("合并交叉匹配（L / T / 十字）",
         "并查集  QVector<int> parent ＋ 路径压缩 findRoot()",
         "shareCell 两两比较后 unite；按根归组并逐格去重，一轮中同格只算一次"),
        ("消除后的重力下落与顶部补充",
         "列内双指针（write / row）＋ QVector<FallMove> 位移表",
         "从底向上压缩，非空宝石保序 O(W·H)；顶部补随机色，fromRow < 0 表示新宝石"),
        ("死局检测：还有没有可行交换",
         "棋盘副本 probe ＋ 枚举 112 对相邻格 ＋ 复用 hasMatch()",
         "只试向右、向下；跳过同色与含 Empty 的相邻对；不修改原棋盘"),
        ("洗牌 · 开局重排",
         "Fisher–Yates 打乱 ＋ QRandomGenerator::global()",
         "验收 !hasMatch && hasPossibleMove，最多 50 次；再用 generate() 重发 50 次兜底"),
        ("动画阶段与输入锁",
         "enum class Phase（6 个值）＋ QTimeLine ×4 ＋ QTimer::singleShot",
         "只有 Idle 且 m_inputEnabled 才接鼠标；动画时长 / 间隔由各时间轴设"),
    ]
    y = 110
    for i,(q,ds,note) in enumerate(rows):
        b.append(R(40, y, 540, 88, FILL_B, LINE, 1.8, 12))
        b.append(T(60, y+52, q, 23, 600, INK))
        b.append(A(580, y+44, 620, y+44, ACC, 2.5))
        b.append(R(630, y, 1230, 88, FILL_A if i%2==0 else FILL_E, ACC if i%2==0 else LINE, 1.8, 12))
        b.append(T(650, y+34, ds, 23, 700, INK))
        b.append(T(650, y+64, note, 18, 400, MUT))
        fit(q, 23, 520, "ds q"); fit(ds, 23, 1190, "ds ds"); fit(note, 18, 1190, "ds note")
        y += 100
    b.append(T(40, y+34, "复杂度注：findGroups 的扫描是 O(W·H)，两两 shareCell 比较上界 O(R²L²)（R = 段数，L = 段长），并查集查询近似 O(1)；", 18, 400, MUT))
    b.append(T(40, y+64, "hasPossibleMove 最多 112 次 hasMatch（每次 findGroups）。8×8 下这些上界都落在常数级；文档不把它们简写成「整体 O(W·H)」。", 18, 400, MUT))
    return svg(W, H, ''.join(b))

def render_pngs(charts):
    """Edge headless: HTML (inline SVG) -> 1900px-wide PNG, same viewport as SVG."""
    import re
    edge = os.environ.get("EDGE_EXE") or r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
    if not os.path.exists(edge):
        print("Edge not found; skip PNG. Open the .html files manually, or set EDGE_EXE.")
        return
    for name, body in charts.items():
        m = re.search(r'<svg[^>]*width="(\d+)"[^>]*height="(\d+)"', body)
        w, h = m.group(1), m.group(2)
        html = (OUT / (name + ".html")).resolve().as_uri()
        png = OUT / (name + ".png")
        cmd = [edge, "--headless=new", "--disable-gpu", "--hide-scrollbars",
               "--force-device-scale-factor=1", f"--window-size={w},{h}",
               f"--screenshot={png}", html]
        subprocess.run(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        print("png", png)

if __name__ == "__main__":
    charts = {"01_datastructures": build_datastruct(), "02_architecture": build_arch(), "03_class_diagram": build_class_diagram(), "04_sequence": build_sequence(), "05_state_machine": build_state()}
    for name, body in charts.items():
        (OUT / (name + ".svg")).write_text(body, encoding="utf-8")
        (OUT / (name + ".html")).write_text(wrap(name, body), encoding="utf-8")
        print("wrote", OUT / (name + ".svg"))
    render_pngs(charts)
