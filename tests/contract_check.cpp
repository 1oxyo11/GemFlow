#include <gem/contract.hpp>
#include <iostream>
#include <type_traits>

static_assert(gem::inRange({7,7}));
static_assert(!gem::inRange({8,0}));
static_assert(std::is_abstract_v<gem::IGameController>);

int main() {
    gem::Snapshot s;
    if (s.board.size() != 8 || s.board[0].size() != 8) return 1;
    // Check every cell plus the one-cell border, including diagonal corners.
    for (int y = -1; y <= 8; ++y) {
        for (int x = -1; x <= 8; ++x) {
            const bool border = x == -1 || x == 8 || y == -1 || y == 8;
            if (gem::inRange({x,y}) == border) {
                std::cerr << "Incorrect inRange at (" << x << ',' << y << ")\n";
                return 1;
            }
        }
    }
    std::cout << "Contract inRange: 64 inside + 36 outside passed\n";
}
