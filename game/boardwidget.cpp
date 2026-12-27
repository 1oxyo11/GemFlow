#include "art.h"
#include "boardwidget.h"
#include "gemboard.h"
#include "scoremanager.h"

#include <QMouseEvent>
#include <QPainter>
#include <QImage>
#include <QFontMetrics>
#include <QRadialGradient>
#include <QTimeLine>
#include <QTimer>
#include <cmath>
#include <QSettings>
#include <QMessageBox>

namespace {
// 棋盘素材 840x840 像素里实测 8x8 网格：第一条格线在 33px，格距 96.6px（33 + 8 * 96.6 ≈ 806）。
// 存成比例，控件尺寸变化时格子跟着等比缩放
constexpr qreal kGridStart = 33.0 / 840.0;
constexpr qreal kGridPitch = 96.6 / 840.0;
// 宝石画布画到格子边长的 90%（画布自带约 6% 透明留白），居中于格子，让网格线露出来
constexpr qreal kGemScale = 0.9;

// 动画时长（ms）：交换滑动 200、消除 180、单格下落 220、级联间隔 80、洗牌 640
constexpr int kClearDuration = 180;
constexpr int kFallPerCell = 220;
constexpr int kCascadeGap = 80;
constexpr int kShuffleDuration = 640;
// 洗牌动画：途中最多缩小 35%，弧线最大横向偏移 0.22 个格距，边旋转 180° 边移动
constexpr qreal kShuffleShrink = 0.35;
constexpr qreal kShuffleArc = 0.22;
constexpr qreal kShuffleSpinDeg = 180.0;
constexpr qreal kPi = 3.14159265358979323846;

const QColor paletteGems[] = {QColor("#e52d5e"), QColor("#fa7421"), QColor("#f4cc16"),
                              QColor("#0cab79"), QColor("#2485ec"), QColor("#9951df")};

// 保留铅笔线和透明边缘。左上方留出反光，右下方压暗。
QPixmap tintGem(const QPixmap &source, QColor color) {
    QImage image = source.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < image.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const QRgb pixel = line[x];
            if (!qAlpha(pixel))
                continue;
            const double u = double(x) / image.width();
            const double v = double(y) / image.height();
            const double ink = qGray(pixel) / 255.0;
            const double dx = u - 0.33, dy = v - 0.26;
            const double shine = 0.82 * std::exp(-28 * (dx * dx + dy * dy)) * ink;
            auto channel = [&](int base) {
                const double pigment = base * (1.12 - 0.28 * v);
                return qBound(0, qRound(18 * (1 - ink) + ink * (pigment + shine * (255 - pigment))), 255);
            };
            line[x] =
                qRgba(channel(color.red()), channel(color.green()), channel(color.blue()), qAlpha(pixel));
        }
    }
    return QPixmap::fromImage(image);
}

// 线性插值 P(t) = P0 + (P1 - P0) * t：t=0 在起点，t=1 在终点
// 这个插值函数主要是用在下面动画的
QPointF interpolate(const QPointF &start, const QPointF &end, qreal t)
{
    return start + (end - start) * t;
}
}

