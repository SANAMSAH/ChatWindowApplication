#pragma once

#include <QtWidgets/QMainWindow>
#include "ui_Chat_Client.h"
#include "TcpClient.h"

class Chat_Client : public QMainWindow
{
    Q_OBJECT

public:
    Chat_Client(QWidget* parent = nullptr);
    ~Chat_Client();

private:
    Ui::Chat_ClientClass ui;
    TcpClient* m_client;
    QString m_userName;

    void AppendMessage(const QString& sender, const QString& message, bool isMine);

private slots:
	void on_btnConnect_clicked();
	void on_btnSend_clicked();
	void on_btnAttach_clicked();


    // TcpClient Events
    void OnConnected();
    void OnDisconnected();
    void OnMessageReceived(const QString& message);
    void OnErrorOccurred(const QString& error);

};

