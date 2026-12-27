#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>

class QStackedWidget;

// 顶层窗口：只负责无边框/透明/阴影边距这些窗口外框，以及用 QStackedWidget 管理页面切换；
// 卡片、顶栏圆点、拖动条等每页共用的布局都在 BasicLayout 里
class Widget : public QWidget
{
    Q_OBJECT

public:
    explicit Widget(QWidget *parent = nullptr);
    ~Widget() override;

protected:
  void resizeEvent(QResizeEvent *event) override;
  void showEvent(QShowEvent *event) override;
  void changeEvent(QEvent *event) override;

private:
  class QSizeGrip *grip = nullptr;
  QStackedWidget *m_stack = nullptr; // 多页面容器
};
#endif // WIDGET_H
