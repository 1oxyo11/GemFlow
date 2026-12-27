#ifndef STARTPAGE_H
#define STARTPAGE_H

#include "basiclayout.h"

// 开始页：游戏标题 + "开始游戏"按钮，点击后由 Widget 切换到 ModePage
// 注意：wingdi.h（windows.h 会带进来）里有个 GDI 函数也叫 StartPage，
// 所以不要在任何包含 windows.h 的 .cpp 里 include 本头文件，否则 StartPage 会被当成函数
class StartPage : public BasicLayout
{
    Q_OBJECT

public:
    explicit StartPage(QWidget *parent = nullptr);

    void refresh();
  signals:
    void resumeClicked(int mode);
    void startClicked();
    void settingsClicked();
};
#endif // STARTPAGE_H
