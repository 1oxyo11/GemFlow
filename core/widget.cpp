#include <QSizeGrip>
#include <QWindow>
#include "session.h"
#include <QScreen>
#include <QGuiApplication>
#include "widget.h"
#include "basiclayout.h"
#include "startpage.h"
#include "modepage.h"
#include "levelpage.h"
#include "movespage.h"
#include "timedpage.h"
#include "casualpage.h"
#include "progressstore.h"
#include "fnqpage.h"
#include "settingspage.h"
#include<QVBoxLayout>
#include<QStackedWidget>
#include<QEvent>

// 因为我们是纯代码进行编写界面，所以我们不需要原本的UI文件
// 纯代码编写比较符合传统的前端编写

Widget::Widget(QWidget *parent)
    : QWidget(parent)
{
    // 窗口的基本设置
    setStyleSheet(
        "QMenu,QDialog,QMessageBox{background:#fff4dc;color:#392439;} QMenu::item{padding:9px 16px;} "
        "QMenu::item:selected{background:#136868;color:white;} QDialog QLabel{color:#392439;} QDialog "
        "QPushButton{background:#ffedc7;color:#453040;border:1px solid #ac7536;border-radius:7px;padding:6px "
        "10px;} QDialog QPushButton:hover{background:#f9d78b;}");
    this->setWindowTitle("宝石消消乐");
    // 必须在窗口显示之前设置
    this->setObjectName("mainWindow");
    this->setWindowFlags(Qt::FramelessWindowHint); //去掉默认的Windows边框，自己做实现
    this->setAttribute(Qt::WA_TranslucentBackground, true);

    // 窗口比卡片大一圈，四周的 kShadowMargin 透明边距用来画阴影
    this->resize(450 + BasicLayout::kShadowMargin * 2,
                 qMin(800 + BasicLayout::kShadowMargin * 2,
                      QGuiApplication::primaryScreen()->availableGeometry().height()));

    // 去掉 Win11 的 1px 系统边框（Qt 不会覆盖此属性，设一次即可）
    BasicLayout::removeSystemBorder(winId());

    // 多页面管理：采用QStackedWidget 铺满整个窗口；
    // 每页自己带一整套卡片/阴影/顶栏/拖动，页面之间只切当前显示页，窗口外框不动
    // 其是就是每一页都去继承一个基本的布局，也就是basiclayout中的内容
    QVBoxLayout *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0,0,0,0);
    rootLayout->setSpacing(0);

    m_stack = new QStackedWidget(this);
    StartPage *startPage = new StartPage();
    ModePage *modePage = new ModePage();
    LevelPage *levelPage = new LevelPage();
    MovesPage *movesPage = new MovesPage();
    TimedPage *timedPage = new TimedPage();
    CasualPage *casualPage = new CasualPage();
    FnqPage *fnqPage = new FnqPage();
    SettingsPage *settingsPage = new SettingsPage();
    m_stack->addWidget(startPage);
    m_stack->addWidget(modePage);
    m_stack->addWidget(levelPage);
    m_stack->addWidget(movesPage);
    m_stack->addWidget(timedPage);
    m_stack->addWidget(casualPage);
    m_stack->addWidget(fnqPage);
    m_stack->addWidget(settingsPage);
    rootLayout->addWidget(m_stack);
    grip = new QSizeGrip(this);
    grip->setToolTip("拖动调整窗口");
    grip->setFixedSize(18, 18);
    // 跨屏时只收小过大的窗口，保留用户已选择的较小尺寸。
    connect(windowHandle(), &QWindow::screenChanged, this, [this](QScreen *screen) {
        if (!screen)
            return;
        auto area = screen->availableGeometry();
        resize(size().boundedTo(area.size()));
        move(qBound(area.left(), x(), qMax(area.left(), area.right() - width() + 1)),
             qBound(area.top(), y(), qMax(area.top(), area.bottom() - height() + 1)));
    });
    auto home = [this, startPage] {
        startPage->refresh();
        m_stack->setCurrentWidget(startPage);
    };
    connect(modePage, &ModePage::homeClicked, this, home);
    connect(movesPage, &MovesPage::savedGame, this, home);
    connect(timedPage, &TimedPage::savedGame, this, home);
    connect(casualPage, &CasualPage::savedGame, this, home);
    connect(startPage, &StartPage::resumeClicked, this, [=](int mode) {
        auto s = Session::load(ModeId(mode));
        if (!s) {
            startPage->refresh();
            return;
        }
        if (mode == 0) {
            levelPage->setMode(ProgressStore::Mode::Moves);
            movesPage->restoreGame(*s);
            m_stack->setCurrentWidget(movesPage);
        }
        if (mode == 1) {
            levelPage->setMode(ProgressStore::Mode::Timed);
            timedPage->restoreGame(*s);
            m_stack->setCurrentWidget(timedPage);
        }
        if (mode == 2) {
            casualPage->restoreGame(*s);
            m_stack->setCurrentWidget(casualPage);
        }
    });

    // 页面跳转：StartPage 点击开始游戏 → ModePage
    connect(startPage, &StartPage::startClicked, this, [this, modePage](){
        m_stack->setCurrentWidget(modePage);
    });
    // ModePage 点击 "?" → FnqPage；FnqPage 点击返回 → ModePage
    connect(modePage, &ModePage::fnqClicked, this, [this, fnqPage](){
        m_stack->setCurrentWidget(fnqPage);
    });
    connect(fnqPage, &FnqPage::backClicked, this, [this, modePage](){
        m_stack->setCurrentWidget(modePage);
    });
    // ModePage 点击"步数模式" → LevelPage（关卡选择）：关卡页切到步数进度表 levels；
    // ModePage 点击"限时模式" → 同一个 LevelPage，切到限时进度表 timedLevels
    connect(modePage, &ModePage::movesClicked, this, [this, levelPage](){
        levelPage->setMode(ProgressStore::Mode::Moves);
        m_stack->setCurrentWidget(levelPage);
    });
    connect(modePage, &ModePage::timedClicked, this, [this, levelPage](){
        levelPage->setMode(ProgressStore::Mode::Timed);
        m_stack->setCurrentWidget(levelPage);
    });
    // ModePage 点击"休闲模式" → 不经过关卡选择页，直接开一局休闲模式（现阶段测试用：
    // 无步数、无时间限制，只累计显示分数，不判胜负、不写进度）
    connect(modePage, &ModePage::casualClicked, this, [this, casualPage](){
        casualPage->startGame();
        m_stack->setCurrentWidget(casualPage);
    });
    // LevelPage 点已解锁关卡 → 按当前模式进 MovesPage 或 TimedPage
    connect(levelPage, &LevelPage::levelSelected, this, [this, levelPage, movesPage, timedPage](int level){
        // 每次选关进入都重新开局（新棋盘、分数归零；限时模式同时重置并启动 120 秒倒计时）
        if (levelPage->mode() == ProgressStore::Mode::Timed) {
            timedPage->startLevel(level);
            m_stack->setCurrentWidget(timedPage);
            return;
        }
        movesPage->startLevel(level);
        m_stack->setCurrentWidget(movesPage);
    });
    // StartPage 点击设置图标 → SettingsPage
    connect(startPage, &StartPage::settingsClicked, this, [this, settingsPage](){
        m_stack->setCurrentWidget(settingsPage);
    });
    // 返回链路：MovesPage / TimedPage → LevelPage → ModePage；SettingsPage → StartPage
    connect(levelPage, &LevelPage::backClicked, this, [this, modePage](){
        m_stack->setCurrentWidget(modePage);
    });
    connect(movesPage, &MovesPage::backClicked, this, [this, levelPage](){
        m_stack->setCurrentWidget(levelPage);
    });
    connect(timedPage, &TimedPage::backClicked, this, [this, levelPage](){
        m_stack->setCurrentWidget(levelPage); // 关卡页模式仍是限时，回去直接再选限时关卡
    });
    connect(casualPage, &CasualPage::backClicked, this, [this, modePage](){
        m_stack->setCurrentWidget(modePage); // 休闲模式没有选关页，退出直接回模式选择
    });
    connect(settingsPage, &SettingsPage::backClicked, this, [this, startPage]() {
        startPage->refresh();
        m_stack->setCurrentWidget(startPage);
    });
}

void Widget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    // show() 之后关掉 DWM 的圆角/阴影（细节见 BasicLayout::disableDwmShadow）
    BasicLayout::disableDwmShadow(winId());
}

// 该函数主要和窗口最大化有关，这个开启变量在 BasicLayout 里(kEnableMaximize)，注意设置这个变量为true会开启最大化按钮
// 当然关于放大化防止界面布局撕裂的模块没做，所以说默认是false;
void Widget::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (BasicLayout::kEnableMaximize && event->type() == QEvent::WindowStateChange) {
        // 最大化时卡片铺满屏幕，圆角要收掉，否则四个角透明会露出后面的桌面；所有页面的卡片都要改
        const bool max = isMaximized();
        const QList<CardWidget *> cards = findChildren<CardWidget *>("card");
        for (CardWidget *card : cards)
            card->setCornerRadius(max ? 0 : 10);
    }
}




Widget::~Widget()
{
    // 为什么我们这里没有写销毁逻辑的原因很简单，因为我们的布局对象是 QVBoxLayout，所以销毁逻辑在父对象中
}

void Widget::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    if (grip) {
        grip->move(width() - BasicLayout::kShadowMargin - 16, height() - BasicLayout::kShadowMargin - 16);
        grip->raise();
    }
}
