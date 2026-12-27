#include "playtools.h"
#include "boardwidget.h"
#include <QDialog>
#include <QBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QMessageBox>
#include <QSettings>
#include <QTimer>

PlayTools::PlayTools(BoardWidget *b, ModeId mode, QWidget *parent) : QWidget(parent), board(b) {
    setObjectName("tools");
    setAttribute(Qt::WA_StyledBackground, true);
    auto stack = new QVBoxLayout(this);
    stack->setContentsMargins(5, 4, 5, 5);
    stack->setSpacing(2);
    progress = new QLabel;
    progress->setAlignment(Qt::AlignCenter);
    stack->addWidget(progress);
    auto bar = new QHBoxLayout;
    bar->setSpacing(4);
    stack->addLayout(bar);
    setStyleSheet(
        "#tools{background:#215256;border:1px solid #f3c96a;border-radius:11px;} "
        "QPushButton:focus{border:2px solid #cd792c;}"
        "QPushButton{background:#fff9ec;color:#412f30;border:1px solid #9c8777;border-radius:8px;padding:4px "
        "3px;font-size:14px;} QPushButton:hover{background:#ffe6a4} QPushButton:pressed{background:#efc971} "
        "QPushButton:disabled{color:#71655e;background:#ede8de} "
        "QLabel{background:#fffaf0;color:#483643;font-size:13px;border-radius:5px;}");
    auto add = [&](QString text, auto action) {
        auto btn = new QPushButton(text);
        bar->addWidget(btn);
        btn->setCursor(Qt::PointingHandCursor);
        connect(btn, &QPushButton::clicked, this, [this, action] {
            if (!board->isBusy() && board->allow())
                action();
        });
        return btn;
    };
    add("提示", [b] { b->suggest(); });
    add(mode == ModeId::Moves ? "洗牌-1" : "洗牌", [b] { b->shuffleNow(); });
    if (mode != ModeId::Timed) {
        undo = add("撤销", [this] { step(-1); });
        redo = add("重做", [this] { step(1); });
    }
    watch = add("回放", [this] { replay(); });
    add("重开", [this] {
        pause();
        if (QMessageBox::question(this, "重新开始", "放弃本局并重新开始？") == QMessageBox::Yes)
            restart();
        else
            resume();
    });
    add("保存退出", [this] { persist(); });
    for (auto signal : {&BoardWidget::validSwap, &BoardWidget::manualShuffle})
        connect(board, signal, this, [this] { changed = true; });
    connect(board, &BoardWidget::boardIdle, this, [this] {
        if (changed) {
            history.record(capture());
            changed = false;
            refresh();
        }
    });
}
void PlayTools::reset() {
    changed = false;
    history = {};
    history.record(capture());
    refresh();
}
void PlayTools::refresh() {
    auto s = capture();
    if (undo) {
        undo->setEnabled(history.cursor > 0);
        redo->setEnabled(history.cursor + 1 < history.states.size());
    }
    watch->setEnabled(history.cursor > 0);
    if (s.mode == ModeId::Casual) {
        progress->setText(QString("休闲最高分  %1").arg(QSettings().value("best", 0).toInt()));
        return;
    }
    int target = s.mode == ModeId::Timed ? ScoreManager::timedTargetForLevel(s.level)
                                         : ScoreManager::targetForLevel(s.level);
    int percent = qMin(100, int(100LL * s.score / qMax(1, target)));
    bool low = s.budget <= (s.mode == ModeId::Timed ? 10000 : 3);
    progress->setText(QString("%1%   ★ %2    ★★ %3    ★★★ %4")
                          .arg(percent)
                          .arg(ScoreManager::threshold(target, 1))
                          .arg(ScoreManager::threshold(target, 2))
                          .arg(ScoreManager::threshold(target, 3)));
    progress->setStyleSheet(QString("color:%1;background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 "
                                    "#c0e6ce,stop:%2 #c0e6ce,stop:%3 #fff9eb,stop:1 #fff9eb)")
                                .arg(low ? "#b12624" : "#453337")
                                .arg(percent * .00999)
                                .arg(percent * .00999 + .001));
}
void PlayTools::load(const Snapshot &s) {
    restore(s);
    reset();
}
void PlayTools::step(int delta) {
    int next = history.cursor + delta;
    if (next < 0 || next >= history.states.size())
        return;
    history.cursor = next;
    restore(history.states[next]);
    refresh();
}
void PlayTools::persist() {
    pause();
    if (Session::save(capture()))
        saved();
    else {
        QMessageBox::warning(this, "未能保存", "请检查存储空间和目录权限。本局仍可继续。");
        resume();
    }
}
void PlayTools::replay() {
    pause();
    // 回放控件绑定副本，计分与进度信号均未连接。
    GemBoard copy;
    QDialog dialog(this);
    dialog.setStyleSheet("QDialog{background:#fff2d5;} QLabel{color:#174a51;font-size:17px;} "
                         "QPushButton{color:#ffeebe;background:#225658;border:1px solid "
                         "#ca9041;padding:6px;border-radius:8px;} QPushButton:hover{background:#317474;}");
    dialog.setWindowTitle("回合回放");
    auto layout = new QVBoxLayout(&dialog);
    auto label = new QLabel;
    layout->addWidget(label);
    auto view = new BoardWidget(&copy);
    int side = qMin(360, board->width());
    view->setFixedSize(side, side);
    view->setInputEnabled(false);
    layout->addWidget(view, 0, Qt::AlignHCenter);
    auto row = new QHBoxLayout;
    layout->addLayout(row);
    QTimer timer;
    int index = 0;
    auto play = new QPushButton("播放");
    auto show = [&](int i) {
        index = qBound(0, i, history.cursor);
        auto s = history.states[index];
        copy = s.board;
        view->update();
        label->setText(QString("第 %1 / %2 步   得分 %3").arg(index).arg(history.cursor).arg(s.score));
        if (index == history.cursor) {
            timer.stop();
            play->setText("播放");
        }
    };
    auto prev = new QPushButton("上一步"), next = new QPushButton("下一步"), exit = new QPushButton("退出");
    for (auto button : {prev, play, next, exit})
        row->addWidget(button);
    connect(prev, &QPushButton::clicked, &dialog, [&] { show(index - 1); });
    connect(next, &QPushButton::clicked, &dialog, [&] { show(index + 1); });
    connect(exit, &QPushButton::clicked, &dialog, &QDialog::accept);
    connect(play, &QPushButton::clicked, &dialog, [&] {
        if (timer.isActive()) {
            timer.stop();
            play->setText("播放");
        } else {
            if (index == history.cursor)
                show(0);
            timer.start(900);
            play->setText("暂停");
        }
    });
    connect(&timer, &QTimer::timeout, &dialog, [&] { show(index + 1); });
    show(0);
    dialog.exec();
    resume();
}
