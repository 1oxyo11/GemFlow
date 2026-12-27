#include "art.h"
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
constexpr int kLevelCount = 6; // 总共 6 关，3 列 × 2 行
constexpr int kColumns = 3;
constexpr int kButtonSize = 100; // 关卡圆盘逻辑边长，素材按 3 倍密度存成 324x324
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
        setFixedSize(116, 146);
        applyLockedState();
    }

    int level() const { return m_level; }
    bool isLocked() const { return m_locked; }

    ProgressStore::Result record;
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
        painter.setRenderHint(QPainter::Antialiasing);
        QRect coin(8, 0, kButtonSize, kButtonSize);
        if (!m_locked && (underMouse() || hasFocus()))
            coin.adjust(-3, 0, 3, 6);
        painter.drawPixmap(QRectF(coin), pix, QRectF(pix.rect()));
        const QStringList labels = {"初识宝石", "直线之力", "彩虹之心", "破冰之旅", "爆破冰谷", "双冰连锁"};
        painter.setBrush(QColor(255, 247, 221, 240));
        painter.setPen(QColor("#b28a54"));
        painter.drawRoundedRect(1, 101, 114, 43, 10, 10);
        QFont small(BasicLayout::uiFontFamily());
        small.setPixelSize(15);
        painter.setFont(small);
        painter.setPen(QColor("#123f49"));
        painter.drawText(QRect(0, 102, width(), 20), Qt::AlignCenter, labels[m_level - 1]);
        small.setPixelSize(13);
        painter.setFont(small);
        painter.setPen(QColor("#764527"));
        painter.drawText(QRect(0, 122, width(), 19), Qt::AlignCenter,
                         m_locked       ? "尚未解锁"
                         : record.stars ? QString("最高 %1").arg(record.bestScore)
                                        : "开始挑战");
        if (m_locked)
            return;
        // 数字画在圆盘内圈正中：内圈直径约为边长的 7 成，40px 下 1~2 位数都放得下
        QFont font(BasicLayout::uiFontFamily());
        font.setPixelSize(40);
        painter.setFont(font);
        painter.setPen(QColor("#2b2b2b"));
        painter.drawText(coin.translated(0, record.stars ? -7 : 0), Qt::AlignCenter,
                         QString::number(m_level));
        small.setPixelSize(16);
        painter.setFont(small);
        painter.setPen(QColor("#a2550d"));
        painter.drawText(coin.translated(0, 20), Qt::AlignCenter, QString(record.stars, QChar(0x2605)));
    }

private:
    void applyLockedState()
    {
        // 已解锁才给手型光标；锁定的点击在 LevelPage 的连接里被忽略
        setFocusPolicy(m_locked ? Qt::NoFocus : Qt::StrongFocus);
        setCursor(m_locked ? Qt::ArrowCursor : Qt::PointingHandCursor);
        update();
    }

    int m_level;
    bool m_locked;
    QPixmap m_lockedPix;   // 锁头素材
    QPixmap m_unlockedPix; // 空白圆盘素材（QPixmap 隐式共享，6 个按钮共用两份像素）
};

LevelPage::LevelPage(QWidget *parent)
    : BasicLayout(parent)
{
    // "关卡"标题图（带翅膀的手绘横幅）：素材按 3 倍显示密度存成 1080 宽，
    // 设 devicePixelRatio=3 后 QLabel 的逻辑尺寸是 360x97，居中在内容区顶部，1.5 倍缩放下也清晰
    QPixmap titlePix = Art::pix(":/ui/level_title.png");
    titlePix.setDevicePixelRatio(3.0);
    QLabel *title = new QLabel();
    title->setObjectName("levelTitle");
    title->setAlignment(Qt::AlignCenter);
    title->setPixmap(titlePix);

    // 关卡圆盘素材：锁头 = 未解锁，空白圆盘 = 已解锁（数字由 LevelButton::paintEvent 程序绘制）
    QPixmap lockedPix = Art::pix(":/ui/level_locked.png");
    QPixmap unlockedPix = Art::pix(":/ui/level_unlocked.png");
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

    m_contentLayout->addStretch(1);
    m_contentLayout->addWidget(title, 0, Qt::AlignHCenter);
    modeLabel = new QLabel;
    modeLabel->setObjectName("modeLabel");
    modeLabel->setStyleSheet("color:#165058;font-size:22px;");
    m_contentLayout->addWidget(modeLabel, 0, Qt::AlignCenter);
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
    modeLabel->setText(m_mode == ProgressStore::Mode::Timed ? "限时模式" : "步数模式");
    for (auto btn : m_levelButtons) {
        btn->record = ProgressStore::result(m_mode, btn->level());
        btn->setLocked(!ProgressStore::isUnlocked(m_mode, btn->level()));
        btn->update();
    }
}

void LevelPage::showEvent(QShowEvent *event)
{
    BasicLayout::showEvent(event);
    // 每次进入关卡选择页都重新读 progress.json：通关回来立刻看到新解锁的关卡，
    // 外部手动改了进度文件也能生效
    ProgressStore::reload();
    refreshLevels();
}
