#ifndef TIMEDPAGE_H
#define TIMEDPAGE_H

#include "basiclayout.h"
#include "gemboard.h"
#include <QElapsedTimer>

class PlayTools;
struct Snapshot;
class BoardWidget;
class ConfirmDialog;
class QLabel;
class QTimer;
class StarDialog;
struct SettleResult;

// 限时模式页：从 LevelPage（限时模式选关）跳转过来；界面布局照搬 MovesPage（左上角并排 32x32 返回/暂停图标、
// 关卡横幅、石牌信息板、居中 8x8 棋盘、洗牌提示、通关竖版星级弹窗 / 失败横向确认弹窗），区别都在对局规则上：
// - 每局限时 120 秒（ScoreManager::timedSeconds()，来自 config/scoring.json 的 timed.seconds）；
// - 交换不消耗任何次数，时间本身是唯一限制，无效交换只是白费时间；
// - 目标分 = 步数模式目标分 × 0.85（timed.targetScale，下调 15%）：3000→2550、4000→3400…10000→8500；
// - 达标立刻通关，通关奖励 = 剩余秒数 × 20（timed.bonusPerSecond，与步数奖励互斥、失败不给）；
// - 星级阈值仍是（限时）目标分的 1.0 / 1.2 / 1.5 倍；
// - 时间归零立即判定：未达标失败；若归零时棋盘还在播交换/消除/级联/洗牌动画，先锁输入让已确认的结算播完再判胜负。
// 计时：QElapsedTimer 记真实经过时间（不受定时器调度延迟影响）+ QTimer(100ms) 定时刷新 HUD 倒计时；
// 暂停/退出确认弹窗期间冻结计时，取消后从冻结的剩余毫秒继续，暂停时间不计入；页面切走（hideEvent）也会停表
class TimedPage : public BasicLayout {
    Q_OBJECT

  public:
    explicit TimedPage(QWidget *parent = nullptr);
    void startLevel(int level); // 生成新棋盘并重置计时、分数、目标分与结算状态（从 LevelPage 选关进入时调用）

    void restoreGame(const Snapshot &s);
  signals:
    void savedGame();
    void backClicked(); // 确认退出/结算确定后由 Widget 切回 LevelPage（关卡选择）

  protected:
    void showEvent(
        QShowEvent *event) override; // 页面显示时恢复计时（startLevel 先于切页调用，真正起表在这里）
    void hideEvent(QHideEvent *event) override; // 页面切走时停表（退出/结算后回选关页，不在后台继续倒计时）

  private:
    PlayTools *tools = nullptr;
    qint64 remainingMs() const; // 剩余毫秒：运行中 = 基准剩余毫秒 - QElapsedTimer 已走毫秒；冻结中 = 基准值
    int remainingSeconds()
        const;             // 剩余秒数（开局 120，每秒减 1，归零即时间耗尽）：等价于剩余毫秒向上取整到秒
    void pauseClock();     // 暂停：把当前剩余毫秒数存进基准值，停掉刷新定时器并让 QElapsedTimer 失效
    void resumeClock();    // 起表/继续：从基准剩余毫秒开始走（暂停期间不计时）
    void stopClock();      // 停表并冻结剩余毫秒数（结算 / 离开页面）
    void updateTimer();    // 100ms 刷新一次：剩余秒数变了才更新 HUD，归零触发 onTimeUp
    void onTimeUp();       // 时间耗尽：停表锁输入；棋盘空闲立即结算，动画中则等它播完
    void onBoardIdle();    // 棋盘回到空闲：时间已耗尽且未结算时补做结算（无效交换回弹、洗牌播完等）
    void onTurnFinished(); // 一次交换的级联结束：达标通关 / 时间已耗尽判失败 / 否则继续
    void settleTimedNow(); // 统一结算：停表、ScoreManager::settleTimed、写限时进度、弹结算窗
    void updateHud();
    void showShuffleToast();                         // 死局自动洗牌完成后在棋盘中央弹 ~1.2 秒"棋盘已重新排列"
    void showSettlement(const SettleResult &result); // 结算弹窗文案（星级、最终得分、消除得分、时间奖励）

    GemBoard m_board;                     // 棋盘数据模型
    BoardWidget *m_boardWidget = nullptr; // 棋盘绘制与交互控件
    QWidget *m_banner = nullptr; // 顶部关卡横幅（timedpage.cpp 里的 LevelBanner：背景素材 + "第 N 关"文字）
    QWidget *m_hud =
        nullptr; // 棋盘上方信息板（timedpage.cpp 里的 HudPlate：石牌背景 + 时间/分数/目标分文字）
    QLabel *m_shuffleToast = nullptr;        // 洗牌提示浮层（挂在棋盘控件上，盖在棋盘中央）
    QTimer *m_toastTimer = nullptr;          // 提示浮层自动隐藏定时器（1.2 秒单次）
    QTimer *m_tickTimer = nullptr;           // 100ms 刷新倒计时（只驱动界面；真实经过时间看 m_clock）
    QElapsedTimer m_clock;                   // 真实经过时间；invalid 表示当前处于暂停/冻结状态
    qint64 m_baseRemainingMs = 0;            // 基准剩余毫秒：起表时 = 时限，冻结/停表时更新为当时的剩余毫秒
    int m_timeLimit = 0;                     // 本关限时总秒数（timed.seconds，默认 120）
    int m_lastShownSeconds = -1;             // HUD 上次显示的剩余秒数，没变就不重绘
    int m_level = 1;                         // 当前关卡号
    int m_targetScore = 0;                   // 本关限时目标分（步数模式目标分 × 0.85）
    int m_score = 0;                         // 当前实际消除得分（基础分 + 连击奖励，累加自每轮 scored）
    bool m_timeUp = false;                   // 倒计时是否已归零（等棋盘动画播完后再统一判胜负）
    bool m_settled = false;                  // 本关是否已结算（防止结算弹窗重复弹出）
    ConfirmDialog *m_exitDialog = nullptr;   // 点返回按钮时弹出的退出确认弹窗（弹出期间停表，取消后恢复）
    ConfirmDialog *m_pauseDialog = nullptr;  // 点暂停按钮时弹出的暂停弹窗（只有"继续"一个按钮，期间停表）
    ConfirmDialog *m_resultDialog = nullptr; // 失败结算弹窗（复用 ConfirmDialog，只有"确定"一个按钮）
    StarDialog *m_starDialog = nullptr;      // 通关结算弹窗（竖版星级边框，按结算星数换 1/2/3 星素材）
};
#endif // TIMEDPAGE_H
