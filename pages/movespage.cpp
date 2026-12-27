#include "playtools.h"
#include <QSettings>
#include <QMessageBox>
#include <QScreen>
#include <QGuiApplication>
#include "movespage.h"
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

// 考虑到一些变数，所以很多的素材是不带文字的，而且存在很多素材的复用
// 所有的素材均由Nano Banana生成，如有侵权纯属巧合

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
// 左半居中写"步数 N"；右半上下两行：上"分数 N"、下"目标 M"（小字灰一点），
// 玩家随时能看到距离通关还差多少分；数值变化只改文字重绘
class HudPlate : public QWidget
{
public:
    explicit HudPlate(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        m_pix.load(QStringLiteral(":/ui/hud_plate.png"));
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
    }

    void setValues(int moves, int score, int target)
    {
        m_movesText = QStringLiteral("步数 %1").arg(moves);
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
        // 左半整块居中写步数；右半按纵向对半分：上半分数（主）、下半目标（次）
        const QRectF left(width() * 0.08, height() * 0.14, width() * 0.42, height() * 0.72);
        const QRectF scoreRect(width() * 0.46, height() * 0.15, width() * 0.44, height() * 0.35);
        const QRectF targetRect(width() * 0.46, height() * 0.50, width() * 0.44, height() * 0.36);
        QFont font(BasicLayout::uiFontFamily());
        font.setPixelSize(qRound(height() * 0.28)); // 294x84 时约 24px
        painter.setFont(font);
        painter.setPen(QColor("#2b2b2b"));
        painter.drawText(left, Qt::AlignCenter, m_movesText);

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
    QString m_movesText;
    QString m_scoreText;
    QString m_targetText;
};
}

