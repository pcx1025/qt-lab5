#include "chatclient.h"

#include <QJsonDocument>
#include <QJsonParseError>

ChatClient::ChatClient(QObject *parent)
    : QObject(parent)
{
    m_socket = new QTcpSocket(this);
    connect(m_socket, &QTcpSocket::connected, this, &ChatClient::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &ChatClient::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &ChatClient::onReadyRead);
    connect(m_socket, &QTcpSocket::errorOccurred, this, &ChatClient::onError);
}

void ChatClient::connectToServer(const QString &host, quint16 port)
{
    m_buffer.clear();
    emit logMessage(QStringLiteral("正在连接 %1:%2 ...").arg(host).arg(port));
    m_socket->connectToHost(host, port);
}

void ChatClient::disconnectFromServer()
{
    if (m_socket->state() != QAbstractSocket::UnconnectedState)
        m_socket->disconnectFromHost();
}

bool ChatClient::isConnected() const
{
    return m_socket->state() == QAbstractSocket::ConnectedState;
}

void ChatClient::sendJson(const QJsonObject &json)
{
    if (!isConnected()) {
        emit logMessage(QStringLiteral("发送失败：未连接到服务器"));
        return;
    }
    const QByteArray data = QJsonDocument(json).toJson(QJsonDocument::Compact) + "\n";
    m_socket->write(data);
    m_socket->flush();
}

void ChatClient::onConnected()
{
    emit connectedToServer();
}

void ChatClient::onDisconnected()
{
    emit disconnectedFromServer();
}

void ChatClient::onReadyRead()
{
    m_buffer.append(m_socket->readAll());
    int idx;
    while ((idx = m_buffer.indexOf('\n')) >= 0) {
        QByteArray line = m_buffer.left(idx).trimmed();
        m_buffer.remove(0, idx + 1);
        if (line.isEmpty())
            continue;
        QJsonParseError err;
        const QJsonDocument doc = QJsonDocument::fromJson(line, &err);
        if (err.error != QJsonParseError::NoError || !doc.isObject()) {
            emit logMessage(QStringLiteral("收到非法数据：%1").arg(QString::fromUtf8(line)));
            continue;
        }
        emit jsonReceived(doc.object());
    }
}

void ChatClient::onError(QAbstractSocket::SocketError)
{
    emit logMessage(QStringLiteral("网络错误：%1").arg(m_socket->errorString()));
}
