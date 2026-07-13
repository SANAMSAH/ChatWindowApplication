#include "Chat_Client.h"
#include <QInputDialog>
#include <QFileDialog>
#include <QListWidgetItem>
#include "ChatBubble.h"
#include <QHBoxLayout>
Chat_Client::Chat_Client(QWidget *parent)
    : QMainWindow(parent)
{
    ui.setupUi(this);
	m_client = new TcpClient(this); //initialize the TcpClient object with this as its parent //sanam

    connect(m_client, &TcpClient::Connected,
        this, &Chat_Client::OnConnected);

    connect(m_client, &TcpClient::Disconnected,
        this, &Chat_Client::OnDisconnected);

    connect(m_client, &TcpClient::MessageReceived,
        this, &Chat_Client::OnMessageReceived);

    connect(m_client, &TcpClient::ErrorOccurred,
        this, &Chat_Client::OnErrorOccurred);


    connect(ui.txtMessage,
        &QLineEdit::returnPressed, this,&Chat_Client::on_btnSend_clicked);

	ui.txtPort->setText("9000"); // Default port number
	ui.txtServerIP->setText("192.168.0.100"); // Default server IP address)
}

Chat_Client::~Chat_Client()
{
   
}


void Chat_Client::on_btnConnect_clicked()
{
   QString text =  ui.btnConnect->text();
   

    if (text == "Connect")
    {
		bool ok = false;
        QString userName = QInputDialog::getText(this, "User Name", "Enter your name:", QLineEdit::Normal, "", &ok);
        if (ok && !userName.trimmed().isEmpty())
        {
            m_userName = userName;
        }
        else
        {
            m_userName = "Unknown";
        }
        QString serverIP = ui.txtServerIP->text();

        quint16 port = ui.txtPort->text().toUShort();

       
        m_client->ConnectToServer(serverIP, port);
    }
    else
    {
        m_client->DisconnectFromServer();
    }
	
}
void Chat_Client::AppendMessage(const QString& sender, const QString& message, bool isMine)
{
    QListWidgetItem* item = new QListWidgetItem(ui.lstChatHistory);

    ChatBubble* bubble = new ChatBubble();

    bubble->SetMessage(sender, message, isMine);

    QWidget* container = new QWidget();
    QHBoxLayout* layout = new QHBoxLayout(container);

    layout->setContentsMargins(10, 5, 10, 5);
    layout->setSpacing(0);

    if (isMine)
    {
        layout->addStretch();
        layout->addWidget(bubble);
    }
    else
    {
        layout->addWidget(bubble);
        layout->addStretch();
    }

    item->setSizeHint(container->sizeHint());

    ui.lstChatHistory->addItem(item);

    ui.lstChatHistory->setItemWidget(item, container);

    ui.lstChatHistory->scrollToBottom();
}
void Chat_Client::on_btnSend_clicked()
{
    QString message = ui.txtMessage->text();

    if (message.trimmed().isEmpty())
        return;


   // ui.txtChatHistory->append(m_userName + " : " + message);
    AppendMessage(m_userName, message, true);

	message = m_userName + " : " + message;
    m_client->SendMessage(message);

    

    ui.txtMessage->clear();
}

void Chat_Client::on_btnAttach_clicked()
{
    QString fileName =
        QFileDialog::getOpenFileName(
            this,
            "Select File",
            "",
            "All Files (*.*)");

    if (fileName.isEmpty())
        return;

    m_client->SendFile(fileName);
}

void Chat_Client::OnConnected()

{
	ui.lblStatus->setText("Connected to server.");

    ui.btnConnect->setText("Disconnect");

    ui.btnSend->setEnabled(true);

    ui.txtServerIP->setEnabled(false);
    ui.txtPort->setEnabled(false);
}
void Chat_Client::OnDisconnected()
{
    ui.lblStatus->setText("Disconnected");

    ui.btnConnect->setText("Connect");

    ui.btnSend->setEnabled(false);

    ui.txtServerIP->setEnabled(true);
    ui.txtPort->setEnabled(true);
}

void Chat_Client::OnErrorOccurred(const QString& error)
{
    ui.lblStatus->setText(error);
}
void Chat_Client::OnMessageReceived(const QString& message)
{
    //ui.txtChatHistory->append( message);

    QString sender = "Unknown";
    QString text = message;

    int index = message.indexOf(':');

    if (index != -1)
    {
        sender = message.left(index).trimmed();
        text = message.mid(index + 1).trimmed();
    }

    bool isMine = (sender == m_userName);

    AppendMessage(sender, text, isMine);
}