#pragma once
#include <QWidget>

// 外层参与布局，棋盘始终居中且为正方形。切换屏幕时使用 Qt 的逻辑尺寸。
class BoardArea final : public QWidget {
    QWidget *board;

  public:
    explicit BoardArea(QWidget *view) : board(view) {
        view->setParent(this);
        setMinimumSize(210, 210);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }
    void resizeEvent(QResizeEvent *) override {
        int side = qMin(width(), height());
        board->setGeometry((width() - side) / 2, (height() - side) / 2, side, side);
    }
};