BoardWidget::BoardWidget(GemBoard *model, QWidget *parent)
    : QWidget(parent)
    , m_model(model)
{
    setMouseTracking(true);
    idle = new QTimer(this);
    idle->setSingleShot(true);
    idle->setInterval(9000);
    connect(idle, &QTimer::timeout, this, [this] {
        if (isVisible() && QSettings().value("autoHint", true).toBool())
            suggest();
    });
    connect(this, &BoardWidget::boardIdle, this, [this] { idle->start(); });
    gap = new QTimer(this);
    gap->setSingleShot(true);
    connect(gap, &QTimer::timeout, this, &BoardWidget::startClearPhase);
    connect(this, &BoardWidget::boardIdle, this, [this] { wave.created.clear(); });
    m_boardPix = Art::pix(":/ui/board.png");
    m_gemPix[Red]    = QPixmap(":/gems/red.png");
    m_gemPix[Orange] = QPixmap(":/gems/orange.png");
    m_gemPix[Yellow] = QPixmap(":/gems/yellow.png");
    m_gemPix[Green]  = QPixmap(":/gems/green.png");
    m_gemPix[Blue]   = QPixmap(":/gems/blue.png");
    m_gemPix[Purple] = QPixmap(":/gems/purple.png");

    for (int i = Red; i < Empty; ++i)
        m_gemPix[i] = tintGem(m_gemPix[i], paletteGems[i]);

    m_pulse = new QTimeLine(1200, this);
    m_pulse->setLoopCount(0);
    m_popup = new QTimeLine(620, this);
    for (auto *effect : {m_pulse, m_popup}) {
        effect->setEasingCurve(QEasingCurve::Linear);
        connect(effect, &QTimeLine::valueChanged, this, [this](qreal) { update(); });
    }

    // 关于动画的具体实现，我们这里主要是用了一个视觉性的欺骗，我们的动画是不影响任何格子中的数据的，仅仅是动画
    // 当这个交换动画结束之后，我们才真正的

    // 交换动画时间轴：200ms，InOutCubic 缓动（两头慢中间快）；
    // Qt 6 的 valueChanged(qreal) 直接发缓动好的 0~1 进度（和帧范围无关），拿去当插值系数；
    // 时间轴只发进度和结束信号，宝石画在哪由 paintEvent 按 progress 插值算，不创建任何控件
    m_swapTimeline = new QTimeLine(200, this);
    m_swapTimeline->setEasingCurve(QEasingCurve::InOutCubic);
    connect(m_swapTimeline, &QTimeLine::valueChanged, this, &BoardWidget::updateSwapAnimation);
    connect(m_swapTimeline, &QTimeLine::finished, this, [this]() {
        m_swapAnim.running = false;
        // 恢复正常逐格绘制：移动中的宝石正好落在交换后的格子里，画面无缝衔接
        update();
        onSwapFinished();
    });

    // 消除动画时间轴：180ms，匹配的宝石原地缩小并淡出
    m_clearTimeline = new QTimeLine(kClearDuration, this);
    m_clearTimeline->setEasingCurve(QEasingCurve::OutQuad);
    connect(m_clearTimeline, &QTimeLine::valueChanged, this, [this](qreal value) {
        m_clearProgress = value;
        update();
    });
    connect(m_clearTimeline, &QTimeLine::finished, this, &BoardWidget::onClearFinished);

    // 下落动画时间轴：时长每次按本轮最大下落格数重设（单格 220ms）
    m_fallTimeline = new QTimeLine(kFallPerCell, this);
    m_fallTimeline->setEasingCurve(QEasingCurve::Linear);
    connect(m_fallTimeline, &QTimeLine::valueChanged, this, [this](qreal value) {
        m_fallProgress = value;
        update();
    });
    connect(m_fallTimeline, &QTimeLine::finished, this, &BoardWidget::onFallFinished);

    // 洗牌动画时间轴：640ms，InOutCubic 缓动，progress 驱动宝石缩放/旋转/弧线位移
    m_shuffleTimeline = new QTimeLine(kShuffleDuration, this);
    for (auto *timeline : {m_swapTimeline, m_clearTimeline, m_fallTimeline, m_shuffleTimeline, m_popup})
        timeline->setUpdateInterval(16);
    m_shuffleTimeline->setEasingCurve(QEasingCurve::InOutCubic);
    connect(m_shuffleTimeline, &QTimeLine::valueChanged, this, [this](qreal value) {
        m_shuffleProgress = value;
        update();
    });
    connect(m_shuffleTimeline, &QTimeLine::finished, this, &BoardWidget::onShuffleFinished);
}


// 该函数主要是用来回溯
void BoardWidget::resetForNewGame()
{
    // 重新开局可能发生在动画播到一半时（退出后重进关卡）：停掉时间轴，恢复初始状态
    // 这个函数不止是用于上面的情况，在未来新增的特殊情况需要用到
    gap->stop();
    idle->start();
    suggestion = {};
    dragging = manual = capped = false;
    wave = {};
    hover = -1;
    contrast = QSettings().value("contrast", false).toBool();
    bool fast = QSettings().value("fast", false).toBool();
    m_swapTimeline->setDuration(fast ? 65 : 200);
    m_clearTimeline->setDuration(fast ? 70 : kClearDuration);
    m_shuffleTimeline->setDuration(fast ? 180 : kShuffleDuration);
    m_pulse->stop();
    m_popup->stop();
    m_swapTimeline->stop();
    m_clearTimeline->stop();
    m_fallTimeline->stop();
    m_shuffleTimeline->stop();
    m_swapAnim.running = false;
    m_swapRevert = false;
    m_clearCells.clear();
    m_clearProgress = 0.0;
    m_fallMoves.clear();
    m_fallMaxDist = 1;
    m_fallProgress = 0.0;
    m_shuffleMoves.clear();
    m_shuffleProgress = 0.0;
    m_cascade = 0;
    m_selRow = -1;
    m_selCol = -1;
    m_phase = Phase::Idle;
    update();
}

void BoardWidget::setInputEnabled(bool enabled)
{
    m_inputEnabled = enabled;
    if (!enabled) {
        dragging = false;
        suggestion = {};
        idle->stop();
        setSelection(-1, -1);
    }
}

bool BoardWidget::isBusy() const
{
    return m_phase != Phase::Idle;
}

// 格子 (row, col) 里宝石的绘制矩形（控件逻辑坐标）：宝石画布居中放在格子中央
QRectF BoardWidget::cellRect(int row, int col) const
{
    const qreal pitchX = width() * kGridPitch;
    const qreal pitchY = height() * kGridPitch;
    const qreal x = width() * kGridStart + col * pitchX;
    const qreal y = height() * kGridStart + row * pitchY;
    const qreal gemW = pitchX * kGemScale;
    const qreal gemH = pitchY * kGemScale;
    return QRectF(x + (pitchX - gemW) / 2.0, y + (pitchY - gemH) / 2.0, gemW, gemH);
}

