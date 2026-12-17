#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QJsonObject>

namespace Ui {
class MainWindow;
}

class ChatClient;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_loginButton_clicked();
    void on_sayButton_clicked();
    void on_logoutButton_clicked();
    void on_sayLineEdit_returnPressed();

    void onConnectedToServer();
    void onDisconnectedFromServer();
    void onJsonReceived(const QJsonObject &doc);
    void onSocketError(const QString &message);

private:
    void backToLoginPage(const QString &tip = QString());
    void appendMessage(const QString &sender, const QString &text);
    void refreshUserList(const QStringList &users);

    Ui::MainWindow *ui;
    ChatClient *m_chatClient;
    QString m_userName;
    bool m_loggedIn;
};

#endif // MAINWINDOW_H
