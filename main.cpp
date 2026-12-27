#include "art.h"
#include "widget.h"
#include "basiclayout.h"

#include <QApplication>
#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setOrganizationName("GemFlow");

    // 全局字体：assets 里的第一个字体 ClawdMono-Bold（爪迹等宽 Bold），
    // 注册一次后设为应用默认字体，所有页面/控件默认都继承它
    QFont appFont = a.font();
    appFont.setFamily(BasicLayout::uiFontFamily());
    a.setFont(appFont);

    // 应用图标：任务栏、Alt+Tab、弹窗默认都用它（exe 文件图标由 app.rc 嵌入的 app.ico 提供）
    a.setWindowIcon(QIcon(Art::pix(":/icons/app.png")));

    Widget w;
    w.show();
    return QCoreApplication::exec();
}
