#ifndef BASICLAYOUT_H
#define BASICLAYOUT_H

#include <QWidget>
#include <QPoint>
#include <QSize>
#include <QPixmap>

class QVBoxLayout;
class QPushButton;

// 卡片容器：圆角矩形（默认 10px，最大化时可改成 0）裁切，白底兜底，再铺满背景插画 :/ui/card_bg.png。
// 插画按"保持比例铺满卡片"（cover）方式随卡片尺寸缩放：原图 756x1344 与卡片 450x800 同为 9:16，
// 默认尺寸下正好整张显示无裁剪无变形；窗口大小不变，图片顺应窗口大小变化
class CardWidget : public QWidget
{
    Q_OBJECT

public:
    explicit CardWidget(QWidget *parent = nullptr);
    void setCornerRadius(int radius);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QPixmap m_bg;      // 背景插画（原图分辨率，绘制时由 painter 缩放到卡片大小）
    int m_radius = 10; // 圆角半径
};

// 所有页面共用的底层布局：四周阴影透明边距 + 带背景插画的圆角卡片(card) + 顶栏红黄圆点 + 30px 拖动条和黑色分界线 + content 内容区。
// 子类页面（StartPage / ModePage / 后续游戏页）只需要在构造函数里往 m_contentLayout 添加自己的内容控件，
// 其余窗口外观、拖动、按钮功能全部复用这里。
// 注意：页面本身是嵌在顶层窗口 QStackedWidget 里的子控件，操作窗口要用 window() 取真正的顶层窗口。
class BasicLayout : public QWidget
{
    Q_OBJECT

public:
    // 是否显示绿色最大化/还原按钮；置为 true 即开启（卡片圆角自动压平逻辑在 Widget::changeEvent 里）
    static constexpr bool kEnableMaximize = false;
    // 窗口最上面可拖动区域的高度（px）
    static constexpr int kDragBarHeight = 30;
    // 窗口四周留给阴影的透明边距（px），卡片本身尺寸不变
    static constexpr int kShadowMargin = 30;

    explicit BasicLayout(QWidget *parent = nullptr);

    // 全局 UI 字体 family 名（assets 里第一个字体 ClawdMono-Bold，首次调用时注册，全程序共用）
    static QString uiFontFamily();

    // 平台相关窗口处理（Win32 DWM，实现集中在 basiclayout.cpp）：
    // wingdi.h 里有个 GDI 函数也叫 StartPage，会把页面类 StartPage 顶掉，
    // 所以包含 windows.h 的代码只放在 basiclayout.cpp，页面/顶层窗口都不直接 include windows.h
    static void removeSystemBorder(WId windowId); // 去掉 Win11 自带的 1px 系统边框（设一次即可）
    static void disableDwmShadow(WId windowId);   // 关掉 DWM 圆角/阴影，阴影改用卡片的 QGraphicsDropShadowEffect

    // 美术字图片按钮（开始/模式/返回/弹窗的确定取消）：图片自带文字，按钮不设文字、透明底、固定尺寸，按下时图标下移 2px 作反馈。
    // 默认 300x68，与 assets/ui 下 898x202 的美术图等比；confirmdialog 也复用这个工厂
    static QPushButton *makeArtButton(const QString &iconPath, const QSize &size = QSize(300, 68));

protected:
    QVBoxLayout *m_contentLayout = nullptr; // 内容区布局：子类页面的界面元素加在这里

    // 给当前页追加专属样式（写进 content 的样式表）。
    // 不能写在页面自己的 setStyleSheet 里：Qt 级联是"离控件越近的样式表优先级越高，不看选择器权重"，
    // 页面上写的 #startBtn 会被 content 自己更近的通用 QPushButton 规则压掉
    void appendContentStyle(const QString &css);

    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    QPoint m_dragOffset; // 按下时鼠标相对窗口左上角的偏移，空点表示没在拖动
    QWidget *m_content = nullptr; // 内容区容器，content 样式表的宿主
    QString m_contentBaseStyle;   // content 的基础样式（BasicLayout 提供），页面专属样式追加在它后面
};
#endif // BASICLAYOUT_H
