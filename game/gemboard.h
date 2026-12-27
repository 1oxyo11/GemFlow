#ifndef GEMBOARD_H
#define GEMBOARD_H

// 宝石类型：前 6 个是六种宝石，Empty 表示空格（消除后留下，后续下落/补充会用到）
enum GemType {
    Red,
    Orange,
    Yellow,
    Green,
    Blue,
    Purple,
    Empty
};

// 颜色与特殊属性一起移动，冰层固定在格子上。扁平索引为行号 × 8 + 列号。
// 绘制、交换、消除、下落都只读写这份数据
#include <random>
enum class Power {
    None,
    Row,
    Column,
    Bomb,
    Rainbow
};
class GemBoard {
  public:
    static constexpr int ROWS = 8;
    static constexpr int COLS = 8;

    // 随机填满整个棋盘：按从左到右、从上到下生成，每个格子避开会和左边两个或上边两个凑成三连的类型
    void generate(unsigned seed = 0);
    std::minstd_rand rng{1};
    Power power[64]{};
    int ice[64]{};
    GemType color(int i) const { return at(i / 8, i % 8); }
    void put(int i, GemType type, Power kind = Power::None) {
        m_cells[i / 8][i % 8] = type;
        power[i] = kind;
    }
    GemType randomGem() { return GemType(std::uniform_int_distribution<int>(0, 5)(rng)); }
    GemType at(int row, int col) const { return m_cells[row][col]; }
    // 直接写入某格（消除清空、下落搬运、顶部补充、测试摆盘都走这里）
    void setCell(int row, int col, GemType gem) { put(row * 8 + col, gem); }
    // 交换两个格子的宝石
    void swapCells(int r1, int c1, int r2, int c2);

  private:
    GemType m_cells[ROWS][COLS] = {};
};

#endif // GEMBOARD_H
