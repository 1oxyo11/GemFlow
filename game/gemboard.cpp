#include "gemboard.h"

#include <QRandomGenerator>
#include <utility>

namespace {
// 六种宝石之一；Qt 6 没有 qrand/qsrand，QRandomGenerator::global() 自带随机种子，不用手动初始化
GemType randomGem()
{
    return static_cast<GemType>(QRandomGenerator::global()->bounded(6));
}
}

void GemBoard::generate()
{
    for (int row = 0; row < ROWS; ++row) {
        for (int col = 0; col < COLS; ++col) {
            GemType gem;
            // 左边两个或上面两个已经同色时，再放同色就会形成三连，重摇；
            // 最多只有两种颜色被禁，六选一必然能摇出合法结果
            do {
                gem = randomGem();
            } while ((col >= 2 && m_cells[row][col - 1] == gem && m_cells[row][col - 2] == gem)
                     || (row >= 2 && m_cells[row - 1][col] == gem && m_cells[row - 2][col] == gem));
            m_cells[row][col] = gem;
        }
    }
}

void GemBoard::swapCells(int r1, int c1, int r2, int c2)
{
    // 本函数只交换数据；交换是否成立（能否形成消除）由 MatchEngine 判断，不成立时调用方再换回来
    std::swap(m_cells[r1][c1], m_cells[r2][c2]);
}
