#include "Chat_Client.h"
#include <QtWidgets/QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    Chat_Client window;
    window.show();
    return app.exec();
}