// paintEvent
// 大部分的关于宝石的动画逻辑在这个里面
void BoardWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.setRenderHint(QPainter::Antialiasing);

    // 底层：棋盘背景铺满控件
    painter.drawPixmap(rect(), m_boardPix);

    // 上层：按数据模型逐格画宝石，Empty 留空不画；
    // 正在交换的格子交给交换动画画，正在消除的格子交给消除动画画，正在下落的格子交给下落动画画；
    // 洗牌期间所有宝石都交给洗牌动画画，这里整层跳过
    if (m_phase != Phase::Shuffling) {
        for (int row = 0; row < GemBoard::ROWS; ++row) {
            for (int col = 0; col < GemBoard::COLS; ++col) {
                if (m_swapAnim.running
                    && ((row == m_swapAnim.row1 && col == m_swapAnim.col1)
                        || (row == m_swapAnim.row2 && col == m_swapAnim.col2)))
                    continue;
                if (m_phase == Phase::Clearing && isClearingCell(row, col))
                    continue;
                if (m_phase == Phase::Falling && isFallingCell(row, col))
                    continue;
                const GemType gem = m_model->at(row, col);
                if (gem == Empty)
                    continue;
                const QPixmap &pix = m_gemPix[gem];
                QRectF target = cellRect(row, col);
                int idx = row * 8 + col;
                if (idx == hover && !isBusy() && m_inputEnabled && !m_model->ice[idx])
                    target.adjust(-2, -2, 2, 2);
                if ((row == m_selRow && col == m_selCol)) {
                    const qreal pulse = 0.5 - 0.5 * std::cos(2 * kPi * m_pulse->currentValue());
                    const qreal radius = target.width() * 0.68;
                    QRadialGradient halo(target.center(), radius);
                    halo.setColorAt(0.52, QColor(255, 211, 71, 130 + int(100 * pulse)));
                    halo.setColorAt(1, QColor(255, 211, 71, 0));
                    painter.save();
                    painter.setPen(Qt::NoPen);
                    painter.setBrush(halo);
                    painter.drawEllipse(target.center(), radius, radius);
                    painter.restore();
                    const qreal d = target.width() * (0.018 + 0.026 * pulse);
                    target.adjust(-d, -d, d, d);
                }
                painter.drawPixmap(target, pix, QRectF(pix.rect()));
                badge(painter, target, idx);
            }
        }
    }

    // 交换动画：两颗宝石沿弧线滑向对方格子。
    // 数据在动画开始前已经换好：原 cell1 的宝石现在存在 cell2，沿源格到目标格移动；原 cell2 的反之，
    // 这样 t=1 时它们恰好落在正常绘制的位置上
    if (m_swapAnim.running) {
        const qreal t = m_swapAnim.progress;
        // 缩放过程中按当前格子位置重新计算路径。
        const auto origin = cellRect(m_swapAnim.row1, m_swapAnim.col1).topLeft();
        const auto dest = cellRect(m_swapAnim.row2, m_swapAnim.col2).topLeft();
        const QSizeF gemSize = cellRect(0, 0).size();
        auto drawMoving = [&](const QPointF &from, const QPointF &to, GemType gem, int idx) {
            if (gem == Empty)
                return;
            const QPointF delta = to - from;
            const qreal arc = (m_swapRevert ? -0.12 : 0.17) * std::sin(kPi * t);
            const QPointF pos = interpolate(from, to, t) + QPointF(delta.y(), -delta.x()) * arc;
            const QPixmap &pix = m_gemPix[gem];
            painter.drawPixmap(QRectF(pos, gemSize), pix, QRectF(pix.rect()));
            badge(painter, QRectF(pos, gemSize), idx);
        };
        const GemType fromCell1 = m_model->at(m_swapAnim.row2, m_swapAnim.col2);
        const GemType fromCell2 = m_model->at(m_swapAnim.row1, m_swapAnim.col1);
        drawMoving(origin, dest, fromCell1, m_swapAnim.row2 * 8 + m_swapAnim.col2);
        drawMoving(dest, origin, fromCell2, m_swapAnim.row1 * 8 + m_swapAnim.col1);
    }

    // 消除动画：匹配到的宝石以格子中心为圆心缩小，同时淡出
    if (m_phase == Phase::Clearing) {
        const qreal scale =
            1.0 + 0.22 * std::sin(kPi * m_clearProgress) - 0.9 * m_clearProgress * m_clearProgress;
        painter.setOpacity(1.0 - m_clearProgress * m_clearProgress);
        for (const CellPos &c : m_clearCells) {
            const GemType gem = m_model->at(c.row, c.col);
            if (gem == Empty)
                continue;
            const QRectF r = cellRect(c.row, c.col);
            if (m_model->ice[c.row * 8 + c.col]) {
                painter.save();
                painter.setOpacity(1);
                painter.drawPixmap(r, m_gemPix[gem], QRectF(m_gemPix[gem].rect()));
                painter.setOpacity(1 - m_clearProgress);
                badge(painter, r, c.row * 8 + c.col);
                painter.restore();
            }
            const QSizeF sz = r.size() * scale;
            const QRectF small(r.center().x() - sz.width() / 2.0, r.center().y() - sz.height() / 2.0,
                               sz.width(), sz.height());
            const QPixmap &pix = m_gemPix[gem];
            painter.drawPixmap(small, pix, QRectF(pix.rect()));
            painter.save();
            const qreal p = m_clearProgress;
            painter.setOpacity(std::sin(kPi * p));
            painter.setPen(QPen(Qt::white, 1));
            painter.setBrush(paletteGems[gem]);
            for (int i = 0; i < 7; ++i) {
                const qreal angle = 2 * kPi * i / 7 + c.row + c.col + p * 0.5;
                const QPointF offset =
                    QPointF(std::cos(angle), std::sin(angle)) * (r.width() * (0.24 + 0.46 * p));
                const qreal size = r.width() * (0.073 - 0.04 * p);
                painter.drawEllipse(r.center() + offset, size, size);
            }
            painter.restore();
        }
        painter.setOpacity(1.0);
        painter.save();
        painter.setOpacity(std::sin(kPi * m_clearProgress));
        painter.setPen(QPen(QColor("#fff4ac"), 4));
        if (wave.crossCenter >= 0) {
            int row = wave.crossCenter / 8, col = wave.crossCenter % 8;
            for (int d = -wave.crossRadius; d <= wave.crossRadius; d++) {
                auto p = cellRect(row + d, col + d).center();
                if (row + d >= 0 && row + d < 8)
                    painter.drawLine(QPointF(0, p.y()), QPointF(width(), p.y()));
                if (col + d >= 0 && col + d < 8)
                    painter.drawLine(QPointF(p.x(), 0), QPointF(p.x(), height()));
            }
        }
        if (wave.largeBomb >= 0) {
            auto r = cellRect(wave.largeBomb / 8, wave.largeBomb % 8);
            qreal radius = r.width() * 2.6 * m_clearProgress;
            painter.drawEllipse(r.center(), radius, radius);
        }
        for (int i : wave.activated) {
            auto r = cellRect(i / 8, i % 8);
            auto center = r.center();
            auto k = wave.effects[i];
            if (k == Power::None)
                continue;
            painter.setPen(QPen(QColor("#fff4ac"), 4));
            if (k == Power::Row)
                painter.drawLine(QPointF(0, center.y()), QPointF(width(), center.y()));
            else if (k == Power::Column)
                painter.drawLine(QPointF(center.x(), 0), QPointF(center.x(), height()));
            else if (k == Power::Rainbow) {
                for (auto h : wave.hits) {
                    painter.setPen(QPen(paletteGems[m_model->at(h.row, h.col)], 1.4));
                    painter.drawLine(center, cellRect(h.row, h.col).center());
                }
            } else {
                painter.setPen(QPen(QColor("#fff4ac"), 4));
                painter.drawEllipse(center, r.width() * 1.6 * m_clearProgress,
                                    r.height() * 1.6 * m_clearProgress);
            }
        }
        painter.restore();
    }

    // 下落动画：宝石从起点行滑到终点行（数据已是落定后的位置）；
    // 每颗宝石按自己的格数消耗 220ms×格数：短距离的先落定，长距离的继续往下追
    if (m_phase == Phase::Falling) {
        // 裁剪到网格内部，顶部新宝石从棋盘上方滑入时不会画到外框上
        const QRectF grid(width() * kGridStart, height() * kGridStart,
                          width() * kGridPitch * GemBoard::COLS, height() * kGridPitch * GemBoard::ROWS);
        painter.save();
        painter.setClipRect(grid);
        for (const FallMove &m : m_fallMoves) {
            const int dist = m.row - m.fromRow;
            qreal t = qBound(0.0, m_fallProgress * m_fallMaxDist / dist, 1.0);
            // 最后四分之一段小幅回弹，幅度按格宽固定。
            const qreal bounce = qMax(0.0, (t - 0.75) * 4);
            t = qMin(1.0, t / 0.75);
            t = t * t - 0.075 * std::sin(kPi * bounce) / dist;
            const QRectF from = cellRect(m.fromRow, m.col);
            const QRectF to = cellRect(m.row, m.col);
            const QRectF cur(from.x(), from.y() + (to.y() - from.y()) * t, to.width(), to.height());
            const GemType gem = m_model->at(m.row, m.col);
            const QPixmap &pix = m_gemPix[gem];
            painter.save();
            painter.setClipRect(
                QRectF(0, height() * (kGridStart + m.segmentTop * kGridPitch), width(), height()),
                Qt::IntersectClip);
            painter.drawPixmap(cur, pix, QRectF(pix.rect()));
            badge(painter, cur, m.row * 8 + m.col);
            painter.restore();
        }
        painter.restore();
    }

    // 洗牌动画：每颗宝石从原格沿直线滑向新格，途中整体轻微缩小、绕自身中心旋转 180°，
    // 并沿垂直于移动方向偏移一段弧线（相邻奇偶格方向相反，形成交错穿插）；p=1 时正好落回新格、大小角度复原
    if (m_phase == Phase::Shuffling) {
        const qreal p = m_shuffleProgress;
        const qreal envelope = std::sin(p * kPi); // 0 → 1 → 0：中段缩得最小、弧线偏移最大
        const qreal scale = 1.0 - kShuffleShrink * envelope;
        const qreal pitchX = width() * kGridPitch;
        for (const ShuffleMove &m : m_shuffleMoves) {
            const GemType gem = m_model->at(m.row, m.col);
            if (gem == Empty)
                continue;
            const QRectF from = cellRect(m.fromRow, m.fromCol);
            const QRectF to = cellRect(m.row, m.col);
            // 起点/终点都按目标格尺寸对齐，插值的是宝石左上角位置
            QPointF pos = interpolate(from.topLeft(), to.topLeft(), p);
            const QPointF delta = to.topLeft() - from.topLeft();
            const qreal len = std::sqrt(delta.x() * delta.x() + delta.y() * delta.y());
            if (len > 0.001) {
                // 垂直方向单位向量 (dy, -dx) / len，乘 arc * spin 决定往哪边绕
                pos += QPointF(delta.y() / len, -delta.x() / len) * (pitchX * kShuffleArc * envelope * m.spin);
            }
            const QRectF cur(pos, to.size());
            const QPixmap &pix = m_gemPix[gem];
            painter.save();
            if (m_model->ice[m.row * 8 + m.col]) {
                painter.drawPixmap(to, pix, QRectF(pix.rect()));
                badge(painter, to, m.row * 8 + m.col);
                painter.restore();
                continue;
            }
            painter.translate(cur.center());
            painter.rotate(kShuffleSpinDeg * envelope * m.spin);
            painter.scale(scale, scale);
            painter.drawPixmap(QRectF(-cur.width() / 2.0, -cur.height() / 2.0, cur.width(), cur.height()),
                               pix, QRectF(pix.rect()));
            badge(painter, QRectF(-cur.width() / 2, -cur.height() / 2, cur.width(), cur.height()),
                  m.row * 8 + m.col);
            painter.restore();
        }
    }

    // 选中高亮：当前选中的宝石外圈画一层半透明暖色圆角框
    // 主要是为了实现一个好的可视化
    if (m_popup->state() == QTimeLine::Running) {
        painter.save();
        const qreal p = m_popup->currentValue();
        const qreal pitch = width() * kGridPitch;
        const qreal x = width() * kGridStart + (m_waveCell.x() + 0.5) * pitch;
        const qreal y = height() * (kGridStart + (m_waveCell.y() + 0.5) * kGridPitch);
        const QString label = m_waveNumber > 1
                                  ? QStringLiteral("+%1  Combo %2").arg(m_waveScore).arg(m_waveNumber)
                                  : QStringLiteral("+%1").arg(m_waveScore);
        QFont font = painter.font();
        font.setBold(true);
        font.setPixelSize(qMax(1, qRound(pitch * 0.32)));
        painter.setFont(font);
        const qreal w = qMin(width() * 0.95, painter.fontMetrics().horizontalAdvance(label) + pitch * 0.35);
        QRectF badge(0, 0, w, pitch * 0.54);
        badge.moveCenter(
            QPointF(qBound(w / 2, x, width() - w / 2), qMax(pitch * 0.47, y - p * pitch * 0.85)));
        painter.setOpacity(qMin(1.0, 3 * (1 - p)));
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(47, 31, 48, 224));
        painter.drawRoundedRect(badge, pitch * 0.23, pitch * 0.23);
        painter.setPen(QColor(255, 238, 164));
        painter.drawText(badge, Qt::AlignCenter, label);
        painter.restore();
    }

    if (suggestion.from >= 0 && !isBusy()) {
        painter.save();
        auto center = [this](int i) { return cellRect(i / 8, i % 8).center(); };
        auto a = center(suggestion.from), b = center(suggestion.to);
        QPointF d = b - a, normal(-d.y(), d.x());
        auto tip = a + d * (.74 + .08 * std::sin(2 * kPi * m_pulse->currentValue()));
        for (int layer = 0; layer < 2; layer++) {
            painter.setPen(QPen(layer ? QColor("#00f6e5") : QColor("#0a3949"), layer ? 3 : 7, Qt::SolidLine,
                                Qt::RoundCap));
            painter.drawLine(a + d * .2, tip);
            for (int sign : {-1, 1})
                painter.drawLine(tip, tip - d * .17 + normal * .15 * sign);
        }
        painter.restore();
    }
    if (m_selRow >= 0) {
        const QRectF r = cellRect(m_selRow, m_selCol).adjusted(-1.5, -1.5, 1.5, 1.5);
        painter.setPen(QPen(QColor(226, 140, 20), 2.5));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(r, 8, 8);
    }
}

