#pragma once
#include <QWidget>
#include "ui_ChatBubble.h"

class ChatBubble : public QWidget
{
    Q_OBJECT

public:
    explicit ChatBubble(QWidget* parent = nullptr);
    ~ChatBubble();

    void SetMessage(const QString& sender,
        const QString& message,
        bool isMine);

private:
    Ui::ChatBubbleClass ui;
};

