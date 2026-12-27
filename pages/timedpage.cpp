#include "playtools.h"
#include <QSettings>
#include <QMessageBox>
#include <QScreen>
#include <QGuiApplication>
#include "timedpage.h"
#include "boardwidget.h"
#include "confirmdialog.h"
#include "matchengine.h"
#include "progressstore.h"
#include "scoremanager.h"
#include "stardialog.h"

#include <QHBoxLayout>
#include <QIcon>
#include <QFontMetricsF>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

namespace {
// 关卡显示名：1~6 关用中文数字，其余退回阿拉伯数字
QString levelTitle(int level)
{
    static const char *const names[] = {"一", "二", "三", "四", "五", "六"};
    const QString num = (level >= 1 && level <= 6) ? QString::fromUtf8(names[level - 1]) : QString::number(level);
    return QStringLiteral("第%1关").arg(num);
}

// 以下横幅/信息板控件照搬步数模式页（movespage.cpp 里的同名匿名类），只是信息板左半显示"时间 N"

// 顶部关卡横幅：底图 :/ui/level_banner.png（1344x756 透明底手绘石框，画框水平居中），
// 在主面板空白区正中用 QPainter 写"第 N 关"，换关只换文字不用重出图
class LevelBanner : public QWidget
{
public:
    explicit LevelBanner(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        m_pix.load(QStringLiteral(":/ui/level_banner.png"));
        // 纯展示控件，不拦截鼠标，点横幅不会挡住页面其他交互
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
    }

    void setTitle(const QString &title)
    {
        m_title = title;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.drawPixmap(QRectF(rect()), m_pix, QRectF(m_pix.rect()));
        if (m_title.isEmpty())
            return;
        // 素材里主面板的空白区中心约在宽 50%、高 61%：文字框取宽 30%~70%、高 44%~77%，居中书写
        const QRectF textRect(width() * 0.30, height() * 0.44, width() * 0.40, height() * 0.33);
        QFont font(BasicLayout::uiFontFamily());
        font.setPixelSize(qRound(height() * 0.19)); // 320x180 时约 34px，三个字正好落进空白区
        painter.setFont(font);
        painter.setPen(QColor("#2b2b2b"));
        painter.drawText(textRect, Qt::AlignCenter, m_title);
    }

private:
    QPixmap m_pix;
    QString m_title;
};

// 棋盘上方信息板：底图 :/ui/hud_plate.png（1512x432 透明底手绘石牌，3.5:1），
// 左半居中写"时间 N"（剩余秒数）；右半上下两行：上"分数 N"、下"目标 M"（限时目标分）
class HudPlate : public QWidget
{
public:
    explicit HudPlate(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        m_pix.load(QStringLiteral(":/ui/hud_plate.png"));
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
    }

    void setValues(int seconds, int score, int target)
    {
        m_timeText = QStringLiteral("时间 %1").arg(seconds);
        m_scoreText = QStringLiteral("分数 %1").arg(score);
        m_targetText = QStringLiteral("目标 %1").arg(target);
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.drawPixmap(QRectF(rect()), m_pix, QRectF(m_pix.rect()));
        // 牌面内框白区：横向约 5%~95%、纵向约 14%~86%（按素材量出）；
        // 右侧 86% 附近有小装饰星，右半文字块中心放在 68% 而不是右半几何中心，给长数字留余量
        // 左半整块居中写时间；右半按纵向对半分：上半分数（主）、下半目标（次）
        const QRectF left(width() * 0.08, height() * 0.14, width() * 0.42, height() * 0.72);
        const QRectF scoreRect(width() * 0.46, height() * 0.15, width() * 0.44, height() * 0.35);
        const QRectF targetRect(width() * 0.46, height() * 0.50, width() * 0.44, height() * 0.36);
        QFont font(BasicLayout::uiFontFamily());
        font.setPixelSize(qRound(height() * 0.28)); // 294x84 时约 24px
        painter.setFont(font);
        painter.setPen(QColor("#2b2b2b"));
        painter.drawText(left, Qt::AlignCenter, m_timeText);

        // 分数从约 22px 起；3 位数以内原样，4~5 位数按比例缩到右半净宽（约 98px）以内，不压装饰星
        font.setPixelSize(qRound(height() * 0.26));
        const qreal scoreMaxW = width() * 0.335;
        const qreal scoreW = QFontMetricsF(font).horizontalAdvance(m_scoreText);
        if (scoreW > scoreMaxW)
            font.setPixelSize(qMax(10, int(font.pixelSize() * scoreMaxW / scoreW)));
        painter.setFont(font);
        painter.drawText(scoreRect, Qt::AlignCenter, m_scoreText);

        font.setPixelSize(qRound(height() * 0.19)); // 约 16px：次要信息小一号、颜色浅一点
        painter.setFont(font);
        painter.setPen(QColor("#4a4a4a"));
        painter.drawText(targetRect, Qt::AlignCenter, m_targetText);
    }

private:
    QPixmap m_pix;
    QString m_timeText;
    QString m_scoreText;
    QString m_targetText;
};
}

