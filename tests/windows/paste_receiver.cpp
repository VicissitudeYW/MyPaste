// input: Explicit system-enabled test profile and private per-run local socket.
// output: Two controlled cross-process text targets and JSON readback.
// pos: Test-only receiver; never opened by a normal MPaste build.
// update: Keep tests/windows/README.md and PasteFocusSmoke.cpp in sync.
#include <QApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>
#include <QTextEdit>
#include <QTimer>
#include <qt_windows.h>
#include "utils/RuntimeProfile.h"

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QString error;
    if (!RuntimeProfile::configure(app.arguments(), &error) || !RuntimeProfile::isTest()
        || !RuntimeProfile::systemClipboardEnabled()) return 2;
    const int serverArg = app.arguments().indexOf(QStringLiteral("--server"));
    const QString serverName = app.arguments().value(serverArg + 1);
    if (serverArg < 0 || !serverName.startsWith(QStringLiteral("mypaste-p01b-"))) return 2;
    app.setQuitOnLastWindowClosed(false);
    QTextEdit target, decoy;
    target.setWindowTitle(QStringLiteral("MyPaste P01b synthetic paste target"));
    decoy.setWindowTitle(QStringLiteral("MyPaste P01b synthetic decoy"));
    target.resize(640,240); decoy.resize(640,240);
    target.move(100,100); decoy.move(780,100);
    decoy.show(); target.show(); target.setFocus(); target.activateWindow();
    QLocalSocket socket;
    const auto reply = [&](QJsonObject message) {
        message.insert(QStringLiteral("foreground"), QString::number(reinterpret_cast<quintptr>(GetForegroundWindow())));
        socket.write(QJsonDocument(message).toJson(QJsonDocument::Compact) + '\n');
        socket.flush();
    };
    QObject::connect(&socket, &QLocalSocket::connected, &app, [&]() {
        reply({{QStringLiteral("type"),QStringLiteral("ready")},
               {QStringLiteral("target"),QString::number(quintptr(target.winId()))},
               {QStringLiteral("decoy"),QString::number(quintptr(decoy.winId()))}});
    });
    QByteArray pending;
    QObject::connect(&socket, &QLocalSocket::readyRead, &app, [&]() {
        pending.append(socket.readAll());
        while (pending.contains('\n')) {
            const int end = pending.indexOf('\n');
            const auto command = QJsonDocument::fromJson(pending.left(end)).object(); pending.remove(0,end+1);
            const QString action = command.value(QStringLiteral("action")).toString();
            if (action == QStringLiteral("prepare")) {
                target.clear(); decoy.clear();
                target.show(); target.raise(); target.setFocus(); target.activateWindow();
                SetForegroundWindow(reinterpret_cast<HWND>(target.winId()));
            } else if (action == QStringLiteral("grant")) {
                const DWORD process = command.value(QStringLiteral("process")).toString().toULong();
                if (GetForegroundWindow() == reinterpret_cast<HWND>(target.winId()) && process)
                    AllowSetForegroundWindow(process);
            } else if (action == QStringLiteral("quit")) {
                app.quit();
            }
            reply({{QStringLiteral("id"),command.value(QStringLiteral("id"))},
                   {QStringLiteral("targetText"),target.toPlainText()},
                   {QStringLiteral("decoyText"),decoy.toPlainText()}});
        }
    });
    QObject::connect(&socket, &QLocalSocket::disconnected, &app, &QApplication::quit);
    QTimer::singleShot(85000,&app,&QApplication::quit);
    socket.connectToServer(serverName);
    return app.exec();
}
