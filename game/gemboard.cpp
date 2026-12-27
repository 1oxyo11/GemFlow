#include "gemboard.h"
#include "matchengine.h"
#include <QRandomGenerator>

void GemBoard::generate(unsigned seed) {
    *this = GemBoard{};
    rng.seed(seed ? seed : QRandomGenerator::global()->generate());
    do {
        for (int i = 0; i < 64; ++i) {
            GemType gem;
            do {
                gem = randomGem();
            } while ((i % 8 >= 2 && color(i - 1) == gem && color(i - 2) == gem) ||
                     (i >= 16 && color(i - 8) == gem && color(i - 16) == gem));
            put(i, gem);
        }
    } while (!MatchEngine::hasPossibleMove(*this));
}

void GemBoard::swapCells(int r, int c, int y, int x) {
    std::swap(m_cells[r][c], m_cells[y][x]);
    std::swap(power[r * 8 + c], power[y * 8 + x]);
}
