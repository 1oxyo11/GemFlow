#include "fixtures/plain_cases.hpp"
#include <iostream>
#include <utility>
#include <string>

using namespace gemtest::reference;
namespace f = gemtest::fixtures;

int checks = 0;
int failures = 0;
void check(bool ok, const std::string& name) {
    ++checks;
    if (!ok) { ++failures; std::cerr << "FAIL: " << name << '\n'; }
}
int main() {
    check(findMatches(f::noMatches()).none(), "no run");
    check(findMatches(f::square()).none(), "connected square is not a run");
    check(findMatches(Board{}).none(), "empty cells are not gems");
    Mask expected;
    for (int i = 2; i <= 4; ++i) { expected.set(index(i,3)); expected.set(index(3,i)); }
    check(findMatches(f::cross()) == expected && expected.count() == 5, "cross union");
    expected.reset();
    for (int x = 3; x < 8; ++x) expected.set(index(x,7));
    check(findMatches(f::edgeRun()) == expected, "five-run on last row");
    Board holes{}, fallen{};
    holes[0][7] = 1; holes[3][7] = 2; holes[6][7] = 3;
    fallen[5][7] = 1; fallen[6][7] = 2; fallen[7][7] = 3;
    check(applyGravity(holes) == fallen, "gravity preserves order at right edge");
    auto b = f::cascadeStart();
    check(findMatches(b).none(), "B03 stable start");
    std::swap(b[0][0], b[0][1]);
    check(findMatches(b).none(), "B03 adjacent swap creates no match");

    // Change only the gem that falls into the bottom left corner.
    auto firstRound = [](int color) {
        auto board = f::cascadeStart(color);
        const auto label = "falling color=" + std::to_string(color);
        check(findMatches(board).none(), label + " stable start");
        std::swap(board[7][1], board[7][0]);
        Mask left;
        for (int y = 5; y < 8; ++y) left.set(index(0,y));
        check(findMatches(board) == left, label + " left column");
        for (int y = 5; y < 8; ++y) board[y][0] = 0;
        board = applyGravity(board);
        auto first = f::afterFirstFill;
        first[7][0] = color;
        for (int y = 0; y < 3; ++y) first[y][0] = 0;
        check(board == first, label + " before refill");
        board[0][0] = 3; board[1][0] = 4; board[2][0] = 5;
        return board;
    };
    const auto single = firstRound(2);
    check(findMatches(single).none(), "B04 stable after one round");
    check(legalSwaps(single) == std::vector<Swap>{{5*Side, 5*Side+1}}, "B04 only (0,5)-(1,5)");
    const auto dead = firstRound(4);
    check(findMatches(dead).none() && legalSwaps(dead).empty(), "H01 stable but dead");
    b = firstRound(5);
    expected.reset();
    for (int x = 0; x < 3; ++x) expected.set(index(x,7));
    check(b == f::afterFirstFill && findMatches(b) == expected, "B05 round 2 bottom row");
    for (int x = 0; x < 3; ++x) b[7][x] = 0;
    b = applyGravity(b);
    auto second = f::afterSecondFill;
    for (int x = 0; x < 3; ++x) second[0][x] = 0;
    check(b == second, "B05 round 2 before refill");
    b[0][0] = 1; b[0][1] = 2; b[0][2] = 3;
    check(b == f::afterSecondFill && findMatches(b).none(), "B05 stable finish");
    check(legalSwaps(b) == std::vector<Swap>{{2*Side+2, 2*Side+3}}, "B05 only (2,2)-(3,2)");
    if (failures == 0) std::cout << "Reference fixtures: " << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
