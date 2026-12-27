#include "art.h"
#include "basiclayout.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QIcon>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QFontDatabase>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <windows.h>
#include <dwmapi.h>

#ifndef DWMWA_BORDER_COLOR
#define DWMWA_BORDER_COLOR 34
#endif
#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif

CardWidget::CardWidget(QWidget *parent)
    : QWidget(parent)
{
    m_bg.load(QStringLiteral(":/ui/card_bg.png"));
}

void CardWidget::setCornerRadius(int radius)
{
    m_radius = radius;
    update();
}

void CardWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    // 圆角裁剪：卡片四个角按圆角裁掉（窗口是半透明的，不裁会露出直角底）
    QPainterPath clip;
    clip.addRoundedRect(QRectF(rect()), m_radius, m_radius);
    painter.setClipPath(clip);
    // 白底兜底：插件资源没加载出来时至少还是原来的白卡片
    painter.fillRect(rect(), Qt::white);
    if (m_bg.isNull())
        return;
    // 保持原图比例铺满卡片（cover）：取宽高缩放比例中较大者，多出来的部分从中间对称裁掉。
    // 彩色插画 与默认卡片 450x800 同为 9:16，所以默认尺寸下源矩形就是整张图，无裁剪无拉伸变形
    const qreal scale = qMax(width() / qreal(m_bg.width()), height() / qreal(m_bg.height()));
    const qreal srcW = width() / scale;
    const qreal srcH = height() / scale;
    const QRectF src((m_bg.width() - srcW) / 2.0, (m_bg.height() - srcH) / 2.0, srcW, srcH);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.drawPixmap(QRectF(rect()), m_bg, src);
}

BasicLayout::BasicLayout(QWidget *parent)
    : QWidget(parent)
{
    // 注意：开启 WA_TranslucentBackground 后，顶层窗口自身背景的绘制会被跳过，
    // 直接给顶层窗口设 background-color 时 alpha 设成什么都不显示（看起来永远全透明）。
    // 正确做法是把背景放到一个铺满页面的子容器(card)上，由 CardWidget 画圆角 + 背景插画
    CardWidget *card = new CardWidget(this);
    card->setObjectName("card");

    // 负责总体的布局：四周留出 kShadowMargin 的透明边距给阴影
    QVBoxLayout *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(kShadowMargin,kShadowMargin,kShadowMargin,kShadowMargin);
    outerLayout->addWidget(card);

    // macOS 风格软阴影：卡片挂一个模糊阴影，画在四周的透明边距里
    // DWM 原生阴影已被 Widget::showEvent 里的 DONOTROUND 关掉，这里的阴影完全由 Qt 绘制
    QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect(card);
    shadow->setBlurRadius(40);          // 模糊半径，阴影向外的扩散约 blur/2
    shadow->setOffset(0, 8);            // 整体略微下移，上半部更淡，更像 macOS
    shadow->setColor(QColor(0, 0, 0, 140));
    card->setGraphicsEffect(shadow);

    // card 内部是纵向结构：最上面 kDragBarHeight(30)px 的拖动条（含顶栏按钮）+ 黑色分界线 + 内容区
    QVBoxLayout *mainLayout = new QVBoxLayout(card);
    mainLayout->setContentsMargins(0,0,0,0);
    mainLayout->setSpacing(0);

    // ==============================================================================================
    //
    // 顶部按钮栏：macOS 风格的红、黄圆点（关、最小化）；kEnableMaximize 为 true 时多一个绿点（最大化/还原）
    // 最大化按钮的设计主要是考虑到当前项目的需求。
    // 页面是顶层窗口里的子控件，所以用 window() 操作真正的顶层窗口
    QHBoxLayout *topBarLayout = new QHBoxLayout();
    topBarLayout->setContentsMargins(15,8,15,8); // 8 + 14 + 8 = 30，正好撑满拖动条高度
    topBarLayout->setSpacing(8);
    auto makeDot = [](const QString &color, const QString &hoverColor) {
        QPushButton *btn = new QPushButton();
        btn->setFixedSize(14,14);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setStyleSheet(QString("QPushButton{background-color:%1;border:none;border-radius:7px;}"
                                   "QPushButton:hover{background-color:%2;}").arg(color, hoverColor));
        return btn;
    };
    QPushButton *btnClose = makeDot("#ff5f57", "#e0443e");
    QPushButton *btnMin   = makeDot("#febc2e", "#dea123");
    // 信号与槽的绑定
    connect(btnClose,&QPushButton::clicked,this,[this](){ window()->close(); });
    connect(btnMin,&QPushButton::clicked,this,[this](){ window()->showMinimized(); });

    topBarLayout->addWidget(btnClose);
    topBarLayout->addWidget(btnMin);
    if (kEnableMaximize) {
        QPushButton *btnMax = makeDot("#28c840", "#1aab29");
        connect(btnMax,&QPushButton::clicked,this,[this](){
            if(window()->isMaximized()) window()->showNormal(); else window()->showMaximized();
        });
        topBarLayout->addWidget(btnMax);
    }
    topBarLayout->addStretch();

    // 顶栏放进 card 的纵向布局，否则 topBarLayout 没有父布局，按钮不会显示
    mainLayout->addLayout(topBarLayout);

    // 拖动区下沿的黑色分界线，标出最上面 30px 是可拖动区域
    QFrame *dragLine = new QFrame();
    dragLine->setFixedHeight(1);
    dragLine->setStyleSheet("background-color: #b98649; border: none;");
    mainLayout->addWidget(dragLine);
    // ==============================================================================================

    // 内容区：子类页面往 m_contentLayout 里加控件。
    // 注意：系统是深色模式时默认文字颜色是白色，白卡片上会看不见，和之前顶栏按钮同一个坑，
    // 所以内容区的控件在 content 这层统一显式给样式；样式表只向下作用于 content 的子控件，不影响顶栏圆点
    // 字体也在这里统一指定（所有页面共用同一 family），页面标题统一用 objectName "pageTitle"
    m_content = new QWidget();
    m_content->setObjectName("content");
    m_contentBaseStyle = QString("QLabel { color: #2b2b2b; font-family: '%1'; }"
                                 "#pageTitle { color:#174956;font-size:34px;font-weight:bold; }"
                                 "QPushButton { background-color: #fff2d2; color: #422734; border: 1px solid "
                                 "#c69452; border-radius: 8px; padding: 8px 18px;"
                                 "              font-family: '%1'; font-size: 16px; }"
                                 "QPushButton:hover { background-color: #ffe7aa; }"
                                 "QPushButton:pressed { background-color: #e3b577; }")
                             .arg(uiFontFamily());
    m_content->setStyleSheet(m_contentBaseStyle);
    m_contentLayout = new QVBoxLayout(m_content);
    m_contentLayout->setContentsMargins(15,10,15,15);
    m_contentLayout->setSpacing(12);
    mainLayout->addWidget(m_content, 1);
}

