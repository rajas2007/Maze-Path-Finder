#include <QApplication>
#include <QFile>
#include <QFont>
#include <QFontDatabase>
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

    const char *fontPaths[] = {
        ":/fonts/ChakraPetch-Light.ttf",
        ":/fonts/ChakraPetch-Regular.ttf",
        ":/fonts/ChakraPetch-Medium.ttf",
        ":/fonts/ChakraPetch-SemiBold.ttf",
        ":/fonts/ChakraPetch-Bold.ttf",
        ":/fonts/ChakraPetch-Italic.ttf",
        ":/fonts/ChakraPetch-SemiBoldItalic.ttf",
        ":/fonts/ChakraPetch-BoldItalic.ttf"
    };
    for (const char *path : fontPaths)
    {
        QFontDatabase::addApplicationFont(QString::fromLatin1(path));
    }

    QFont appFont;
#if QT_VERSION >= QT_VERSION_CHECK(5, 13, 0)
    appFont.setFamilies({QStringLiteral("Chakra Petch"), QStringLiteral("Segoe UI"),
                         QStringLiteral("SF Pro Display"), QStringLiteral("sans-serif")});
#else
    appFont.setFamily(QStringLiteral("Chakra Petch"));
#endif
    appFont.setPointSize(10);
    appFont.setWeight(QFont::Medium);
    appFont.setStyleStrategy(QFont::PreferAntialias);
    app.setFont(appFont);

    if (QStyle *fusion = QStyleFactory::create("Fusion"))
    {
        app.setStyle(fusion);
    }

    // Catppuccin Mocha base palette (high-contrast Crust -> Mantle -> Base hierarchy)
    QPalette mochaPalette;
    mochaPalette.setColor(QPalette::Window, QColor(17, 17, 27));           // #11111B (Crust backdrop)
    mochaPalette.setColor(QPalette::WindowText, QColor(205, 214, 244));    // #CDD6F4 (Text)
    mochaPalette.setColor(QPalette::Base, QColor(24, 24, 37));             // #181825 (Mantle)
    mochaPalette.setColor(QPalette::AlternateBase, QColor(30, 30, 46));    // #1E1E2E (Base)
    mochaPalette.setColor(QPalette::ToolTipBase, QColor(49, 50, 68));      // #313244 (Surface0)
    mochaPalette.setColor(QPalette::ToolTipText, QColor(205, 214, 244));   // #CDD6F4 (Text)
    mochaPalette.setColor(QPalette::Text, QColor(205, 214, 244));          // #CDD6F4 (Text)
    mochaPalette.setColor(QPalette::Button, QColor(49, 50, 68));           // #313244 (Surface0)
    mochaPalette.setColor(QPalette::ButtonText, QColor(205, 214, 244));    // #CDD6F4 (Text)
    mochaPalette.setColor(QPalette::Highlight, QColor(137, 180, 250));     // #89B4FA (Blue)
    mochaPalette.setColor(QPalette::HighlightedText, QColor(17, 17, 27));  // #11111B (Crust)
    app.setPalette(mochaPalette);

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
