#ifndef CHATCLIENT_H
#define CHATCLIENT_H

#include <QObject>
#include <QTcpSocket>
#include <QJsonObject>

// 客户端网络层：负责连接、收发 JSON（每行一个 JSON 对象）
class ChatClient : public QObject
{
    Q_OBJECT
public:
    explicit ChatClient(QObject *parent = nullptr);

    void connectToServer(const QString &host, quint16 port);
    void disconnectFromServer();
    bool isConnected() const;

public slots:
    void sendJson(const QJsonObject &json);

signals:
    void connectedToServer();
    void disconnectedFromServer();
    void jsonReceived(const QJsonObject &json);
    void logMessage(const QString &message);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onError(QAbstractSocket::SocketError err);

private:
    QTcpSocket *m_socket = nullptr;
    QByteArray m_buffer;
};

#endif // CHATCLIENT_H
