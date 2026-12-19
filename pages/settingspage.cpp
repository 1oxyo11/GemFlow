#include "settingspage.h"

#include <QPushButton>
#include <QVBoxLayout>

SettingsPage::SettingsPage(QWidget *parent)
    : BasicLayout(parent)
{
    // 内容区暂空，只放底部返回按钮（回 StartPage）
    QPushButton *back = makeArtButton(":/ui/back_btn.png");
    back->setObjectName("backBtn");
    connect(back, &QPushButton::clicked, this, &SettingsPage::backClicked);

    m_contentLayout->addStretch();
    m_contentLayout->addWidget(back, 0, Qt::AlignHCenter);
}
