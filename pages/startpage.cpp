#include "art.h"
#include "session.h"
#include <QMenu>
#include "startpage.h"

#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

StartPage::StartPage(QWidget *parent)
    : BasicLayout(parent)
{
    QLabel* title = new QLabel("宝石消消乐");
    title->setObjectName("pageTitle");
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("QLabel#pageTitle{font-size:46px;color:#174958;}");
    auto subtitle = new QLabel("✦   G E M F L O W   ✦");
    subtitle->setStyleSheet("color:#955021;font-size:18px;font-weight:bold;");
    // 美术字图片按钮：图片自带"开始游戏"笔画，按钮不设文字；布局用 AlignHCenter 居中
    QPushButton* start = makeArtButton(":/ui/start_btn.png");
    start->setObjectName("startBtn");
    connect(start, &QPushButton::clicked, this, &StartPage::startClicked);

    QPushButton* settings = new QPushButton();
    settings->setFixedSize(102, 36);
    settings->setText("设置");
    settings->setCursor(Qt::PointingHandCursor);
    settings->setIcon(QIcon(Art::pix(":/icons/settings.png")));
    settings->setIconSize(QSize(32,32));
    // 自身样式表优先于 content 的通用 QPushButton 规则。
    // padding 必须清零：content 里 QPushButton 的 padding: 8px 18px 会把 32px 按钮的内容区挤成负数，图标不显示
    settings->setStyleSheet("background:#fff9ec; padding:0px;");
    connect(settings, &QPushButton::clicked, this, &StartPage::settingsClicked);

    m_contentLayout->addStretch();
    m_contentLayout->addWidget(title);
    m_contentLayout->addWidget(subtitle, 0, Qt::AlignHCenter);
    m_contentLayout->addStretch();
    m_contentLayout->addWidget(start, 0, Qt::AlignHCenter);
    m_contentLayout->addStretch();
    auto resume = new QPushButton("继续游戏");
    resume->setObjectName("resume");
    resume->setStyleSheet(
        "QPushButton{background:#fff9ec;border:1px solid #997f64;color:#382728;padding:7px 30px} "
        "QPushButton:disabled{color:#857c72;background:#eee9df} QPushButton:hover{background:#ffe7ab}");
    m_contentLayout->insertWidget(5, resume, 0, Qt::AlignHCenter);
    connect(resume, &QPushButton::clicked, this, [this, resume] {
        QMenu menu(this);
        for (int i = 0; i < 3; i++)
            if (auto s = Session::load(ModeId(i))) {
                auto text = QStringList{"步数", "限时", "休闲"}[i];
                if (i != 2)
                    text += QString(" · 第%1关 · %2%3")
                                .arg(s->level)
                                .arg(i == 0 ? s->budget : (s->budget + 999) / 1000)
                                .arg(i == 0 ? "步" : "秒");
                menu.addAction(text + QString("  %1 分").arg(s->score), this,
                               [this, i] { emit resumeClicked(i); });
            }
        menu.exec(resume->mapToGlobal(QPoint(0, resume->height())));
    });
    refresh();
    m_contentLayout->addWidget(settings);
}

void StartPage::refresh() {
    auto resume = findChild<QPushButton *>("resume");
    resume->setEnabled(Session::load(ModeId::Moves) || Session::load(ModeId::Timed) ||
                       Session::load(ModeId::Casual));
}