TimedPage::TimedPage(QWidget *parent)
    : BasicLayout(parent)
{
    constexpr int kBoardSize = 420;
    m_boardWidget = new BoardWidget(&m_board);
    m_boardWidget->setObjectName("board");
    const int side =
        qBound(270, QGuiApplication::primaryScreen()->availableGeometry().height() - 340, kBoardSize);
    m_boardWidget->setFixedSize(side, side);

    // 洗牌提示浮层：挂在棋盘控件上，死局自动洗牌结束时盖在棋盘中央显示 1.2 秒（不拦鼠标）
    m_shuffleToast = new QLabel(QStringLiteral("棋盘已重新排列"), m_boardWidget);
    m_shuffleToast->setObjectName("shuffleToast");
    m_shuffleToast->setStyleSheet("background-color: rgba(255, 255, 255, 225); border-radius: 16px; padding: 6px 16px; font-size: 18px;");
    m_shuffleToast->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_shuffleToast->hide();
    m_toastTimer = new QTimer(this);
    m_toastTimer->setSingleShot(true);
    connect(m_toastTimer, &QTimer::timeout, m_shuffleToast, &QWidget::hide);

    // 倒计时刷新定时器：每 100ms 只做"算剩余秒数 → 变了就刷 HUD → 归零就结算"，
    // 真实经过时间由 m_clock(QElapsedTimer) 记录，调度延迟不会让计时越走越慢
    m_tickTimer = new QTimer(this);
    m_tickTimer->setInterval(100);
    connect(m_tickTimer, &QTimer::timeout, this, &TimedPage::updateTimer);

    // 顶部关卡横幅：放在内容区最上面，300x169（保持素材 16:9）
    LevelBanner *banner = new LevelBanner();
    banner->setObjectName("levelBanner");
    banner->setFixedSize(200, 112);
    m_banner = banner;

    // 左上角的圆形返回图标，写法同 ModePage 的 fnq 图标按钮
    QPushButton *back = new QPushButton();
    back->setObjectName("backBtn");
    back->setFixedSize(32, 32);
    back->setCursor(Qt::PointingHandCursor);
    back->setIcon(QIcon(":/icons/back.png"));
    back->setIconSize(QSize(32, 32));
    // padding 必须清零：content 通用 QPushButton 的 padding: 8px 18px 会把 32px 按钮的内容区挤成负数，图标不显示
    back->setStyleSheet("background: transparent; padding: 0px;");

    // 返回按钮不再直接退出：先弹确认弹窗，点"确定"才停表并发 backClicked 返回关卡选择，"取消"关弹窗并恢复计时
    m_exitDialog = new ConfirmDialog(this);
    connect(m_exitDialog, &ConfirmDialog::canceled, this, [this]() {
        resumeClock(); // 取消退出：从弹确认框前的剩余时间继续走，确认期间不计时
    });
    connect(m_exitDialog, &ConfirmDialog::confirmed, this, [this]() {
        // 确定退出：停表并标记已结算，防止切回选关页后棋盘残留动画的回调再触发结算/写进度
        m_settled = true;
        stopClock();
        m_boardWidget->setInputEnabled(false);
        emit backClicked();
    });
    connect(back, &QPushButton::clicked, this, [this]() {
        if (m_boardWidget->isBusy() || !m_boardWidget->allow())
            return;
        if (m_settled)
            return;
        pauseClock(); // 确认弹窗期间先停表
        m_exitDialog->showMessage(QStringLiteral("是否要退出游戏？\n直接退出会导致当前记录丢失。"));
    });

    // 返回按钮右侧并排的暂停按钮：同样的 32x32 圆盘图标按钮
    QPushButton *pause = new QPushButton();
    pause->setObjectName("pauseBtn");
    pause->setFixedSize(32, 32);
    pause->setCursor(Qt::PointingHandCursor);
    pause->setIcon(QIcon(":/icons/pause.png"));
    pause->setIconSize(QSize(32, 32));
    // padding 必须清零，原因同返回按钮
    pause->setStyleSheet("background: transparent; padding: 0px;");

    // 暂停弹窗复用 ConfirmDialog：主按钮换成"继续"美术图，隐藏"取消"按钮；
    // 点暂停先冻住计时（暂停时间不计入），点"继续"关弹窗、恢复计时并把暂停按钮图标恢复成暂停
    m_pauseDialog = new ConfirmDialog(this);
    m_pauseDialog->setConfirmButton(":/ui/continue_btn.png");
    m_pauseDialog->setCancelButton(QString());
    connect(m_pauseDialog, &ConfirmDialog::confirmed, this, [this, pause]() {
        pause->setIcon(QIcon(":/icons/pause.png"));
        resumeClock();
    });
    connect(pause, &QPushButton::clicked, this, [this, pause]() {
        if (m_boardWidget->isBusy() || !m_boardWidget->allow())
            return;
        if (m_settled || m_timeUp)
            return;
        // 暂停期间遮罩挡住底下所有点击，棋盘交互自然被冻结，时钟同时停走
        pauseClock();
        pause->setIcon(QIcon(":/icons/play.png"));
        m_pauseDialog->showMessage(QStringLiteral("游戏暂停中"));
    });

    // 通关结算弹窗：竖版星级边框（1/2/3 星三张素材，按结算星数选图），只有"确定"一个美术按钮，
    // 点确定后关弹窗并发 confirmed → 这里转成 backClicked 由 Widget 切回关卡选择
    m_starDialog = new StarDialog(this);
    connect(m_starDialog, &StarDialog::confirmed, this, [this] {
        if (m_level < 6 && QMessageBox::question(this, "通关", "继续挑战下一关？") == QMessageBox::Yes)
            startLevel(m_level + 1);
        else
            emit backClicked();
    });

    // 失败结算弹窗：复用横向 ConfirmDialog，只保留"确定"按钮（默认美术图 confirm_btn），连接同上
    m_resultDialog = new ConfirmDialog(this);
    m_resultDialog->setCancelButton(QString());
    connect(m_resultDialog, &ConfirmDialog::confirmed, this, [this] {
        if (QMessageBox::question(this, "挑战结束", "再试一次？") == QMessageBox::Yes)
            startLevel(m_level);
        else
            emit backClicked();
    });

    // 棋盘上方信息板：时间 + 分数 + 目标分共用一块石牌背景，294x84（保持裁边后素材 3.5:1）
    HudPlate *hud = new HudPlate();
    hud->setObjectName("hudPlate");
    hud->setFixedSize(266, 76);
    m_hud = hud;
    QHBoxLayout *hudRow = new QHBoxLayout();
    hudRow->addStretch();
    hudRow->addWidget(hud);
    hudRow->addStretch();

    // 布局：左上角返回 + 暂停并排 → 关卡横幅 → 留白 → 时间/分数/目标分石牌 → 紧贴棋盘 → 底部留白
    m_contentLayout->setSpacing(6);
    QHBoxLayout *topRow = new QHBoxLayout();
    topRow->setSpacing(10);
    topRow->addWidget(back);
    topRow->addWidget(pause);
    topRow->addStretch();
    m_contentLayout->addLayout(topRow);
    m_contentLayout->addWidget(m_banner, 0, Qt::AlignHCenter);
    m_contentLayout->addStretch(1);
    m_contentLayout->addLayout(hudRow);
    m_contentLayout->addWidget(m_boardWidget, 0, Qt::AlignHCenter);
    m_contentLayout->addStretch(1);

    // 棋盘只负责动画和交互，分数与倒计时由本页维护：
    // 有效交换不消耗次数（所以不接 validSwap），无效交换也只是白费时间；
    // 每轮消除得分（已含连击倍率）累加进实际消除得分
    connect(m_boardWidget, &BoardWidget::scored, this, [this](int points) {
        m_score += points;
        updateHud();
    });
    // 一次交换引发的全部级联播完后判定通关/失败（在死局洗牌之前）
    connect(m_boardWidget, &BoardWidget::turnFinished, this, &TimedPage::onTurnFinished);
    // 死局自动洗牌由棋盘控件完成（不耗时扣分），这里只负责弹提示
    connect(m_boardWidget, &BoardWidget::boardShuffled, this, &TimedPage::showShuffleToast);
    // 棋盘任意动画回到空闲（含无效交换回弹、洗牌播完）：时间归零时若正在等动画结束，这里补做结算
    connect(m_boardWidget, &BoardWidget::boardIdle, this, &TimedPage::onBoardIdle);

    tools = new PlayTools(m_boardWidget, ModeId::Timed, this);
    m_contentLayout->insertWidget(m_contentLayout->count() - 1, tools);
    tools->capture = [this] { return Snapshot{m_board, ModeId::Timed, m_level, m_score, remainingMs()}; };
    tools->restore = [this](const Snapshot &s) {
        m_boardWidget->resetForNewGame();
        m_board = s.board;
        m_score = s.score;
        stopClock();
        m_baseRemainingMs = s.budget;
        m_lastShownSeconds = -1;
        if (isVisible())
            resumeClock();
        m_shuffleToast->hide();
        updateHud();
    };
    tools->restart = [this] { startLevel(m_level); };
    tools->saved = [this] { emit savedGame(); };
    tools->pause = [this] { pauseClock(); };
    tools->resume = [this] { resumeClock(); };
    m_boardWidget->allow = [this] {
        if (remainingMs() <= 0) {
            onTimeUp();
            return false;
        }
        return m_clock.isValid() && !m_settled;
    };
    startLevel(1);
}

