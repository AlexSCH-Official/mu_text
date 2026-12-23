#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("mu-text");
    app.setOrganizationName("mu-text");
    app.setApplicationDisplayName("mu-text — программа для написания текстов песен");

    MainWindow window;
    window.show();
    return app.exec();
}
