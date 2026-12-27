#include "art.h"
#include "confirmdialog.h"
#include "basiclayout.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>

// 关于这个文件，是一个用来复用的弹窗，任何的游戏弹窗基本都使用此布局
// 但是下面给写死了，就是这个素材变成横的了，原本打算在某些特殊的情况
// 用来竖着写内容的，但是目前没有碰到这个情况，写死也就无妨了。

namespace {
constexpr int kFrameW = 384; // 横向边框逻辑宽度（素材 1152 宽 / 3 倍密度）
constexpr int kFrameH = 282; // 横向边框逻辑高度（素材 846 高 / 3 倍密度）
// 边框内圈可写区域的边距比例（按素材上内框线的位置量出来的）：不动素材本身，只把内容放进内圈里
constexpr qreal kInnerLeft = 0.093;
constexpr qreal kInnerRight = 0.086;
constexpr qreal kInnerTop = 0.121;
constexpr qreal kInnerBottom = 0.121;
constexpr int kInnerPad = 6; // 内框线再往里收一点，文字和按钮不贴着装饰线
constexpr int kCornerRadius = 10; // 与 BasicLayout 卡片圆角一致，遮罩圆角对齐卡片
}

ConfirmDialog::ConfirmDialog(QWidget *parent)
    : QWidget(parent)
{
    m_framePix = Art::pix(":/ui/dialog_frame.png");
    m_framePix.setDevicePixelRatio(3.0);

    m_content = new QWidget(this);

    m_message = new QLabel(m_content);
    m_message->setObjectName("dialogMessage");
    m_message->setAlignment(Qt::AlignCenter);
    m_message->setWordWrap(true);
    // 弹窗不在 BasicLayout 的 content 容器里，吃不到 content 的通用样式，文字样式单独设
    // 注意系统深色模式下 QLabel 默认白字，白卡片上会看不见，字体与全程序统一
    m_message->setStyleSheet(QString("color: #2b2b2b; font-family: '%1'; font-size: 18px;")
                                 .arg(BasicLayout::uiFontFamily()));

    m_confirmBtn = BasicLayout::makeArtButton(":/ui/confirm_btn.png", QSize(142, 32));
    m_confirmBtn->setObjectName("dialogConfirmBtn");
    m_cancelBtn = BasicLayout::makeArtButton(":/ui/cancel_btn.png", QSize(142, 32));
    m_cancelBtn->setObjectName("dialogCancelBtn");
    connect(m_confirmBtn, &QPushButton::clicked, this, [this]() {
        hide();
        emit confirmed();
    });
    connect(m_cancelBtn, &QPushButton::clicked, this, [this]() {
        hide();
        emit canceled();
    });

    QHBoxLayout *btnRow = new QHBoxLayout();
    btnRow->setSpacing(14);
    btnRow->addStretch(1);
    btnRow->addWidget(m_confirmBtn);
    btnRow->addWidget(m_cancelBtn);
    btnRow->addStretch(1);

    // 内容在内圈里垂直居中：上面是提示文字，下面是确定/取消按钮
    QVBoxLayout *contentLayout = new QVBoxLayout(m_content);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(0);
    contentLayout->addStretch(1);
    contentLayout->addWidget(m_message);
    contentLayout->addSpacing(14);
    contentLayout->addLayout(btnRow);
    contentLayout->addStretch(1);

    if (parent)
        parent->installEventFilter(this); // 父页面尺寸变化时跟着重排
    hide();
}

void ConfirmDialog::showMessage(const QString &message)
{
    m_message->setText(message);
    updateLayout();
    show();
    raise();
}

void ConfirmDialog::setConfirmButton(const QString &iconPath)
{
    if (iconPath.isEmpty()) {
        m_confirmBtn->hide();
        return;
    }
    m_confirmBtn->setIcon(QIcon(Art::pix(iconPath)));
    m_confirmBtn->show();
}

void ConfirmDialog::setCancelButton(const QString &iconPath)
{
    if (iconPath.isEmpty()) {
        m_cancelBtn->hide();
        return;
    }
    m_cancelBtn->setIcon(QIcon(Art::pix(iconPath)));
    m_cancelBtn->show();
}

QRect ConfirmDialog::frameRect() const
{
    QSize size =
        QSize(kFrameW, kFrameH).scaled(qMin(width(), kFrameW), qMin(height(), kFrameH), Qt::KeepAspectRatio);
    return QRect((width() - size.width()) / 2, (height() - size.height()) / 2, size.width(), size.height());
}

void ConfirmDialog::updateLayout()
{
    QWidget *p = parentWidget();
    if (!p)
        return;
    // 遮罩正好铺满白色卡片：页面四周 kShadowMargin 是透明阴影边距，不盖；圆角和卡片一样 10px
    const int m = BasicLayout::kShadowMargin;
    setGeometry(m, m, p->width() - 2 * m, p->height() - 2 * m);
    // 内容容器对齐边框内圈，再往里收 kInnerPad
    const QRect fr = frameRect();
    m_content->setGeometry(QRect(
        fr.x() + qRound(fr.width() * kInnerLeft) + kInnerPad,
        fr.y() + qRound(fr.height() * kInnerTop) + kInnerPad,
        fr.width() - qRound(fr.width() * kInnerLeft) - qRound(fr.width() * kInnerRight) - 2 * kInnerPad,
        fr.height() - qRound(fr.height() * kInnerTop) - qRound(fr.height() * kInnerBottom) - 2 * kInnerPad));
}

void ConfirmDialog::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    // 半透明黑色遮罩，盖住整张卡片但保留圆角（四角透明不露黑）
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 110));
    painter.drawRoundedRect(rect(), kCornerRadius, kCornerRadius);
    // 横向手绘边框当弹窗面板；素材 3 倍密度，源矩形取整张图，按逻辑坐标映射到 384x282
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.drawPixmap(QRectF(frameRect()), m_framePix, QRectF(m_framePix.rect()));
}

void ConfirmDialog::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    updateLayout();
    raise(); // 保证盖在页面所有兄弟控件（棋盘、返回按钮）上面
}

bool ConfirmDialog::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == parentWidget() && event->type() == QEvent::Resize && isVisible())
        updateLayout();
    return QWidget::eventFilter(watched, event);
}

void ConfirmDialog::useRetryActions() {
    Art::styleAction(m_confirmBtn, "再试一次", true);
    Art::styleAction(m_cancelBtn, "返回选关", false);
    // 让失败操作与正文分开，避免紧贴分数。
    auto layout = static_cast<QVBoxLayout *>(m_content->layout());
    layout->setStretch(0, 3);
    layout->setStretch(layout->count() - 1, 1);
}
