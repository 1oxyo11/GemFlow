// Integration tests: compile the REAL BoardWidget and pages unchanged.
// Input boards are injected only into the real GemBoard model while idle; UI
// assertions then read real BoardWidget/page state. Clicks go through QTest;
// real animations finish in real time. The timeout boundary shortens only the
// visible trial's remaining duration, then waits for the actual UI timer.
// See the integration README for input/precondition details.
#include "integration/game_adapter.hpp"
#include "integration/gui_observation.hpp"
#include "boardwidget.h"
#include <QtTest/qtestmouse.h>
#include "confirmdialog.h"
#include "gemboard.h"
#include "movespage.h"
#include "timedpage.h"
#include "casualpage.h"
#include "progressstore.h"
#include "scoremanager.h"
#include <QApplication>
#include <QDir>
#include <QDialog>
#include <QTimer>
#include <QStandardPaths>
#include "playtools.h"
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QCoreApplication>
#include <QLabel>
#include <QPushButton>
#include <QJsonArray>
#include <iostream>
#include <numeric>

using namespace gemtest;
using namespace gemtest::reference;
using namespace gemtest::integration;

namespace {
int failures = 0;
int checks = 0;
QString shotsDir;
int shotNo = 0;
void expect(bool ok, const char* id, const QString& title, const QString& details = {})
{
    ++checks; if (!ok) ++failures;
    std::cout << (ok ? "PASS " : "FAIL ") << id << " | " << title.toStdString();
    if (!details.isEmpty()) std::cout << " | " << details.toStdString();
    std::cout << std::endl;
}
void pump(int ms)
{
    QElapsedTimer t; t.start();
    while (t.elapsed() < ms) { QCoreApplication::processEvents(QEventLoop::AllEvents, 5); QTest::qWait(3); }
}
void waitUntil(const std::function<bool()>& ready, int ms = 6000)
{
    QElapsedTimer t; t.start();
    while (!ready() && t.elapsed() < ms) { QCoreApplication::processEvents(QEventLoop::AllEvents, 5); QTest::qWait(3); }
}
void shot(QWidget* w, const QString& name)
{
    if (shotsDir.isEmpty()) return;
    pump(20);
    w->grab().save(QStringLiteral("%1/%2-%3.png").arg(shotsDir, QStringLiteral("%1").arg(++shotNo, 2, 10, QChar('0'))).arg(name));
}

struct Events {
    int valid=0, rounds=0, turn=0, shuffled=0, idle=0;
    QList<int> points;
};
void attach(BoardWidget* bw, Events& ev)
{
    QObject::connect(bw, &BoardWidget::validSwap, [&ev]() { ++ev.valid; });
    QObject::connect(bw, &BoardWidget::scored, [&ev](int p) { ++ev.rounds; ev.points << p; });
    QObject::connect(bw, &BoardWidget::turnFinished, [&ev]() { ++ev.turn; });
    QObject::connect(bw, &BoardWidget::boardShuffled, [&ev]() { ++ev.shuffled; });
    QObject::connect(bw, &BoardWidget::boardIdle, [&ev]() { ++ev.idle; });
}
int actualAccumScore(const Events& ev) { int s = 0; for (int p : ev.points) s += p; return s; }
QString listPoints(const Events& ev) { QStringList a; for (int p : ev.points) a << QString::number(p); return a.join(','); }

// Input coordinate uses actual BoardWidget::cellRect centre. The click itself is
// sent to the real BoardWidget through QTest, never to model state.
QPointF cellPoint(BoardWidget* bw, int r, int c) { return bw->cellRect(r, c).center(); }
QWidget* hitCell(BoardWidget* bw, int r, int c)
{
    QWidget* window = bw->window();
    const QPoint p = bw->mapTo(window, cellPoint(bw, r, c)).toPoint();
    return window->childAt(p);
}
void click(BoardWidget* bw, int r, int c, int hold = 16)
{
    // Let the native Qt widget hit test deliver to the topmost child. A click
    // under a modal overlay reaches the overlay, not the board underneath it.
    QWidget* window = bw->window();
    const QPoint p = bw->mapTo(window, cellPoint(bw, r, c)).toPoint();
    QWidget* target = window->childAt(p);
    if (!target) return;
    const QPoint local = target->mapFrom(window, p);
    QTest::mousePress(target, Qt::LeftButton, Qt::NoModifier, local, hold);
    QTest::mouseRelease(target, Qt::LeftButton, Qt::NoModifier, local, hold);
}
void setup(BoardWidget* bw, const Board& input)
{
    bw->resetForNewGame();
    *bw->m_model = toReal(input);
    bw->setInputEnabled(true);
    QCoreApplication::processEvents();
}
QPushButton* visibleDialogButton(QWidget* page, const QString& name)
{
    for (auto* dialog : page->findChildren<ConfirmDialog*>()) {
        if (!dialog->isVisible()) continue;
        auto* button = dialog->findChild<QPushButton*>(name);
        if (button && button->isVisible()) return button;
    }
    for (auto* dialog : page->findChildren<StarDialog*>()) {
        if (!dialog->isVisible()) continue;
        auto* button = dialog->findChild<QPushButton*>(name);
        if (button && button->isVisible()) return button;
    }
    return nullptr;
}
void clickButton(QWidget* page, const QString& name)
{
    auto* button = page->findChild<QPushButton*>(name);
    if (!button) { ++failures; std::cerr << "FAIL missing real page button: " << name.toStdString() << '\n'; return; }
    const QPoint p = button->rect().center();
    QWidget* hit = page->window()->childAt(button->mapTo(page->window(), p));
    if (hit != button) { std::cerr << "FAIL click real button intercepted: " << name.toStdString() << " hit=" << (hit ? hit->metaObject()->className() : "null") << " button=" << button->metaObject()->className() << " parent=" << (button->parentWidget() ? button->parentWidget()->metaObject()->className() : "null") << ' ' << (button->parentWidget() ? button->parentWidget()->objectName().toStdString() : "") << '\n'; ++failures; return; }
    QTest::mouseClick(button, Qt::LeftButton, Qt::NoModifier, p); pump(250); // let pushed icon/latch repaint before next action
}
void clickDialogButton(QWidget* page, const QString& name)
{
    auto* button = visibleDialogButton(page, name);
    if (!button) { ++failures; std::cerr << "FAIL missing button in visible dialog: " << name.toStdString() << '\n'; return; }
    QTest::mouseClick(button, Qt::LeftButton, Qt::NoModifier, button->rect().center()); pump(60);
}
QString boardString(const GemBoard& b)
{
    QStringList rows;
    for (int r = 0; r < Side; ++r) { QString line; for (int c = 0; c < Side; ++c) line += QStringLiteral("%1").arg(int(b.at(r,c))); rows << line; }
    return rows.join(QStringLiteral(" "));
}
QString visibleDialogText(QWidget* page)
{
    QStringList found;
    for (auto* d : page->findChildren<ConfirmDialog*>()) if (d->isVisible()) found << d->m_message->text();
    for (auto* d : page->findChildren<StarDialog*>()) if (d->isVisible()) found << d->m_title->text() + " | " + d->m_scoreValue->text() + " | " + d->m_detail->text();
    return found.join(QStringLiteral(" ++ "));
}
bool noVisibleDialog(QWidget* page) { return visibleDialogText(page).isEmpty(); }

// Fixed independent calculations: given swap, show unique reference groups
// with colours, then compute the property facts asserted after actual clicks.
struct Derived {
    Board swapped;
    Mask expected;
};
Derived afterSwap(const Board& b, int r1,int c1,int r2,int c2)
{
    Derived d; d.swapped = b; std::swap(d.swapped[r1][c1],d.swapped[r2][c2]); d.expected = findMatches(d.swapped); return d;
}
} // namespace

