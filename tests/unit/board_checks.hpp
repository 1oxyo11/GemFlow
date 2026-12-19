#pragma once
#include "reference/plain_rules.hpp"
#include <iostream>

namespace gemtest {
using reference::Board;
using reference::Side;
using reference::Mask;

// Read survivors bottom-up. They must occupy consecutive output cells
// in that order, with only empty cells remaining above them.
inline bool packedInOrder(const Board& before, const Board& after) {
    for (int x = 0; x < Side; ++x) {
        int dest = Side - 1;
        for (int y = Side - 1; y >= 0; --y) {
            if (!before[y][x]) continue;
            if (before[y][x] != after[dest][x]) return false;
            --dest;
        }
        while (dest >= 0) if (after[dest--][x] != 0) return false;
    }
    return true;
}

inline void printBoard(const Board& b) {
    for (const auto& row : b) {
        for (int v : row) std::cerr << v;
        std::cerr << '\n';
    }
}

// Independent of the sliding windows: count equal neighbors on both
// sides of each cell. A run of three needs at least two neighbors total.
inline Mask byNeighbors(const Board& b) {
    Mask out;
    for (int y = 0; y < Side; ++y) {
        for (int x = 0; x < Side; ++x) {
            if (!b[y][x]) continue;
            auto count = [&](int dx, int dy) {
                int i = x + dx, j = y + dy, n = 0;
                while (i >= 0 && i < Side && j >= 0 && j < Side && b[j][i] == b[y][x]) {
                    ++n;
                    i += dx;
                    j += dy;
                }
                return n;
            };
            if (count(-1,0) + count(1,0) >= 2 || count(0,-1) + count(0,1) >= 2)
                out.set(y * Side + x);
        }
    }
    return out;
}

} // namespace gemtest
