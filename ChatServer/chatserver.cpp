#include "chatserver.h"
#include "serverworker.h"

#include <QJsonDocument>
#include <QJsonArray>
#include <QRunnable>
#include <QMetaObject>

// ======================================================================
// 线程池任务：把一次「发送」投递回 worker 所属线程（排队执行，保证线程安全）
// ======================================================================
namespace {
class SendJsonTask : public QRunnable
{
public:
    SendJsonTask(ServerWorker *worker, const QJsonObject &json)
        : m_worker(worker), m_json(json) {}

    void run() override
    {
        if (!m_worker)
            return;
        // worker 属于主线程，跨线程调用必须用 QueuedConnection
        QMetaObject::invokeMethod(m_worker, "sendJson", Qt::QueuedConnection,
                                  Q_ARG(QJsonObject, m_json));
    }

private:
    ServerWorker *m_worker;
    QJsonObject m_json;
};
} // namespace

ChatServer::ChatServer(QObject *parent)
    : QTcpServer(parent)
{
    m_pool.setMaxThreadCount(4);
}

ChatServer::~ChatServer()
{
    stopServer();
}

bool ChatServer::startServer(quint16 port)
{
    return listen(QHostAddress::Any, port);
}

void ChatServer::stopServer()
{
    if (isListening())
        close();

    const auto clients = m_clients;
    for (ServerWorker *w : clients) {
        if (w) {
            w->disconnect(this);
            w->deleteLater();
        }
    }
    m_clients.clear();
    emit logMessage(QStringLiteral("服务器已停止，所有连接已断开"));
    notifyUserList();
}

void ChatServer::incomingConnection(qintptr socketDescriptor)
{
    auto *worker = new ServerWorker(this);
    if (!worker->setSocketDescriptor(socketDescriptor)) {
        worker->deleteLater();
        return;
    }
    connect(worker, &ServerWorker::jsonReceived, this, &ChatServer::onJsonReceived);
    connect(worker, &ServerWorker::logMessage, this, &ChatServer::logMessage);
    connect(worker, &ServerWorker::disconnectedFromPeer, this, &ChatServer::onDisconnected);

    m_clients.append(worker);
    emit logMessage(QStringLiteral("新的用户连接上了（当前连接数 %1）").arg(m_clients.size()));
}

QStringList ChatServer::userList() const
{
    QStringList names;
    for (ServerWorker *w : m_clients) {
        if (w && !w->userName().isEmpty())
            names << w->userName();
    }
    return names;
}

ServerWorker *ChatServer::findWorkerByUser(const QString &name) const
{
    for (ServerWorker *w : m_clients) {
        if (w && w->userName() == name)
            return w;
    }
    return nullptr;
}

void ChatServer::notifyUserList()
{
    emit userListChanged(userList());
    QJsonObject msg;
    msg[QStringLiteral("type")] = QStringLiteral("userlist");
    msg[QStringLiteral("userlist")] = QJsonArray::fromStringList(userList());
    broadcast(msg);
}

// 广播：线程池开启时把发送任务投递到线程池，否则直接发送
void ChatServer::broadcast(const QJsonObject &message, ServerWorker *exclude)
{
    for (ServerWorker *w : m_clients) {
        if (!w || w == exclude)
            continue;
        if (m_useThreadPool)
            m_pool.start(new SendJsonTask(w, message));
        else
            w->sendJson(message);
    }
}

void ChatServer::sendToUser(const QJsonObject &message, const QString &userName)
{
    if (ServerWorker *w = findWorkerByUser(userName)) {
        if (m_useThreadPool)
            m_pool.start(new SendJsonTask(w, message));
        else
            w->sendJson(message);
    }
}

// ======================================================================
// JSON 处理
// ======================================================================
void ChatServer::onJsonReceived(ServerWorker *sender, const QJsonObject &doc)
{
    emit logMessage(QStringLiteral("收到 JSON：%1")
        .arg(QString::fromUtf8(QJsonDocument(doc).toJson(QJsonDocument::Compact))));

    const QJsonValue typeVal = doc.value(QStringLiteral("type"));
    if (!typeVal.isString())
        return;

    const QString type = typeVal.toString();
    if (type == QLatin1String("login"))
        handleLogin(sender, doc);
    else if (type == QLatin1String("message"))
        handleMessage(sender, doc);
}

void ChatServer::handleLogin(ServerWorker *sender, const QJsonObject &doc)
{
    const QString name = doc.value(QStringLiteral("username")).toString().trimmed();
    if (name.isEmpty())
        return;

    // 昵称重复处理：自动加后缀，保证用户列表唯一
    QString unique = name;
    int n = 2;
    while (findWorkerByUser(unique) && findWorkerByUser(unique) != sender) {
        unique = QStringLiteral("%1(%2)").arg(name).arg(n++);
    }
    sender->setUserName(unique);

    QJsonObject newUser;
    newUser[QStringLiteral("type")] = QStringLiteral("newuser");
    newUser[QStringLiteral("username")] = unique;
    broadcast(newUser);

    notifyUserList();
    emit logMessage(QStringLiteral("用户 %1 登录成功（在线 %2 人）")
                        .arg(unique).arg(userList().size()));
}

void ChatServer::handleMessage(ServerWorker *sender, const QJsonObject &doc)
{
    const QString text = doc.value(QStringLiteral("text")).toString().trimmed();
    if (text.isEmpty())
        return;
    if (sender->userName().isEmpty())          // 未登录不允许发消息
        return;

    // 选做：私聊 —— 带 to 字段则只转发给目标用户
    const QString to = doc.value(QStringLiteral("to")).toString().trimmed();
    if (!to.isEmpty()) {
        QJsonObject msg;
        msg[QStringLiteral("type")] = QStringLiteral("message");
        msg[QStringLiteral("text")] = text;
        msg[QStringLiteral("sender")] = sender->userName();
        msg[QStringLiteral("to")] = to;
        sendToUser(msg, to);
        sendToUser(msg, sender->userName());    // 回显给自己
        emit logMessage(QStringLiteral("私聊 %1 → %2：%3").arg(sender->userName(), to, text));
        return;
    }

    QJsonObject msg;
    msg[QStringLiteral("type")] = QStringLiteral("message");
    msg[QStringLiteral("text")] = text;
    msg[QStringLiteral("sender")] = sender->userName();
    broadcast(msg, sender);                     // 广播给其他人
    sender->sendJson(msg);                      // 回显给自己
    emit logMessage(QStringLiteral("广播 %1：%2").arg(sender->userName(), text));
}

void ChatServer::onDisconnected(ServerWorker *sender)
{
    const QString name = sender ? sender->userName() : QString();
    m_clients.removeAll(sender);

    if (!name.isEmpty()) {
        QJsonObject msg;
        msg[QStringLiteral("type")] = QStringLiteral("userdisconnected");
        msg[QStringLiteral("username")] = name;
        broadcast(msg);
        emit logMessage(QStringLiteral("用户 %1 已退出（在线 %2 人）")
                            .arg(name).arg(userList().size()));
    } else {
        emit logMessage(QStringLiteral("一个未登录的连接已断开"));
    }
    notifyUserList();
}
