#ifndef MATCHENGINE_H
#define MATCHENGINE_H

#include <QVector>

#include "gemboard.h"

// 棋盘格坐标（row 行、col 列，都从 0 开始）
struct CellPos {
    int row = 0;
    int col = 0;
};

// 一次下落补充中一颗宝石的位移：最终落在 (row, col)，从 (fromRow, col) 落下；
// fromRow 为负数表示顶部补充的新宝石（起点在棋盘上方，落到最后一格正好落进棋盘）
struct FallMove {
    int row = 0;
    int col = 0;
    int fromRow = 0;
    int segmentTop = 0;
};

// 三消匹配引擎：纯逻辑，不依赖任何控件/绘制/动画类，可以脱离界面单独测试。
struct Wave {
    GemBoard after;
    QVector<CellPos> hits;
    QVector<int> activated, created;
    // 记录实际传播的效果，包括彩虹转换与组合覆盖，绘制时无需猜测。
    Power effects[64]{};
    int crossCenter = -1, crossRadius = 0, largeBomb = -1;
    int score = 0;
};
struct Move {
    int from = -1, to = -1, value = -1;
};
class MatchEngine {
  public:
    static constexpr int kMaxCascade = 20; // 单步允许的最大级联层数

    // 扫描整个棋盘，返回所有匹配组（每组格子已去重，组与组互不重叠；空格不算匹配）
    static QVector<QVector<CellPos>> findGroups(const GemBoard &board);
    // 棋盘上是否还存在可消除的匹配
    static bool hasMatch(const GemBoard &board);

    // 死局检测：是否还存在至少一步能形成匹配的相邻交换（只试向右/向下，覆盖全部相邻对；
    // 判定复用 resolve，包含无需三连的特殊交换）
    static Wave resolve(const GemBoard &swapped, int from = -1, int to = -1);
    static Move hint(const GemBoard &board, bool first = false);
    static bool hasPossibleMove(const GemBoard &board);
    // 自动洗牌：保持现有宝石种类数量不变重新随机排列，直到盘面无直接三连且有可行交换（避免洗完立刻消或仍是死局）；
    // 重排 maxAttempts 次仍不满足时兜底重抽非冻结普通颜色（同样要求无三连且有可行交换）。成功返回 true
    static bool shuffle(GemBoard &board, int maxAttempts = 50);
    // 把给定格子清空（置 Empty）
    static void clearCells(GemBoard &board, const QVector<CellPos> &cells);
    // 重力下落 + 顶部补充：每列非空宝石向下压紧到底部，顶部空位随机生成六种宝石之一。
    // 返回下落动画需要的位移列表（只包含真正移动了的宝石和新宝石）
    static QVector<FallMove> dropAndRefill(GemBoard &board);
};

#endif // MATCHENGINE_H
