#ifndef BOARDWIDGET_H
#define BOARDWIDGET_H

#include <QPointF>
#include <QPixmap>
#include <QVector>
#include <QWidget>
#include "matchengine.h"

class GemBoard;
class QTimeLine;

// 棋盘绘制与交互控件：底层画棋盘背景图，上层按 GemBoard 里的数据用 QPainter 逐格画宝石图。
// 鼠标交互：左键点一颗选中（高亮），再点上下左右相邻的一颗就把两颗交换（先改数据，再播 200ms 滑动动画）；
// 点不相邻的改成选中新那颗，重复点同一颗或点棋盘格线外取消选中。
// 交换滑动结束后交给 MatchEngine 判定：没有匹配就换回原位并滑回；有匹配就进入结算循环：
// 消除（180ms 缩小淡出）→ 清空并下落补充（单格 220ms）→ 间隔 80ms 再扫描，有级联继续，直到盘面稳定。
// 整轮消除结束（且输入未被禁用）后做死局检测：棋盘没有任何可行交换时自动洗牌
// （640ms 动画：宝石缩小、旋转并沿弧线交错滑到新位置，结束时恢复原大小并发出 boardShuffled）。
// 本控件只管棋盘和动画，步数和分数由外部（MovesPage）通过 validSwap / scored 信号维护
class BoardWidget : public QWidget
{
    Q_OBJECT

public:
    explicit BoardWidget(GemBoard *model, QWidget *parent = nullptr);
    void resetForNewGame();             // 停掉所有进行中的动画并清空选中/动画状态（换新棋盘时调用）
    void setInputEnabled(bool enabled); // 置 false 时忽略点击并取消选中（步数用尽、限时结束等）
    bool isBusy() const;                // 是否正在播交换/消除/下落/级联间隔/洗牌动画（不是 Idle 就是忙）

