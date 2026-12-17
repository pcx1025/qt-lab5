#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <QTcpServer>
#include <QJsonObject>
#include <QList>
#include <QThreadPool>

class ServerWorker;

// 服务器核心：监听端口、管理所有客户端连接、解析 JSON 并广播/私聊转发
class ChatServer : public QTcpServer
{
    Q_OBJECT
public:
    explicit ChatServer(QObject *parent = nullptr);
    ~ChatServer() override;

    bool startServer(quint16 port);
    void stopServer();

    QStringList userList() const;                       // 当前在线用户名
    ServerWorker *findWorkerByUser(const QString &name) const;

    // 线程池开关（选做）：广播时把每个客户端的发送任务投递到线程池
    void setUseThreadPool(bool on) { m_useThreadPool = on; }

signals:
    void logMessage(const QString &message);
    void userListChanged(const QStringList &users);

protected:
    void incomingConnection(qintptr socketDescriptor) override;

private slots:
    void onJsonReceived(ServerWorker *sender, const QJsonObject &doc);
    void onDisconnected(ServerWorker *sender);

private:
    void broadcast(const QJsonObject &message, ServerWorker *exclude = nullptr);
    void sendToUser(const QJsonObject &message, const QString &userName);
    void handleLogin(ServerWorker *sender, const QJsonObject &doc);
    void handleMessage(ServerWorker *sender, const QJsonObject &doc);
    void notifyUserList();

    QList<ServerWorker *> m_clients;
    QThreadPool m_pool;                 // 选做：线程池
    bool m_useThreadPool = false;
};

#endif // CHATSERVER_H
