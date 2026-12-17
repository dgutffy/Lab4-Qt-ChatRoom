#ifndef CHATCLIENT_H
#define CHATCLIENT_H

#include <QObject>
#include <QJsonObject>

class QTcpSocket;

// 客户端网络层：只负责“连服务器、收发 JSON”，不碰界面。
// 界面通过信号得到通知，这样网络与界面解耦，便于调试。
class ChatClient : public QObject
{
    Q_OBJECT

public:
    explicit ChatClient(QObject *parent = nullptr);
    ~ChatClient() override;

    void connectToServer(const QString &host, quint16 port);
    void disconnectFromServer();
    bool isConnected() const;

    void sendJson(const QJsonObject &json);
    void sendMessage(const QString &text,
                     const QString &type = QStringLiteral("message"),
                     const QString &target = QString());

signals:
    void connectedToServer();
    void disconnectedFromServer();
    void jsonReceived(const QJsonObject &doc);
    void errorOccurred(const QString &message);

private slots:
    void onReadyRead();
    void onConnected();
    void onDisconnected();
    void onSocketError();

private:
    QTcpSocket *m_clientSocket;
};

#endif // CHATCLIENT_H
