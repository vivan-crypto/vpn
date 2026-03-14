#include <QApplication>
#include <QStyleFactory>
#include <QPalette>
#include "MainWindow.h"

void setupDarkTheme(QApplication &app)
{
    // Set dark theme palette
    QPalette darkPalette;
    darkPalette.setColor(QPalette::Window, QColor(33, 37, 43));
    darkPalette.setColor(QPalette::WindowText, QColor(240, 240, 240));
    darkPalette.setColor(QPalette::Base, QColor(42, 48, 55));
    darkPalette.setColor(QPalette::AlternateBase, QColor(53, 60, 68));
    darkPalette.setColor(QPalette::ToolTipBase, QColor(25, 28, 32));
    darkPalette.setColor(QPalette::ToolTipText, QColor(240, 240, 240));
    darkPalette.setColor(QPalette::Text, QColor(240, 240, 240));
    darkPalette.setColor(QPalette::Button, QColor(53, 60, 68));
    darkPalette.setColor(QPalette::ButtonText, QColor(240, 240, 240));
    darkPalette.setColor(QPalette::BrightText, QColor(255, 255, 255));
    darkPalette.setColor(QPalette::Link, QColor(42, 130, 218));
    darkPalette.setColor(QPalette::Highlight, QColor(42, 130, 218));
    darkPalette.setColor(QPalette::HighlightedText, QColor(240, 240, 240));
    darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(120, 120, 120));

    app.setPalette(darkPalette);

    // Set style
    app.setStyle(QStyleFactory::create("Fusion"));
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // Setup dark theme
    setupDarkTheme(app);

    // Create and show main window
    MainWindow window;
    window.show();

    return app.exec();
}
