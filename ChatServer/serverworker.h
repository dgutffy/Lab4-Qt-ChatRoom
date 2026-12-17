#ifndef SERVERWORKER_H
#define SERVERWORKER_H

#include <QObject>
#include <QString>
#include <QJsonObject>

class QTcpSocket;

// 一个 ServerWorker 代表一个已经接入的客户端连接。
// 它负责：收数据（readyRead）、把 JSON 交给 ChatServer、
// 按服务器要求把 JSON 发回客户端、在断开时通知 ChatServer。
class ServerWorker : public QObject
{
    Q_OBJECT

public:
    explicit ServerWorker(QObject *parent = nullptr);
    ~ServerWorker() override;

    bool setSocketDescriptor(qintptr socketDescriptor);
    void disconnectFromClient();

    QString userName() const;
    void setUserName(const QString &userName);

    void sendJson(const QJsonObject &json);
    void sendMessage(const QString &text, const QString &type = QStringLiteral("message"));
    void sendError(const QString &text);

signals:
    void logMessage(const QString &msg);
    void jsonReceived(ServerWorker *sender, const QJsonObject &docObj);
    void disconnectedFromClient(ServerWorker *worker);

private slots:
    void onReadyRead();
    void onDisconnected();

private:
    QTcpSocket *m_serverSocket;
    QString m_userName;
};

#endif // SERVERWORKER_H
