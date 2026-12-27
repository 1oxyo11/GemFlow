#ifndef LEVELPAGE_H
#define LEVELPAGE_H

#include "basiclayout.h"
#include "progressstore.h"
#include <QVector>

class LevelButton;
class QLabel;
class QShowEvent;

// 关卡选择页：模式选择 → 关卡选择 → 棋盘（步数模式进 MovesPage，限时模式进 TimedPage）。
// 内容区顶部是"关卡"手绘标题图，中间 3 列 × 2 行关卡圆盘（未解锁显示锁头，已解锁显示关卡数字），底部返回按钮回 ModePage。
// 两种模式共用本页，靠 setMode 切换进度表：步数模式看 progress.json 的 levels，限时模式看 timedLevels，解锁互不影响；
// 每次显示本页都会重新读文件，通关回来立刻看到新解锁的关卡
class LevelPage : public BasicLayout
{
    Q_OBJECT

public:
    explicit LevelPage(QWidget *parent = nullptr);
    void setMode(ProgressStore::Mode mode); // 切换模式（决定读哪一节进度、选关后进哪个游戏页）
    ProgressStore::Mode mode() const;

signals:
    void levelSelected(int level); // 点击已解锁关卡，由 Widget 按当前模式切换到 MovesPage 或 TimedPage
    void backClicked();            // 点击底部返回按钮，由 Widget 切回 ModePage

protected:
    void showEvent(QShowEvent *event) override; // 每次显示时重读进度并刷新各关锁定状态

private:
  QLabel *modeLabel;
  void refreshLevels(); // 按 ProgressStore 当前模式的解锁状态逐个刷新圆盘（锁头 <-> 数字圆盘）

  ProgressStore::Mode m_mode = ProgressStore::Mode::Moves; // 当前模式，默认步数模式
  QVector<LevelButton *> m_levelButtons;                   // 6 个关卡圆盘按钮，下标 0~5 对应第 1~6 关
};
#endif // LEVELPAGE_H
