#ifndef CASUALPAGE_H
#define CASUALPAGE_H

#include "basiclayout.h"
#include "gemboard.h"

class PlayTools;
struct Snapshot;
class BoardWidget;
class ConfirmDialog;
class QLabel;
class QTimer;

// 休闲模式页：从 ModePage 点击"休闲模式"直接进入，不经过关卡选择页；
// 无步数限制、无时间限制、不判定胜负，也不写 progress.json；
// 只累计并展示分数：每轮消除的 scored 分数累加进实际消除得分，显示在棋盘上方石牌正中；
// 死局自动洗牌照常（不扣步数、不扣分的规则在棋盘控件里）；左上角返回弹退出确认，确认后由 Widget 切回 ModePage。
class CasualPage : public BasicLayout
{
    Q_OBJECT

public:
    explicit CasualPage(QWidget *parent = nullptr);
    void startGame(); // 生成新棋盘并把分数清零（从 ModePage 点击休闲模式进入时调用）

    void restoreGame(const Snapshot &s);
signals:
    void savedGame();
    void backClicked(); // 确认退出后由 Widget 切回 ModePage

private:
    PlayTools *tools=nullptr;
    void updateHud();
    void showShuffleToast(); // 死局自动洗牌完成后在棋盘中央弹 ~1.2 秒"棋盘已重新排列"

    GemBoard m_board;                      // 棋盘数据模型
    BoardWidget *m_boardWidget = nullptr;  // 棋盘绘制与交互控件
    QWidget *m_banner = nullptr;           // 顶部横幅（casualpage.cpp 里的 Banner：背景素材 + "休闲模式"文字）
    QWidget *m_hud = nullptr;              // 棋盘上方信息板（casualpage.cpp 里的 ScorePlate：石牌背景 + "分数 N"）
    QLabel *m_shuffleToast = nullptr;      // 洗牌提示浮层（挂在棋盘控件上，盖在棋盘中央）
    QTimer *m_toastTimer = nullptr;        // 提示浮层自动隐藏定时器（1.2 秒单次）
    int m_score = 0;                       // 当前实际消除得分（基础分 + 连击奖励，累加自每轮 scored）
    ConfirmDialog *m_exitDialog = nullptr; // 点返回按钮时弹出的退出确认弹窗
};
#endif // CASUALPAGE_H
