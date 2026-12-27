#ifndef CONFIRMDIALOG_H
#define CONFIRMDIALOG_H

#include <QPixmap>
#include <QWidget>

class QLabel;
class QPushButton;

// 通用确认弹窗：覆盖在父页面卡片区域上的模态遮罩层（半透明黑底 + 横向手绘边框 + 提示文字 + 美术字按钮）。
// 边框复用素材 :/ui/dialog_frame.png：竖版原图裁掉透明边后逆时针转 90 度成横向，按 3 倍密度存成 1152x846（逻辑 384x282）。
// 用法：父页面里 new ConfirmDialog(this)；需要确认时调 showMessage(提示语)；
// 默认下面是"确定"/"取消"两个按钮，可用 setConfirmButton/setCancelButton 换图或隐藏（比如暂停弹窗只要一个"继续"）；
// 点主按钮发 confirmed()，点次按钮发 canceled()，两者都会先关掉弹窗；显示期间遮罩挡住底下所有点击
class ConfirmDialog : public QWidget
{
    Q_OBJECT

public:
    explicit ConfirmDialog(QWidget *parent = nullptr);

    void useRetryActions();
    void showMessage(const QString &message);
    // 换主/次按钮的美术字图片（142x32 同规格）；传空路径则隐藏该按钮
    void setConfirmButton(const QString &iconPath);
    void setCancelButton(const QString &iconPath);

signals:
    void confirmed();
    void canceled();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    QRect frameRect() const; // 横向边框在遮罩里的位置（水平垂直居中）
    void updateLayout();     // 遮罩铺满父页面卡片区，内容容器对齐边框内圈

    QLabel *m_message = nullptr;
    QPushButton *m_confirmBtn = nullptr; // 主按钮，默认"确定"
    QPushButton *m_cancelBtn = nullptr;  // 次按钮，默认"取消"
    QWidget *m_content = nullptr;        // 叠在边框内圈上的内容容器（提示文字 + 按钮）
    QPixmap m_framePix;                  // 横向手绘边框，3 倍密度
};
#endif // CONFIRMDIALOG_H
