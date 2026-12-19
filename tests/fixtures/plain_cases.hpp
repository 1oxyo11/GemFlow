#pragma once
#include "reference/plain_rules.hpp"

namespace gemtest::fixtures {
using reference::Board;
inline Board noMatches() {
    Board b{};
    for (int y = 0; y < reference::Side; ++y)
        for (int x = 0; x < reference::Side; ++x)
            b[y][x] = (x + 2*y) % 5 + 1;
    return b;
}
inline Board cross() {
    auto b = noMatches();
    for (int i = 2; i <= 4; ++i) { b[3][i] = 6; b[i][3] = 6; }
    return b;
}
inline Board square() {
    auto b = noMatches();
    b[2][2] = b[2][3] = b[3][2] = b[3][3] = 6;
    return b;
}
inline Board edgeRun() {
    auto b = noMatches();
    for (int x = 3; x < 8; ++x) b[7][x] = 6;
    return b;
}
// After swapping (1,7) and (0,7), the gem at (0,4) falls to (0,7).
inline Board cascadeStart(int fallingColor = 5) {
    auto b = noMatches();
    b[5][0] = b[6][0] = b[7][1] = 6;
    b[4][0] = fallingColor;
    b[7][2] = 5;
    return b;
}
// Expected full boards also specify refill colors at the top of each column.
inline constexpr Board afterFirstFill{{
    {3,2,3,4,5,1,2,3},
    {4,4,5,1,2,3,4,5},
    {5,1,2,3,4,5,1,2},
    {1,3,4,5,1,2,3,4},
    {3,5,1,2,3,4,5,1},
    {5,2,3,4,5,1,2,3},
    {2,4,5,1,2,3,4,5},
    {5,5,5,3,4,5,1,2}
}};
inline constexpr Board afterSecondFill{{
    {1,2,3,4,5,1,2,3},
    {3,2,3,1,2,3,4,5},
    {4,4,5,3,4,5,1,2},
    {5,1,2,5,1,2,3,4},
    {1,3,4,2,3,4,5,1},
    {3,5,1,4,5,1,2,3},
    {5,2,3,1,2,3,4,5},
    {2,4,5,3,4,5,1,2}
}};
} // namespace gemtest::fixtures
