#ifndef SETTINGSPAGE_H
#define SETTINGSPAGE_H

#include "basiclayout.h"

// 设置页：从 StartPage 点击设置图标后跳转过来；内容区暂保持空白，仅底部有返回按钮
class SettingsPage : public BasicLayout
{
    Q_OBJECT

public:
    explicit SettingsPage(QWidget *parent = nullptr);

signals:
    void backClicked(); // 点击返回按钮，由 Widget 切回 StartPage
};
#endif // SETTINGSPAGE_H
