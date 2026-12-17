#include "serverworker.h"

#include <QJsonDocument>
#include <QDebug>

ServerWorker::ServerWorker(QObject *parent)
    : QObject(parent)
{
}

bool ServerWorker::setSocketDescriptor(qintptr socketDescriptor)
{
    m_socket = new QTcpSocket(this);
    if (!m_socket->setSocketDescriptor(socketDescriptor)) {
        qWarning() << "setSocketDescriptor failed";
        m_socket->deleteLater();
        m_socket = nullptr;
        return false;
    }
    connect(m_socket, &QTcpSocket::readyRead, this, &ServerWorker::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ServerWorker::onDisconnected);
    return true;
}

void ServerWorker::sendJson(const QJsonObject &json)
{
    if (!m_socket)
        return;
    const QByteArray data = QJsonDocument(json).toJson(QJsonDocument::Compact) + "\n";
    m_socket->write(data);
    m_socket->flush();
}

// 读取并按行切分 JSON（每行一个 JSON 对象），处理半包
void ServerWorker::onReadyRead()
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
            emit logMessage(QStringLiteral("收到非法 JSON：%1").arg(QString::fromUtf8(line)));
            continue;
        }
        emit jsonReceived(this, doc.object());
    }
}

void ServerWorker::onDisconnected()
{
    emit disconnectedFromPeer(this);
    m_socket->deleteLater();
    m_socket = nullptr;
    deleteLater();                 // worker 生命周期结束
}
