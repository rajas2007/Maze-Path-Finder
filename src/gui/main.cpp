#include <QApplication>
#include <QFile>
#include "MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Maze Path Finder V2");
    app.setApplicationVersion("2.0.0");

    QFile themeFile(":/styles/theme.qss");
    if (themeFile.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        app.setStyleSheet(QString::fromUtf8(themeFile.readAll()));
        themeFile.close();
    }

    MainWindow window;
    window.show();

    return app.exec();
}
