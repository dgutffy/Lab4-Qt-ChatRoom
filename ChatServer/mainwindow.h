#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

namespace Ui {
class MainWindow;
}

class ChatServer;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_startStopButton_clicked();
    void logMessage(const QString &msg);

private:
    Ui::MainWindow *ui;
    ChatServer *m_server;
    bool m_started;
};

#endif // MAINWINDOW_H