int main(int argc, char** argv)
{
    for (int i = 1; i < argc; ++i) {
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--shots") && i + 1 < argc) shotsDir = QString::fromLocal8Bit(argv[++i]);
    }
    QApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    app.setApplicationName("GemFlowGuiTest-"+QString::number(app.applicationPid()));
    // The CTest post-build step stages this test executable with its private Qt runtime and plugins beside it.
    const QString appDir = QDir::fromNativeSeparators(QCoreApplication::applicationDirPath());
    const QString progress = ProgressStore::filePath();
    // Never run this from the application exe directory or another shared output dir.
    if (QFile::exists(progress) || QDir(appDir).exists(QStringLiteral("GemFlow.exe")) || QDir(appDir).exists(QStringLiteral("GemFlow.pdb"))) {
        std::cerr << "Refuse to modify progress next to the real game binary: " << progress.toStdString() << "\n"; return 2;
    }
    QFile::remove(progress); ProgressStore::reload();
    QJsonObject overrideConf;
    overrideConf.insert(QStringLiteral("levels"), QJsonArray{
        QJsonObject{{QStringLiteral("targetScore"), 500}, {QStringLiteral("moves"), 20}},
        QJsonObject{{QStringLiteral("targetScore"), 100000}, {QStringLiteral("moves"), 1}}
    });
    QFile confFile(appDir + QStringLiteral("/scoring.json"));
    const bool configPrepared = confFile.open(QIODevice::WriteOnly | QIODevice::Truncate)
        && confFile.write(QJsonDocument(overrideConf).toJson(QJsonDocument::Compact)) > 0;
    confFile.close();
    expect(configPrepared, "GUI-ENV", "隔离应用目录写入评分覆盖，由真实 ScoreManager 按应用程序目录读取", QStringLiteral("file=%1 chosen_level1_target=500 chosen_level2_target=100000 chosen_level2_moves=1").arg(confFile.fileName()));
    std::cout << "REAL GUI | GemFlow cfa37fa | real BoardWidget/pages + QtTest " << qVersion() << " | Qt platform=" << QGuiApplication::platformName().toStdString() << " | isolated external scoring override" << std::endl;
    const QFont originalFont = app.font();
    QFont font = app.font(); font.setPixelSize(13); app.setFont(font);
    auto* moves = new MovesPage();
    auto* timedPage = new TimedPage();
    auto* casual = new CasualPage();
    for (QWidget* p : std::initializer_list<QWidget*>{moves, timedPage, casual}) { p->resize(450,800); }
    moves->show(); expect(QTest::qWaitForWindowExposed(moves), "G00-window", "真实 Windows Qt 平台显示测试页面", QStringLiteral("platform=%1 visible=%2 size=%3x%4").arg(QGuiApplication::platformName()).arg(moves->isVisible()).arg(moves->width()).arg(moves->height())); QCoreApplication::processEvents();
    auto* mb = moves->findChild<BoardWidget*>("board");
    auto* tb = timedPage->findChild<BoardWidget*>("board");
    auto* cb = casual->findChild<BoardWidget*>("board");
    expect(mb && tb && cb && mb->m_model == &moves->m_board && tb->m_model == &timedPage->m_board && cb->m_model == &casual->m_board, "G00", "真实 MovesPage/TimedPage/CasualPage 各持有 BoardWidget 并绑定真实 GemBoard", "real widgets located via QObject names; no mocks");

    Events me, te;
    attach(mb, me); attach(tb, te);
    expect(mb && hitCell(mb,0,0) == mb, "G00a", "测试命中检测：真实窗口板面中心命中 BoardWidget", QStringLiteral("platform=%1 widget_visible=%2 board=%3x%4 center=%5,%6 manual_hit=%7").arg(QGuiApplication::platformName()).arg(mb && mb->isVisible()).arg(mb ? mb->width() : -1).arg(mb ? mb->height() : -1).arg(cellPoint(mb,0,0).x()).arg(cellPoint(mb,0,0).y()).arg(mb && hitCell(mb,0,0) == mb));

    std::cout << "\n--- REAL USER SWAP: B03 invalid / cross 5 / straight 4 ---\n";
    {
        const Board invalid = parseBoard(
            "33423566"
            "33542314"
            "26136141"
            "51625356"
            "46323116"
            "23532565"
            "61621245"
            "16416523");
        const auto invalidAfter = afterSwap(invalid, 0,0,0,1); // (0,0),(0,1) reference x/y -> (row0,col0),(row0,col1)
        expect(invalidAfter.expected.none(), "fixture B03", "handoff input swap (0,0)-(0,1) yields no run in independent matcher");
        me = {}; setup(mb, invalid); pump(100);
        click(mb, 0, 0); pump(80);
        expect(mb->m_selRow == 0 && mb->m_selCol == 0, "G01a", "真实鼠标按下第一颗宝石：BoardWidget 选中状态高亮", QStringLiteral("selected=(%1,%2)").arg(mb->m_selRow).arg(mb->m_selCol));
        shot(moves, QStringLiteral("hw-selected-invalid-first"));
        const QString before = boardString(*mb->m_model);
        // Actual BoardWidget receives two QTest clicks.
        click(mb, 0, 1); pump(90);
        const bool duringRebound = mb->m_phase != BoardWidget::Phase::Idle;
        waitUntil([&]() { return !mb->isBusy(); });
        pump(50);
        const bool after = (boardString(*mb->m_model) == before && me.valid == 0 && me.rounds == 0 && me.idle == 1 && mb->m_selRow == -1 && moves->m_moves == ScoreManager::movesForLevel(1) && moves->m_score == 0);
        expect(after, "G01b B03", "真实无效相邻交换：回弹结束恢复棋盘；不发 validSwap/scored；不扣步不计分", QStringLiteral("during_busy=%1 rebound_to_original=%2 validSwap=%3 scored_rounds=%4 boardIdle=%5 moves=%6 score=%7").arg(duringRebound).arg(boardString(*mb->m_model)==before).arg(me.valid).arg(me.rounds).arg(me.idle).arg(moves->m_moves).arg(moves->m_score));
        shot(moves, QStringLiteral("hw-invalid-rebounded"));
        // Same first cell again cancels selection, non-adjacent changes selection; both should not score.
        click(mb, 2, 2); pump(25);
        const bool selectedOne = mb->m_selRow == 2 && mb->m_selCol == 2;
        click(mb, 2, 4); pump(25);
        const bool nonAdjacentReselects = mb->m_selRow == 2 && mb->m_selCol == 4;
        click(mb, 2, 4); pump(25);
        const bool selfDeselects = mb->m_selRow == -1 && me.valid == 0 && me.idle == 1;
        expect(selectedOne && nonAdjacentReselects && selfDeselects, "G02 B02/B03-input", "真实交互：非相邻选新格、重复点同格取消选择；均未发起逻辑交换", QStringLiteral("selected_first=%1 reselect_nonadjacent=%2 self_deselect=%3 validSwap=%4 boardIdle=%5").arg(selectedOne).arg(nonAdjacentReselects).arg(selfDeselects).arg(me.valid).arg(me.idle));
    }

    // Fixed interior cross: after swap, independent rule says exactly 5 cells
    // in ONE horizontal+vertical cross, no initial run. Additional fall/cascade
    // randomness affects later points; first round must be exactly 700.
    Board crossSrc = parseBoard(
        "54663644"
        "64626511"
        "33223243"
        "22162235"
        "34151152"
        "21215124"
        "43413311"
        "56461312");
    {
        const Derived d = afterSwap(crossSrc, 4,2,4,3);
        expect(d.expected.none() == false && d.expected.count() == 5 && findMatches(crossSrc).none(), "fixture B07", "B07 real-gui fixture: before stable; swap (row4,col2)-(row4,col3) gives 5 reference cells", QString::fromStdString(findMatches(d.swapped).to_string()));
        me = {}; setup(mb, crossSrc); pump(250);
        shot(moves, QStringLiteral("hw-moves-cross-before"));
        click(mb, 4, 2); pump(80); click(mb, 4, 3); pump(260);
        waitUntil([&]() { return me.rounds >= 1; });
        shot(moves, QStringLiteral("hw-moves-cross-clearing-or-falling"));
        expect(me.valid == 1 && me.rounds >= 1 && me.points.value(0) == 700 && moves->m_moves == ScoreManager::movesForLevel(1) - 1,
            "G03a B07", "真实交叉盘面点击相邻交换：真实 BoardWidget 发 validSwap 1 次，第一轮为五格交叉组实际计分 700，步数只减 1",
            QStringLiteral("validSwap=%1 rounds_so_far=%2 points=%3 moves=%4 during_busy=%5").arg(me.valid).arg(me.rounds).arg(listPoints(me)).arg(moves->m_moves).arg(mb->isBusy()));
        // This run lets the real cascade start and checks the emitted records
        // against the visible score; it stops after the first round for
        // deterministic cleanup by starting a fresh level below if needed.
        waitUntil([&]() { return me.turn >= 1; }, 25000);
        waitUntil([&]() { return me.turn >= 1 && !mb->isBusy(); });
        pump(60);
        shot(moves, QStringLiteral("hw-moves-cross-after"));
        expect(me.turn == 1 && me.valid == 1 && me.rounds >= 1 && actualAccumScore(me) == moves->m_score && moves->m_moves == ScoreManager::movesForLevel(1) - 1,
            "G03b B07/B05", "真实多轮消费：一轮或多轮级联合计分等于真实 emitted points 之和；整次交换只扣 1 步并只发一次 turnFinished",
            QStringLiteral("rounds=%1 emitted_points=[%2] page_score=%3 moves=%4 validSwap=%5 turnFinished=%6 boardIdle=%7 final_board=%8").arg(me.rounds).arg(listPoints(me)).arg(moves->m_score).arg(moves->m_moves).arg(me.valid).arg(me.turn).arg(me.idle).arg(boardString(*mb->m_model)));
    }

    // Straight four on row3: exactly four reference cells, first round 500.
    const Board fourSrc = parseBoard(
        "14436246"
        "41223412"
        "36644552"
        "16532464"
        "31656165"
        "55232631"
        "43353535"
        "16134464");
    {
        // Start the next independent scenario through the real page reset.
        // It also re-enables board input after the preceding test target was hit.
        moves->startLevel(1);
        pump(80);
        const Derived d = afterSwap(fourSrc, 5,3,6,3);
        expect(d.expected.count() == 4 && findMatches(fourSrc).none(), "fixture straight4", "G04 fixed four: before stable; after real click swap independent matcher marks exactly 4 cells", QStringLiteral("expected_mask=%1").arg(QString::fromStdString(d.expected.to_string())));
        me = {}; setup(mb, fourSrc); pump(250);
        shot(moves, QStringLiteral("hw-moves-four-before"));
        click(mb, 5,3); pump(30); click(mb, 6,3);
        waitUntil([&]() { return me.rounds >= 1; });
        shot(moves, QStringLiteral("hw-moves-four-in-motion"));
        waitUntil([&]() { return me.turn >= 1; }, 25000);
        waitUntil([&]() { return me.turn >= 1 && !mb->isBusy(); });
        shot(moves, QStringLiteral("hw-moves-four-finished"));
        expect(me.valid == 1 && me.rounds >= 1 && me.points.value(0) == 500 && actualAccumScore(me) == moves->m_score && moves->m_moves == ScoreManager::movesForLevel(1) - 1 && me.turn == 1 && me.idle == 1,
            "G04 straight-four", "真实交换形成四连：实际首轮基础计分 500；后续 emitted 随机级联分全部计入、总分与页面一致，仅扣 1 步", QStringLiteral("rounds_observed=%1 points=[%2] page_score=%3 moves=%4 validSwap=%5 turnFinished=%6 boardIdle=%7").arg(me.rounds).arg(listPoints(me)).arg(moves->m_score).arg(moves->m_moves).arg(me.valid).arg(me.turn).arg(me.idle));
        // Assert observed points, not a fixed cascade length: refill colours
        // are random and each additional emitted round reuses the real rules.
    }

    std::cout << "\n--- REAL BOARD CONTROL/REAL PAGES ---\n";
    // Selection is ignored while busy or when input is explicitly disabled.
    {
        moves->startLevel(1); pump(100);
        me = {}; setup(mb, crossSrc); pump(200);
        mb->setInputEnabled(false);
        click(mb, 1, 1); pump(25);
        const bool lockedOnDisable = mb->m_selRow == -1 && me.valid == 0;
        mb->setInputEnabled(true); pump(30);
        click(mb, 3, 3); pump(30);
        const bool selected = mb->m_selRow == 3 && mb->m_selCol == 3;
        mb->setInputEnabled(false);
        const bool deselectedOnDisable = mb->m_selRow == -1;
        expect(lockedOnDisable && selected && deselectedOnDisable, "G05 U01", "真实输入锁：setInputEnabled(false) 忽略点击并清除已有选择；恢复后可用", QStringLiteral("click_ignored=%1 reselect_ok=%2 selection_cleared=%3").arg(lockedOnDisable).arg(selected).arg(deselectedOnDisable));
    }
    // Pause overlay: actual pause button shows actual real dialog; no clicks accepted while open; Continue resumes.
    {
        moves->startLevel(1); pump(120);
        me = {}; setup(mb, crossSrc); pump(150);
        clickButton(moves, QStringLiteral("pauseBtn"));
        const QString pauseText = visibleDialogText(moves);
        shot(moves, QStringLiteral("hw-moves-paused"));
        click(mb, 4, 2); pump(40);
        const bool noInputUnderDialog = pauseText.contains(QStringLiteral("游戏暂停中")) && mb->m_selRow == -1 && me.valid == 0;
        clickDialogButton(moves, QStringLiteral("dialogConfirmBtn"));
        pump(60);
        click(mb, 4, 2); pump(35);
        const bool continuesAfterDialog = noVisibleDialog(moves) && mb->m_selRow == 4 && mb->m_selCol == 2;
        expect(noInputUnderDialog && continuesAfterDialog, "G06 U02", "真实步数页暂停：打开确认层阻塞棋盘选择，点继续后可以选中；无扣步/计分副作用", QStringLiteral("dialog='%1' blocked_board=%2 resumed_selection=%3 validSwap=%4").arg(pauseText).arg(noInputUnderDialog).arg(continuesAfterDialog).arg(me.valid));
        mb->resetForNewGame();
    }

    std::cout << "\n--- REAL MOVES SETTLEMENT AND PROGRESS ---\n";
    {
        // These two scenarios use the documented external scoring.json override
        // in this process's temporary app dir. The user's normal app and its
        // built-in defaults are untouched. No private page counter is changed:
        // real startLevel reads the override and actual click/cascade/settlement
        // paths run to the dialog.
        for (int testLevel : {1, 2}) {
            moves->startLevel(testLevel);
            pump(130);
            const bool shouldPass = testLevel == 1;
            const int configuredTarget = moves->m_targetScore;
            const int configuredMoves = moves->m_moves;
            me = {}; setup(mb, crossSrc); pump(120);
            click(mb, 4, 2); pump(45); click(mb, 4, 3);
            // Let all actual animations and random refill cascades finish.
            waitUntil([&]() { return me.turn >= 1 && moves->m_settled; }, 30000);
            pump(160);
            const QString dialog = visibleDialogText(moves);
            const int actualScore = moves->m_score;
            const int emittedTotal = actualAccumScore(me);
            const bool firstRoundFixed = me.points.value(0) == 700;
            const bool usedOne = me.valid == 1 && moves->m_moves == configuredMoves - 1;
            if (shouldPass) {
                shot(moves, QStringLiteral("hw-moves-pass-result"));
                if(!shotsDir.isEmpty()){pump(600);shot(moves,QStringLiteral("stars-lit"));}
                expect(usedOne && emittedTotal == actualScore && firstRoundFixed && actualScore >= configuredTarget && dialog.contains(QStringLiteral("完成")) && moves->m_moves > 0 && configPrepared,
                    "G-a moves target reached before moves run out", "isolated test config level1 target=500, moves=20; real swap, full cascade, actual settlement", QStringLiteral("level=%1 target=%2 actualScore=%3 emitted=[%4] rounds=%5 moves_before=%6 moves_left=%7 dialog='%8' stored_stars=%9").arg(testLevel).arg(configuredTarget).arg(actualScore).arg(listPoints(me)).arg(me.rounds).arg(configuredMoves).arg(moves->m_moves).arg(QString(dialog).replace(QLatin1Char('\n'), QLatin1Char(' '))).arg(ProgressStore::isCleared(ProgressStore::Mode::Moves, 1) ? 1 : 0));
                expect(ProgressStore::isCleared(ProgressStore::Mode::Moves, 1) && ProgressStore::isUnlocked(ProgressStore::Mode::Moves, 2) && !ProgressStore::isCleared(ProgressStore::Mode::Timed, 1),
                    "G-c actual pass persists progress and unlocks next moves level only", "real MovesPage settlement -> actual ProgressStore.markCleared -> isolated progress.json", QStringLiteral("file=%1 moves_level1_cleared=%2 moves_level2_unlocked=%3 timed_level1_cleared=%4 timed_level2_unlocked=%5").arg(progress).arg(ProgressStore::isCleared(ProgressStore::Mode::Moves, 1)).arg(ProgressStore::isUnlocked(ProgressStore::Mode::Moves, 2)).arg(ProgressStore::isCleared(ProgressStore::Mode::Timed, 1)).arg(ProgressStore::isUnlocked(ProgressStore::Mode::Timed, 2)));
            } else {
                shot(moves, QStringLiteral("hw-moves-last-step-fail"));
                expect(usedOne && emittedTotal == actualScore && actualScore < configuredTarget && moves->m_moves == 0 && dialog.contains(QStringLiteral("步数用尽")) && configPrepared,
                    "G-b moves final step below target fails", "isolated test config level2 target=100000, moves=1; real swap, full cascade, actual failure dialog", QStringLiteral("level=%1 target=%2 actualScore=%3 emitted=[%4] rounds=%5 moves_before=%6 moves_left=%7 dialog='%8'").arg(testLevel).arg(configuredTarget).arg(actualScore).arg(listPoints(me)).arg(me.rounds).arg(configuredMoves).arg(moves->m_moves).arg(QString(dialog).replace(QLatin1Char('\n'), QLatin1Char(' '))));
            }
            // Start the next independent scenario on a clean same-level page.
            moves->startLevel(1);
            pump(100);
        }
    }


    // Real timer paths: use normal actual countdown and actual Qt events, no direct settlement calls.
    // Display a real timed page with fresh board; clock starts only when visible.
    moves->hide(); timedPage->show(); expect(QTest::qWaitForWindowExposed(timedPage), "G07-window", "真实限时页显示后才起表", QStringLiteral("visible=%1 timer_before_startLevel=%2").arg(timedPage->isVisible()).arg(timedPage->m_clock.isValid())); QCoreApplication::processEvents();
        timedPage->startLevel(1); pump(300);
    shot(timedPage, QStringLiteral("hw-timed-start"));
    {
        const int t0 = timedPage->remainingSeconds();
        expect(t0 <= 120 && t0 >= 119 && timedPage->m_clock.isValid() && timedPage->m_targetScore == ScoreManager::timedTargetForLevel(1), "G07 M03", "真实限时页启动：目标=当前评分配置×0.85，初始时限120秒，真实 QElapsedTimer 正在计时", QStringLiteral("remaining=%1 actual_target=%2 manager_timed_target=%3 timer_valid=%4").arg(t0).arg(timedPage->m_targetScore).arg(ScoreManager::timedTargetForLevel(1)).arg(timedPage->m_clock.isValid()));
        clickButton(timedPage, QStringLiteral("pauseBtn"));
        expect(visibleDialogText(timedPage).contains(QStringLiteral("游戏暂停中")), "real pause dialog visibility", visibleDialogText(timedPage));
        pump(600);
        const int beforePause = timedPage->remainingSeconds();
        // Pause dialog is still open: click Continue to release the real clock.
        clickDialogButton(timedPage, QStringLiteral("dialogConfirmBtn"));
        pump(1100);
        clickButton(timedPage, QStringLiteral("pauseBtn"));
        expect(visibleDialogText(timedPage).contains(QStringLiteral("游戏暂停中")), "real paused after counted second", visibleDialogText(timedPage));
        const qint64 beforePauseMs = timedPage->remainingMs();
        const int startSec = timedPage->remainingSeconds();
        pump(1300);
        const qint64 pausedMs = timedPage->remainingMs();
        const int pausedSec = timedPage->remainingSeconds();
        clickDialogButton(timedPage, QStringLiteral("dialogConfirmBtn"));
        pump(1150);
        const int afterPause = timedPage->remainingSeconds();
        expect(timedPage->m_clock.isValid() && noVisibleDialog(timedPage) && beforePauseMs == pausedMs && pausedMs > 0 && pausedMs <= 120000 && afterPause < pausedSec,
            "G08 M03", "真实限时暂停/继续：暂停1.3秒真实墙钟仍冻结剩余时间；继续1.15秒后秒数真实下降",
            QStringLiteral("remaining_at_pause_begin=%1ms after_hold_1300ms=%2ms seconds_paused_start=%3 seconds_after_resume_1150ms=%4").arg(beforePauseMs).arg(pausedMs).arg(startSec).arg(afterPause));
        // Make the real timeout visible in a test run without sleeping two
        // minutes: shorten only this isolated trial to 0.9 seconds of budget,
        // then let the real 100ms UI timer drive actual onTimeUp/settlement.
        timedPage->m_baseRemainingMs = 900;
        timedPage->m_clock.restart();
        waitUntil([&]() { return timedPage->m_timeUp; }, 4500);
        pump(130);
        const QString text = visibleDialogText(timedPage);
        shot(timedPage, QStringLiteral("hw-timed-timeout-fail"));
        expect(timedPage->m_timeUp && timedPage->m_settled && !timedPage->m_boardWidget->m_inputEnabled && text.contains(QStringLiteral("挑战失败")) && text.contains(QStringLiteral("时间耗尽")), "G09 M03", "真实限时归零：经真实100ms刷新计时器判超时；输入锁定并弹出失败结算一次", QStringLiteral("time_up=%1 settled=%2 input=%3 dialog='%4' score=%5").arg(timedPage->m_timeUp).arg(timedPage->m_settled).arg(timedPage->m_boardWidget->m_inputEnabled).arg(text).arg(timedPage->m_score));
        // No duplicate settlement on clicks while the timeout dialog is visible.
        const int before = timedPage->m_score;
        click(tb, 2, 2); pump(500);
        const QString later = visibleDialogText(timedPage);
        expect(later == text && timedPage->m_score == before && timedPage->m_boardWidget->m_selRow == -1, "G10 M03/U01", "真实超时后保持单一失败弹窗与锁定输入，不重复触发结算", QStringLiteral("dialog_unchanged=%1 score_before=%2 score_after=%3 selection_ignored=%4").arg(later == text).arg(before).arg(timedPage->m_score).arg(timedPage->m_boardWidget->m_selRow == -1));
    }

    clickDialogButton(timedPage,QStringLiteral("dialogConfirmBtn"));
    expect(!timedPage->m_settled && timedPage->m_clock.isValid() && timedPage->m_score==0 && noVisibleDialog(timedPage),"G23","失败直接重试并启动新时钟");
    // 输入发生在截止前，截止时交换动画尚未完成，仍须计入这一整步。
    timedPage->startLevel(1);
    setup(tb,crossSrc);
    timedPage->m_baseRemainingMs=155;
    timedPage->m_clock.restart();
    click(tb,4,2,1);click(tb,4,3,1);
    waitUntil([&]{return timedPage->m_timeUp;});
    expect(tb->isBusy() && !timedPage->m_settled,"G13","时间耗尽等待本轮");
    waitUntil([&]{return !tb->isBusy();},15000);
    expect(timedPage->m_settled && timedPage->m_score>=700 && visibleDialogText(timedPage).contains("完成"),"G14","超时后完整处理交换并通关");

    auto nextButton=timedPage->findChild<QPushButton*>("starDialogConfirmBtn");
    if(nextButton && nextButton->isVisible())QTest::mouseClick(nextButton,Qt::LeftButton);
    expect(timedPage->m_level==2 && timedPage->m_score==0 && !timedPage->m_settled && noVisibleDialog(timedPage),"G24","通关直接进入下一关");
    moves->startLevel(1);
    const int budget=moves->m_moves;
    mb->shuffleNow();
    mb->shuffleNow();
    waitUntil([&]{return !mb->isBusy();});
    expect(moves->m_moves==budget-1 && moves->m_score==0 && !MatchEngine::hasMatch(moves->m_board) && MatchEngine::hasPossibleMove(moves->m_board),"G22","主动洗牌期间禁止重复扣步");

    std::cout << "\n--- REAL CASUAL MODE ---\n";
    {
        timedPage->hide(); casual->show(); expect(QTest::qWaitForWindowExposed(casual), "G11-window", "真实休闲页显示", QStringLiteral("visible=%1 width=%2 height=%3").arg(casual->isVisible()).arg(casual->width()).arg(casual->height())); QCoreApplication::processEvents();
        pump(150); shot(casual, QStringLiteral("hw-casual-start"));
        Events ce; attach(cb, ce);
        setup(cb, crossSrc); pump(200);
        // Inject into real casual model only while idle, then all progress uses real mouse events.
        click(cb, 4, 2); pump(60); click(cb, 4, 3);
        waitUntil([&]() { return ce.rounds >= 1; }); pump(220);
        shot(casual, QStringLiteral("hw-casual-scored-or-falling"));
        waitUntil([&]() { return ce.turn >= 1 && !cb->isBusy(); }); pump(150);
        shot(casual, QStringLiteral("hw-casual-after-one-move"));
        const bool noPause = casual->findChild<QPushButton*>("pauseBtn") == nullptr;
        expect(ce.valid == 1 && ce.rounds >= 1 && actualAccumScore(ce) == casual->m_score && casual->m_score >= 700 && !noPause && noVisibleDialog(casual), "G11 M04", "真实休闲模式：一次有效交换后累计显示真实各轮 points，有暂停，无步数/限时/自动结算弹窗", QStringLiteral("rounds=%1 points=[%2] score=%3 actual_accum=%4 validSwap=%5 has_pause_button=%6 dialog_visible=%7").arg(ce.rounds).arg(listPoints(ce)).arg(casual->m_score).arg(actualAccumScore(ce)).arg(ce.valid).arg(!noPause).arg(!noVisibleDialog(casual)));
        // Actual back confirmation: Cancel stays on page; Confirm exits.
        auto pressTool=[](QWidget *page,QString label){
            for(auto btn:page->findChildren<QPushButton*>())if(btn->text()==label && btn->isEnabled()){
                QTest::mouseClick(btn,Qt::LeftButton);return true;
            }
            return false;
        };
        casual->startGame();
        auto oldWidth=cb->width();
        casual->resize(620,960);pump(100);
        expect(cb->width()==cb->height() && cb->width()>oldWidth,"G25","大窗口棋盘等比例放大");
        casual->resize(450,710);pump(100);
        expect(cb->width()==cb->height() && cb->width()<oldWidth,"G26","小窗口棋盘等比例缩小");
        casual->resize(450,800);pump(100);
        auto initial=boardString(casual->m_board);
        pressTool(casual,"提示");
        auto move=cb->suggestion;
        expect(move.from>=0 && initial==boardString(casual->m_board),"G15","提示不修改原盘");
        if(move.from>=0){
            auto pos=[&](int i){return cellPoint(cb,i/8,i%8).toPoint();};
            QTest::mousePress(cb,Qt::LeftButton,Qt::NoModifier,pos(move.from));
            QTest::mouseMove(cb,pos(move.to));
            QTest::mouseRelease(cb,Qt::LeftButton,Qt::NoModifier,pos(move.to));
            waitUntil([&]{return !cb->isBusy();},15000);
            auto finalBoard=boardString(casual->m_board);
            int finalScore=casual->m_score;
            expect(finalScore>0 && pressTool(casual,"撤销") && casual->m_score==0 && initial==boardString(casual->m_board),"G16","拖拽后撤销");
            expect(pressTool(casual,"重做") && casual->m_score==finalScore && finalBoard==boardString(casual->m_board),"G17","重做恢复分数和棋盘");
            bool replay=false;
            QTimer::singleShot(150,casual,[&]{
                if(auto dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget())){
                    shot(dialog,QStringLiteral("replay"));
                    replay=pressTool(dialog,"播放") && pressTool(dialog,"暂停") && pressTool(dialog,"下一步") && pressTool(dialog,"上一步");
                    dialog->accept();
                }
            });
            if(!pressTool(casual,"回放"))pump(200);
            expect(replay && finalBoard==boardString(casual->m_board) && finalScore==casual->m_score,"G18","回放只读");
            pressTool(casual,"保存退出");
            auto saved=Session::load(ModeId::Casual);
            casual->startGame();
            if(saved)casual->restoreGame(*saved);
            expect(saved && finalScore==casual->m_score && finalBoard==boardString(casual->m_board),"G19","保存重开恢复");
            QFile::remove(Session::path(ModeId::Casual));
            cb->shuffleNow();casual->startGame();auto fresh=boardString(casual->m_board);pump(750);
            expect(!cb->isBusy() && casual->m_score==0 && fresh==boardString(casual->m_board),"G20","洗牌中重开取消旧时间轴");
        }
        // 构造第 20 轮下落结束但仍有三连的边界。
        casual->startGame();
        for(int col=0;col<3;col++)casual->m_board.setCell(0,col,Red);
        cb->m_cascade=MatchEngine::kMaxCascade-1;
        cb->onFallFinished();
        waitUntil([&]{return !cb->isBusy();});
        expect(!MatchEngine::hasMatch(casual->m_board) && MatchEngine::hasPossibleMove(casual->m_board),"G21","级联上限后可操作");
        clickButton(casual,QStringLiteral("pauseBtn"));
        expect(visibleDialogText(casual).contains("游戏暂停中"),"G11 pause","休闲暂停弹窗可见");
        clickDialogButton(casual,QStringLiteral("dialogConfirmBtn"));
        expect(noVisibleDialog(casual),"G11 resume","恢复休闲对局");
        clickButton(casual, QStringLiteral("backBtn"));
        const QString back = visibleDialogText(casual);
        shot(casual, QStringLiteral("hw-casual-exit-confirm"));
        bool emittedBack = false;
        QObject::connect(casual, &CasualPage::backClicked, [&emittedBack]() { emittedBack = true; });
        clickDialogButton(casual, QStringLiteral("dialogCancelBtn")); pump(70);
        const bool canceled = noVisibleDialog(casual) && !emittedBack && casual->isVisible();
        clickButton(casual, QStringLiteral("backBtn")); clickDialogButton(casual, QStringLiteral("dialogConfirmBtn")); pump(100);
        QString oneLine = back;
        oneLine.replace(QLatin1Char('\n'), QLatin1Char(' '));
        expect(back.contains(QStringLiteral("是否要退出游戏")) && canceled && emittedBack, "G12 U03", "真实休闲返回确认：取消留局；再次确认才发 backClicked", QStringLiteral("cancel_stays=%1 confirm_emits_back=%2 dialog='%3'").arg(canceled).arg(emittedBack).arg(oneLine));
    }

    casual->hide(); timedPage->hide(); moves->hide();
    delete moves; delete timedPage; delete casual;
    app.setFont(originalFont);
    QFile::remove(progress);
        std::cout << "REAL GUI SUMMARY passed=" << checks - failures << " failed=" << failures << std::endl;
    return failures ? 1 : 0;
}
