#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "chatserver.h"

#include <QHostAddress>
#include <QTime>

static const quint16 kServerPort = 8888;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_server(new ChatServer(this))
    , m_started(false)
{
    ui->setupUi(this);

    connect(m_server, &ChatServer::logMessage,
            this, &MainWindow::logMessage);

    logMessage(QStringLiteral("服务器尚未启动，点击下方按钮启动（端口 %1）").arg(kServerPort));
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_startStopButton_clicked()
{
    if (!m_started) {
        if (!m_server->listen(QHostAddress::Any, kServerPort)) {
            logMessage(QStringLiteral("服务器启动失败：%1").arg(m_server->errorString()));
            return;
        }
        m_started = true;
        ui->startStopButton->setText(QStringLiteral("停止服务器"));
        logMessage(QStringLiteral("服务器已经启动，正在监听端口 %1").arg(kServerPort));
    } else {
        m_server->stopServer();
        m_started = false;
        ui->startStopButton->setText(QStringLiteral("启动服务器"));
        logMessage(QStringLiteral("服务器已经停止"));
    }
}

void MainWindow::logMessage(const QString &msg)
{
    const QString line = QStringLiteral("[%1] %2")
                             .arg(QTime::currentTime().toString(QStringLiteral("HH:mm:ss")), msg);
    ui->plainTextEdit->appendPlainText(line);
}
