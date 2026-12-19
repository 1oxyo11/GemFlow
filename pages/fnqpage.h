#ifndef FNQPAGE_H
#define FNQPAGE_H

#include "basiclayout.h"

// 规则说明页：从 ModePage 点击 "?" 按钮跳转过来，内容区是游戏规则文字（参考设计文稿 v4.0）
class FnqPage : public BasicLayout
{
    Q_OBJECT

public:
    explicit FnqPage(QWidget *parent = nullptr);

signals:
    void backClicked();
};
#endif // FNQPAGE_H
