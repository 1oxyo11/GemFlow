#ifndef GEMBOARD_H
#define GEMBOARD_H

// 宝石类型：前 6 个是六种宝石，Empty 表示空格（消除后留下，后续下落/补充会用到）
enum GemType
{
    Red,
    Orange,
    Yellow,
    Green,
    Blue,
    Purple,
    Empty
};

// 8x8 棋盘数据模型：只记录每个格子的宝石类型，不涉及任何图片和控件；
// 绘制、交换、消除、下落都只读写这份数据
class GemBoard
{
public:
    static constexpr int ROWS = 8;
    static constexpr int COLS = 8;

    // 随机填满整个棋盘：按从左到右、从上到下生成，每个格子避开会和左边两个或上边两个凑成三连的类型
    void generate();
    GemType at(int row, int col) const { return m_cells[row][col]; }
    // 直接写入某格（消除清空、下落搬运、顶部补充、测试摆盘都走这里）
    void setCell(int row, int col, GemType gem) { m_cells[row][col] = gem; }
    // 交换两个格子的宝石
    void swapCells(int r1, int c1, int r2, int c2);

private:
    GemType m_cells[ROWS][COLS] = {};
};

#endif // GEMBOARD_H
