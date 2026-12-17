#include "chatserver.h"
#include "serverworker.h"

#include <QJsonValue>
#include <QJsonArray>

ChatServer::ChatServer(QObject *parent)
    : QTcpServer(parent)
{
}

ChatServer::~ChatServer()
{
    stopServer();
}

void ChatServer::incomingConnection(qintptr socketDescriptor)
{
    auto *worker = new ServerWorker(this);

    if (!worker->setSocketDescriptor(socketDescriptor)) {
        emit logMessage(QStringLiteral("设置套接字失败，拒绝该连接"));
        worker->deleteLater();
        return;
    }

    connect(worker, &ServerWorker::jsonReceived,
            this, &ChatServer::onJsonReceived);
    connect(worker, &ServerWorker::disconnectedFromClient,
            this, &ChatServer::onDisconnected);
    connect(worker, &ServerWorker::logMessage,
            this, &ChatServer::logMessage);

    m_clients.append(worker);
    emit logMessage(QStringLiteral("新的客户端已连接，当前连接数：%1").arg(m_clients.size()));
}

void ChatServer::stopServer()
{
    if (!isListening() && m_clients.isEmpty())
        return;

    close(); // 停止监听，不再接受新连接

    const auto clients = m_clients;
    m_clients.clear();

    for (ServerWorker *worker : clients) {
        worker->disconnect(this);        // 不再触发 onDisconnected 里的广播
        worker->disconnectFromClient();  // 关闭 socket
        worker->deleteLater();
    }

    emit logMessage(QStringLiteral("服务器已停止，所有客户端连接已关闭"));
}

void ChatServer::onJsonReceived(ServerWorker *sender, const QJsonObject &doc)
{
    const QJsonValue typeValue = doc.value(QStringLiteral("type"));
    if (!typeValue.isString())
        return;

    const QString type = typeValue.toString();
    const QString text = doc.value(QStringLiteral("text")).toString();

    if (type.compare(QStringLiteral("login"), Qt::CaseInsensitive) == 0) {
        QString userName = text.trimmed();
        if (userName.isEmpty())
            userName = doc.value(QStringLiteral("username")).toString().trimmed();

        if (userName.isEmpty()) {
            sender->sendError(QStringLiteral("昵称不能为空"));
            return;
        }
        if (findUser(userName) != nullptr) {
            sender->sendError(QStringLiteral("昵称“%1”已在线，请换一个").arg(userName));
            return;
        }

        sender->setUserName(userName);
        emit logMessage(QStringLiteral("用户 %1 登录成功").arg(userName));

        // 1) 广播“有新用户”
        QJsonObject newUser;
        newUser.insert(QStringLiteral("type"), QStringLiteral("newuser"));
        newUser.insert(QStringLiteral("username"), userName);
        broadcast(newUser);

        // 2) 广播完整用户列表（用列表做全量同步，避免重复/遗漏）
        broadcastUserList();
    } else if (type.compare(QStringLiteral("message"), Qt::CaseInsensitive) == 0) {
        if (sender->userName().isEmpty()) {
            sender->sendError(QStringLiteral("请先登录再发送消息"));
            return;
        }
        const QString messageText = text.trimmed();
        if (messageText.isEmpty())
            return;

        QJsonObject message;
        message.insert(QStringLiteral("type"), QStringLiteral("message"));
        message.insert(QStringLiteral("sender"), sender->userName());
        message.insert(QStringLiteral("text"), messageText);
        broadcast(message);

        emit logMessage(QStringLiteral("[广播] %1：%2").arg(sender->userName(), messageText));
    } else if (type.compare(QStringLiteral("private"), Qt::CaseInsensitive) == 0) {
        // 选做：私聊，服务器只转发给目标用户和发送者本人
        if (sender->userName().isEmpty())
            return;

        const QString targetName = doc.value(QStringLiteral("target")).toString();
        ServerWorker *target = findUser(targetName);
        if (target == nullptr) {
            sender->sendError(QStringLiteral("用户“%1”不在线").arg(targetName));
            return;
        }

        QJsonObject message;
        message.insert(QStringLiteral("type"), QStringLiteral("private"));
        message.insert(QStringLiteral("sender"), sender->userName());
        message.insert(QStringLiteral("target"), targetName);
        message.insert(QStringLiteral("text"), text);
        target->sendJson(message);
        if (target != sender)
            sender->sendJson(message);

        emit logMessage(QStringLiteral("[私聊] %1 -> %2：%3").arg(sender->userName(), targetName, text));
    } else if (type.compare(QStringLiteral("logout"), Qt::CaseInsensitive) == 0) {
        emit logMessage(QStringLiteral("用户 %1 请求退出").arg(sender->userName()));
        sender->disconnectFromClient();
    } else {
        emit logMessage(QStringLiteral("收到未知类型消息：%1").arg(type));
    }
}

void ChatServer::onDisconnected(ServerWorker *worker)
{
    if (!m_clients.contains(worker))
        return;

    m_clients.removeOne(worker);

    const QString userName = worker->userName();
    worker->deleteLater();

    if (!userName.isEmpty()) {
        QJsonObject message;
        message.insert(QStringLiteral("type"), QStringLiteral("userdisconnected"));
        message.insert(QStringLiteral("username"), userName);
        broadcast(message);

        broadcastUserList();
        emit logMessage(QStringLiteral("用户 %1 已退出，当前在线：%2 人")
                            .arg(userName).arg(m_clients.size()));
    }
}

void ChatServer::broadcast(const QJsonObject &message, ServerWorker *exclude)
{
    for (ServerWorker *client : qAsConst(m_clients)) {
        if (client != exclude)
            client->sendJson(message);
    }
}

void ChatServer::sendUserList(ServerWorker *destination)
{
    QJsonArray userList;
    for (ServerWorker *client : qAsConst(m_clients)) {
        if (!client->userName().isEmpty())
            userList.append(client->userName());
    }

    QJsonObject message;
    message.insert(QStringLiteral("type"), QStringLiteral("userlist"));
    message.insert(QStringLiteral("userlist"), userList);
    destination->sendJson(message);
}

void ChatServer::broadcastUserList()
{
    for (ServerWorker *client : qAsConst(m_clients))
        sendUserList(client);
}

ServerWorker *ChatServer::findUser(const QString &userName) const
{
    for (ServerWorker *client : qAsConst(m_clients)) {
        if (client->userName() == userName)
            return client;
    }
    return nullptr;
}