// 这个函数主要是辅助鼠标点击事件的，防止鼠标选中错误的宝石。
bool BoardWidget::cellAt(const QPointF &pos, int &row, int &col) const
{
    // cellRect 的逆运算：先减掉网格起点，再除以格距得到带小数的格坐标，取整即行列
    const qreal fx = (pos.x() - width() * kGridStart) / (width() * kGridPitch);
    const qreal fy = (pos.y() - height() * kGridStart) / (height() * kGridPitch);
    if (fx < 0 || fy < 0)
        return false;
    col = static_cast<int>(fx);
    row = static_cast<int>(fy);
    return row < GemBoard::ROWS && col < GemBoard::COLS;
}

bool BoardWidget::isClearingCell(int row, int col) const
{
    for (const CellPos &c : m_clearCells)
        if (c.row == row && c.col == col)
            return true;
    return false;
}

bool BoardWidget::isFallingCell(int row, int col) const
{
    for (const FallMove &m : m_fallMoves)
        if (m.row == row && m.col == col)
            return true;
    return false;
}

void BoardWidget::setSelection(int row, int col)
{
    m_pulse->stop();
    if (row >= 0)
        m_pulse->start();
    m_selRow = row;
    m_selCol = col;
    update();
}

void BoardWidget::startSwapAnimation(int row1, int col1, int row2, int col2)
{
    m_phase = Phase::Swapping;
    m_swapAnim.running = true;
    m_swapAnim.row1 = row1;
    m_swapAnim.col1 = col1;
    m_swapAnim.row2 = row2;
    m_swapAnim.col2 = col2;
    // 起点/终点取宝石画布在各自格子里的左上角，滑到对面格子时和正常绘制的位置严丝合缝
    m_swapAnim.progress  = 0.0;
    m_swapTimeline->setCurrentTime(0);
    m_swapTimeline->start();
}

