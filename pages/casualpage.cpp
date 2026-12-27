#include "playtools.h"
#include <QSettings>
#include <QMessageBox>
#include <QScreen>
#include <QGuiApplication>
#include "casualpage.h"
#include "boardwidget.h"
#include "confirmdialog.h"
#include "matchengine.h"

#include <QFontMetricsF>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

namespace {
// 以下横幅/信息板控件照搬步数模式页（movespage.cpp 里的同名匿名类）：
// 横幅改为写"休闲模式"（四字超出三个字的空白区，按宽度缩字号）；
// 信息板没有步数/时间/目标分可写，只在牌面正中显示"分数 N"

// 顶部横幅：底图 :/ui/level_banner.png（1344x756 透明底手绘石框，画框水平居中），
// 在主面板空白区正中用 QPainter 写标题文字，换模式只换文字不用重出图
class Banner : public QWidget
{
public:
    explicit Banner(QWidget *parent = nullptr)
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
        font.setPixelSize(qRound(height() * 0.19)); // 三字标题（第N关）时约 34px，正好落进空白区
        // "休闲模式"四个字比三字宽，超出空白区宽度时按比例缩小字号，避免压到画框边
        const qreal textW = QFontMetricsF(font).horizontalAdvance(m_title);
        if (textW > textRect.width())
            font.setPixelSize(qMax(10, int(font.pixelSize() * textRect.width() / textW)));
        painter.setFont(font);
        painter.setPen(QColor("#2b2b2b"));
        painter.drawText(textRect, Qt::AlignCenter, m_title);
    }

private:
    QPixmap m_pix;
    QString m_title;
};

// 棋盘上方信息板：底图 :/ui/hud_plate.png（1512x432 透明底手绘石牌，3.5:1），
// 整块牌面正中写"分数 N"——休闲模式只有分数一项，不显示步数 / 时间 / 目标分
class ScorePlate : public QWidget
{
public:
    explicit ScorePlate(QWidget *parent = nullptr)
        : QWidget(parent)
    {
        m_pix.load(QStringLiteral(":/ui/hud_plate.png"));
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
    }

    void setScore(int score)
    {
        m_scoreText = QStringLiteral("分数 %1").arg(score);
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.drawPixmap(QRectF(rect()), m_pix, QRectF(m_pix.rect()));
        // 牌面内框白区：横向约 5%~95%、纵向约 14%~86%（与步数/限时页信息板同一块石牌），
        // 居中的文字框取宽 10%~90%；分数从约 25px 起，位数多了按比例缩到牌面净宽以内
        const QRectF textRect(width() * 0.10, height() * 0.14, width() * 0.80, height() * 0.72);
        QFont font(BasicLayout::uiFontFamily());
        font.setPixelSize(qRound(height() * 0.30)); // 294x84 时约 25px
        const qreal maxW = width() * 0.70;
        const qreal textW = QFontMetricsF(font).horizontalAdvance(m_scoreText);
        if (textW > maxW)
            font.setPixelSize(qMax(10, int(font.pixelSize() * maxW / textW)));
        painter.setFont(font);
        painter.setPen(QColor("#2b2b2b"));
        painter.drawText(textRect, Qt::AlignCenter, m_scoreText);
    }

private:
    QPixmap m_pix;
    QString m_scoreText;
};
}

