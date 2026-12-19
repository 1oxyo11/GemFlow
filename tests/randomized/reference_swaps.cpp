#include "unit/board_checks.hpp"
#include <algorithm>
#include <cstdlib>
#include <random>
#include <set>

using namespace gemtest;
using namespace gemtest::reference;

int main() {
    constexpr unsigned seed = 20261218u;
    std::mt19937 rng(seed);
    int valid = 0;
    std::set<Swap> positive, negative;
    for (int n = 0; n < 100; ++n) {
        // Reject a color if it completes an initial horizontal or vertical run.
        Board b{};
        for (int y = 0; y < Side; ++y) {
            for (int x = 0; x < Side; ++x) {
                int& v = b[y][x];
                do {
                    v = 1 + static_cast<int>(rng() % 6);
                } while ((x >= 2 && v == b[y][x-1] && v == b[y][x-2]) ||
                         (y >= 2 && v == b[y-1][x] && v == b[y-2][x]));
            }
        }
        if (byNeighbors(b).any()) {
            std::cerr << "Unstable input seed=" << seed << " case=" << n << '\n';
            printBoard(b);
            return 1;
        }
        const auto moves = legalSwaps(b);
        int checked = 0, expectedCount = 0;
        // Enumerate unordered pairs independently, keeping Manhattan distance 1.
        for (int a = 0; a < Side*Side; ++a) {
            for (int c = a+1; c < Side*Side; ++c) {
                if (std::abs(a/Side-c/Side) + std::abs(a%Side-c%Side) != 1) continue;
                Board trial = b;
                std::swap(trial[a/Side][a%Side], trial[c/Side][c%Side]);
                const bool expected = byNeighbors(trial).any();
                const auto occurrences = std::count(moves.begin(), moves.end(), Swap{a,c});
                if (occurrences != int(expected)) {
                    std::cerr << "seed=" << seed << " case=" << n << " swap=("
                              << a%Side << ',' << a/Side << ")-(" << c%Side << ',' << c/Side
                              << ") expected=" << expected << " occurrences=" << occurrences << '\n';
                    printBoard(b);
                    return 1;
                }
                (expected ? positive : negative).emplace(a,c);
                ++checked;
                expectedCount += expected;
            }
        }
        if (checked != 112 || moves.size() != static_cast<std::size_t>(expectedCount)) {
            std::cerr << "Unexpected pair count seed=" << seed << " case=" << n
                      << " checked=" << checked << " expected valid=" << expectedCount
                      << " returned=" << moves.size() << '\n';
            printBoard(b);
            return 1;
        }
        valid += expectedCount;
    }
    std::cout << "Pair positions with a valid / invalid example: "
              << positive.size() << " / " << negative.size() << '\n';
    if (positive.size() != 112 || negative.size() != 112) return 1;
    std::cout << "Reference swaps: 100 stable boards x 112 pairs, valid=" << valid
              << " invalid=" << 11200-valid << " seed=" << seed << '\n';
}
