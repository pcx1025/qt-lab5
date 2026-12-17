#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "chatserver.h"

#include <QMessageBox>
#include <QTime>
#include <QCloseEvent>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    resize(940, 580);                       // 初始尺寸，避免用户列表被挤掉
    ui->logEditor->setMinimumWidth(560);

    m_chatServer = new ChatServer(this);
    connect(m_chatServer, &ChatServer::logMessage, this, &MainWindow::logMessage);
    connect(m_chatServer, &ChatServer::userListChanged, this, &MainWindow::updateUserList);

    logMessage(QStringLiteral("服务器未启动，端口 %1").arg(ui->spinPort->value()));
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_btnStartStop_clicked()
{
    if (m_chatServer->isListening()) {
        m_chatServer->stopServer();
        ui->btnStartStop->setText(QStringLiteral("启动服务器"));
        ui->labelState->setText(QStringLiteral("状态：已停止"));
        return;
    }

    if (!m_chatServer->startServer(static_cast<quint16>(ui->spinPort->value()))) {
        QMessageBox::critical(this, QStringLiteral("错误"),
                              QStringLiteral("无法启动服务器，端口可能被占用。"));
        return;
    }
    ui->btnStartStop->setText(QStringLiteral("停止服务器"));
    ui->labelState->setText(QStringLiteral("状态：监听中（端口 %1）").arg(ui->spinPort->value()));
    logMessage(QStringLiteral("服务器已启动，监听端口 %1").arg(ui->spinPort->value()));
}

bool MainWindow::startServerForTest()
{
    if (!m_chatServer->startServer(static_cast<quint16>(ui->spinPort->value())))
        return false;
    ui->btnStartStop->setText(QStringLiteral("停止服务器"));
    ui->labelState->setText(QStringLiteral("状态：监听中（端口 %1）").arg(ui->spinPort->value()));
    logMessage(QStringLiteral("服务器已启动（自动测试模式），监听端口 %1").arg(ui->spinPort->value()));
    return true;
}

void MainWindow::on_chkThreadPool_toggled(bool checked)
{
    m_chatServer->setUseThreadPool(checked);
    logMessage(checked ? QStringLiteral("已开启线程池广播（选做功能）")
                       : QStringLiteral("已关闭线程池广播"));
}

void MainWindow::logMessage(const QString &message)
{
    ui->logEditor->appendPlainText(QStringLiteral("[%1] %2")
        .arg(QTime::currentTime().toString("HH:mm:ss"), message));
}

void MainWindow::updateUserList(const QStringList &users)
{
    ui->listUsers->clear();
    ui->listUsers->addItems(users);
    ui->labelOnline->setText(QStringLiteral("在线用户：%1 人").arg(users.size()));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    m_chatServer->stopServer();
    event->accept();
}
