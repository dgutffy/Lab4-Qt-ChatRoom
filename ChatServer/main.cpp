#include "mainwindow.h"

#include <QApplication>
#include <QNetworkProxy>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // 本实验只使用本机 TCP；忽略系统 HTTP 代理，避免 Qt 把 listen/连接也交给代理
    QNetworkProxy::setApplicationProxy(QNetworkProxy::NoProxy);

    MainWindow w;
    w.show();

    return a.exec();
}