#include "matchengine.h"
#include "gemboard.h"

#include "scoremanager.h"
#include <algorithm>
#include <queue>
namespace {
struct Run {
    QVector<CellPos> cells;
};

// 沿途把节点指向祖父，缩短后续查询的路径。
int findRoot(QVector<int> &parent, int i) {
    while (parent[i] != i) {
        parent[i] = parent[parent[i]]; // 路径压缩
        i = parent[i];
    }
    return i;
}

// 并查集合并：把 b 所在集合挂到 a 所在集合的根下
void unite(QVector<int> &parent, int a, int b) {
    a = findRoot(parent, a);
    b = findRoot(parent, b);
    if (a != b)
        parent[b] = a;
}

// 两个 Run 是否共享至少一个格子，用于判断横段与纵段是否相交
bool shareCell(const Run &a, const Run &b) {
    for (const CellPos &p : a.cells)
        for (const CellPos &q : b.cells)
            if (p.row == q.row && p.col == q.col)
                return true;
    return false;
}
} // namespace

// 逻辑层一:
// 作用：扫描整个棋盘，找出本轮所有可消除的匹配组。每组是一份去重后的格坐标列表，
//       组与组之间互不重叠；空格不参与匹配。
// 实现思路：
//   1. 横向扫描：逐行从左往右找"连续同色且非空、长度 >= 3"的段，每段记为一个 Run；
//   2. 纵向扫描：逐列从上往下做同样的事，得到纵向 Run；
//   3. 并查集合并：任意横段与纵段只要共享格子就 union 成同一组，
//      所以 L 形、T 形、十字形等交叉匹配自然合并为一组（四连、五连也按普通组处理）；
//   4. 收集输出：按并查集根节点把各 Run 的格子归入对应 group，交叉点同时属于横段和纵段，
//      收集时去重只保留一份。
QVector<QVector<CellPos>> MatchEngine::findGroups(const GemBoard &board) {
    QVector<Run> runs;

    // 横向扫描：逐行找出连续同色且非空达到 3 颗的段
    for (int row = 0; row < GemBoard::ROWS; ++row) {
        int col = 0;
        while (col < GemBoard::COLS) {
            const GemType gem = board.at(row, col);
            int end = col + 1;
            while (gem != Empty && end < GemBoard::COLS && board.at(row, end) == gem)
                ++end;
            if (gem != Empty && end - col >= 3) {
                Run run;
                for (int c = col; c < end; ++c)
                    run.cells.push_back({row, c});
                runs.push_back(run);
            }
            col = end;
        }
    }

    // 纵向扫描：规则完全一样，只是按列从上往下扫
    for (int col = 0; col < GemBoard::COLS; ++col) {
        int row = 0;
        while (row < GemBoard::ROWS) {
            const GemType gem = board.at(row, col);
            int end = row + 1;
            while (gem != Empty && end < GemBoard::ROWS && board.at(end, col) == gem)
                ++end;
            if (gem != Empty && end - row >= 3) {
                Run run;
                for (int r = row; r < end; ++r)
                    run.cells.push_back({r, col});
                runs.push_back(run);
            }
            row = end;
        }
    }

    // 并查集：共享格子的横段和纵段合并成同一组
    // 这里就是关于扩展的匹配了，对于特殊型匹配，例如什么T字形，L字形，十字形都算同一组
    const int n = runs.size();
    QVector<int> parent(n);
    for (int i = 0; i < n; ++i)
        parent[i] = i;
    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j)
            if (shareCell(runs[i], runs[j]))
                unite(parent, i, j);

    // 收集每组格子并去重,交叉点同时属于横段和纵段，只保留一份
    QVector<QVector<CellPos>> groups;
    QVector<int> rootToGroup;
    for (int i = 0; i < n; ++i)
        rootToGroup.append(-1);
    for (int i = 0; i < n; ++i) {
        const int root = findRoot(parent, i);
        if (rootToGroup[root] < 0) {
            rootToGroup[root] = groups.size();
            groups.push_back({});
        }
        QVector<CellPos> &cells = groups[rootToGroup[root]];
        for (const CellPos &p : runs[i].cells) {
            bool seen = false;
            for (const CellPos &q : cells) {
                if (p.row == q.row && p.col == q.col) {
                    seen = true;
                    break;
                }
            }
            if (!seen)
                cells.push_back(p);
        }
    }
    return groups;
}

