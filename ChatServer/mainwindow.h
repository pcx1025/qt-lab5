#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class ChatServer;

namespace Ui { class MainWindow; }

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    // 自动化测试用：直接启动监听（不影响正常界面操作）
    bool startServerForTest();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void on_btnStartStop_clicked();
    void on_chkThreadPool_toggled(bool checked);
    void logMessage(const QString &message);
    void updateUserList(const QStringList &users);

private:
    Ui::MainWindow *ui;
    ChatServer *m_chatServer = nullptr;
};

#endif // MAINWINDOW_H
