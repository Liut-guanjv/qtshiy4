#include "ServerWindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QTimer>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName("ChatServer");
    QCoreApplication::setApplicationVersion("1.0");

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOption({"port", "监听端口", "port", "8899"});
    parser.addOption({"manual", "启动后不自动监听（需手动点启动）"});
    parser.addOption({"shot", "截图保存路径", "png"});
    parser.addOption({"shot-delay", "截图前等待毫秒", "ms", "6000"});
    parser.process(app);

    ServerWindow window;
    window.show();

    if (!parser.isSet("manual"))
        window.autoStart(static_cast<quint16>(parser.value("port").toUInt()));

    if (parser.isSet("shot")) {
        const QString path = parser.value("shot");
        const int delay = parser.value("shot-delay").toInt();
        QTimer::singleShot(delay, &app, [&window, path, &app] {
            window.grab().save(path);
            app.quit();
        });
    }

    return app.exec();
}
