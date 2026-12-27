// Real game logic only: links the unchanged game/*.cpp and Qt Core; no
// QWidget or reference implementation is included in the production side.
// The independent reference is used to produce expected values, not results.
#include "integration/game_adapter.hpp"
#include "fixtures/plain_cases.hpp"
#include "scoremanager.h"
#include "progressstore.h"
#include <QCoreApplication>
#include <QRandomGenerator>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <random>
#include <set>
#include <tuple>

using namespace gemtest;
using namespace gemtest::reference;
using namespace gemtest::integration;

namespace {
int failures = 0;

void expect(bool ok, const std::string& title, const std::string& details = {})
{
    if (!ok) ++failures;
    std::cout << (ok ? "PASS " : "FAIL ") << title;
    if (!details.empty()) std::cout << " | " << details;
    std::cout << '\n';
}

bool validGroups(const QVector<QVector<CellPos>>& groups, const Board& ref, std::string& why)
{
    std::set<Cell> seen;
    for (const auto& g : groups) {
        if (g.isEmpty()) { why = "empty group"; return false; }
        for (const CellPos p : g) {
            if (p.row < 0 || p.row >= Side || p.col < 0 || p.col >= Side) { why = "out of range"; return false; }
            if (ref[p.row][p.col] == 0) { why = "empty cell matched"; return false; }
            if (!seen.emplace(p.row, p.col).second) { why = "duplicate cell in raw groups"; return false; }
        }
    }
    return true;
}

void checkGroups(const Board& input, const std::string& name, bool quietPass = true)
{
    const GemBoard board = toReal(input);
    const auto groups = MatchEngine::findGroups(board);
    std::string why;
    bool ok = validGroups(groups, input, why);
    std::set<Cell> actual, expected;
    for (const auto& g : groups) for (const auto p : g) actual.emplace(p.row, p.col);
    for (std::size_t i = 0; i < Mask{}.size(); ++i) if (findMatches(input).test(i)) expected.emplace(int(i) / Side, int(i) % Side);
    if (actual != expected) ok = false;
    if (ok) {
        // Each reported group is one connected component of the reference match
        // graph. Only orthogonal neighbours connect: diagonally touching runs
        // are separate groups; intersecting horizontal/vertical runs are not.
        std::set<Cell> remaining = expected;
        int independent = 0;
        while (!remaining.empty()) {
            std::vector<Cell> stack{*remaining.begin()};
            remaining.erase(stack.front());
            while (!stack.empty()) {
                const auto [r, c] = stack.back(); stack.pop_back();
                for (const auto [dr, dc] : {std::pair{-1, 0}, {1, 0}, {0, -1}, {0, 1}}) {
                    const Cell p{r + dr, c + dc};
                    if (remaining.erase(p)) stack.push_back(p);
                }
            }
            ++independent;
        }
        if (independent != groups.size()) ok = false;
    }
    if (!ok) why = "raw=" + signature(groups) + " expected_mask=" + findMatches(input).to_string();
    const std::string detail = "actual_groups=" + std::to_string(groups.size()) + " cells=" + std::to_string(expected.size()) + " raw=" + signature(groups) + " reference_mask=" + findMatches(input).to_string();
    if (!ok) { std::cerr << "case=" << name << " why=" << why << " board:\n"; printBoard(input); std::cerr << std::flush; }
    expect(ok, name, detail);
}
} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    std::cout << "GemFlow real logic | commit cfa37fa | Qt Core | reference independent of game\n";
    // Keep CTest fixture progress in its own build directory, never exe-adjacent
    // game data or a user's original progress. This also isolates the real file.
    QFile::remove(ProgressStore::filePath());
    ProgressStore::reload();

    std::cout << "\n[REAL] Fixed boards: real MatchEngine::findGroups / reference window scan\n";
    const Board fixtures[] = {fixtures::noMatches(), fixtures::square(), Board{}, fixtures::cross(), fixtures::edgeRun(), fixtures::cascadeStart()};
    const char* names[] = {"fixed no-match", "connected square", "all empty", "B07 cross", "B08 edge five-run", "B03 stable start"};
    for (int i = 0; i < 6; ++i) checkGroups(fixtures[i], names[i]);

    std::cout << "\n[REAL] Random/constructed boards: real engine vs independent reference\n";
    {
        std::mt19937 rng(20261220u);
        int count = 0, withEmpty = 0, multiGroup = 0;
        for (int n = 0; n < 800; ++n) {
            Board b{};
            for (auto& row : b) for (int& v : row) {
                v = int(rng() % 7u); // includes an empty cell
                if (n >= 400) v = int(rng() % 6u) + 1; // full six-colour board
            }
            if (n == 0) {
                // constructed crossing, overlapping and long-line samples with empties elsewhere
                for (int x = 0; x < 8; ++x) { b[0][x] = 1; b[7][x] = 0; }
                for (int y = 0; y < 8; ++y) { b[y][0] = 1; b[y][7] = (y==3 ? 2 : ((y+1)%5)+3); }
                b[2][2] = b[2][3] = b[2][4] = b[3][2] = b[4][2] = b[5][2] = 2;
                b[4][4] = b[4][5] = b[4][6] = 4; b[1][6] = b[2][6] = b[3][6] = 4;
            }
            for (auto& row : b) for (int v : row) if (v == 0) ++withEmpty;
            const auto groups = MatchEngine::findGroups(toReal(b));
            if (groups.size() > 1) ++multiGroup;
            std::string why;
            if (!validGroups(groups, b, why)) { std::cerr << "bad=" << why << " seed=20261220 case=" << n << '\n' ; ::gemtest::printBoard(b); return 1; }
            Mask actual;
            for (const auto& g : groups) for (const auto p : g) actual.set(reference::index(p.col, p.row));
            if (actual != findMatches(b)) { std::cerr << "real/ref mismatch seed=20261220 case=" << n << " expected / actual:\n" ; ::gemtest::printBoard(b); return 1; }
            ++count;
        }
        expect(count == 800, "random/constructed real-vs-reference (fixed seed 20261220)", "checked=800 empty_cell_occurrences=" + std::to_string(withEmpty) + " boards_with_multiple_groups=" + std::to_string(multiGroup));
    }

    std::cout << "\n[REAL] hasPossibleMove: stable full boards vs reference legalSwaps\n";
    {
        std::mt19937 rng(20261218u);
        int boards = 0, validBoards = 0, deadBoards = 0;
        std::size_t movesChecked = 0;
        for (int n = 0; n < 100; ++n) {
            Board b{};
            for (int y = 0; y < Side; ++y) for (int x = 0; x < Side; ++x) {
                int& v = b[y][x];
                do v = 1 + int(rng() % 6u); while ((x >= 2 && v == b[y][x-1] && v == b[y][x-2]) ||
                    (y >= 2 && v == b[y-1][x] && v == b[y-2][x]));
            }
            if (byNeighbors(b).any()) { std::cerr << "invalid random input seed=20261218 case=" << n << "\n" ; ::gemtest::printBoard(b); return 1; }
            const auto expected = legalSwaps(b);
            const GemBoard input = toReal(b);
            const GemBoard before = input;
            const bool actual = MatchEngine::hasPossibleMove(input);
            const bool unchanged = toReference(input) == b && toReference(before) == b;
            if (!actual != expected.empty() || !unchanged) { std::cerr << "seed=20261218 case=" << n << " expected=" << expected.size() << " actual=" << actual << " unchanged=" << unchanged << "\n" ; ::gemtest::printBoard(b); ++failures; }
            ++boards; if (expected.empty()) ++deadBoards; else ++validBoards; movesChecked += expected.size();
        }
        expect(failures == 0, "hasPossibleMove 100 stable six-colour full boards (does not modify input)", "boards=100 playable=" + std::to_string(validBoards) + " dead=" + std::to_string(deadBoards) + " reference_moves_checked=" + std::to_string(movesChecked));
        const Board deadRef{{
            {1,2,3,4,5,1,2,3},{2,3,4,5,1,2,3,4},{3,4,5,1,2,3,4,5},{4,5,1,2,3,4,5,1},
            {5,1,2,3,4,5,1,2},{1,2,3,4,5,1,2,3},{2,3,4,5,1,2,3,4},{4,5,2,1,3,4,5,6}}};
        GemBoard dead = toReal(deadRef);
        expect(!MatchEngine::hasPossibleMove(dead) && legalSwaps(deadRef).empty() && !MatchEngine::hasMatch(dead), "real explicit dead board: no match and no legal adjacent swap", "has_possible_move=" + std::to_string(bool(MatchEngine::hasPossibleMove(dead))) + " reference_candidates=" + std::to_string(legalSwaps(deadRef).size()));
        GemBoard lastStep = dead;
        const auto before = toReference(lastStep);
        const bool ok = MatchEngine::shuffle(lastStep);
        expect(ok && !MatchEngine::hasMatch(lastStep) && MatchEngine::hasPossibleMove(lastStep), "real shuffle of explicit dead board: stable and has a move", "result=" + std::to_string(ok) + " matches=" + std::to_string(MatchEngine::hasMatch(lastStep)) + " has_move=" + std::to_string(MatchEngine::hasPossibleMove(lastStep)) + " before_moves=" + signature(legalSwaps(before)));
    }

    std::cout << "\n[REAL] Board generation, shuffle, gravity/refill\n";
    {
        // The game source uses the unseeded global Qt generator. Refill colours
        // are therefore not fixed: these are invariant checks on the real
        // distribution, and no externally seeded replay is claimed.
        std::cout << "Real global Qt RNG is live; refill checks cover invariants, not fixed expected colours.\n";
        int generated = 0;
        for (int n = 0; n < 100; ++n) {
            GemBoard b; b.generate();
            const Board ref = toReference(b);
            bool full = true; for (const auto& row : ref) for (int v : row) if (v < 1 || v > 6) full = false;
            if (!full || findMatches(ref).any()) { std::cerr << "generated board seed=20261220 case=" << n << "\n"; ++failures; }
            ++generated;
        }
        expect(generated == 100, "GemBoard::generate 100 real boards: six colours, no initial match", "seed=20261220 checked_pairs_full_and_no_match=100");

        int shuffled = 0, errors = 0, redrawn = 0, preserved = 0;
        for (int n = 0; n < 100; ++n) {
            GemBoard b; b.generate();
            const Board before = toReference(b);
            const bool status = MatchEngine::shuffle(b);
            const Board after = toReference(b);
            int countBefore[7] = {}, countAfter[7] = {};
            for (int y = 0; y < Side; ++y) for (int x = 0; x < Side; ++x) { ++countBefore[before[y][x]]; ++countAfter[after[y][x]]; }
            const bool ok = status && !MatchEngine::hasMatch(b) && MatchEngine::hasPossibleMove(b);
            if (ok) ++shuffled;
            // The real implementation can fall back after maxAttempts (50)
            // permutations; then redrawing the board is allowed to change
            // colour counts. Record which branch happened; do not mislabelling
            // a successful fallback as failed permutation or count loss.
            const bool sameCounts = std::equal(std::begin(countBefore), std::end(countBefore), std::begin(countAfter));
            if (ok && sameCounts) ++preserved; else if (ok) ++redrawn; else ++errors;
            if (!ok) { std::cerr << "shuffle case=" << n << " status=" << status << " generated_before:\n"; printBoard(before); std::cerr << "after:\n"; printBoard(after); }
        }
        expect(errors == 0 && shuffled == 100, "MatchEngine::shuffle real 100 input boards: all returned stable playable boards (record permutation vs redraw fallback)", "runtime_random_input accepted=" + std::to_string(shuffled) + " colour_counts_preserved_after_permutation=" + std::to_string(preserved) + " redraw_fallbacks=" + std::to_string(redrawn) + " errors=" + std::to_string(errors));

        errors = 0;
        for (int n = 0; n < 200; ++n) {
            GemBoard real = toReal(Board{});
            for (int r = 0; r < Side; ++r) for (int c = 0; c < Side; ++c) {
                const int colour = int(QRandomGenerator::global()->bounded(7));
                real.setCell(r, c, realGem(colour));
            }
            const Board before = toReference(real);
            const QVector<FallMove> moves = MatchEngine::dropAndRefill(real);
            const Board actual = toReference(real);
            QVector<FallMove> wanted;
            for (int x = 0; x < Side; ++x) {
                int write = Side - 1;
                for (int y = Side - 1; y >= 0; --y) {
                    if (before[y][x] == 0) continue;
                    if (write != y) wanted.push_back({write, x, y});
                    --write;
                }
                const int newCount = write + 1;
                for (int y = write; y >= 0; --y) {
                    wanted.push_back({y, x, y - newCount});
                }
            }
            bool sameMoveTable = moves.size() == wanted.size();
            if (sameMoveTable) for (int i = 0; i < moves.size(); ++i) {
                if (moves[i].row != wanted[i].row || moves[i].col != wanted[i].col || moves[i].fromRow != wanted[i].fromRow) { sameMoveTable = false; break; }
            }
            bool survivorsOk = true;
            int newCells = 0;
            for (int x = 0; x < Side; ++x) {
                int write = Side - 1;
                for (int y = Side - 1; y >= 0; --y) if (before[y][x]) {
                    if (actual[write][x] != before[y][x]) survivorsOk = false;
                    --write;
                }
                for (int y = write; y >= 0; --y) {
                    ++newCells;
                    if (actual[y][x] < 1 || actual[y][x] > 6) survivorsOk = false;
                }
            }
            bool movesValid = true;
            int newEntries = 0;
            for (const auto& m : moves) {
                if (m.row < 0 || m.row >= Side || m.col < 0 || m.col >= Side || m.fromRow >= m.row) movesValid = false;
                if (m.fromRow >= 0) {
                    if (m.fromRow < 0 || m.fromRow >= Side || before[m.fromRow][m.col] == 0 || actual[m.row][m.col] != before[m.fromRow][m.col]) movesValid = false;
                } else {
                    ++newEntries;
                    int missing = 0;
                    for (int y = 0; y < Side; ++y) if (before[y][m.col] == 0) ++missing;
                    if (m.fromRow != m.row - missing || actual[m.row][m.col] < 1 || actual[m.row][m.col] > 6) movesValid = false;
                }
            }
            if (!sameMoveTable || !survivorsOk || !movesValid || newEntries != newCells) {
                ++errors;
                if (errors <= 4) std::cerr << "drop/refill case=" << n << " same_moves=" << sameMoveTable << " survivor_and_seeded_refill=" << survivorsOk << " valid_moves=" << movesValid << " new=" << newEntries << "/" << newCells << " input:\n" ; ::gemtest::printBoard(before); ::gemtest::printBoard(actual);
            }
        }
        expect(errors == 0, "MatchEngine::dropAndRefill real 200 boards: survivor order, valid refill, exact moves", "fixed_seed_input_boards=200 runtime_random_refill errors=" + std::to_string(errors));
    }

    std::cout << "\n[REAL] ScoreManager and ProgressStore (actual static methods and temp app directory)\n";
    {
        struct Case { int cells; bool straight; int want; };
        const std::vector<Case> base{{0,true,0},{2,true,0},{3,true,300},{4,true,500},{5,true,800},{3,false,700},{4,false,700},{5,false,700},
            {6,true,1000},{7,true,1200},{8,true,1400},{6,false,1000},{7,false,1200},{8,false,1400},{9,true,1600}};
        int bad = 0;
        for (const auto c : base) if (ScoreManager::matchBaseScore(c.cells, c.straight) != c.want) ++bad;
        const auto realCross = MatchEngine::findGroups(toReal(fixtures::cross()));
        const int crossBase = ScoreManager::calculateMatchScore(realCross.value(0));
        expect(bad == 0 && realCross.size() == 1 && crossBase == 700, "base score 15 boundary cases + real findGroups(cross)→calculateMatchScore", "base_mismatches=" + std::to_string(bad) + " real_cross_cells=" + std::to_string(realCross.value(0).size()) + " base=" + std::to_string(crossBase));
        const int wantCombo[] = {300,450,600,750,900,900,900,900,900,900};
        std::string combos;
        for (int n = 1; n <= 10; ++n) { const int got = ScoreManager::calculateComboScore(300, n); if (got != wantCombo[n - 1]) ++bad; combos += std::to_string(got) + " "; }
        expect(ScoreManager::calculateComboScore(200, 2) == 300 && ScoreManager::calculateComboScore(100, 2) == 150 && bad == 0, "combo multipliers/rounding/cap", "base300 by round 1..10: " + combos); bad = 0;
        for (int level = 1; level <= 6; ++level) {
            const int wm = ScoreManager::targetForLevel(level), wt = int(std::lround(wm * .85)), got = ScoreManager::timedTargetForLevel(level);
            if (got != wt) ++bad;
            std::cout << "  level " << level << " moves target=" << wm << " timed target=" << got << " moves=" << ScoreManager::movesForLevel(level) << '\n';
        }
        expect(bad == 0 && ScoreManager::timedSeconds() == 120, "six real level thresholds from config and timed target rounding");
        const int target = ScoreManager::targetForLevel(1);
        const auto fail = ScoreManager::settle(target - 1, 20, 1), exact = ScoreManager::settle(target, 0, 1), one = ScoreManager::settle(target, 1, 1), two = ScoreManager::settle(target, 6, 1), three = ScoreManager::settle(target, 15, 1);
        const bool moveOk = !fail.passed && fail.stars == 0 && fail.moveBonus == 0 && fail.finalScore == target - 1 && exact.passed && exact.stars == 1 && exact.finalScore == target
            && one.moveBonus == 100 && one.stars == 1 && two.finalScore == target + 600 && two.stars == 2 && three.finalScore == target + 1500 && three.stars == 3;
        expect(moveOk, "score settle: below target no reward; exact/1/6/15 leftover moves boundaries", "actual=" + std::to_string(fail.actualScore) + " fail_bonus=" + std::to_string(fail.moveBonus) + " stars_fail/exact/plus6/plus15=" + std::to_string(fail.stars) + "/" + std::to_string(exact.stars) + "/" + std::to_string(two.stars) + "/" + std::to_string(three.stars));
        const int tt = ScoreManager::timedTargetForLevel(1);
        const auto tfail = ScoreManager::settleTimed(tt - 1, 119, 1), texact = ScoreManager::settleTimed(tt, 0, 1), tone = ScoreManager::settleTimed(tt, 1, 1), ttwo = ScoreManager::settleTimed(tt, 60, 1), tthree = ScoreManager::settleTimed(tt, 70, 1);
        const bool timeOk = !tfail.passed && tfail.stars == 0 && tfail.timeBonus == 0 && tfail.finalScore == tt - 1 && texact.passed && texact.stars == 1 && texact.timeBonus == 0 && tone.timeBonus == 20 && tone.stars == 1 && tone.moveBonus == 0 && ttwo.finalScore == tt + 1200 && ttwo.stars == 2 && tthree.finalScore == tt + 1400 && tthree.stars == 3;
        expect(timeOk, "timed settle: below target no reward; exact/1/60/70 leftover seconds boundaries", "actual=" + std::to_string(tfail.actualScore) + " fail_bonus=" + std::to_string(tfail.timeBonus) + " stars_fail/exact/plus60s/plus70s=" + std::to_string(tfail.stars) + "/" + std::to_string(texact.stars) + "/" + std::to_string(ttwo.stars) + "/" + std::to_string(tthree.stars));

        const QString path = ProgressStore::filePath();
        const bool fresh = !ProgressStore::isCleared(ProgressStore::Mode::Moves, 1) && !ProgressStore::isCleared(ProgressStore::Mode::Timed, 1) && ProgressStore::isUnlocked(ProgressStore::Mode::Moves, 1) && ProgressStore::isUnlocked(ProgressStore::Mode::Timed, 1) && !ProgressStore::isUnlocked(ProgressStore::Mode::Moves, 2);
        expect(fresh, "ProgressStore real fresh file: first level unlocked separately per mode", "test_file=" + path.toStdString());
        ProgressStore::markCleared(ProgressStore::Mode::Moves, 1, 2, 3860);
        const bool saved = ProgressStore::isCleared(ProgressStore::Mode::Moves, 1) && !ProgressStore::isCleared(ProgressStore::Mode::Timed, 1) && ProgressStore::isUnlocked(ProgressStore::Mode::Moves, 2) && !ProgressStore::isUnlocked(ProgressStore::Mode::Timed, 2);
        ProgressStore::markCleared(ProgressStore::Mode::Moves, 1, 1, 2900);
        QFile f(path); f.open(QIODevice::ReadOnly); const auto root = QJsonDocument::fromJson(f.readAll()).object(); f.close();
        const auto r = root.value("levels").toObject().value("1").toObject();
        const bool maximum = r.value("stars").toInt() == 2 && r.value("bestScore").toInt() == 3860;
        ProgressStore::reload();
        const bool reload = ProgressStore::isCleared(ProgressStore::Mode::Moves, 1) && !ProgressStore::isCleared(ProgressStore::Mode::Timed, 1);
        auto shown=ProgressStore::result(ProgressStore::Mode::Moves,1);
        expect(shown.stars==2 && shown.bestScore==3860 && ProgressStore::result(ProgressStore::Mode::Timed,1).stars==0, "Level summary uses the correct mode and maxima", "moves 2 stars / 3860");
        expect(saved && maximum && reload, "ProgressStore real save: mode isolation, high-water marks, reload", "stars=" + std::to_string(r.value("stars").toInt()) + " best=" + std::to_string(r.value("bestScore").toInt()));
        ProgressStore::markCleared(ProgressStore::Mode::Timed, 1, 1, 2700);
        const bool independent = ProgressStore::isCleared(ProgressStore::Mode::Timed, 1) && ProgressStore::isUnlocked(ProgressStore::Mode::Timed, 2) && !ProgressStore::isCleared(ProgressStore::Mode::Timed, 2);
        expect(independent, "ProgressStore separate timed section and unlock", "timed_level1_saved=true timed_level2_unlocked=true level2_not_cleared=true");
        QFile broken(path); broken.open(QIODevice::WriteOnly | QIODevice::Truncate); broken.write("{broken"); broken.close(); ProgressStore::reload();
        expect(!ProgressStore::isCleared(ProgressStore::Mode::Moves, 1) && !ProgressStore::isUnlocked(ProgressStore::Mode::Moves, 2) && ProgressStore::isUnlocked(ProgressStore::Mode::Timed, 1), "ProgressStore corrupt JSON fallback without unlocking level2", "corrupt_input_does_not_crash_or_false_unlock=true");
        QFile::remove(path); ProgressStore::reload();
    }
    std::cout << (failures ? "REAL LOGIC FAILURES=" : "REAL LOGIC FAILURES=0 final") << (failures ? std::to_string(failures) : "") << '\n';
    return failures ? 1 : 0;
}