void BoardWidget::updateSwapAnimation(qreal value)
{
    m_swapAnim.progress = value; // 注意别再除以帧范围：Qt 6 发出来的就是 0~1 进度
    update(); // 每帧触发 paintEvent，按新进度重画移动中的宝石
}

void BoardWidget::onSwapFinished()
{
    if (m_swapRevert) {
        // 无效交换已经滑回原位，本轮结束
        m_swapRevert = false;
        m_phase = Phase::Idle;
        update();
        emit boardIdle();
        return;
    }
    // 玩家交换滑完：数据此时已是交换后的状态，扫描是否形成匹配
    wave = MatchEngine::resolve(*m_model, m_swapAnim.row1 * 8 + m_swapAnim.col1,
                                m_swapAnim.row2 * 8 + m_swapAnim.col2);
    if (wave.hits.isEmpty()) {
        emit rejectedSwap();
        // 无效交换：数据换回去，再播一遍滑动动画让两颗宝石滑回原位
        const int r1 = m_swapAnim.row1, c1 = m_swapAnim.col1;
        const int r2 = m_swapAnim.row2, c2 = m_swapAnim.col2;
        m_model->swapCells(r1, c1, r2, c2);
        m_swapRevert = true;
        startSwapAnimation(r1, c1, r2, c2);
        return;
    }
    // 有效交换：先通知外部扣步数，再进入消除结算，级联轮数从 0 开始计
    emit validSwap();
    m_cascade = 0;
    startClearPhase();
}

