#ifndef SERVERWORKER_H
#define SERVERWORKER_H

#include <QObject>
#include <QJsonObject>
#include <QTcpSocket>

// 每个客户端连接对应一个 ServerWorker，负责该 socket 的收发（参考教学实现）
class ServerWorker : public QObject
{
    Q_OBJECT
public:
    explicit ServerWorker(QObject *parent = nullptr);

    bool setSocketDescriptor(qintptr socketDescriptor);
    QString userName() const { return m_userName; }
    void setUserName(const QString &name) { m_userName = name; }

public slots:
    void sendJson(const QJsonObject &json);

signals:
    void jsonReceived(ServerWorker *sender, const QJsonObject &doc);
    void disconnectedFromPeer(ServerWorker *sender);
    void logMessage(const QString &message);

private slots:
    void onReadyRead();
    void onDisconnected();

private:
    QTcpSocket *m_socket = nullptr;
    QByteArray m_buffer;     // 粘包/半包处理缓冲
    QString m_userName;
};

#endif // SERVERWORKER_H
