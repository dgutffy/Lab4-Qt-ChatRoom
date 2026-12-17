#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "chatclient.h"

#include <QJsonArray>
#include <QJsonValue>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QInputDialog>
#include <QTime>

static const quint16 kServerPort = 8888;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_chatClient(new ChatClient(this))
    , m_loggedIn(false)
{
    ui->setupUi(this);

    ui->stackWidget->setCurrentWidget(ui->loginPage);
    ui->roomTextEdit->setReadOnly(true);

    connect(m_chatClient, &ChatClient::connectedToServer,
            this, &MainWindow::onConnectedToServer);
    connect(m_chatClient, &ChatClient::disconnectedFromServer,
            this, &MainWindow::onDisconnectedFromServer);
    connect(m_chatClient, &ChatClient::jsonReceived,
            this, &MainWindow::onJsonReceived);
    connect(m_chatClient, &ChatClient::errorOccurred,
            this, &MainWindow::onSocketError);

    connect(ui->sayLineEdit, &QLineEdit::returnPressed,
            this, &MainWindow::on_sayLineEdit_returnPressed);

    // 双击用户列表中的名字 -> 私聊（选做）
    connect(ui->userListWidget, &QListWidget::itemDoubleClicked,
            this, [this](QListWidgetItem *item) {
                if (!m_loggedIn || item == nullptr)
                    return;
                bool ok = false;
                const QString text = QInputDialog::getText(
                    this, QStringLiteral("私聊"),
                    QStringLiteral("发送给 %1：").arg(item->text()),
                    QLineEdit::Normal, QString(), &ok);
                if (ok && !text.isEmpty())
                    m_chatClient->sendMessage(text, QStringLiteral("private"), item->text());
            });
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_loginButton_clicked()
{
    if (m_loggedIn)
        return;

    const QString userName = ui->usernameEdit->text().trimmed();
    const QString host = ui->serverEdit->text().trimmed();

    if (userName.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请输入昵称"));
        return;
    }
    if (host.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请输入服务器地址"));
        return;
    }

    m_userName = userName;
    ui->loginButton->setEnabled(false);
    ui->roomTextEdit->clear();
    m_chatClient->connectToServer(host, kServerPort);
}

void MainWindow::onConnectedToServer()
{
    // 连接成功后立刻用 login 包把昵称报给服务器
    m_chatClient->sendMessage(m_userName, QStringLiteral("login"));
}

void MainWindow::on_sayButton_clicked()
{
    const QString text = ui->sayLineEdit->text().trimmed();
    if (text.isEmpty())
        return;

    m_chatClient->sendMessage(text, QStringLiteral("message"));
    ui->sayLineEdit->clear();
}

void MainWindow::on_sayLineEdit_returnPressed()
{
    on_sayButton_clicked();
}

void MainWindow::on_logoutButton_clicked()
{
    if (m_loggedIn)
        m_chatClient->sendMessage(QString(), QStringLiteral("logout"));
    m_chatClient->disconnectFromServer();
    backToLoginPage(QStringLiteral("你已退出聊天室"));
}

void MainWindow::onDisconnectedFromServer()
{
    if (m_loggedIn)
        backToLoginPage(QStringLiteral("与服务器的连接已断开"));
}

void MainWindow::onJsonReceived(const QJsonObject &doc)
{
    const QString type = doc.value(QStringLiteral("type")).toString();

    if (type.compare(QStringLiteral("message"), Qt::CaseInsensitive) == 0) {
        const QString sender = doc.value(QStringLiteral("sender")).toString();
        const QString text = doc.value(QStringLiteral("text")).toString();
        appendMessage(sender, text);
    } else if (type.compare(QStringLiteral("private"), Qt::CaseInsensitive) == 0) {
        const QString sender = doc.value(QStringLiteral("sender")).toString();
        const QString target = doc.value(QStringLiteral("target")).toString();
        const QString text = doc.value(QStringLiteral("text")).toString();
        const QString who = (sender == m_userName)
                                ? QStringLiteral("我 → %1").arg(target)
                                : QStringLiteral("%1 → 我").arg(sender);
        ui->roomTextEdit->append(QStringLiteral("<b style='color:#7b1fa2;'>【私聊】%1</b>：%2")
                                     .arg(who.toHtmlEscaped(), text.toHtmlEscaped()));
    } else if (type.compare(QStringLiteral("newuser"), Qt::CaseInsensitive) == 0) {
        const QString userName = doc.value(QStringLiteral("username")).toString();
        if (userName == m_userName && !m_loggedIn) {
            m_loggedIn = true;
            ui->loginButton->setEnabled(true);
            ui->stackWidget->setCurrentWidget(ui->chatPage);
        }
        appendMessage(QStringLiteral("系统"), QStringLiteral("%1 加入了聊天室").arg(userName));
    } else if (type.compare(QStringLiteral("userlist"), Qt::CaseInsensitive) == 0) {
        QStringList users;
        const QJsonArray array = doc.value(QStringLiteral("userlist")).toArray();
        for (const QJsonValue &value : array)
            users.append(value.toString());
        refreshUserList(users);
    } else if (type.compare(QStringLiteral("userdisconnected"), Qt::CaseInsensitive) == 0) {
        const QString userName = doc.value(QStringLiteral("username")).toString();
        appendMessage(QStringLiteral("系统"), QStringLiteral("%1 离开了聊天室").arg(userName));
    } else if (type.compare(QStringLiteral("error"), Qt::CaseInsensitive) == 0) {
        const QString text = doc.value(QStringLiteral("text")).toString();
        QMessageBox::warning(this, QStringLiteral("提示"), text);
        m_chatClient->disconnectFromServer();
        backToLoginPage();
    }
}

void MainWindow::onSocketError(const QString &message)
{
    if (!m_loggedIn) {
        ui->loginButton->setEnabled(true);
        QMessageBox::warning(this, QStringLiteral("连接失败"),
                             QStringLiteral("无法连接服务器：%1").arg(message));
    }
}

void MainWindow::backToLoginPage(const QString &tip)
{
    m_loggedIn = false;
    ui->loginButton->setEnabled(true);
    ui->userListWidget->clear();
    ui->stackWidget->setCurrentWidget(ui->loginPage);
    if (!tip.isEmpty())
        QMessageBox::information(this, QStringLiteral("提示"), tip);
}

void MainWindow::appendMessage(const QString &sender, const QString &text)
{
    ui->roomTextEdit->append(
        QStringLiteral("<b>%1</b> : %2")
            .arg(sender.toHtmlEscaped(), text.toHtmlEscaped()));
}

void MainWindow::refreshUserList(const QStringList &users)
{
    ui->userListWidget->clear();
    for (const QString &user : users) {
        if (!user.isEmpty())
            ui->userListWidget->addItem(user);
    }
}
