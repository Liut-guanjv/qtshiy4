#include "ChatWindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QTimer>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName("ChatClient");
    QCoreApplication::setApplicationVersion("1.0");

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addOption({"server", "服务器地址，格式 host:port", "addr", "127.0.0.1:8899"});
    parser.addOption({"name", "登录昵称", "nick"});
    parser.addOption({"autologin", "启动后自动登录（配合 --name 使用）"});
    parser.addOption({"script", "自动发送演示消息：1/2/3", "n", "0"});
    parser.addOption({"shot", "截图保存路径", "png"});
    parser.addOption({"shot-delay", "截图前等待毫秒", "ms", "6000"});
    parser.process(app);

    const QString addr = parser.value("server");
    const QString host = addr.section(':', 0, 0);
    const quint16 port = static_cast<quint16>(addr.section(':', 1, 1).toUInt());

    ChatWindow window;
    window.show();
    window.prefill(host, port, parser.value("name"));

    if (parser.isSet("autologin")) {
        QTimer::singleShot(200, &window, &ChatWindow::login);
    }

    const int script = parser.value("script").toInt();
    if (script > 0) {
        QTimer::singleShot(1200, &window, [&window, script] {
            window.runDemo(script);
        });
    }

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
