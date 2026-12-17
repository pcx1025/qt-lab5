#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.show();

    // 自动化测试开关：--autostart 直接开始监听
    if (a.arguments().contains(QStringLiteral("--autostart")))
        w.startServerForTest();

    return a.exec();
}
