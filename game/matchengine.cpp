#include "matchengine.h"
#include "gemboard.h"

#include <QRandomGenerator>
#include <utility>


// 说明一些问题，这些问题很关键，必须要拿出来说，其中的一些问题违背了常规的开发思路

// 首先就是为什么要用QVector?
// 1.用QVector的原因很简单，Qt本身就是个被高度抽象的开发工具，不会因为我在不同操作系统下导致一些东西失效
// 如果你用std::vector，我不敢保证我后面写的东西没问题，
// 2.其次就是我的其他东西均是采用Qt原生的，如果你在一些Qt原生的东西中使用std::vector，我也不敢保证没有一些兼容性问
// 题
// 3.我更加相信QVector对于边界的检查，QVector 在 [] 和 at() 操作时均提供严格的边界检查，越界会触发断言，有助于在
// 开发的时候快速定位内存访问错误。



// 其次就是整个项目中有没有采用Qt的元对象系统？
//
// 回答：元对象系统用了，但只用"信号槽 + 类信息"这一层；真正属于反射的那一层我们是没有用的。按照需求目前只需要这些。









namespace {
    // 六种宝石之一；与 GemBoard::generate 用同一个全局随机源
    GemType randomGem()
    {
        // 事实证明Qt并没有给C++写一个更好更方便的类型转换函数
        return static_cast<GemType>(QRandomGenerator::global()->bounded(6));
    }

    // 一段横向或纵向的连续同色（长度 >= 3）
    struct Run
    {
        QVector<CellPos> cells;
    };

    //  常规操作，这也是为什么并查集能够实现O(1)查询的关键原因
    //  当然实现方法有很多，你可以用栈，也可以用递归，也可以如下
    int findRoot(QVector<int> &parent, int i)
    {
        while (parent[i] != i) {
            parent[i] = parent[parent[i]]; // 路径压缩
            i = parent[i];
        }
        return i;
    }

    // 并查集合并：把 b 所在集合挂到 a 所在集合的根下
    void unite(QVector<int> &parent, int a, int b)
    {
        a = findRoot(parent, a);
        b = findRoot(parent, b);
        if (a != b)
            parent[b] = a;
    }

