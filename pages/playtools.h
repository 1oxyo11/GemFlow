#pragma once
#include "session.h"
#include <QWidget>
#include <functional>

class BoardWidget;
class QPushButton;
class QLabel;
class PlayTools : public QWidget {
  public:
    PlayTools(BoardWidget *board, ModeId mode, QWidget *parent);
    std::function<Snapshot()> capture;
    std::function<void(const Snapshot &)> restore;
    std::function<void()> restart, saved, pause = [] {}, resume = [] {};
    void reset();
    void refresh();
    void load(const Snapshot &s);

  private:
    void step(int delta);
    void replay();
    void persist();
    QPushButton *undo = nullptr, *redo = nullptr, *watch;
    QLabel *progress;
    History history;
    BoardWidget *board;
    bool changed = false;
};
