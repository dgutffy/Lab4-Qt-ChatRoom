#include "chatclient.h"

#include <QTcpSocket>
#include <QDataStream>
#include <QJsonDocument>
#include <QJsonParseError>

ChatClient::ChatClient(QObject *parent)
    : QObject(parent)
    , m_clientSocket(new QTcpSocket(this))
{
    connect(m_clientSocket, &QTcpSocket::readyRead,
            this, &ChatClient::onReadyRead);
    connect(m_clientSocket, &QTcpSocket::connected,
            this, &ChatClient::onConnected);
    connect(m_clientSocket, &QTcpSocket::disconnected,
            this, &ChatClient::onDisconnected);

    // Qt 5.12 中 error 信号没有改名，用 QOverload 选择正确的重载
    connect(m_clientSocket,
            QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),
            this, &ChatClient::onSocketError);
}

ChatClient::~ChatClient() = default;

void ChatClient::connectToServer(const QString &host, quint16 port)
{
    if (m_clientSocket->state() != QAbstractSocket::UnconnectedState)
        m_clientSocket->abort();

    m_clientSocket->connectToHost(host, port);
}

void ChatClient::disconnectFromServer()
{
    if (m_clientSocket->state() != QAbstractSocket::UnconnectedState)
        m_clientSocket->disconnectFromHost();
}

bool ChatClient::isConnected() const
{
    return m_clientSocket->state() == QAbstractSocket::ConnectedState;
}

void ChatClient::sendJson(const QJsonObject &json)
{
    if (m_clientSocket->state() != QAbstractSocket::ConnectedState)
        return;

    QDataStream stream(m_clientSocket);
    stream.setVersion(QDataStream::Qt_5_12);
    stream << QJsonDocument(json).toJson(QJsonDocument::Compact);
}

void ChatClient::sendMessage(const QString &text,
                             const QString &type,
                             const QString &target)
{
    QJsonObject message;
    message.insert(QStringLiteral("type"), type);
    message.insert(QStringLiteral("text"), text);
    if (!target.isEmpty())
        message.insert(QStringLiteral("target"), target);
    sendJson(message);
}

void ChatClient::onReadyRead()
{
    QDataStream stream(m_clientSocket);
    stream.setVersion(QDataStream::Qt_5_12);

    while (true) {
        stream.startTransaction();

        QByteArray jsonData;
        stream >> jsonData;
        if (!stream.commitTransaction())
            break;

        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(jsonData, &error);
        if (error.error != QJsonParseError::NoError || !doc.isObject()) {
            emit errorOccurred(QStringLiteral("收到无法解析的数据：%1").arg(error.errorString()));
            continue;
        }

        emit jsonReceived(doc.object());
    }
}

void ChatClient::onConnected()
{
    emit connectedToServer();
}

void ChatClient::onDisconnected()
{
    emit disconnectedFromServer();
}

void ChatClient::onSocketError()
{
    emit errorOccurred(m_clientSocket->errorString());
}