// 作用：判断当前盘面上是否还存在可消除的匹配。
// 实现思路：直接复用 findGroups，结果非空即表示有匹配；
//           不另写一套判断，保证"有没有匹配"与"消哪些格"用的是同一套规则。
bool MatchEngine::hasMatch(const GemBoard &board) {
    return !findGroups(board).isEmpty();
}

// 输入已完成交换。只计算一轮，保留原盘供动画、提示和回放使用。
Wave MatchEngine::resolve(const GemBoard &b, int from, int to) {
    Wave w;
    w.after = b;
    using P = Power;
    bool seen[64]{}, matched[64]{}, keep[64]{};
    std::queue<int> queue;
    const bool pair = from >= 0 && to >= 0;
    if (pair && (from >= 64 || to >= 64 || b.ice[from] || b.ice[to] ||
                 abs(from / 8 - to / 8) + abs(from % 8 - to % 8) != 1 || b.color(from) == Empty ||
                 b.color(to) == Empty))
        return w;
    P a = pair ? b.power[from] : P::None, d = pair ? b.power[to] : P::None;
    bool combo = a != P::None && d != P::None;
    bool rainbow = a == P::Rainbow || d == P::Rainbow;
    bool direct = combo || rainbow;
    auto hit = [&](int i) {
        if (!seen[i] && b.color(i) != Empty) {
            seen[i] = true;
            queue.push(i);
        }
    };
    for (const auto &group : findGroups(b)) {
        w.score += ScoreManager::calculateMatchScore(group);
        int anchor = -1, rank = 4;
        bool horizontal = true, vertical = true;
        for (auto p : group) {
            int i = p.row * 8 + p.col;
            matched[i] = true;
            hit(i);
            horizontal &= p.row == group.first().row;
            vertical &= p.col == group.first().col;
            int priority = i == to ? 0 : i == from ? 1 : 2;
            if (!b.ice[i] && b.power[i] == P::None && (priority < rank || (priority == rank && i < anchor))) {
                anchor = i;
                rank = priority;
            }
        }
        if (group.size() < 4 || anchor < 0 || direct)
            continue;
        // 交叉组优先生成炸弹。级联四连沿匹配方向。
        P kind = (!horizontal && !vertical)                 ? P::Bomb
                 : group.size() >= 5                        ? P::Rainbow
                 : (pair ? from / 8 == to / 8 : horizontal) ? P::Row
                                                            : P::Column;
        keep[anchor] = true;
        w.after.power[anchor] = kind;
        w.created.append(anchor);
    }
    auto area = [&](int center, int radius, bool cross) {
        for (int i = 0; i < 64; i++) {
            bool x = abs(i % 8 - center % 8) <= radius, y = abs(i / 8 - center / 8) <= radius;
            if (cross ? (x || y) : (x && y))
                hit(i);
        }
    };
    if (direct) {
        hit(from);
        hit(to);
        if (combo)
            w.score += ScoreManager::calculateSpecialComboBonus();
        if (rainbow) {
            w.effects[a == P::Rainbow ? from : to] = P::Rainbow;
            int other = a == P::Rainbow ? to : from;
            for (int i = 0; i < 64; i++)
                if (b.power[other] == P::Rainbow || b.color(i) == b.color(other))
                    hit(i);
        } else if (a == P::Bomb && d == P::Bomb) {
            w.largeBomb = to;
            area(to, 2, false);
        } else {
            w.crossCenter = to;
            w.crossRadius = a == P::Bomb || d == P::Bomb ? 1 : 0;
            area(to, w.crossRadius, true);
        }
    }
    // 入队即标记。先传播旧属性，再提交破冰和清除，避免新生成物同轮触发。
    int extras = 0;
    while (!queue.empty()) {
        int i = queue.front();
        queue.pop();
        if (keep[i])
            continue;
        w.hits.append({i / 8, i % 8});
        if (b.ice[i] && --w.after.ice[i] > 0)
            continue;
        if (!matched[i])
            ++extras;
        w.after.put(i, Empty);
        P kind = b.power[i];
        if (direct && (i == from || i == to)) {
            if (kind != P::None)
                w.activated.append(i);
            if (!rainbow || kind == P::Rainbow)
                continue;
        }
        if (combo && rainbow && kind == P::None) {
            int other = a == P::Rainbow ? to : from;
            if (b.power[other] != P::Rainbow && b.color(i) == b.color(other))
                kind = b.power[other];
        }
        if (kind == P::None)
            continue;
        if (!(direct && (i == from || i == to)))
            w.activated.append(i);
        w.effects[i] = kind;
        if (kind == P::Bomb)
            area(i, 1, false);
        else
            for (int j = 0; j < 64; j++) {
                if (kind == P::Row      ? i / 8 == j / 8
                    : kind == P::Column ? i % 8 == j % 8
                                        : b.color(j) == b.color(i))
                    hit(j);
            }
    }
    w.score += ScoreManager::calculateSpecialScore(extras);
    return w;
}