    // 两个 Run 是否共享至少一个格子，用于判断横段与纵段是否相交
    bool shareCell(const Run &a, const Run &b)
    {
        for (const CellPos &p : a.cells)
            for (const CellPos &q : b.cells)
                if (p.row == q.row && p.col == q.col)
                    return true;
        return false;
    }
}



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
QVector<QVector<CellPos>> MatchEngine::findGroups(const GemBoard &board)
{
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
    QVector<int> rootToGroup(n, -1);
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
bool MatchEngine::hasMatch(const GemBoard &board)
{
    return !findGroups(board).isEmpty();
}

// 作用：死局检测 —— 判断当前盘面是否还存在至少一步能形成匹配的相邻交换。
// 实现思路：在棋盘副本 probe 上暴力枚举所有相邻对，每对交换后用 hasMatch 判定，判定完立刻换回；
//           只试"向右"和"向下"两个方向，因为向左/向上交换与对应方向的那一对是同一件事；
//           同色互换或含空格的相邻对无意义直接跳过。8x8 棋盘最多 8*7 + 7*8 = 112 对；
//           判定复用 hasMatch，和玩家实战交换的规则完全一致。全程只动副本，不改调用方的棋盘。
bool MatchEngine::hasPossibleMove(const GemBoard &board)
{
    // 在副本上试交换再换回，不改动调用方的棋盘；8x8 最多检查 8*7 + 7*8 = 112 对相邻格
    GemBoard probe = board;
    for (int row = 0; row < GemBoard::ROWS; ++row) {
        for (int col = 0; col < GemBoard::COLS; ++col) {
            const GemType gem = probe.at(row, col);
            if (gem == Empty)
                continue;
            // 向右：向左交换等价于左边那颗向右，无需重复检查
            if (col + 1 < GemBoard::COLS && probe.at(row, col + 1) != gem
                && probe.at(row, col + 1) != Empty) {
                probe.swapCells(row, col, row, col + 1);
                const bool ok = hasMatch(probe);
                probe.swapCells(row, col, row, col + 1);
                if (ok)
                    return true;
            }
            // 向下：向上交换等价于上边那颗向下
            if (row + 1 < GemBoard::ROWS && probe.at(row + 1, col) != gem
                && probe.at(row + 1, col) != Empty) {
                probe.swapCells(row, col, row + 1, col);
                const bool ok = hasMatch(probe);
                probe.swapCells(row, col, row + 1, col);
                if (ok)
                    return true;
            }
        }
    }
    return false;
}

// 作用：死局自动洗牌 —— 把现有宝石重新排列，直到得到一个"无直接三连且存在可行交换"的合法盘面。
// 实现思路：
//   1. 先把盘面 64 颗宝石收进一维数组 gems，后续每轮都是对同一批宝石重排，种类数量守恒；
//   2. 主循环最多 maxAttempts 次：Fisher-Yates 原地打乱 gems 后按行写回棋盘，
//      用 !hasMatch && hasPossibleMove 验收——既不能洗完自带三连（会白消一轮），也不能仍是死局；
//   3. 兜底：重排一直不达标（如宝石种类过于单一怎么排都是死局）时改为 board.generate() 重新生成整盘，
//      同样按上述条件验收；成功返回 true；
//   4. 全部失败返回 false（此时盘面留在最后一次尝试的结果，由调用方决定怎么处理）。
bool MatchEngine::shuffle(GemBoard &board, int maxAttempts)
{
    // 收集当前盘面全部宝石，之后每轮都是"同一批宝石重新排列"，数量守恒
    QVector<GemType> gems;
    gems.reserve(GemBoard::ROWS * GemBoard::COLS);
    for (int row = 0; row < GemBoard::ROWS; ++row)
        for (int col = 0; col < GemBoard::COLS; ++col)
            gems.push_back(board.at(row, col));

    for (int attempt = 0; attempt < maxAttempts; ++attempt) {
        // Fisher-Yates 原地洗牌（与 generate 共用 QRandomGenerator 全局随机源）
        for (int i = gems.size() - 1; i > 0; --i)
            std::swap(gems[i], gems[QRandomGenerator::global()->bounded(i + 1)]);
        int k = 0;
        for (int row = 0; row < GemBoard::ROWS; ++row)
            for (int col = 0; col < GemBoard::COLS; ++col)
                board.setCell(row, col, gems[k++]);
        // 洗完既不能自带三连（否则会立刻白消一轮），也不能还是死局
        if (!hasMatch(board) && hasPossibleMove(board))
            return true;
    }

    // 兜底：重排一直不满足时重新生成整盘，同样要求无三连且有可行交换
    for (int attempt = 0; attempt < maxAttempts; ++attempt) {
        board.generate();
        if (!hasMatch(board) && hasPossibleMove(board))
            return true;
    }
    return false;
}

// 作用：把本轮要消除的格子全部清空（置为 Empty）。
// 实现思路：遍历格子表逐格 setCell(..., Empty)；纯数据操作，消除动画由 BoardWidget 负责。
void MatchEngine::clearCells(GemBoard &board, const QVector<CellPos> &cells)
{
    for (const CellPos &p : cells)
        board.setCell(p.row, p.col, Empty);
}

// 作用：消除后的重力下落 + 顶部补充：每列非空宝石向下压紧到底部，顶部空位随机生成新宝石；
//       返回下落动画需要的位移表 moves（只包含真正移动过的宝石和顶部新补的宝石）。
// 实现思路：
//   1. 双指针压缩：write 从最底行出发，指向下一颗宝石该落脚的行；row 从底往上扫，遇到空位跳过，
//      遇到非空宝石就写到 write 行并清空原行，同时记录 FallMove{落点行, 列, 起始行}，然后 write--；
//      结果是非空宝石的相对上下顺序不变，空格全被挤到顶部；
//   2. 补充新宝石：扫完后 [0, write] 共 newCount = write + 1 个顶部空位，
//      从下往上依次 randomGem() 填入并记录 FallMove{row, col, row - newCount}：
//      整列新宝石起点都在棋盘上方（负行号）且依次错开一行，动画里排队从上方滑入、互不重叠。
QVector<FallMove> MatchEngine::dropAndRefill(GemBoard &board)
{
    QVector<FallMove> moves;
    for (int col = 0; col < GemBoard::COLS; ++col) {
        // 从底往上扫，write 指向下一颗宝石该落脚的行；非空宝石往下压紧，保持原有上下顺序
        int write = GemBoard::ROWS - 1;
        for (int row = GemBoard::ROWS - 1; row >= 0; --row) {
            const GemType gem = board.at(row, col);
            if (gem == Empty)
                continue;
            if (write != row) {
                board.setCell(write, col, gem);
                board.setCell(row, col, Empty);
                moves.push_back({write, col, row});
            }
            --write;
        }
        // 顶部剩下的 write+1 个空位生成新宝石；整列新宝石从棋盘上方依次滑入，
        // 最终在第 row 行的宝石起点在 row - newCount 行（都 < 0），相邻宝石不会重叠
        const int newCount = write + 1;
        for (int row = write; row >= 0; --row) {
            board.setCell(row, col, randomGem());
            moves.push_back({row, col, row - newCount});
        }
    }
    return moves;
}