void TimedPage::startLevel(int level)
{
    // 先停掉上一局的刷新定时器和时钟，再重置棋盘
    m_tickTimer->stop();
    m_clock.invalidate();
    // 可能在上次动画播到一半时退出重进：先换新盘，再让棋盘停掉时间轴、清空动画状态
    ScoreManager::setup(m_board, level);
    m_boardWidget->resetForNewGame();
    static_cast<LevelBanner *>(m_banner)->setTitle(levelTitle(level));
    // 时限、目标分都来自计分配置（config/scoring.json 的 timed 节 + levels 表），不在代码里写死
    m_level = level;
    m_timeLimit = ScoreManager::timedSeconds(level);
    m_targetScore = ScoreManager::timedTargetForLevel(level);
    m_score = 0;
    m_timeUp = false;
    m_settled = false;
    m_baseRemainingMs = qint64(m_timeLimit) * 1000;
    m_lastShownSeconds = -1;
    m_resultDialog->hide();
    m_starDialog->hide();
    updateHud();
    m_toastTimer->stop();
    m_shuffleToast->hide();
    m_boardWidget->setInputEnabled(true);
    tools->reset();
    // 从选关页进来时 startLevel 先于切页调用（页面此时不可见），真正起表在 showEvent；
    // 页面已经显示着时（重开本关）立即起表
    if (isVisible())
        resumeClock();
}

