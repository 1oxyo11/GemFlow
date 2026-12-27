#ifndef STARDIALOG_H
#define STARDIALOG_H

#include <QPixmap>
#include <QString>
#include <QWidget>

class QLabel;
class QPushButton;

// 通关结算弹窗（竖版）：盖在卡片上的半透明遮罩 + 竖版边框图（3:4，按星数分三张素材
// result_1star / result_2star / result_3star，图里已画好亮/暗三颗星）。
// 顶部翼牌写"第 N 关完成！"，星星下方空白区从上到下是"最终得分"小标题、大号最终得分、
// "消除得分 / 剩余步数（或剩余时间）奖励"两行明细，底部显示选关和下一关，末关只显示选关。
// 用法同 ConfirmDialog：showResult 显示，点主按钮 hide 并发 confirmed；父页面尺寸变化自动重排
class StarDialog : public QWidget
{
    Q_OBJECT

public:
    explicit StarDialog(QWidget *parent);
    // bonusLabel 是明细第二行的奖励名称：步数模式"剩余步数奖励"、限时模式传"剩余时间奖励"
    void showResult(const QString &title, int stars, int finalScore, int actualScore, int bonus,
                    const QString &bonusLabel = QStringLiteral("剩余步数奖励"));

    void setFinal(bool last);
  signals:
    void returnRequested();
    void confirmed();

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QRect frameRect() const;
    void updateLayout();

    QPixmap m_starPix[3]; // 1/2/3 星素材，下标 = 星数 - 1
    int m_stars = 1;      // 当前显示几星（决定画哪张图）
    QLabel *m_title = nullptr;        // 顶部翼牌里的标题
    QLabel *m_scoreCaption = nullptr; // "最终得分"小标题
    QLabel *m_scoreValue = nullptr;   // 大号最终得分数字
    QLabel *m_detail = nullptr;       // 两行明细：消除得分 / 剩余步数（时间）奖励
    QPushButton *back;
    QPushButton *m_confirmBtn = nullptr; // 下一关或末关返回
};
#endif // STARDIALOG_H
