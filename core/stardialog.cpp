#include "art.h"
#include <QTimer>
#include "stardialog.h"
#include "basiclayout.h"

#include <QEvent>
#include <QLabel>
#include <QPainter>
#include <QPushButton>

namespace {
constexpr int kFrameW = 384; // 竖版边框逻辑宽度（素材 864 宽 / 2.25 倍密度）
constexpr int kFrameH = 512; // 竖版边框逻辑高度（素材 1152 高 / 2.25 倍密度）
constexpr qreal kFrameDpr = 2.25;
constexpr int kCornerRadius = 10; // 与 BasicLayout 卡片圆角一致，遮罩圆角对齐卡片
} // namespace

StarDialog::StarDialog(QWidget *parent) : QWidget(parent) {
    const char *const paths[3] = {":/ui/result_1star.png", ":/ui/result_2star.png", ":/ui/result_3star.png"};
    for (int i = 0; i < 3; ++i) {
        m_starPix[i] = Art::pix(QString::fromLatin1(paths[i]));
        m_starPix[i].setDevicePixelRatio(kFrameDpr);
    }

    // 弹窗不在 BasicLayout 的 content 容器里，吃不到 content 的通用样式，文字样式全部单独设
    // 注意系统深色模式下 QLabel 默认白字，在浅色边框上会看不见，字体与全程序统一
    const QString family = BasicLayout::uiFontFamily();

    m_title = new QLabel(this);
    m_title->setObjectName("starDialogTitle");
    m_title->setAlignment(Qt::AlignCenter);
    m_title->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_title->setStyleSheet(QString("color: #2b2b2b; font-family: '%1'; font-size: 26px;").arg(family));

    m_scoreCaption = new QLabel(QStringLiteral("最终得分"), this);
    m_scoreCaption->setObjectName("starDialogCaption");
    m_scoreCaption->setAlignment(Qt::AlignCenter);
    m_scoreCaption->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_scoreCaption->setStyleSheet(QString("color: #4a4a4a; font-family: '%1'; font-size: 18px;").arg(family));

    m_scoreValue = new QLabel(this);
    m_scoreValue->setObjectName("starDialogScore");
    m_scoreValue->setAlignment(Qt::AlignCenter);
    m_scoreValue->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_scoreValue->setStyleSheet(QString("color: #2b2b2b; font-family: '%1'; font-size: 44px;").arg(family));

    m_detail = new QLabel(this);
    m_detail->setObjectName("starDialogDetail");
    m_detail->setAlignment(Qt::AlignCenter);
    m_detail->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_detail->setStyleSheet(QString("color: #2b2b2b; font-family: '%1'; font-size: 18px;").arg(family));

    back = new QPushButton(this);
    Art::styleAction(back, "返回选关", false);
    connect(back, &QPushButton::clicked, this, [this] {
        hide();
        emit returnRequested();
    });
    m_confirmBtn = new QPushButton(this);
    Art::styleAction(m_confirmBtn, "下一关", true);
    m_confirmBtn->setParent(this); // makeArtButton 不带父对象；本弹窗不用布局而是手动摆位置，必须显式挂进来
    m_confirmBtn->setObjectName("starDialogConfirmBtn");
    connect(m_confirmBtn, &QPushButton::clicked, this, [this]() {
        hide();
        emit confirmed();
    });

    if (parent)
        parent->installEventFilter(this); // 父页面尺寸变化时跟着重排
    hide();
}

void StarDialog::setFinal(bool last) {
    back->setHidden(last);
    m_confirmBtn->setText(last ? "返回选关" : "下一关");
}
void StarDialog::showResult(const QString &title, int stars, int finalScore, int actualScore, int bonus,
                            const QString &bonusLabel) {
    m_stars = 1;
    auto timer = findChild<QTimer *>("stars");
    if (!timer) {
        timer = new QTimer(this);
        timer->setObjectName("stars");
    }
    timer->stop();
    timer->disconnect();
    connect(timer, &QTimer::timeout, this, [this, timer, stars] {
        if (!isVisible() || m_stars >= qMin(stars, 3)) {
            timer->stop();
            return;
        }
        ++m_stars;
        update();
    });
    if (stars > 1)
        timer->start(260); // 通关按规则至少 1 星，这里再兜个底
    m_title->setText(title);
    m_scoreValue->setText(QString::number(finalScore));
    m_detail->setText(QStringLiteral("消除得分 %1\n%2 +%3").arg(actualScore).arg(bonusLabel).arg(bonus));
    updateLayout();
    show();
    raise();
}

QRect StarDialog::frameRect() const {
    QSize size =
        QSize(kFrameW, kFrameH).scaled(qMin(width(), kFrameW), qMin(height(), kFrameH), Qt::KeepAspectRatio);
    return QRect((width() - size.width()) / 2, (height() - size.height()) / 2, size.width(), size.height());
}

void StarDialog::updateLayout() {
    QWidget *p = parentWidget();
    if (!p)
        return;
    // 遮罩正好铺满白色卡片（四周 kShadowMargin 是透明阴影边距，不盖），圆角和卡片一样 10px
    const int m = BasicLayout::kShadowMargin;
    setGeometry(m, m, p->width() - 2 * m, p->height() - 2 * m);
    // 子控件按竖版边框内的位置摆放（各比例按素材量出）：
    // 顶部翼牌白区约 x 24%~76%、y 11.5%~20%；星星占到 y≈47%；下方 49%~90% 是整片空白区
    const QRect fr = frameRect();
    auto rectAt = [&fr](qreal x, qreal y, qreal w, qreal h) {
        return QRect(fr.x() + qRound(fr.width() * x), fr.y() + qRound(fr.height() * y),
                     qRound(fr.width() * w), qRound(fr.height() * h));
    };
    m_title->setGeometry(rectAt(0.25, 0.115, 0.50, 0.085));
    m_scoreCaption->setGeometry(rectAt(0.15, 0.515, 0.70, 0.06));
    m_scoreValue->setGeometry(rectAt(0.15, 0.575, 0.70, 0.11));
    m_detail->setGeometry(rectAt(0.15, 0.70, 0.70, 0.10));
    int y = fr.y() + qRound(fr.height() * .815);
    back->move(fr.center().x() - 108, y);
    m_confirmBtn->move(fr.center().x() + (back->isHidden() ? -52 : 4), y);
}

void StarDialog::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    // 半透明黑色遮罩，盖住整张卡片但保留圆角（四角透明不露黑）
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 110));
    painter.drawRoundedRect(rect(), kCornerRadius, kCornerRadius);
    // 竖版结算边框：按星数选 1/2/3 星素材；源矩形取整张图，按逻辑坐标映射到 384x512
    const QPixmap &pix = m_starPix[m_stars - 1];
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.drawPixmap(QRectF(frameRect()), pix, QRectF(pix.rect()));
}

void StarDialog::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    updateLayout();
    raise(); // 保证盖在页面所有兄弟控件（棋盘、返回按钮）上面
}

bool StarDialog::eventFilter(QObject *watched, QEvent *event) {
    if (watched == parentWidget() && event->type() == QEvent::Resize && isVisible())
        updateLayout();
    return QWidget::eventFilter(watched, event);
}
