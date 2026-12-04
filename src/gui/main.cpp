#include <QApplication>
#include <QFile>
#include <QFont>
#include <QIcon>
#include <QPalette>
#include <QStyleFactory>
#include "MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Maze Path Finder");
    app.setApplicationVersion("2.0.0");
    app.setWindowIcon(QIcon(QStringLiteral(":/images/logo.png")));

    QFont appFont(QStringLiteral("Segoe UI"), 10, QFont::Medium);
    appFont.setStyleStrategy(QFont::PreferAntialias);
    app.setFont(appFont);

    if (QStyle *fusion = QStyleFactory::create("Fusion"))
    {
        app.setStyle(fusion);
    }

    QPalette slatePalette;
    slatePalette.setColor(QPalette::Window, QColor(22, 27, 38));          // #161B26
    slatePalette.setColor(QPalette::WindowText, QColor(243, 246, 252));   // #F3F6FC
    slatePalette.setColor(QPalette::Base, QColor(25, 32, 45));            // #19202D
    slatePalette.setColor(QPalette::AlternateBase, QColor(31, 40, 56));   // #1F2838
    slatePalette.setColor(QPalette::ToolTipBase, QColor(36, 45, 62));     // #242D3E
    slatePalette.setColor(QPalette::ToolTipText, QColor(243, 246, 252));
    slatePalette.setColor(QPalette::Text, QColor(243, 246, 252));
    slatePalette.setColor(QPalette::Button, QColor(42, 52, 71));          // #2A3447
    slatePalette.setColor(QPalette::ButtonText, QColor(243, 246, 252));
    slatePalette.setColor(QPalette::Highlight, QColor(59, 130, 246));     // #3B82F6
    slatePalette.setColor(QPalette::HighlightedText, QColor(255, 255, 255));
    app.setPalette(slatePalette);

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
