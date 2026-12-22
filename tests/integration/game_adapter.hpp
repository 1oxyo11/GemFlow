#pragma once
// Integration test adapter only. Game colours stay as GemType in the game; the
// reference side keeps 0=empty and 1..6=colours. This translates the board,
// not rules, counts or score expectations.
#include "gemboard.h"
#include "matchengine.h"
#include "reference/plain_rules.hpp"
#include "unit/board_checks.hpp"
#include <QString>
#include <QVector>
#include <algorithm>
#include <cstddef>
#include <ostream>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace gemtest::integration {
using reference::Board;
using Cell = std::pair<int, int>; // (row, col) on the real game side

inline GemType realGem(int ref)
{
    return ref == 0 ? Empty : static_cast<GemType>(ref - 1);
}

inline GemBoard toReal(const Board& b)
{
    GemBoard out{};
    for (int row = 0; row < GemBoard::ROWS; ++row)
        for (int col = 0; col < GemBoard::COLS; ++col)
            out.setCell(row, col, realGem(b[row][col]));
    return out;
}

inline Board toReference(const GemBoard& b)
{
    Board out{};
    for (int y = 0; y < reference::Side; ++y)
        for (int x = 0; x < reference::Side; ++x) {
            const GemType g = b.at(y, x);
            out[y][x] = (g == Empty) ? 0 : static_cast<int>(g) + 1;
        }
    return out;
}

// ASCII digits 1..6, rows top to bottom; 0 is an empty cell.
inline Board parseBoard(const char* rows)
{
    Board out{};
    const std::string lines(rows);
    std::size_t at = 0;
    for (int y = 0; y < reference::Side; ++y) {
        for (int x = 0; x < reference::Side; ++x) {
            while (at < lines.size() && (lines[at] == '\n' || lines[at] == '\r')) ++at;
            if (at >= lines.size() || lines[at] < '0' || lines[at] > '6') throw std::runtime_error("bad fixed board");
            out[y][x] = lines[at++] - '0';
        }
    }
    return out;
}

inline std::string signature(const QVector<QVector<CellPos>>& groups)
{
    std::vector<std::string> chunks;
    for (const auto& g : groups) {
        std::set<Cell> cells;
        for (const auto p : g) cells.emplace(p.row, p.col);
        std::string out;
        for (const auto& [r, c] : cells) out += "(" + std::to_string(r) + "," + std::to_string(c) + ") ";
        chunks.push_back(out);
    }
    std::sort(chunks.begin(), chunks.end());
    std::string out;
    for (const auto& s : chunks) out += s + "|";
    return out;
}

inline std::string signature(const std::vector<reference::Swap>& swaps)
{
    std::vector<std::pair<int,int>> cells;
    for (const auto& [a, b] : swaps) cells.emplace_back(a >> 3, a & 7);
    std::sort(cells.begin(), cells.end());
    std::string out;
    for (const auto& [r,c] : cells) out += "(" + std::to_string(r) + "," + std::to_string(c) + ") ";
    return out;
}
} // namespace gemtest::integration