CasualPage::CasualPage(QWidget *parent)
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

    // 顶部横幅：放在内容区最上面，300x169（保持素材 16:9）
    Banner *banner = new Banner();
    banner->setObjectName("levelBanner");
    banner->setFixedSize(200, 112);
    banner->setTitle(QStringLiteral("休闲模式"));
    m_banner = banner;

    // 左上角的圆形返回图标，写法同 MovesPage 的返回按钮
    QPushButton *back = new QPushButton();
    back->setObjectName("backBtn");
    back->setFixedSize(32, 32);
    back->setCursor(Qt::PointingHandCursor);
    back->setIcon(QIcon(":/icons/back.png"));
    back->setIconSize(QSize(32, 32));
    // padding 必须清零：content 通用 QPushButton 的 padding: 8px 18px 会把 32px 按钮的内容区挤成负数，图标不显示
    back->setStyleSheet("background: transparent; padding: 0px;");

    // 返回按钮先弹确认弹窗，点"确定"才发 backClicked 由 Widget 切回模式选择页，"取消"只关弹窗留在棋盘
    m_exitDialog = new ConfirmDialog(this);
    connect(m_exitDialog, &ConfirmDialog::confirmed, this, &CasualPage::backClicked);
    connect(back, &QPushButton::clicked, this, [this]() {
        if (m_boardWidget->isBusy() || !m_boardWidget->allow())
            return;
        m_exitDialog->showMessage(QStringLiteral("是否要退出游戏？\n直接退出会导致当前记录丢失。"));
    });

    // 棋盘上方信息板：只有分数一项，294x84（保持裁边后素材 3.5:1）
    ScorePlate *hud = new ScorePlate();
    hud->setObjectName("hudPlate");
    hud->setFixedSize(266, 76);
    m_hud = hud;
    QHBoxLayout *hudRow = new QHBoxLayout();
    hudRow->addStretch();
    hudRow->addWidget(hud);
    hudRow->addStretch();

    // 布局：左上角返回 → 休闲模式横幅 → 留白 → 分数石牌 → 紧贴棋盘 → 底部留白（间距同 MovesPage 取 6）
    m_contentLayout->setSpacing(6);
    QHBoxLayout *topRow = new QHBoxLayout();
    topRow->addWidget(back);
    topRow->addStretch();
    m_contentLayout->addLayout(topRow);
    m_contentLayout->addWidget(m_banner, 0, Qt::AlignHCenter);
    m_contentLayout->addStretch(1);
    m_contentLayout->addLayout(hudRow);
    m_contentLayout->addWidget(m_boardWidget, 0, Qt::AlignHCenter);
    m_contentLayout->addStretch(1);

    // 棋盘只负责动画和交互，分数由本页维护：每轮消除得分（已含连击倍率）累加进实际消除得分。
    // 休闲模式不接 validSwap（无步数）、不接 turnFinished（不判胜负、不结算），得分没有上限也不会锁输入；
    // 死局自动洗牌照常由棋盘控件完成，这里只负责弹提示
    connect(m_boardWidget, &BoardWidget::scored, this, [this](int points) {
        m_score += points;
        updateHud();
    });
    connect(m_boardWidget, &BoardWidget::boardShuffled, this, &CasualPage::showShuffleToast);

    tools = new PlayTools(m_boardWidget, ModeId::Casual, this);
    m_contentLayout->insertWidget(m_contentLayout->count() - 1, tools);
    tools->capture = [this] { return Snapshot{m_board, ModeId::Casual, 1, m_score, 0}; };
    tools->restore = [this](const Snapshot &s) {
        m_boardWidget->resetForNewGame();
        m_board = s.board;
        m_score = s.score;

        m_shuffleToast->hide();
        updateHud();
    };
    tools->restart = [this] { startGame(); };
    tools->saved = [this] { emit savedGame(); };
    auto pause = new QPushButton("暂停");
    pause->setObjectName("pauseBtn");
    topRow->insertWidget(1, pause);
    auto dialog = new ConfirmDialog(this);
    dialog->setCancelButton({});
    dialog->setConfirmButton(":/ui/continue_btn.png");
    connect(pause, &QPushButton::clicked, this, [this, dialog] {
        if (!m_boardWidget->isBusy())
            dialog->showMessage("游戏暂停中");
    });
    auto finish = new QPushButton("结束本局");
    topRow->addWidget(finish);
    connect(finish, &QPushButton::clicked, this, [this] {
        if (m_boardWidget->isBusy())
            return;
        QSettings settings;
        int best = settings.value("best", 0).toInt();
        settings.setValue("best", qMax(best, m_score));
        QMessageBox::information(this, "休闲结算",
                                 QString("本局 %1 分    最高 %2 分%3")
                                     .arg(m_score)
                                     .arg(qMax(best, m_score))
                                     .arg(m_score > best ? "\n刷新纪录！" : ""));
        emit backClicked();
    });
    startGame();
}

void CasualPage::startGame()
{
    // 可能在上次动画播到一半时退出重进：先换新盘，再让棋盘停掉时间轴、清空动画状态
    m_board.generate();
    m_boardWidget->resetForNewGame();
    m_score = 0;
    updateHud();
    m_toastTimer->stop();
    m_shuffleToast->hide();
    m_boardWidget->setInputEnabled(true);
    tools->reset();
}

void CasualPage::updateHud()
{
    if (tools)
        tools->refresh();
    static_cast<ScorePlate *>(m_hud)->setScore(m_score);
}

void CasualPage::showShuffleToast()
{
    m_shuffleToast->adjustSize();
    m_shuffleToast->move((m_boardWidget->width() - m_shuffleToast->width()) / 2,
                         (m_boardWidget->height() - m_shuffleToast->height()) / 2);
    m_shuffleToast->show();
    m_shuffleToast->raise();
    m_toastTimer->start(1200);
}

void CasualPage::restoreGame(const Snapshot &s) {
    startGame();
    tools->load(s);
}
