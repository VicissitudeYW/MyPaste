// input: Explicit system-enabled test profile, parent PID and private per-run socket.
// output: Click/native-foreground handshake, diagnostics and controlled text readback.
// pos: Test-only receiver; never opened by a normal MPaste build.
// update: Keep tests/windows/README.md and PasteFocusSmoke.cpp in sync.
#include <QApplication>
#include <QCryptographicHash>
#include <QJsonArray>
#include <QKeyEvent>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLocalSocket>
#include <QMouseEvent>
#include <QPushButton>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>
#include <functional>
#include "PasteFocusDiagnostics.h"
#include "utils/RuntimeProfile.h"

// Only an in-window mouse release can produce the start event. A socket
// command, Qt activation or programmatic button click cannot complete it.
class StartButton : public QPushButton {
public:
    using QPushButton::QPushButton;
    bool mouseRelease=false;
protected:
    void mouseReleaseEvent(QMouseEvent *event) override {
        mouseRelease=event->button()==Qt::LeftButton && event->spontaneous();
        QPushButton::mouseReleaseEvent(event);
        mouseRelease=false;
    }
};

class ReceiverEditor : public QTextEdit {
public:
    QJsonArray inputEvents;
    void observe(QKeyEvent *event, const QString &phase) {
        if(inputEvents.size()>=64) return;
        inputEvents.append(QJsonObject{{"at",QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)},
            {"phase",phase},{"key",event->key()},{"modifiers",int(event->modifiers())},
            {"nativeVirtualKey",int(event->nativeVirtualKey())},{"spontaneous",event->spontaneous()},
            {"editorFocused",hasFocus()},{"foreground",PasteFocusDiagnostics::handle(GetForegroundWindow())},
            {"textLength",toPlainText().size()},{"clipboardSequence",QString::number(GetClipboardSequenceNumber())}});
    }
protected:
    void keyPressEvent(QKeyEvent *event) override {
        observe(event,"key-press-before");
        QTextEdit::keyPressEvent(event);
        observe(event,"key-press-after");
    }
    void keyReleaseEvent(QKeyEvent *event) override {
        observe(event,"key-release");
        QTextEdit::keyReleaseEvent(event);
    }
};

class DecoyEditor : public QTextEdit {
public:
    std::function<qintptr(DWORD)> activateForParent;
protected:
    bool nativeEvent(const QByteArray &type,void *message,qintptr *result) override {
        const auto native=static_cast<MSG *>(message);
        if(native->message==PasteFocusDiagnostics::activateDecoyMessage) {
            *result=activateForParent ? activateForParent(DWORD(native->wParam)) : 0;
            return true;
        }
        return QTextEdit::nativeEvent(type,message,result);
    }
};

