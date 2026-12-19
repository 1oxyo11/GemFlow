#include "unit/board_checks.hpp"
#include <random>

using namespace gemtest;
using reference::applyGravity;

int main() {
    constexpr unsigned seed = 20261218u;
    std::mt19937 rng(seed);
    for (int n = 0; n < 100; ++n) {
        Board b{};
        for (auto& row : b) for (auto& v : row) v = static_cast<int>(rng() % 7u);
        const auto once = applyGravity(b);
        const auto twice = applyGravity(once);
        if (!packedInOrder(b, once) || twice != once) {
            std::cerr << "Reference gravity seed=" << seed << " case=" << n
                      << " input / gravity / gravity again:\n";
            printBoard(b);
            printBoard(once);
            printBoard(twice);
            return 1;
        }
    }
    std::cout << "Reference gravity: 100 boards passed, seed=" << seed << '\n';
}