void TimedPage::showEvent(QShowEvent *event)
{
    BasicLayout::showEvent(event);
    // 首次进入或从其它页面回来：本关未结算、时间未归零就从冻结的剩余毫秒继续倒计时
    if (!m_settled && !m_timeUp)
        resumeClock();
}

void TimedPage::hideEvent(QHideEvent *event)
{
    // 切走页面（退出/结算后回选关页）时停表，不在后台继续倒计时
    stopClock();
    BasicLayout::hideEvent(event);
}

qint64 TimedPage::remainingMs() const
{
    if (!m_clock.isValid())
        return m_baseRemainingMs; // 暂停/冻结中：基准值就是冻结时的剩余毫秒
    return qMax<qint64>(0, m_baseRemainingMs - m_clock.elapsed());
}

// 与参考文档公式一致：剩余 = 上限 - floor(已过毫秒/1000)，等价于把剩余毫秒向上取整到秒：
// 开局 120 → 过 0.1 秒仍是 120 → 过满 1 秒变 119 → 过满 120 秒变 0
int TimedPage::remainingSeconds() const
{
    return static_cast<int>((remainingMs() + 999) / 1000);
}

void TimedPage::pauseClock()
{
    if (!m_clock.isValid())
        return; // 已经停着（暂停中/冻结中）
    m_baseRemainingMs = remainingMs(); // 记下暂停这一刻的剩余毫秒
    m_clock.invalidate();
    m_tickTimer->stop();
}

void TimedPage::resumeClock()
{
    if (m_settled || m_timeUp || m_clock.isValid() || m_baseRemainingMs <= 0)
        return;
    m_clock.start(); // 从 0 重新计经过时间，剩余 = 冻结时的基准值 - 新经过时间 → 暂停区间不计入
    m_tickTimer->start(100);
}

void TimedPage::stopClock()
{
    if (m_clock.isValid()) {
        m_baseRemainingMs = remainingMs();
        m_clock.invalidate();
    }
    m_tickTimer->stop();
}

