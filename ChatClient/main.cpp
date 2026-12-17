#include "mainwindow.h"
#include <QApplication>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.show();

    // 自动化测试开关：--autologin=昵称
    for (const QString &arg : a.arguments()) {
        if (arg.startsWith(QStringLiteral("--autologin=")))
            w.autoLogin(arg.mid(int(QStringLiteral("--autologin=").size())));
    }

    return a.exec();
}
