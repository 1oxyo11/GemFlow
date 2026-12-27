#ifndef MOVESPAGE_H
#define MOVESPAGE_H

#include "basiclayout.h"
#include "gemboard.h"

class PlayTools;
struct Snapshot;
class BoardWidget;
class ConfirmDialog;
class QLabel;
class QTimer;
class StarDialog;
struct SettleResult;

// 步数模式页：从 LevelPage 选择关卡后跳转过来；左上角并排 32x32 返回/暂停两个圆盘图标
// （返回弹退出确认弹窗；暂停点击后图标变播放并弹"游戏暂停中"弹窗，点"继续"后图标恢复暂停），
// 内容区顶部是带关卡文字的横幅，其下是石牌背景的步数/分数/目标分信息板（紧贴棋盘上方），
// 内容区居中显示 8x8 棋盘（支持选中、相邻交换、匹配消除、下落补充与级联）。
// 对局规则：有效交换扣 1 步、无效交换不扣；消除按 ScoreManager 计分（基础分 × 连击倍率，级联每轮倍率递增）。
// 一次交换的级联播完后判定：实际得分达到本关目标分即通关（剩余步数 ×100 作为奖励，最终得分评 0~3 星），
// 通关同时把进度写进本地 progress.json 解锁下一关；未达标但还有步数就继续，步数用尽仍未达标判失败；
// 通关结算用竖版星级弹窗（按星数换 1/2/3 星边框图），失败用横向确认弹窗；
// 结算弹窗点"确定"由 Widget 切回关卡选择
class MovesPage : public BasicLayout {
    Q_OBJECT

  public:
    explicit MovesPage(QWidget *parent = nullptr);
    void startLevel(int level); // 生成新棋盘并重置步数、分数、目标分与结算状态（从 LevelPage 选关进入时调用）

    void restoreGame(const Snapshot &s);
  signals:
    void savedGame();
    void backClicked(); // 确认退出/结算确定后由 Widget 切回 LevelPage（关卡选择）

  private:
    PlayTools *tools = nullptr;
    void updateHud();
    void showShuffleToast();                         // 死局自动洗牌完成后在棋盘中央弹 ~1.2 秒"棋盘已重新排列"
    void onTurnFinished();                           // 一次交换的级联结束：通关/失败结算，或继续玩
    void showSettlement(const SettleResult &result); // 结算弹窗文案（星级、最终得分、消除得分、步数奖励）

    GemBoard m_board;                     // 棋盘数据模型
    BoardWidget *m_boardWidget = nullptr; // 棋盘绘制与交互控件
    QWidget *m_banner = nullptr; // 顶部关卡横幅（movespage.cpp 里的 LevelBanner：背景素材 + "第 N 关"文字）
    QWidget *m_hud =
        nullptr; // 棋盘上方信息板（movespage.cpp 里的 HudPlate：石牌背景 + 步数/分数/目标分文字）
    QLabel *m_shuffleToast = nullptr;        // 洗牌提示浮层（挂在棋盘控件上，盖在棋盘中央）
    QTimer *m_toastTimer = nullptr;          // 提示浮层自动隐藏定时器（1.2 秒单次）
    int m_level = 1;                         // 当前关卡号
    int m_targetScore = 0;                   // 本关目标分（实际消除得分达到它才算通关）
    int m_moves = 0;                         // 剩余步数
    int m_score = 0;                         // 当前实际消除得分（基础分 + 连击奖励，累加自每轮 scored）
    bool m_settled = false;                  // 本关是否已结算（防止结算弹窗重复弹出）
    ConfirmDialog *m_exitDialog = nullptr;   // 点返回按钮时弹出的退出确认弹窗
    ConfirmDialog *m_pauseDialog = nullptr;  // 点暂停按钮时弹出的暂停弹窗（只有"继续"一个按钮）
    ConfirmDialog *m_resultDialog = nullptr; // 失败结算弹窗（复用 ConfirmDialog，只有"确定"一个按钮）
    StarDialog *m_starDialog = nullptr;      // 通关结算弹窗（竖版星级边框，按结算星数换 1/2/3 星素材）
};
#endif // MOVESPAGE_H