MovesPage::MovesPage(QWidget *parent)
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

    // 返回按钮不再直接退出：先弹确认弹窗，点"确定"才发 backClicked 返回关卡选择，"取消"只关弹窗留在棋盘
    m_exitDialog = new ConfirmDialog(this);
    connect(m_exitDialog, &ConfirmDialog::confirmed, this, &MovesPage::backClicked);
    connect(back, &QPushButton::clicked, this, [this]() {
        if (m_boardWidget->isBusy() || !m_boardWidget->allow())
            return;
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
    // 点"继续"关弹窗（ConfirmDialog 自己 hide）并把暂停按钮图标恢复成暂停
    m_pauseDialog = new ConfirmDialog(this);
    m_pauseDialog->setConfirmButton(":/ui/continue_btn.png");
    m_pauseDialog->setCancelButton(QString());
    connect(m_pauseDialog, &ConfirmDialog::confirmed, this, [pause]() {
        pause->setIcon(QIcon(":/icons/pause.png"));
    });
    connect(pause, &QPushButton::clicked, this, [this, pause]() {
        if (m_boardWidget->isBusy() || !m_boardWidget->allow())
            return;
        // 暂停期间遮罩挡住底下所有点击，棋盘交互自然被冻结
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

    // 棋盘上方信息板：步数 + 分数 + 目标分共用一块石牌背景，294x84（保持裁边后素材 3.5:1）
    HudPlate *hud = new HudPlate();
    hud->setObjectName("hudPlate");
    hud->setFixedSize(266, 76);
    m_hud = hud;
    QHBoxLayout *hudRow = new QHBoxLayout();
    hudRow->addStretch();
    hudRow->addWidget(hud);
    hudRow->addStretch();

    // 布局：左上角返回 + 暂停并排 → 关卡横幅 → 留白 → 步数/分数/目标分石牌 → 紧贴棋盘 → 底部留白。
    // 本页内容多，布局间距从 12 收到 6，保证横幅 + 石牌 + 420 棋盘在卡片内放得下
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

    // 棋盘只负责动画和交互，步数/分数由本页维护：
    // 有效交换（滑完确认有匹配）扣 1 步，无效交换不发信号不扣；
    // 步数扣到 0 不在这里锁棋盘——等本次交换的级联全部播完由 turnFinished 统一结算（可能刚好达标通关）
    connect(m_boardWidget, &BoardWidget::validSwap, this, [this]() {
        if (m_moves > 0)
            --m_moves;
        updateHud();
    });
    // 每轮消除的得分（已含连击倍率）累加进实际消除得分
    connect(m_boardWidget, &BoardWidget::scored, this, [this](int points) {
        m_score += points;
        updateHud();
    });
    // 一次交换引发的全部级联播完后判定通关/失败（在死局洗牌之前）
    connect(m_boardWidget, &BoardWidget::turnFinished, this, &MovesPage::onTurnFinished);
    // 死局自动洗牌由棋盘控件完成（不扣步数、不改分数），这里只负责弹提示
    connect(m_boardWidget, &BoardWidget::boardShuffled, this, &MovesPage::showShuffleToast);

    tools = new PlayTools(m_boardWidget, ModeId::Moves, this);
    m_contentLayout->insertWidget(m_contentLayout->count() - 1, tools);
    tools->capture = [this] { return Snapshot{m_board, ModeId::Moves, m_level, m_score, m_moves}; };
    tools->restore = [this](const Snapshot &s) {
        m_boardWidget->resetForNewGame();
        m_board = s.board;
        m_score = s.score;
        m_moves = s.budget;
        m_shuffleToast->hide();
        updateHud();
    };
    tools->restart = [this] { startLevel(m_level); };
    tools->saved = [this] { emit savedGame(); };
    connect(m_boardWidget, &BoardWidget::manualShuffle, this, [this] {
        --m_moves;
        updateHud();
    });
    startLevel(1);
}

void MovesPage::startLevel(int level)
{
    // 可能在上次动画播到一半时退出重进：先换新盘，再让棋盘停掉时间轴、清空动画状态
    ScoreManager::setup(m_board, level);
    m_boardWidget->resetForNewGame();
    static_cast<LevelBanner *>(m_banner)->setTitle(levelTitle(level));
    // 步数、目标分都来自计分配置（config/scoring.json 的 levels 表），不在代码里写死
    m_level = level;
    m_moves = ScoreManager::movesForLevel(level);
    m_targetScore = ScoreManager::targetForLevel(level);
    m_score = 0;
    m_settled = false;
    m_resultDialog->hide();
    m_starDialog->hide();
    updateHud();
    m_toastTimer->stop();
    m_shuffleToast->hide();
    m_boardWidget->setInputEnabled(true);
    tools->reset();
}

void MovesPage::updateHud()
{
    if (tools)
        tools->refresh();
    static_cast<HudPlate *>(m_hud)->setValues(m_moves, m_score, m_targetScore);
}

void MovesPage::showShuffleToast()
{
    m_shuffleToast->adjustSize();
    m_shuffleToast->move((m_boardWidget->width() - m_shuffleToast->width()) / 2,
                         (m_boardWidget->height() - m_shuffleToast->height()) / 2);
    m_shuffleToast->show();
    m_shuffleToast->raise();
    m_toastTimer->start(1200);
}

// 一次交换引发的全部级联播完（盘面稳定）后由 BoardWidget::turnFinished 触发。
// 判定顺序：实际消除得分达到本关目标分 → 通关（剩余步数折算奖励后结算，并把通关信息写进本地 progress.json 解锁下一关）；
//           未达标但还有步数 → 什么都不做，继续玩；
//           未达标且步数用尽 → 失败结算（不写进度）。
void MovesPage::onTurnFinished()
{
    if (m_settled)
        return;
    const bool reachedTarget = m_score >= m_targetScore;
    if (!reachedTarget && m_moves > 0)
        return;
    m_settled = true;
    m_boardWidget->setInputEnabled(false); // 冻结棋盘：结算弹窗期间不能再操作，死局洗牌也会被跳过
    const SettleResult result = ScoreManager::settle(m_score, m_moves, m_level);
    // 先落盘再弹窗：弹窗点"确定"会切回关卡选择页，那里 showEvent 重新读 progress.json 就能看到新解锁的关卡
    if (result.passed && !ProgressStore::markCleared(ProgressStore::Mode::Moves, result.level, result.stars,
                                                     result.finalScore))
        QMessageBox::warning(this, "成绩未写入", "关卡成绩仅在本次运行中有效。请检查程序目录写入权限。");
    showSettlement(result);
}

// 结算弹窗：
// 通关 → 竖版星级弹窗（按结算星数换 1/2/3 星边框图，翼牌写"第 N 关完成！"，
//        下方显示最终得分大数字 + 消除得分 + 剩余步数奖励）；
// 失败 → 横向 ConfirmDialog，只显示实际得分与目标分（失败不评星、不计步数奖励）
void MovesPage::showSettlement(const SettleResult &result)
{
    if (result.passed) {
        m_starDialog->showResult(result.level == 6 ? QStringLiteral("全部完成！")
                                                   : QStringLiteral("%1完成！").arg(levelTitle(result.level)),
                                 result.stars, result.finalScore, result.actualScore, result.moveBonus);
        return;
    }
    m_resultDialog->showMessage(QStringLiteral("步数用尽，挑战失败\n得分 %1 / 目标 %2")
                                    .arg(result.actualScore)
                                    .arg(result.targetScore));
}

void MovesPage::restoreGame(const Snapshot &s) {
    startLevel(s.level);
    tools->load(s);
}
