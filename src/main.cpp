// DirectXChess entry point: sets up Qt, the theme and the main window.

#include "app/ChessApp.h"
#include "gui/MainWindow.h"
#include "gui/Theme.h"

#include <QtCore/QDir>
#include <QtGui/QIcon>

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);

    QApplication application(__argc, __argv);
    QApplication::setApplicationName(QStringLiteral("DirectXChess"));
    QApplication::setOrganizationName(QStringLiteral("DirectXChess"));

    // Engines, settings files and the UCI log live next to the executable.
    QDir::setCurrent(QCoreApplication::applicationDirPath());
    SetCurrentDirectoryW(QCoreApplication::applicationDirPath().toStdWString().c_str());

    theme::ApplyApplicationTheme(application);
    QApplication::setWindowIcon(QIcon(QCoreApplication::applicationDirPath() + QStringLiteral("/assets/icons/best.png")));

    ChessApp app;
    MainWindow window(app);
    if (!window.Start())
    {
        QMessageBox::critical(nullptr, QStringLiteral("DirectXChess"),
            QStringLiteral("DirectXChess could not start (failed to create its engine message window)."));
        return -1;
    }
    return application.exec();
}