void BoardWidget::startClearPhase()
{
    if (m_cascade)
        wave = MatchEngine::resolve(*m_model);
    m_clearCells = wave.hits;
    m_clearProgress = 0;
    m_phase = Phase::Clearing;
    int baseScore = wave.score;
    m_waveNumber = m_cascade + 1;
    m_waveScore = ScoreManager::calculateComboScore(baseScore, m_waveNumber);
    m_waveCell = QPointF();
    for (const auto &cell : m_clearCells)
        m_waveCell += QPointF(cell.col, cell.row);
    m_waveCell /= qMax(qsizetype(1), m_clearCells.size());
    m_popup->stop();
    m_popup->start();
    int iceHits = 0;
    for (auto p : wave.hits)
        if (m_model->ice[p.row * 8 + p.col])
            ++iceHits;
    emit waveEffects(wave.created.size(), wave.activated.size(), iceHits);
    emit scored(m_waveScore);
    m_clearTimeline->setCurrentTime(0);
    m_clearTimeline->start();
    update();
}

void BoardWidget::onClearFinished()
{
    // 消除动画播完才真正清空数据，再执行重力下落和顶部补充
    *m_model = wave.after;
    m_clearCells.clear();
    m_fallMoves = MatchEngine::dropAndRefill(*m_model);
    m_fallMaxDist = 1;
    for (const FallMove &m : m_fallMoves)
        m_fallMaxDist = qMax(m_fallMaxDist, m.row - m.fromRow);
    m_fallProgress = 0.0;
    m_phase = Phase::Falling;
    // 距离越长速度越快，按距离平方根分档。
    m_fallTimeline->setDuration((m_swapTimeline->duration() < 100 ? 70 : 180) *
                                int(std::ceil(std::sqrt(m_fallMaxDist))));
    m_fallTimeline->setCurrentTime(0);
    m_fallTimeline->start();
    update();
}

