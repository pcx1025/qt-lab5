#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "chatclient.h"

#include <QJsonArray>
#include <QMessageBox>
#include <QTime>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    resize(900, 600);

    m_client = new ChatClient(this);
    connect(m_client, &ChatClient::connectedToServer, this, &MainWindow::on_connectedToServer);
    connect(m_client, &ChatClient::disconnectedFromServer, this, &MainWindow::on_disconnectedFromServer);
    connect(m_client, &ChatClient::jsonReceived, this, &MainWindow::on_jsonReceived);
    connect(m_client, &ChatClient::logMessage, this, &MainWindow::on_logMessage);
}

MainWindow::~MainWindow()
{
    delete ui;
}

// ---------------- 登录 ----------------
void MainWindow::on_btnLogin_clicked()
{
    const QString nick = ui->leNick->text().trimmed();
    if (nick.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请输入昵称。"));
        ui->leNick->setFocus();
        return;
    }
    const QString host = ui->leHost->text().trimmed().isEmpty()
                             ? QStringLiteral("127.0.0.1") : ui->leHost->text().trimmed();
    m_nickName = nick;
    ui->btnLogin->setEnabled(false);
    m_client->connectToServer(host, static_cast<quint16>(ui->spinPort->value()));
}

void MainWindow::on_connectedToServer()
{
    ui->btnLogin->setEnabled(true);
    ui->stack->setCurrentWidget(ui->pageChat);
    setChatEnabled(true);
    appendChat(QStringLiteral("*** 已连接到服务器 ***"));

    QJsonObject login;
    login[QStringLiteral("type")] = QStringLiteral("login");
    login[QStringLiteral("username")] = m_nickName;
    m_client->sendJson(login);
}

void MainWindow::on_disconnectedFromServer()
{
    ui->btnLogin->setEnabled(true);
    setChatEnabled(false);
    appendChat(QStringLiteral("*** 与服务器断开连接 ***"));
    ui->stack->setCurrentWidget(ui->pageLogin);
    QMessageBox::warning(this, QStringLiteral("连接断开"),
                         QStringLiteral("与服务器的连接已断开（服务器可能已关闭）。"));
}

void MainWindow::autoLogin(const QString &nick)
{
    ui->leNick->setText(nick);
    on_btnLogin_clicked();
}

// ---------------- 发送 ----------------
void MainWindow::on_btnSend_clicked()
{
    const QString text = ui->leMessage->text().trimmed();
    if (text.isEmpty())
        return;
    if (!m_client->isConnected()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("尚未连接服务器。"));
        return;
    }

    QJsonObject msg;
    msg[QStringLiteral("type")] = QStringLiteral("message");
    msg[QStringLiteral("text")] = text;

    // 选做：私聊（下拉框选择某个用户而不是“所有人”）
    const QString target = ui->cmbTarget->currentText();
    if (target != QStringLiteral("所有人"))
        msg[QStringLiteral("to")] = target;

    m_client->sendJson(msg);
    ui->leMessage->clear();
    ui->leMessage->setFocus();
}

void MainWindow::on_btnExit_clicked()
{
    m_client->disconnectFromServer();
    ui->stack->setCurrentWidget(ui->pageLogin);
    setChatEnabled(false);
}

// ---------------- 接收 ----------------
void MainWindow::on_jsonReceived(const QJsonObject &json)
{
    const QString type = json.value(QStringLiteral("type")).toString();

    if (type == QLatin1String("message")) {
        const QString sender = json.value(QStringLiteral("sender")).toString();
        const QString text = json.value(QStringLiteral("text")).toString();
        const QString to = json.value(QStringLiteral("to")).toString();
        if (!to.isEmpty())
            appendChat(QStringLiteral("[私聊] %1 → %2: %3").arg(sender, to, text));
        else
            appendChat(QStringLiteral("%1: %2").arg(sender, text));
    } else if (type == QLatin1String("newuser")) {
        appendChat(QStringLiteral("*** %1 加入了聊天室 ***")
                       .arg(json.value(QStringLiteral("username")).toString()));
    } else if (type == QLatin1String("userdisconnected")) {
        appendChat(QStringLiteral("*** %1 离开了聊天室 ***")
                       .arg(json.value(QStringLiteral("username")).toString()));
    } else if (type == QLatin1String("userlist")) {
        QStringList users;
        const QJsonArray arr = json.value(QStringLiteral("userlist")).toArray();
        for (const QJsonValue &v : arr)
            users << v.toString();
        updateUserList(users);
    }
}

void MainWindow::on_logMessage(const QString &message)
{
    statusBar()->showMessage(message, 5000);
}

// ---------------- 辅助 ----------------
void MainWindow::appendChat(const QString &text)
{
    ui->txtChat->appendPlainText(QStringLiteral("[%1] %2")
        .arg(QTime::currentTime().toString("HH:mm:ss"), text));
}

void MainWindow::updateUserList(const QStringList &users)
{
    ui->listUsers->clear();
    ui->listUsers->addItems(users);

    const QString current = ui->cmbTarget->currentText();
    ui->cmbTarget->clear();
    ui->cmbTarget->addItem(QStringLiteral("所有人"));
    for (const QString &u : users) {
        if (u != m_nickName)
            ui->cmbTarget->addItem(u);
    }
    const int idx = ui->cmbTarget->findText(current);
    ui->cmbTarget->setCurrentIndex(idx >= 0 ? idx : 0);
}

void MainWindow::setChatEnabled(bool enabled)
{
    ui->txtChat->setEnabled(enabled);
    ui->leMessage->setEnabled(enabled);
    ui->btnSend->setEnabled(enabled);
    ui->btnExit->setEnabled(enabled);
    ui->listUsers->setEnabled(enabled);
    ui->cmbTarget->setEnabled(enabled);
}