    void suggest();
    void shuffleNow();
    std::function<bool()> allow = []() { return true; };
  signals:
    void manualShuffle();
    void waveEffects(int created, int triggered, int iceHits);
    void rejectedSwap();
    void validSwap();      // 交换滑完并确认能形成匹配（无效交换滑回原位不发）
    void scored(int points); // 一轮消除判定完成时发一次：本轮基础分之和 × 连击倍率（ScoreManager 计算）
    void turnFinished();   // 一次交换引发的全部消除/级联结束、盘面稳定时发一次（死局洗牌之前），页面据此判断通关/失败
    void boardShuffled();  // 死局自动洗牌动画播完，盘面已是新的稳定布局（用于弹"棋盘已重新排列"提示）
    void boardIdle();      // 棋盘从任意动画阶段回到空闲时发一次（有效交换走 turnFinished 后再发、无效交换回弹完发、洗牌完发）；限时模式时间归零后靠它补做结算

protected:
  void hideEvent(QHideEvent *) override;
  void showEvent(QShowEvent *) override;
  void mouseMoveEvent(QMouseEvent *) override;
  void mouseReleaseEvent(QMouseEvent *) override;
  void leaveEvent(QEvent *) override;
  void paintEvent(QPaintEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;

private:
    // 当前播放阶段：只要不是 Idle 就不接受鼠标点击
    enum class Phase
    {
        Idle,
        Swapping,     // 交换滑动 / 无效交换滑回原位
        Clearing,     // 匹配宝石缩小淡出
        Falling,      // 宝石下落 + 顶部新宝石滑入
        CascadeDelay, // 一轮下落结束后的 80ms 级联间隔
        Shuffling     // 死局自动洗牌动画
    };

    // 洗牌动画状态：洗牌后的数据已写入模型，这里只记录每颗宝石从哪一格来
    struct ShuffleMove
    {
        int row = 0, col = 0;         // 洗牌后的目标格
        int fromRow = 0, fromCol = 0; // 洗牌前所在格（动画起点）
        qreal spin = 1.0;             // 旋转方向 +1/-1，棋盘格奇偶交替形成交错感
    };

    // 交换动画状态：只影响绘制位置，不碰棋盘数据
    struct SwapAnimation
    {
        bool running = false;
        int row1 = -1, col1 = -1;   // 交换前被选中的格子
        int row2 = -1, col2 = -1;   // 交换前点中的相邻格子
        QPointF startPos1, endPos1; // 原 cell1 的宝石：cell1 画布左上角 → cell2 画布左上角
        QPointF startPos2, endPos2; // 原 cell2 的宝石：cell2 画布左上角 → cell1 画布左上角
        qreal progress = 0.0;       // 动画进度 0~1
    };

    QRectF cellRect(int row, int col) const;
    bool cellAt(const QPointF &pos, int &row, int &col) const; // 控件坐标 → 行列，点在网格外返回 false
    void setSelection(int row, int col);                       // 传 (-1, -1) 取消选中
    void startSwapAnimation(int row1, int col1, int row2, int col2);
    void updateSwapAnimation(qreal value);

    // 结算流程各阶段
    void onSwapFinished(); // 交换滑完：无效交换换回数据再滑回；有效则开始消除
    void startClearPhase(); // 扫描匹配 → 播放消除动画；没有匹配则回到 Idle
    void onClearFinished(); // 清空格子 + 重力补充 → 播放下落动画
    void onFallFinished();  // 一轮结束：还有匹配就 80ms 后进入下一轮级联；否则做死局检测，死局就自动洗牌
    void startShufflePhase(); // 死局自动洗牌：记录原盘面 → 引擎重排数据 → 播洗牌动画
    void onShuffleFinished(); // 洗牌动画播完：回到 Idle 并发出 boardShuffled
    bool isClearingCell(int row, int col) const;
    bool isFallingCell(int row, int col) const;

    GemBoard *m_model;
    Wave wave;
    Move suggestion;
    int hover = -1;
    QPointF press;
    bool capped = false;
    bool contrast = false;
    bool dragging = false, manual = false;
    QTimer *idle, *gap;
    void exchange(int i, int j);
    void badge(QPainter &p, QRectF r, int i);
    QTimeLine *m_pulse = nullptr;
    QTimeLine *m_popup = nullptr;
    int m_waveScore = 0;
    int m_waveNumber = 0;
    QPointF m_waveCell;
    int m_selRow = -1;   // 当前选中的行，-1 表示没有选中
    int m_selCol = -1;   // 当前选中的列
    Phase m_phase = Phase::Idle;
    bool m_swapRevert = false; // 当前交换动画是"无效交换滑回原位"，播完直接回 Idle
    bool m_inputEnabled = true; // 外部是否允许落子

    QTimeLine *m_swapTimeline = nullptr; // 200ms 交换/回弹时间轴，valueChanged 驱动重绘
    SwapAnimation m_swapAnim;

    QTimeLine *m_clearTimeline = nullptr; // 180ms 消除时间轴
    QVector<CellPos> m_clearCells;        // 本轮正在消除的格子
    qreal m_clearProgress = 0.0;

    QTimeLine *m_fallTimeline = nullptr;  // 下落时间轴，时长 = 220ms × 最大下落格数
    QVector<FallMove> m_fallMoves;        // 本轮下落/补充的位移列表（数据已是最终状态）
    int m_fallMaxDist = 1;                // 本轮最大下落格数
    qreal m_fallProgress = 0.0;

    int m_cascade = 0; // 本次交换已经进行的消除轮数：用于 20 轮上限，也用于连击倍率（轮次 = m_cascade + 1）

    QTimeLine *m_shuffleTimeline = nullptr; // 640ms 洗牌动画时间轴
    QVector<ShuffleMove> m_shuffleMoves;    // 洗牌时每颗宝石的起点 → 目标格
    qreal m_shuffleProgress = 0.0;

    QPixmap m_boardPix;  // 棋盘背景（840x840 手绘棋盘）
    QPixmap m_gemPix[6]; // 六种宝石图（透明底 256x256），下标就是 GemType 取值
};

#endif // BOARDWIDGET_H