void BoardWidget::onFallFinished()
{
    m_fallMoves.clear();
    ++m_cascade;
    // 未到级联上限且还有匹配：隔 80ms 再扫描并播放下一轮消除（级联），间隔期间保持不接受点击
    if (m_cascade < MatchEngine::kMaxCascade && MatchEngine::hasMatch(*m_model)) {
        m_phase = Phase::CascadeDelay;
        update();
        gap->start(kCascadeGap);
        return;
    }
    // 达到上限仍有匹配时先稳定，再通知页面结算。
    if (MatchEngine::hasMatch(*m_model)) {
        capped = true;
        startShufflePhase();
        return;
    }
    // 本次交换的级联全部结束（盘面稳定）：先通知外部"本回合结束"，由页面判断通关/失败
    // （结算优先于洗牌：若页面判定已结束会调 setInputEnabled(false)，下面的死局检测自然被跳过）
    emit turnFinished();
    // 没到级联上限、输入未被禁用（步数未耗尽且未结算）时做死局检测，
    // 盘面已稳定（无匹配）但没有任何可行交换 → 自动洗牌（不扣步数、不扣分）
    if (m_inputEnabled && !MatchEngine::hasPossibleMove(*m_model)) {
        startShufflePhase();
        return;
    }
    m_phase = Phase::Idle;
    update();
    emit boardIdle();
}

void BoardWidget::startShufflePhase()
{
    // 先按原盘面记录每种宝石各在哪些格子，再让引擎重排数据（数据先行，动画只负责把过程演出来）
    QVector<CellPos> sources[30];
    QVector<CellPos> oldCells;
    for (int row = 0; row < GemBoard::ROWS; ++row) {
        for (int col = 0; col < GemBoard::COLS; ++col) {
            const GemType gem = m_model->at(row, col);
            if (gem != Empty && !m_model->ice[row * 8 + col]) {
                sources[gem + 6 * int(m_model->power[row * 8 + col])].push_back({row, col});
                oldCells.push_back({row, col});
            }
        }
    }
    if (!MatchEngine::shuffle(*m_model)) {
        m_phase = Phase::Idle;
        if (!manual) {
            m_inputEnabled = false;
            capped = false;
        }
        manual = false;
        QMessageBox::warning(this, "洗牌失败", "未找到可玩布局，已保留原盘。请重新开始。");
        emit boardIdle();
        return;
    }

    // 新盘面每个格子的宝石优先从原盘面一颗同色宝石的位置出发（数量守恒时同色一一配对）；
    // 若引擎走了兜底重生成导致某种颜色变多，多出来的格子随便配一个还没用过的原格，保证动画不缺格
    bool used[GemBoard::ROWS][GemBoard::COLS] = {};
    QVector<CellPos> pendingTargets;
    m_shuffleMoves.clear();
    for (int row = 0; row < GemBoard::ROWS; ++row) {
        for (int col = 0; col < GemBoard::COLS; ++col) {
            const GemType gem = m_model->at(row, col);
            if (gem == Empty)
                continue;
            if (m_model->ice[row * 8 + col]) {
                m_shuffleMoves.append({row, col, row, col, 1});
                continue;
            }
            if (sources[gem + 6 * int(m_model->power[row * 8 + col])].isEmpty()) {
                pendingTargets.push_back({row, col});
                continue;
            }
            const CellPos from = sources[gem + 6 * int(m_model->power[row * 8 + col])].takeLast();
            used[from.row][from.col] = true;
            const qreal spin = ((row + col) % 2 == 0) ? 1.0 : -1.0;
            m_shuffleMoves.push_back({row, col, from.row, from.col, spin});
        }
    }
    if (!pendingTargets.isEmpty()) {
        QVector<CellPos> freeSources;
        for (const CellPos &c : oldCells)
            if (!used[c.row][c.col])
                freeSources.push_back(c);
        for (const CellPos &target : pendingTargets) {
            const CellPos from = freeSources.isEmpty() ? target : freeSources.takeLast();
            const qreal spin = ((target.row + target.col) % 2 == 0) ? 1.0 : -1.0;
            m_shuffleMoves.push_back({target.row, target.col, from.row, from.col, spin});
        }
    }
    m_shuffleProgress = 0.0;
    m_phase = Phase::Shuffling;
    if (manual)
        emit manualShuffle();
    m_shuffleTimeline->setCurrentTime(0);
    m_shuffleTimeline->start();
    update();
}

void BoardWidget::onShuffleFinished()
{
    m_shuffleMoves.clear();
    m_shuffleProgress = 1.0;
    m_phase = Phase::Idle;
    update();
    if (manual || capped) {
        manual = capped = false;
        emit turnFinished();
    }
    emit boardShuffled();
    emit boardIdle();
}

void BoardWidget::mousePressEvent(QMouseEvent *event)
{
    // 规定左键才有用
    QWidget::mousePressEvent(event);
    if (event->button() != Qt::LeftButton)
        return;
    // 任何动画/结算阶段或外部禁用输入时都不响应点击，避免交换、消除、下落播放到一半被插队
    if (!m_inputEnabled || m_phase != Phase::Idle || !allow())
        return;

    int row = -1, col = -1;
    suggestion = {};
    idle->start();
    dragging = false;
    if (!cellAt(event->position(), row, col) || m_model->ice[row * 8 + col]) {
        // 点在网格外（边框/角标）：取消选中
        setSelection(-1, -1);
        return;
    }

    press = event->position();
    dragging = true;
    if (m_selRow < 0) {
        // 当前没有选中：选中点到的这颗
        setSelection(row, col);
    } else if (row == m_selRow && col == m_selCol) {
        // 又点了一次同一颗：取消选中
        setSelection(-1, -1);
    } else if (qAbs(row - m_selRow) + qAbs(col - m_selCol) == 1) {
        // 与已选格上下左右相邻：先交换数据（动画期间数据已是最终状态），
        // 再播 200ms 动画让两颗宝石滑到对面格子；滑完在 onSwapFinished 里判断是否形成匹配
        exchange(m_selRow * 8 + m_selCol, row * 8 + col);
    } else {
        // 这个else中的内容主要是判断你点击第一颗后是不是点击相邻的进行交换
        // 如果你不是点击相邻的自然认为你不是在交换，而是选中一个新的
        setSelection(row, col);
    }
}

