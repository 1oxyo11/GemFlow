#ifndef MATCHENGINE_H
#define MATCHENGINE_H

#include <QVector>

class GemBoard;

// 棋盘格坐标（row 行、col 列，都从 0 开始）
struct CellPos
{
    int row = 0;
    int col = 0;
};

// 一次下落补充中一颗宝石的位移：最终落在 (row, col)，从 (fromRow, col) 落下；
// fromRow 为负数表示顶部补充的新宝石（起点在棋盘上方，落到最后一格正好落进棋盘）
struct FallMove
{
    int row = 0;
    int col = 0;
    int fromRow = 0;
};

// 三消匹配引擎：纯逻辑，不依赖任何控件/绘制/动画类，可以脱离界面单独测试。
// 只有六种普通宝石（不含冰块、特殊棋子）：横向或纵向连续 3 颗及以上同色为一段匹配；
// 横段与纵段共享格子时合并为同一个匹配组（L 形、T 形、十字形），同一格在一轮中只消除一次；
// 四连、五连、L/T 形都按普通匹配整组清除，不生成任何特殊棋子
class MatchEngine
{
public:
    static constexpr int kMaxCascade = 20; // 单步允许的最大级联层数

    // 扫描整个棋盘，返回所有匹配组（每组格子已去重，组与组互不重叠；空格不算匹配）
    static QVector<QVector<CellPos>> findGroups(const GemBoard &board);
    // 棋盘上是否还存在可消除的匹配
    static bool hasMatch(const GemBoard &board);


    // 死局检测：是否还存在至少一步能形成匹配的相邻交换（只试向右/向下，覆盖全部相邻对；
    // 判定复用 hasMatch，和玩家实际交换时的规则完全一致；相等宝石互换无意义直接跳过）
    static bool hasPossibleMove(const GemBoard &board);
    // 自动洗牌：保持现有宝石种类数量不变重新随机排列，直到盘面无直接三连且有可行交换（避免洗完立刻消或仍是死局）；
    // 重排 maxAttempts 次仍不满足时兜底重新生成整盘（同样要求无三连且有可行交换）。成功返回 true
    static bool shuffle(GemBoard &board, int maxAttempts = 50);
    // 把给定格子清空（置 Empty）
    static void clearCells(GemBoard &board, const QVector<CellPos> &cells);
    // 重力下落 + 顶部补充：每列非空宝石向下压紧到底部，顶部空位随机生成六种宝石之一。
    // 返回下落动画需要的位移列表（只包含真正移动了的宝石和新宝石）
    static QVector<FallMove> dropAndRefill(GemBoard &board);
};

#endif // MATCHENGINE_H
