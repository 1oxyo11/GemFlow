#ifndef MODEPAGE_H
#define MODEPAGE_H

#include "basiclayout.h"

// 模式选择页：从 StartPage 点击开始游戏后跳转过来
class ModePage : public BasicLayout
{
    Q_OBJECT

public:
    explicit ModePage(QWidget *parent = nullptr);

signals:
  void homeClicked();
  void fnqClicked();    // 点击 "?" 按钮，由 Widget 切换到 FnqPage
  void movesClicked();  // 点击"步数模式"按钮，由 Widget 切换到 LevelPage（步数模式关卡选择）
  void timedClicked();  // 点击"限时模式"按钮，由 Widget 切换到 LevelPage（限时模式关卡选择）
  void casualClicked(); // 点击"休闲模式"按钮，由 Widget 直接切到 CasualPage（不经过关卡选择）
};
#endif // MODEPAGE_H