Move MatchEngine::hint(const GemBoard &board, bool first) {
    Move best;
    for (int i = 0; i < 64; i++)
        for (int j : {i + 1, i + 8}) {
            if (j >= 64 || (j == i + 1 && i % 8 == 7) || board.ice[i] || board.ice[j] ||
                board.color(i) == Empty || board.color(j) == Empty)
                continue;
            GemBoard probe = board;
            probe.swapCells(i / 8, i % 8, j / 8, j % 8);
            auto w = resolve(probe, i, j);
            if (w.hits.empty())
                continue;
            int value = w.score + 200 * w.created.size();
            for (auto p : w.hits)
                if (board.ice[p.row * 8 + p.col])
                    value += 100;
            if (value > best.value)
                best = {i, j, value};
            if (first)
                return best;
        }
    return best;
}

bool MatchEngine::hasPossibleMove(const GemBoard &board) {
    return hint(board, true).from >= 0;
}

bool MatchEngine::shuffle(GemBoard &board, int maxAttempts) {
    GemBoard test = board;
    QVector<int> cells;
    for (int i = 0; i < 64; i++)
        if (!board.ice[i])
            cells.append(i);
    // 候选盘独立试排。兜底只重抽可移动普通颜色，冻结格不动。
    for (int n = 0; n < maxAttempts + 256; n++) {
        if (n < maxAttempts || (n - maxAttempts) % 8 == 7) {
            for (int k = cells.size() - 1; k > 0; k--) {
                int i = cells[k], j = cells[std::uniform_int_distribution<int>(0, k)(test.rng)];
                test.swapCells(i / 8, i % 8, j / 8, j % 8);
            }
        } else {
            for (int i : cells)
                if (test.power[i] == Power::None) {
                    // 尽量避免已填前缀形成三连，右侧、下方固定宝石由整盘检查兜底。
                    GemType color;
                    do {
                        color = test.randomGem();
                    } while ((i % 8 >= 2 && test.color(i - 1) == color && test.color(i - 2) == color) ||
                             (i >= 16 && test.color(i - 8) == color && test.color(i - 16) == color));
                    test.put(i, color);
                }
        }
        bool full = true;
        for (int i = 0; i < 64; i++)
            if (test.color(i) == Empty)
                full = false;
        if (full && !hasMatch(test) && hasPossibleMove(test)) {
            board = test;
            return true;
        }
    }
    return false;
}

void MatchEngine::clearCells(GemBoard &board, const QVector<CellPos> &cells) {
    for (auto p : cells)
        board.setCell(p.row, p.col, Empty);
}

QVector<FallMove> MatchEngine::dropAndRefill(GemBoard &board) {
    QVector<FallMove> moves;
    for (int c = 0; c < 8; c++) {
        int bottom = 7;
        while (bottom >= 0) {
            if (board.ice[bottom * 8 + c]) {
                --bottom;
                continue;
            }
            int write = bottom, end = bottom + 1;
            // 每段独立压紧，虚拟补充入口紧贴本段上界。
            while (bottom >= 0 && !board.ice[bottom * 8 + c])
                --bottom;
            int top = bottom + 1;

            for (int r = end - 1; r >= top; r--) {
                if (board.at(r, c) == Empty)
                    continue;
                if (write != r) {
                    board.swapCells(write, c, r, c);
                    moves.append({write, c, r, top});
                }
                --write;
            }
            int count = write - top + 1;
            for (int r = write; r >= top; --r) {
                board.setCell(r, c, board.randomGem());
                moves.append({r, c, r - count, top});
            }
        }
    }
    return moves;
}
