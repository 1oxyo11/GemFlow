#include "levelpage.h"
#include "progressstore.h"

#include <QAbstractButton>
#include <QFont>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QShowEvent>
#include <QVBoxLayout>

namespace {
constexpr int kLevelCount = 12;     // 总共 12 关，3 列 × 4 行
constexpr int kColumns = 3;
constexpr int kButtonSize = 108;    // 关卡圆盘逻辑边长，素材按 3 倍密度存成 324x324
}

// 关卡圆盘按钮：未解锁画锁头素材；已解锁画空白圆盘素材，再用 QPainter 把关卡数字画在正中，
// 这样 1~N 关共用两张素材，不用每关单独出一张带数字的图。
// 锁定状态运行中可切换（通关后解锁下一关），两张素材都留着按状态选画
class LevelButton : public QAbstractButton
{
public:
    LevelButton(int level, bool locked, const QPixmap &lockedPix, const QPixmap &unlockedPix)
        : m_level(level), m_locked(locked), m_lockedPix(lockedPix), m_unlockedPix(unlockedPix)
    {
        setFixedSize(kButtonSize, kButtonSize);
        applyLockedState();
    }

    int level() const { return m_level; }
    bool isLocked() const { return m_locked; }

    void setLocked(bool locked)
    {
        if (m_locked == locked)
            return;
        m_locked = locked;
        applyLockedState();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        // 按下时整体下移 2px，和美术字按钮的按压反馈一致
        if (isDown() && !m_locked)
            painter.translate(0, 2);
        // 素材 3 倍密度，逻辑尺寸正好 108x108；源矩形取整张图，目标矩形取整个按钮，按逻辑坐标映射
        const QPixmap &pix = m_locked ? m_lockedPix : m_unlockedPix;
        painter.drawPixmap(QRectF(rect()), pix, QRectF(pix.rect()));
        if (m_locked)
            return;
        // 数字画在圆盘内圈正中：内圈直径约为边长的 7 成，40px 下 1~2 位数都放得下
        QFont font(BasicLayout::uiFontFamily());
        font.setPixelSize(40);
        painter.setFont(font);
        painter.setPen(QColor("#2b2b2b"));
        painter.drawText(rect(), Qt::AlignCenter, QString::number(m_level));
    }

private:
    void applyLockedState()
    {
        // 已解锁才给手型光标；锁定的点击在 LevelPage 的连接里被忽略
        setCursor(m_locked ? Qt::ArrowCursor : Qt::PointingHandCursor);
        update();
    }

    int m_level;
    bool m_locked;
    QPixmap m_lockedPix;   // 锁头素材
    QPixmap m_unlockedPix; // 空白圆盘素材（QPixmap 隐式共享，12 个按钮共用两份像素）
};

LevelPage::LevelPage(QWidget *parent)
    : BasicLayout(parent)
{
    // "关卡"标题图（带翅膀的手绘横幅）：素材按 3 倍显示密度存成 1080 宽，
    // 设 devicePixelRatio=3 后 QLabel 的逻辑尺寸是 360x97，居中在内容区顶部，1.5 倍缩放下也清晰
    QPixmap titlePix(":/ui/level_title.png");
    titlePix.setDevicePixelRatio(3.0);
    QLabel *title = new QLabel();
    title->setObjectName("levelTitle");
    title->setAlignment(Qt::AlignCenter);
    title->setPixmap(titlePix);

    // 关卡圆盘素材：锁头 = 未解锁，空白圆盘 = 已解锁（数字由 LevelButton::paintEvent 程序绘制）
    QPixmap lockedPix(":/ui/level_locked.png");
    QPixmap unlockedPix(":/ui/level_unlocked.png");
    lockedPix.setDevicePixelRatio(3.0);
    unlockedPix.setDevicePixelRatio(3.0);

    QGridLayout *grid = new QGridLayout();
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(12);
    for (int i = 0; i < kLevelCount; ++i) {
        const int level = i + 1;
        // 锁定状态来自本地 progress.json 的当前模式进度表：第 1 关恒解锁，其余要同模式前一关已通关
        LevelButton *btn = new LevelButton(level, !ProgressStore::isUnlocked(m_mode, level), lockedPix, unlockedPix);
        btn->setObjectName(QString("levelBtn%1").arg(level));
        // 所有按钮都接 clicked，锁定的点击在槽里忽略：解锁后直接生效，不用重新连接
        connect(btn, &QAbstractButton::clicked, this, [this, btn]() {
            if (!btn->isLocked())
                emit levelSelected(btn->level());
        });
        m_levelButtons.append(btn);
        grid->addWidget(btn, i / kColumns, i % kColumns, Qt::AlignCenter);
    }
    // 网格左右各加一个 stretch，保证整块水平居中
    QHBoxLayout *gridRow = new QHBoxLayout();
    gridRow->addStretch();
    gridRow->addLayout(grid);
    gridRow->addStretch();

    QPushButton *back = makeArtButton(":/ui/back_btn.png");
    back->setObjectName("backBtn");
    connect(back, &QPushButton::clicked, this, &LevelPage::backClicked);

    m_contentLayout->addSpacing(12);
    m_contentLayout->addWidget(title, 0, Qt::AlignHCenter);
    m_contentLayout->addStretch(1);
    m_contentLayout->addLayout(gridRow);
    m_contentLayout->addStretch(1);
    m_contentLayout->addWidget(back, 0, Qt::AlignHCenter);
}

void LevelPage::setMode(ProgressStore::Mode mode)
{
    m_mode = mode;
    refreshLevels();
}

ProgressStore::Mode LevelPage::mode() const
{
    return m_mode;
}

void LevelPage::refreshLevels()
{
    for (LevelButton *btn : m_levelButtons)
        btn->setLocked(!ProgressStore::isUnlocked(m_mode, btn->level()));
}

void LevelPage::showEvent(QShowEvent *event)
{
    BasicLayout::showEvent(event);
    // 每次进入关卡选择页都重新读 progress.json：通关回来立刻看到新解锁的关卡，
    // 外部手动改了进度文件也能生效
    ProgressStore::reload();
    refreshLevels();
}
