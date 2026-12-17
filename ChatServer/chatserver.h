#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <QTcpServer>
#include <QVector>
#include <QJsonObject>

class ServerWorker;

// 服务器：负责监听端口、管理所有连接、广播消息、维护用户列表。
class ChatServer : public QTcpServer
{
    Q_OBJECT

public:
    explicit ChatServer(QObject *parent = nullptr);
    ~ChatServer() override;

    void stopServer();

signals:
    void logMessage(const QString &msg);

protected:
    // QTcpServer 收到新连接时调用；qintptr 是 Qt 5 推荐的写法
    void incomingConnection(qintptr socketDescriptor) override;

private slots:
    void onJsonReceived(ServerWorker *sender, const QJsonObject &doc);
    void onDisconnected(ServerWorker *worker);

private:
    void broadcast(const QJsonObject &message, ServerWorker *exclude = nullptr);
    void sendUserList(ServerWorker *destination);
    void broadcastUserList();
    ServerWorker *findUser(const QString &userName) const;

    QVector<ServerWorker *> m_clients;
};

#endif // CHATSERVER_H