QJsonObject textSummary(const QString &text) {
    return {{"length",text.size()},
            {"sha256",QString::fromLatin1(QCryptographicHash::hash(text.toUtf8(),QCryptographicHash::Sha256).toHex())}};
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QString error;
    if (!RuntimeProfile::configure(app.arguments(), &error) || !RuntimeProfile::isTest()
        || !RuntimeProfile::systemClipboardEnabled()) return 2;
    const int serverArg=app.arguments().indexOf(QStringLiteral("--server"));
    const QString serverName=app.arguments().value(serverArg+1);
    const int parentArg=app.arguments().indexOf(QStringLiteral("--parent-process"));
    const DWORD parent=app.arguments().value(parentArg+1).toULong();
    if(serverArg<0 || !serverName.startsWith(QStringLiteral("mypaste-p01b-")) || parentArg<0 || !parent) return 2;
    app.setQuitOnLastWindowClosed(false);
    QWidget target;
    ReceiverEditor editor;
    DecoyEditor decoy;
    QLabel status(QStringLiteral("等待测试进程就绪；请勿向窗口输入私人内容。"));
    status.setWordWrap(true);
    StartButton start(QStringLiteral("开始验证"));
    start.setEnabled(false); start.setFocusPolicy(Qt::NoFocus);
    QVBoxLayout layout(&target);
    layout.addWidget(&status); layout.addWidget(&start); layout.addWidget(&editor);
    target.setWindowTitle(QStringLiteral("MyPaste P01b synthetic paste target"));
    decoy.setWindowTitle(QStringLiteral("MyPaste P01b synthetic decoy"));
    target.resize(640,320); decoy.resize(640,240);
    target.move(100,100); decoy.move(780,100);
    decoy.show(); target.show();
    const HWND targetWindow=reinterpret_cast<HWND>(target.winId());
    const HWND decoyWindow=reinterpret_cast<HWND>(decoy.winId());
    bool armed=false,handshakeComplete=false;
    QString nonce;
    QLocalSocket socket;
    const auto reply=[&](QJsonObject message) {
        message.insert("foreground",PasteFocusDiagnostics::handle(GetForegroundWindow()));
        message.insert("native",PasteFocusDiagnostics::snapshot(targetWindow,decoyWindow));
        message.insert("handshakeComplete",handshakeComplete);
        socket.write(QJsonDocument(message).toJson(QJsonDocument::Compact)+'\n'); socket.flush();
    };
    decoy.activateForParent=[&](DWORD requestedParent)->qintptr {
        if(!handshakeComplete || requestedParent!=parent) return 0;
        const auto before=PasteFocusDiagnostics::snapshot(targetWindow,decoyWindow);
        // This call originates on the window's own input queue. Unlike the
        // parent's cross-queue request, its activation is synchronous.
        SetLastError(ERROR_SUCCESS);
        const bool activated=SetForegroundWindow(decoyWindow);
        const DWORD activationError=GetLastError();
        const bool foreground=GetForegroundWindow()==decoyWindow;
        reply({{"type","decoy-activation"},{"activationAccepted",activated},
               {"lastErrorDiagnosticOnly",int(activationError)},{"foregroundMatches",foreground},
               {"before",before}});
        return (activated ? 1 : 0) | (foreground ? 2 : 0);
    };
    QObject::connect(&start,&QPushButton::clicked,&app,[&]() {
        if(!armed || handshakeComplete || !start.mouseRelease) return;
        const auto clickNative=PasteFocusDiagnostics::snapshot(targetWindow,decoyWindow);
        const bool foreground=GetForegroundWindow()==targetWindow;
        editor.setFocus();
        const HWND focus=GetFocus();
        const bool editorFocused=editor.hasFocus() && focus && (focus==targetWindow || IsChild(targetWindow,focus));
        SetLastError(ERROR_SUCCESS);
        const bool granted=foreground && editorFocused && AllowSetForegroundWindow(parent);
        const DWORD grantError=granted ? ERROR_SUCCESS : GetLastError();
        handshakeComplete=foreground && editorFocused && granted;
        status.setText(handshakeComplete ? QStringLiteral("前台握手完成，正在验证；请等待结束并勿切换窗口。")
                                        : QStringLiteral("前台握手失败；详情已写入本轮诊断，请等待测试结束。"));
        start.setEnabled(false); armed=false;
        reply({{"type","start"},{"nonce",nonce},{"accepted",handshakeComplete},{"mouseRelease",true},
               {"clickNative",clickNative},{"editorFocused",editorFocused},
               {"parentGrant",QJsonObject{{"process",QString::number(parent)},
                   {"accepted",granted},{"error",int(grantError)}}}});
    });
    QObject::connect(&socket,&QLocalSocket::connected,&app,[&]() {
        reply({{"type","ready"},{"protocolVersion",2},
               {"target",QString::number(quintptr(target.winId()))},
               {"decoy",QString::number(quintptr(decoy.winId()))}});
    });
    QByteArray pending;
    QObject::connect(&socket,&QLocalSocket::readyRead,&app,[&]() {
        pending+=socket.readAll();
        while(pending.contains('\n')) {
            const int end=pending.indexOf('\n');
            const auto command=QJsonDocument::fromJson(pending.left(end)).object(); pending.remove(0,end+1);
            const QString action=command.value("action").toString();
            const bool ownParent=command.value("process").toString().toULong()==parent;
            bool accepted=false;
            QJsonObject operation;
            if(action==QStringLiteral("arm") && ownParent && !armed && !handshakeComplete
               && command.value("nonce").toString().size()>=16) {
                nonce=command.value("nonce").toString(); armed=true; accepted=true;
                editor.clear(); decoy.clear(); editor.inputEvents={};
                status.setText(QStringLiteral("请在本窗口点击“开始验证”。确认原生前台后才会开始十轮粘贴。"));
                start.setEnabled(true);
            } else if(action==QStringLiteral("prepare") && ownParent && handshakeComplete) {
                editor.clear(); decoy.clear(); editor.inputEvents={};
                operation.insert("before",PasteFocusDiagnostics::snapshot(targetWindow,decoyWindow));
                target.show(); target.raise(); editor.setFocus(); target.activateWindow();
                SetLastError(ERROR_SUCCESS);
                const bool activated=SetForegroundWindow(targetWindow);
                const DWORD activationError=GetLastError();
                operation.insert("activationAccepted",activated);
                // SetForegroundWindow does not document GetLastError as a reason.
                operation.insert("lastErrorDiagnosticOnly",int(activationError));
                accepted=true;
            } else if(action==QStringLiteral("grant") && ownParent && handshakeComplete) {
                const bool foreground=GetForegroundWindow()==targetWindow;
                SetLastError(ERROR_SUCCESS);
                const bool granted=foreground && AllowSetForegroundWindow(parent);
                const DWORD grantError=granted ? ERROR_SUCCESS : GetLastError();
                operation={{"foregroundMatches",foreground},{"grantAccepted",granted},{"grantError",int(grantError)}};
                accepted=granted;
            } else if(action==QStringLiteral("read")) {
                accepted=true;
            } else if(action==QStringLiteral("quit") && ownParent) {
                accepted=true; app.quit();
            }
            reply({{"id",command.value("id")},{"commandAccepted",accepted},{"operation",operation},
                   {"inputEvents",editor.inputEvents},{"editorFocused",editor.hasFocus()},
                   {"targetSummary",textSummary(editor.toPlainText())},{"decoySummary",textSummary(decoy.toPlainText())},
                   {"targetText",editor.toPlainText()},{"decoyText",decoy.toPlainText()}});
        }
    });
    QObject::connect(&socket,&QLocalSocket::disconnected,&app,&QApplication::quit);
    QTimer::singleShot(175000,&app,&QApplication::quit);
    socket.connectToServer(serverName);
    return app.exec();
}
