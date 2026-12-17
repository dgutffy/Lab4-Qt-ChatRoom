#include "serverworker.h"

#include <QTcpSocket>
#include <QDataStream>
#include <QJsonDocument>
#include <QJsonParseError>

ServerWorker::ServerWorker(QObject *parent)
    : QObject(parent)
    , m_serverSocket(new QTcpSocket(this))
{
    connect(m_serverSocket, &QTcpSocket::readyRead,
            this, &ServerWorker::onReadyRead);
    connect(m_serverSocket, &QTcpSocket::disconnected,
            this, &ServerWorker::onDisconnected);
}

ServerWorker::~ServerWorker() = default;

bool ServerWorker::setSocketDescriptor(qintptr socketDescriptor)
{
    return m_serverSocket->setSocketDescriptor(socketDescriptor);
}

void ServerWorker::disconnectFromClient()
{
    if (m_serverSocket->state() != QAbstractSocket::UnconnectedState)
        m_serverSocket->disconnectFromHost();
}

QString ServerWorker::userName() const
{
    return m_userName;
}

void ServerWorker::setUserName(const QString &userName)
{
    m_userName = userName;
}

void ServerWorker::sendJson(const QJsonObject &json)
{
    if (m_serverSocket->state() != QAbstractSocket::ConnectedState)
        return;

    QDataStream stream(m_serverSocket);
    stream.setVersion(QDataStream::Qt_5_12);
    stream << QJsonDocument(json).toJson(QJsonDocument::Compact);
    // 不强制 flush：让 Qt 自己批量发送，高频消息时性能更好。
}

void ServerWorker::sendMessage(const QString &text, const QString &type)
{
    if (text.isEmpty())
        return;

    QJsonObject message;
    message.insert(QStringLiteral("type"), type);
    message.insert(QStringLiteral("text"), text);
    sendJson(message);
}

void ServerWorker::sendError(const QString &text)
{
    QJsonObject message;
    message.insert(QStringLiteral("type"), QStringLiteral("error"));
    message.insert(QStringLiteral("text"), text);
    sendJson(message);
}

void ServerWorker::onReadyRead()
{
    QDataStream stream(m_serverSocket);
    stream.setVersion(QDataStream::Qt_5_12);

    // 一次 readyRead 可能到达 0 个、1 个或多个完整的 JSON 包，
    // 用事务保证“要么整包读到，要么等下一次 readyRead”。
    while (true) {
        stream.startTransaction();

        QByteArray jsonData;
        stream >> jsonData;
        if (!stream.commitTransaction())
            break; // 数据还不完整，退出循环，等待下一次 readyRead

        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(jsonData, &error);
        if (error.error != QJsonParseError::NoError || !doc.isObject()) {
            emit logMessage(QStringLiteral("收到非法 JSON：%1").arg(error.errorString()));
            continue;
        }

        emit jsonReceived(this, doc.object());
    }
}

void ServerWorker::onDisconnected()
{
    emit logMessage(QStringLiteral("客户端 %1 断开连接")
                        .arg(m_userName.isEmpty() ? QStringLiteral("(未登录)") : m_userName));
    emit disconnectedFromClient(this);
}