void BasicLayout::appendContentStyle(const QString &css)
{
    m_content->setStyleSheet(m_contentBaseStyle + css);
}

QPushButton *BasicLayout::makeArtButton(const QString &iconPath, const QSize &size)
{
    QPushButton *btn = new QPushButton();
    btn->setCursor(Qt::PointingHandCursor);
    btn->setIcon(QIcon(Art::pix(iconPath)));
    btn->setIconSize(size);
    btn->setFixedSize(size);
    // 自身样式表覆盖 content 通用 QPushButton 的灰底和 padding。
    // 必须带 QPushButton 选择器：裸声明和伪状态规则混写时 background 不生效，会露出通用灰底
    btn->setStyleSheet("QPushButton { background: transparent; border:none; padding: 0px; }"
                       "QPushButton:focus { border: 1px solid #288082; } QPushButton:hover { background: "
                       "rgba(255,224,156,90); } QPushButton:pressed { padding-top: 2px; }");
    return btn;
}

QString BasicLayout::uiFontFamily()
{
    // 全局只注册一次：assets 里的第一个字体 ClawdMono-Bold（爪迹等宽 Bold），所有页面统一用它
    static const QString family = [] {
        int fontId = QFontDatabase::addApplicationFont(":/fonts/ClawdMono-Bold.ttf");
        return QFontDatabase::applicationFontFamilies(fontId).value(0);
    }();
    return family;
}

void BasicLayout::removeSystemBorder(WId windowId)
{
    DWORD noBorder = 0xFFFFFFFE; // DWMWA_COLOR_NONE
    DwmSetWindowAttribute((HWND)windowId, DWMWA_BORDER_COLOR, &noBorder, sizeof(noBorder));
}

void BasicLayout::disableDwmShadow(WId windowId)
{
    // Qt 在 show() 时才给窗口设 CORNER_PREFERENCE=ROUND，DWM 会因此画阴影；
    // 必须在 show 之后覆盖成 DONOTROUND（放构造函数里会被 Qt 盖回去）
    int cornerPref = 1; // DWMWCP_DONOTROUND
    DwmSetWindowAttribute((HWND)windowId, DWMWA_WINDOW_CORNER_PREFERENCE, &cornerPref, sizeof(cornerPref));
}

// 这一块主要是负责我们窗口拖动的逻辑
// 拖动窗口：只有卡片最上面 kDragBarHeight(30)px 内（窗口坐标从 kShadowMargin 开始算）按下左键才生效；
// 按在圆点按钮上时事件被按钮吃掉，不会走到这里
void BasicLayout::mousePressEvent(QMouseEvent *event)
{
    const qreal y = event->position().y();
    if (event->button() == Qt::LeftButton && y >= kShadowMargin && y < kShadowMargin + kDragBarHeight && !window()->isMaximized())
        m_dragOffset = event->globalPosition().toPoint() - window()->frameGeometry().topLeft();
    else
        m_dragOffset = QPoint();
    QWidget::mousePressEvent(event);
}

void BasicLayout::mouseMoveEvent(QMouseEvent *event)
{
    if ((event->buttons() & Qt::LeftButton) && !m_dragOffset.isNull())
        window()->move(event->globalPosition().toPoint() - m_dragOffset);
    QWidget::mouseMoveEvent(event);
}

void BasicLayout::mouseReleaseEvent(QMouseEvent *event)
{
    m_dragOffset = QPoint();
    QWidget::mouseReleaseEvent(event);
}