void BoardWidget::exchange(int i, int j) {
    dragging = false;
    if (!allow() || !m_inputEnabled || isBusy() || m_model->ice[i] || m_model->ice[j])
        return;
    suggestion = {};
    idle->stop();
    m_model->swapCells(i / 8, i % 8, j / 8, j % 8);
    setSelection(-1, -1);
    m_swapRevert = false;
    startSwapAnimation(i / 8, i % 8, j / 8, j % 8);
}
void BoardWidget::mouseMoveEvent(QMouseEvent *e) {
    int r, c;
    int i = cellAt(e->position(), r, c) ? 8 * r + c : -1;
    if (i != hover) {
        hover = i;
        update();
    }
}
void BoardWidget::leaveEvent(QEvent *) {
    hover = -1;
    update();
}
void BoardWidget::mouseReleaseEvent(QMouseEvent *e) {
    if (!dragging || e->button() != Qt::LeftButton)
        return;
    dragging = false;
    auto delta = e->position() - press;
    int r, c;
    if (!cellAt(press, r, c) || delta.manhattanLength() < width() * kGridPitch * .38)
        return;
    int i = 8 * r + c;
    if (abs(delta.x()) > abs(delta.y()))
        c += delta.x() > 0 ? 1 : -1;
    else
        r += delta.y() > 0 ? 1 : -1;
    if (r >= 0 && c >= 0 && r < 8 && c < 8 && rect().contains(e->pos()))
        exchange(i, 8 * r + c);
    else
        setSelection(-1, -1);
}
void BoardWidget::suggest() {
    if (isBusy() || !m_inputEnabled || !allow())
        return;
    suggestion = MatchEngine::hint(*m_model);
    setSelection(-1, -1);
    if (suggestion.from >= 0)
        m_pulse->start();
}
void BoardWidget::shuffleNow() {
    if (isBusy() || !m_inputEnabled || !allow())
        return;
    suggestion = {};
    setSelection(-1, -1);
    manual = true;
    startShufflePhase();
}
void BoardWidget::badge(QPainter &p, QRectF r, int i) {
    p.save();
    auto k = m_model->power[i];
    if (k != Power::None) {
        auto center = r.center();
        if (m_phase == Phase::Idle && m_pulse->state() == QTimeLine::Running) {
            p.setPen(QPen(QColor(255, 240, 163, 130), 2));
            qreal halo = r.width() * (.35 + .04 * std::sin(2 * kPi * m_pulse->currentValue()));
            p.drawEllipse(center, halo, halo);
        }
        qreal radius = r.width() * .27;
        if (m_phase == Phase::Falling && !wave.created.isEmpty())
            radius *= 1 + .22 * std::sin(kPi * m_fallProgress);
        p.setBrush(QColor("#302337"));
        p.setPen(QPen(Qt::white, contrast ? 3 : 1.5));
        p.drawEllipse(center, radius, radius);
        if (k == Power::Rainbow) {
            for (int n = 0; n < 6; n++) {
                p.setPen(QPen(paletteGems[n], radius * .34));
                p.drawArc(
                    QRectF(center - QPointF(radius * .7, radius * .7), QSizeF(radius * 1.4, radius * 1.4)),
                    960 * n, 960);
            }
        } else if (k == Power::Bomb) {
            p.setBrush(QColor("#ffbf4f"));
            p.drawEllipse(center, radius * .55, radius * .55);
            p.drawLine(center, center + QPointF(6, -8));
        } else {
            auto v = k == Power::Row ? QPointF(1, 0) : QPointF(0, 1);
            p.setPen(QPen(Qt::white, 3));
            p.drawLine(center - v * radius, center + v * radius);
        }
    }
    if (m_model->ice[i]) {
        p.setPen(QPen(QColor(contrast ? "#13436a" : "#4d99bc"), contrast ? 3 : 2));
        p.setBrush(QColor(165, 225, 255, 98));
        p.drawRoundedRect(r, 5, 5);
        p.setPen(QPen(Qt::white, 2));
        p.drawLine(r.topLeft() + QPointF(4, 16), r.topLeft() + QPointF(16, 4));
        p.setBrush(Qt::NoBrush);
        if (m_model->ice[i] == 2)
            p.drawRoundedRect(r.adjusted(4, 4, -4, -4), 4, 4);
    }
    p.restore();
}

void BoardWidget::hideEvent(QHideEvent *) {
    idle->stop();
    m_pulse->stop();
    dragging = false;
}
void BoardWidget::showEvent(QShowEvent *) {
    if (m_inputEnabled)
        idle->start();
}
