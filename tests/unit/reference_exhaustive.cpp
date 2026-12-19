#include "unit/board_checks.hpp"

using namespace gemtest;
using namespace gemtest::reference;

bool checkMatches(const Board& b, const char* shape, int id) {
    const Mask expected = byNeighbors(b), actual = findMatches(b);
    if (expected == actual) return true;
    std::cerr << shape << " case=" << id << " expected=" << expected
              << " actual=" << actual << '\n';
    printBoard(b);
    return false;
}

int main() {
    static_assert(Side == 8, "Enumeration bounds assume 8 cells");
    // Base 3 digits enumerate colors 1..3. Other cells are empty.
    for (int id = 0; id < 6561; ++id) {
        Board row{}, col{};
        int code = id;
        for (int i = 0; i < Side; ++i) {
            row[0][i] = col[i][Side-1] = code % 3 + 1;
            code /= 3;
        }
        if (!checkMatches(row, "top row", id) || !checkMatches(col, "right column", id))
            return 1;
    }
    for (int id = 0; id < 19683; ++id) {
        Board b{};
        int code = id;
        for (int i = 0; i < 9; ++i) {
            b[5 + i/3][i%3] = code % 3 + 1;
            code /= 3;
        }
        if (!checkMatches(b, "bottom left 3x3", id)) return 1;
    }
    std::cout << "Reference matches: 6561 rows + 6561 columns + 19683 squares passed\n";

    // Base 4 adds empty cells. Compare every column, including untouched ones.
    for (int id = 0; id < 65536; ++id) {
        Board b{};
        int code = id;
        for (auto& row : b) {
            row[0] = code % 4;
            code /= 4;
        }
        const Board fallen = applyGravity(b);
        if (!packedInOrder(b, fallen) || applyGravity(fallen) != fallen) {
            std::cerr << "left column case=" << id << " input / gravity:\n";
            printBoard(b);
            printBoard(fallen);
            return 1;
        }
    }
    std::cout << "Reference gravity: 65536 columns passed\n";
}
