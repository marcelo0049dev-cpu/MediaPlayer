#include <QApplication>
#include <QCommandLineParser>
#include <QFileInfo>

#include "views/Icons.h"
#include "views/MainWindow.h"
#include "views/MediaEngine.h"
#include "views/SingleInstance.h"
#include "views/Theme.h"

#ifndef APP_VERSION
#define APP_VERSION "1.0.0"
#endif

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setOrganizationName("MediaPlayer");
    QApplication::setApplicationName("MediaPlayer");
    QApplication::setApplicationVersion(APP_VERSION);
    QApplication::setDesktopFileName("MediaPlayer"); // matches the .desktop file (icon on Wayland)
    QApplication::setWindowIcon(Icons::appIcon());

    QCommandLineParser parser;
    parser.setApplicationDescription("Leitor de vídeo e áudio");
    parser.addHelpOption();
    parser.addVersionOption();
    QCommandLineOption videoOpt("video", "Abrir os ficheiros no leitor de vídeo.");
    QCommandLineOption audioOpt("audio", "Abrir os ficheiros no leitor de áudio.");
    parser.addOption(videoOpt);
    parser.addOption(audioOpt);
    parser.addPositionalArgument("ficheiros", "Ficheiros, pastas ou endereços a abrir.", "[ficheiros...]");
    parser.process(app);

    // Absolute paths: a second launch may run in another working directory than the first.
    QStringList args;
    if (parser.isSet(videoOpt))
        args << "--video";
    else if (parser.isSet(audioOpt))
        args << "--audio";
    for (const QString &a : parser.positionalArguments())
        args << (MediaFiles::isUrl(a) ? a : QFileInfo(a).absoluteFilePath());

    const QString user = qEnvironmentVariable("USER", qEnvironmentVariable("USERNAME", "user"));
    SingleInstance single("MediaPlayer-" + user);
    if (!single.isPrimary() && single.sendToPrimary(args))
        return 0; // the running window will handle it

    Theme::apply(app);

    MainWindow window;
    QObject::connect(&single, &SingleInstance::messageReceived, &window, &MainWindow::openPaths);
    window.show();
    if (!args.isEmpty())
        window.openPaths(args);
    return QApplication::exec();
}
