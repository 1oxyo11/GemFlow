#include "session.h"
#include <QCoreApplication>
#include <QFile>
#include <QStandardPaths>
#include <QSet>
#include <iostream>
using P = Power;
using E = MatchEngine;
static unsigned seed;
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            std::cerr << "seed=" << seed << " line=" << __LINE__ << " failed " << #x << std::endl;           \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (false)

GemBoard latin() {
    GemBoard b;
    for (int i = 0; i < 64; i++)
        b.put(i, GemType((i / 8 + i % 8) % 6));
    return b;
}
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    app.setApplicationName("GemFlowTest-" + QString::number(app.applicationPid()));
    auto b = latin();
    CHECK(!E::hasPossibleMove(b));
    CHECK(E::shuffle(b) && E::hasPossibleMove(b) && !E::hasMatch(b));
    for (int length : {3, 4, 5, 6}) {
        b = latin();
        for (int i = 0; i < length; i++)
            b.put(i, Purple);
        if (length == 5)
            b.put(5, Red);
        auto w = E::resolve(b, 0, 1);
        CHECK(w.after.power[1] == (length == 3 ? P::None : length == 4 ? P::Row : P::Rainbow));
        CHECK(w.hits.size() == length - (length > 3));
    }
    b = latin();
    for (int i : {1, 8, 9, 10, 17})
        b.put(i, Purple);
    auto cross = E::resolve(b, 8, 9);
    CHECK(cross.after.power[9] == P::Bomb && cross.hits.size() == 4 && cross.score == 700);
    b = latin();
    for (int i : {0, 1, 2})
        b.put(i, Blue);
    b.power[0] = P::Bomb;
    b.ice[1] = 2;
    b.ice[9] = 1;
    auto edge = E::resolve(b);
    CHECK(edge.hits.size() == 5 && edge.after.ice[1] == 1 && edge.after.color(1) == Blue &&
          edge.after.color(9) == Empty);
    b = latin();
    b.ice[24] = 2;
    b.put(16, Empty);
    b.put(56, Empty);
    b.power[8] = P::Column;
    auto moves = E::dropAndRefill(b);
    CHECK(b.power[16] == P::Column && b.color(24) == Green && b.ice[24] == 2 && b.color(56) == Red);
    for (auto m : moves)
        if (m.col == 0 && m.row > 3)
            CHECK(m.segmentTop == 4);
    b = latin();
    b.power[0] = P::Rainbow;
    CHECK(E::hasPossibleMove(b));
    auto single = E::resolve(b, 0, 1);
    for (int i = 0; i < 64; i++)
        CHECK((single.after.color(i) == Empty) == (i == 0 || b.color(i) == Orange));
    for (P a : {P::Row, P::Column, P::Bomb, P::Rainbow})
        for (P d : {P::Row, P::Column, P::Bomb, P::Rainbow}) {
            b = latin();
            b.power[26] = a;
            b.power[27] = d;
            auto w = E::resolve(b, 26, 27);
            QSet<int> unique;
            for (auto cell : w.hits)
                unique.insert(cell.row * 8 + cell.col);
            CHECK(unique.size() == w.hits.size() && w.score == 300 + 50 * unique.size());
            if (a != P::Rainbow && d != P::Rainbow)
                CHECK(unique.size() == (a == P::Bomb && d == P::Bomb   ? 25
                                        : a == P::Bomb || d == P::Bomb ? 39
                                                                       : 15));
            else if (a == d)
                CHECK(unique.size() == 64);
            else {
                int other = a == P::Rainbow ? 27 : 26;
                for (int i = 0; i < 64; i++)
                    if (b.color(i) == b.color(other))
                        CHECK(unique.contains(i));
                CHECK(w.activated.size() > 2);
            }
        }
    b = latin();
    b.power[0] = P::Row;
    b.power[1] = P::Column;
    b.power[9] = P::Bomb;
    b.power[10] = P::Row;
    CHECK(E::resolve(b, 0, 1).activated.size() == 4);
    for (int &ice : b.ice)
        ice = 1;
    CHECK(E::resolve(b, 0, 1).hits.isEmpty());
    auto old = b;
    CHECK(!E::shuffle(b, 0) && b.rng == old.rng && b.color(0) == old.color(0));
    ScoreManager::setup(b, 6, 123);
    for (auto mode : {ModeId::Moves, ModeId::Timed, ModeId::Casual}) {
        Snapshot s{b, mode, mode == ModeId::Casual ? 1 : 6, 350,
                   mode == ModeId::Timed   ? 45678
                   : mode == ModeId::Moves ? 12
                                           : 0};
        CHECK(Session::save(s));
        auto copy = Session::load(mode);
        CHECK(copy && copy->board.rng == b.rng && copy->score == 350 && copy->budget == s.budget);
        for (int i = 0; i < 64; i++)
            CHECK(copy->board.power[i] == b.power[i] && copy->board.ice[i] == b.ice[i] &&
                  copy->board.color(i) == b.color(i));
        QFile file(Session::path(mode));
        CHECK(file.open(QIODevice::WriteOnly));
        file.write("{broken");
        file.close();
        CHECK(!Session::load(mode));
        file.remove();
        History h;
        h.record(s);
        h.record(s);
        h.cursor--;
        s.score++;
        h.record(s);
        CHECK(h.states.size() == 2 && h.states.last().score == 351);
    }
    // 固定种子，使用首轮启发式策略，不把结果当作真人通关率。
    int cascades = 0;
    for (bool first : {false, true})
        for (int level = 1; level <= 6; level++) {
            int passed = 0, total = 0;
            for (seed = 1; seed <= 30; seed++) {
                ScoreManager::setup(b, level, seed);
                int layers = 0;
                for (int ice : b.ice)
                    layers += ice;
                CHECK(layers == (level < 4 ? 0 : level == 4 ? 6 : level == 5 ? 8 : 12));
                int score = 0;
                for (int step = 1; step <= ScoreManager::movesForLevel(level); step++) {
                    CHECK(!E::hasMatch(b));
                    auto rng = b.rng;
                    auto m = E::hint(b, first);
                    CHECK(m.from >= 0 && !b.ice[m.from] && !b.ice[m.to] && rng == b.rng);
                    b.swapCells(m.from / 8, m.from % 8, m.to / 8, m.to % 8);
                    for (int round = 1; round <= E::kMaxCascade; round++) {
                        auto w = round == 1 ? E::resolve(b, m.from, m.to) : E::resolve(b);
                        CHECK(!w.hits.isEmpty());
                        if (round > 1)
                            cascades++;
                        score += ScoreManager::calculateComboScore(w.score, round);
                        b = w.after;
                        E::dropAndRefill(b);
                        for (int i = 0; i < 64; i++)
                            CHECK(b.color(i) != Empty);
                        if (!E::hasMatch(b))
                            break;
                    }
                    if (E::hasMatch(b) || !E::hasPossibleMove(b))
                        CHECK(E::shuffle(b));
                    if (score >= ScoreManager::targetForLevel(level)) {
                        passed++;
                        total += step;
                        break;
                    }
                }
            }
            std::cout << (first ? "first " : "hint ") << "level=" << level << " passed=" << passed
                      << "/30 meanWinningSteps=" << double(total) / qMax(passed, 1) << std::endl;
        }
    CHECK(cascades > 0);
    std::cout << "cascade waves=" << cascades << std::endl;
}
