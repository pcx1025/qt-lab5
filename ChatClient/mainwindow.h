#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QJsonObject>

class ChatClient;

namespace Ui { class MainWindow; }

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    // 自动化测试用：自动填入昵称并登录
    void autoLogin(const QString &nick);

private slots:
    void on_btnLogin_clicked();
    void on_btnSend_clicked();
    void on_btnExit_clicked();
    void on_connectedToServer();
    void on_disconnectedFromServer();
    void on_jsonReceived(const QJsonObject &json);
    void on_logMessage(const QString &message);

private:
    void appendChat(const QString &text);
    void updateUserList(const QStringList &users);
    void setChatEnabled(bool enabled);

    Ui::MainWindow *ui;
    ChatClient *m_client = nullptr;
    QString m_nickName;
};

#endif // MAINWINDOW_H
