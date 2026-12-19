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
    // 美术字图片按钮：图片自带"开始游戏"笔画，按钮不设文字；布局用 AlignHCenter 居中
    QPushButton* start = makeArtButton(":/ui/start_btn.png");
    start->setObjectName("startBtn");
    connect(start, &QPushButton::clicked, this, &StartPage::startClicked);

    QPushButton* settings = new QPushButton();
    settings->setFixedSize(32,32);
    settings->setCursor(Qt::PointingHandCursor);
    settings->setIcon(QIcon(":/icons/settings.png"));
    settings->setIconSize(QSize(32,32));
    // 自身样式表优先于 content 的通用 QPushButton 规则。
    // padding 必须清零：content 里 QPushButton 的 padding: 8px 18px 会把 32px 按钮的内容区挤成负数，图标不显示
    settings->setStyleSheet("background: transparent; padding: 0px;");
    connect(settings, &QPushButton::clicked, this, &StartPage::settingsClicked);

    m_contentLayout->addStretch();
    m_contentLayout->addWidget(title);
    m_contentLayout->addStretch();
    m_contentLayout->addWidget(start, 0, Qt::AlignHCenter);
    m_contentLayout->addStretch();
    m_contentLayout->addWidget(settings);
}
