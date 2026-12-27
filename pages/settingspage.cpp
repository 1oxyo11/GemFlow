#include <QSettings>
#include <QMessageBox>
#include <QCheckBox>
#include <QFile>
#include <QLabel>
#include "progressstore.h"
#include "session.h"
#include "settingspage.h"

#include <QPushButton>
#include <QVBoxLayout>

SettingsPage::SettingsPage(QWidget *parent)
    : BasicLayout(parent)
{
    auto title = new QLabel("游戏设置");
    title->setObjectName("pageTitle");
    m_contentLayout->addStretch();
    m_contentLayout->addWidget(title, 0, Qt::AlignCenter);
    auto toggle = [this](QString key, QString label, bool fallback) {
        auto box = new QCheckBox(label);
        box->setStyleSheet("QCheckBox{background:#fff5dc;color:#354347;border:1px solid "
                           "#ca9d63;border-radius:9px;padding:12px;font-size:18px;} "
                           "QCheckBox:hover,QCheckBox:focus{border-color:#177571;} "
                           "QCheckBox::indicator{width:18px;height:18px;border:2px solid "
                           "#9b7540;border-radius:10px;background:#fff9e6;} "
                           "QCheckBox::indicator:checked{background:qradialgradient(cx:.5,cy:.5,radius:.5,fx:"
                           ".5,fy:.5,stop:0 #188781,stop:.65 #156461,stop:.7 #ffefc2,stop:1 #fff7cd);}");
        box->setChecked(QSettings().value(key, fallback).toBool());
        connect(box, &QCheckBox::toggled, this, [key](bool on) { QSettings().setValue(key, on); });
        m_contentLayout->addWidget(box);
    };
    toggle("fast", "快速动画", false);
    toggle("autoHint", "空闲 9 秒后提示", true);
    toggle("contrast", "加深宝石标记边框", false);
    auto about = new QPushButton("关于游戏"), clear = new QPushButton("清除游戏进度");
    connect(about, &QPushButton::clicked, this, [this] {
        QMessageBox::about(this, "关于 GemFlow",
                           "GemFlow · 宝石消消乐\n北京交通大学课程项目\nQt Widgets · C++17");
    });
    clear->setStyleSheet("QPushButton{color:#962c26;background:#ffe1ca;border:1px solid #c37556;} "
                         "QPushButton:hover{background:#ffcbad;}");
    connect(clear, &QPushButton::clicked, this, [this] {
        if (QMessageBox::question(this, "清除进度", "删除关卡成绩、休闲纪录和三个模式的存档？",
                                  QMessageBox::Yes | QMessageBox::Cancel,
                                  QMessageBox::Cancel) != QMessageBox::Yes)
            return;
        if (QMessageBox::warning(this, "再次确认", "删除后无法撤销。确定清除？",
                                 QMessageBox::Yes | QMessageBox::Cancel,
                                 QMessageBox::Cancel) != QMessageBox::Yes)
            return;
        bool ok = true;
        for (auto path : {ProgressStore::filePath(), Session::path(ModeId::Moves),
                          Session::path(ModeId::Timed), Session::path(ModeId::Casual)})
            if (QFile::exists(path) && !QFile::remove(path))
                ok = false;
        ProgressStore::reload();
        QSettings().remove("best");
        if (!ok)
            QMessageBox::warning(this, "清除不完整", "部分文件无法删除，请检查目录权限。");
    });
    m_contentLayout->addWidget(about);
    m_contentLayout->addWidget(clear);

    QPushButton *back = makeArtButton(":/ui/back_btn.png");
    back->setObjectName("backBtn");
    connect(back, &QPushButton::clicked, this, &SettingsPage::backClicked);

    m_contentLayout->addStretch();
    m_contentLayout->addWidget(back, 0, Qt::AlignHCenter);
}
