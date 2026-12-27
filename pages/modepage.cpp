#include "art.h"
#include "modepage.h"

#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

ModePage::ModePage(QWidget *parent) : BasicLayout(parent) {
    QLabel *title = new QLabel("选择模式");
    title->setObjectName("pageTitle");
    title->setAlignment(Qt::AlignCenter);

    // 模式按钮改成美术字图片按钮（同 StartPage 的开始按钮）：图片自带文字，按钮不设文字
    auto makeModeBtn = [](const QString &iconPath) {
        QPushButton *btn = makeArtButton(iconPath);
        btn->setObjectName("modeBtn");
        return btn;
    };
    QPushButton *fnq = new QPushButton();
    fnq->setFixedSize(114, 36);
    fnq->setText("玩法说明");
    fnq->setCursor(Qt::PointingHandCursor);
    fnq->setIcon(QIcon(Art::pix(":/icons/fnq.png")));
    fnq->setIconSize(QSize(32, 32));
    // 自身样式表优先于 content 的通用 QPushButton 规则。
    // padding 必须清零：content 里 QPushButton 的 padding: 8px 18px 会把 32px 按钮的内容区挤成负数，图标不显示
    fnq->setStyleSheet("background:#fff9ec; padding:0px;");
    connect(fnq, &QPushButton::clicked, this, &ModePage::fnqClicked);
    // fnq 图标按钮放左上角：横向一行 + 右侧 stretch，写法同 MovesPage 的返回/暂停按钮
    QHBoxLayout *topRow = new QHBoxLayout();
    topRow->addWidget(fnq);
    topRow->addStretch();
    auto home = makeArtButton(":/ui/back_btn.png", QSize(106, 32));
    connect(home, &QPushButton::clicked, this, &ModePage::homeClicked);
    topRow->addWidget(home);
    m_contentLayout->addLayout(topRow);
    m_contentLayout->addStretch();
    m_contentLayout->addWidget(title);
    m_contentLayout->addStretch();
    QPushButton *moves = makeModeBtn(":/ui/mode_moves.png");
    connect(moves, &QPushButton::clicked, this, &ModePage::movesClicked);
    m_contentLayout->addWidget(moves, 0, Qt::AlignHCenter);
    QPushButton *timed = makeModeBtn(":/ui/mode_timed.png");
    connect(timed, &QPushButton::clicked, this, &ModePage::timedClicked);
    m_contentLayout->addWidget(timed, 0, Qt::AlignHCenter);
    // 休闲模式：不经过选关页，点击后由 Widget 直接切到 CasualPage 开一局
    QPushButton *casual = makeModeBtn(":/ui/mode_casual.png");
    casual->setObjectName("casualBtn");
    connect(casual, &QPushButton::clicked, this, &ModePage::casualClicked);
    m_contentLayout->addWidget(casual, 0, Qt::AlignHCenter);
    m_contentLayout->addStretch();
}
