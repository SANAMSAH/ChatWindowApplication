#include "ChatBubble.h"

ChatBubble::ChatBubble(QWidget* parent)
    : QWidget(parent)
{
    ui.setupUi(this);
}

ChatBubble::~ChatBubble()
{
}

void ChatBubble::SetMessage(const QString& sender, const QString& message, bool isMine)
{
    ui.lblSender->setText(sender);
    ui.lblMessage->setText(message);

    if (isMine)
    {
        ui.frameBubble->setStyleSheet(
            "QFrame {"
            "background:#005C4B;"
            "border-radius:12px;"
            "}");
    }
    else
    {
        ui.frameBubble->setStyleSheet(
            "QFrame {"
            "background:#395980;"
            "border-radius:12px;"
            "}");
    }

    ui.lblSender->setStyleSheet(
        "font-weight:bold;"
        "color:white;"
    );

    ui.lblMessage->setStyleSheet(
        "color:white;"
    );
}