void TimedPage::updateTimer()
{
    if (m_settled)
        return;
    const int remaining = remainingSeconds();
    if (remaining != m_lastShownSeconds) {
        m_lastShownSeconds = remaining;
        updateHud();
    }
    if (remaining <= 0)
        onTimeUp();
}

// 倒计时归零：冻结时间、锁棋盘输入（不能再发起新交换）。
// 若棋盘正空闲直接结算；若正在播交换/消除/下落/级联/洗牌动画，则等已确认的逻辑结算播完
// （scored 继续累分，turnFinished / boardIdle 回来）再统一判胜负，避免动画和分数结算竞态
void TimedPage::onTimeUp()
{
    if (m_timeUp || m_settled)
        return;
    m_timeUp = true;
    stopClock(); // 冻结在 0，HUD 上显示"时间 0"
    m_lastShownSeconds = 0;
    updateHud();
    m_boardWidget->setInputEnabled(false);
    if (!m_boardWidget->isBusy())
        settleTimedNow();
}

// 棋盘动画回到空闲：时间耗尽时等在这里的统一出口（无效交换回弹、死局洗牌播完等）。
// 有效交换级联结束是先发 turnFinished（onTurnFinished 里已结算），再发 boardIdle，这里因 m_settled 直接返回
void TimedPage::onBoardIdle()
{
    if (m_timeUp && !m_settled)
        settleTimedNow();
}

// 一次交换引发的全部级联播完（盘面稳定）后由 BoardWidget::turnFinished 触发。
// 判定顺序：实际消除得分达到限时目标分 → 立刻通关（按此刻剩余秒数折算时间奖励）；
//           未达标但时间已耗尽（归零时正在播动画）→ 失败结算；
//           未达标且还有时间 → 什么都不做，继续玩
void TimedPage::onTurnFinished()
{
    if (m_settled)
        return;
    if (m_score < m_targetScore && !m_timeUp)
        return;
    settleTimedNow();
}

void TimedPage::settleTimedNow()
{
    if (m_settled)
        return;
    m_settled = true;
    stopClock(); // 先停表冻结剩余时间：通关按停表这一刻的剩余秒数折算奖励
    m_boardWidget->setInputEnabled(false); // 冻结棋盘：结算弹窗期间不能再操作，死局洗牌也会被跳过
    const SettleResult result = ScoreManager::settleTimed(m_score, remainingSeconds(), m_level);
    // 先落盘再弹窗：限时进度写进 progress.json 的 timedLevels 节，与步数模式的 levels 节互不影响
    if (result.passed && !ProgressStore::markCleared(ProgressStore::Mode::Timed, result.level, result.stars,
                                                     result.finalScore))
        QMessageBox::warning(this, "成绩未写入", "关卡成绩仅在本次运行中有效。请检查程序目录写入权限。");
    showSettlement(result);
}

void TimedPage::updateHud()
{
    if (tools)
        tools->refresh();
    static_cast<HudPlate *>(m_hud)->setValues(remainingSeconds(), m_score, m_targetScore);
}

void TimedPage::showShuffleToast()
{
    m_shuffleToast->adjustSize();
    m_shuffleToast->move((m_boardWidget->width() - m_shuffleToast->width()) / 2,
                         (m_boardWidget->height() - m_shuffleToast->height()) / 2);
    m_shuffleToast->show();
    m_shuffleToast->raise();
    m_toastTimer->start(1200);
}

// 结算弹窗：
// 通关 → 竖版星级弹窗（按结算星数换 1/2/3 星边框图，翼牌写"第 N 关完成！"，
//        下方显示最终得分大数字 + 消除得分 + 剩余时间奖励）；
// 失败 → 横向 ConfirmDialog，只显示实际得分与目标分（失败不评星、不计时间奖励）
void TimedPage::showSettlement(const SettleResult &result)
{
    if (result.passed) {
        m_starDialog->showResult(result.level == 6 ? QStringLiteral("全部完成！")
                                                   : QStringLiteral("%1完成！").arg(levelTitle(result.level)),
                                 result.stars, result.finalScore, result.actualScore, result.timeBonus,
                                 QStringLiteral("剩余时间奖励"));
        return;
    }
    m_resultDialog->showMessage(QStringLiteral("时间耗尽，挑战失败\n得分 %1 / 目标 %2")
                                    .arg(result.actualScore)
                                    .arg(result.targetScore));
}

void TimedPage::restoreGame(const Snapshot &s) {
    startLevel(s.level);
    tools->load(s);
}
