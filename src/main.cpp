#include <QApplication>
#include "mainwindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("sysmon");
    app.setApplicationVersion("0.1.0");

    MainWindow w;
    w.show();

    return app.exec();
}
