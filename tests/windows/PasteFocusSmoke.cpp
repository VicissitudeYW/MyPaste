// input: Test-only receiver process, real native foreground and paste controller.
// output: Actual receiver text checks, separate from SendInput enqueue results.
// pos: Windows system-clipboard integration; invoked only by explicit opt-in.
// update: Keep tests/windows/README.md and tools/windows/verify.ps1 in sync.
#include "PasteFocusSmoke.h"
#include <QCoreApplication>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QProcess>
#include <QSaveFile>
#include <QSignalSpy>
#include <QUuid>
#include <QtTest/QTest>
#include <qt_windows.h>
#include "PasteFocusDiagnostics.h"
#include "utils/RuntimeProfile.h"
#include "widget/ClipboardPasteController.h"
#include "widget/MPasteWidget.h"

namespace {
struct OwnedReceiver {
    QProcess process;
    ~OwnedReceiver() {
        if (process.state() != QProcess::NotRunning) { process.kill(); process.waitForFinished(3000); }
    }
};
}

bool runWindowsPasteSmoke(MPasteWidget &panel, ClipboardPasteController &paste, const ClipboardItem &item,
                          QJsonArray &checks, QJsonObject &system) {
    system.insert(QStringLiteral("pasteRounds"),0);
    system.insert(QStringLiteral("startHandshakeVerified"),false);
    QJsonArray diagnostics;
    const auto record=[&](const QString &phase, const QJsonObject &details) {
        diagnostics.append(QJsonObject{{"phase",phase},{"details",details}});
        system.insert("focusDiagnostics",diagnostics);
        QSaveFile file(QDir(RuntimeProfile::rootDir()).filePath("artifacts/paste-focus-diagnostics.json"));
        if(file.open(QIODevice::WriteOnly)) {
            file.write(QJsonDocument(QJsonObject{{"events",diagnostics}}).toJson());
            if(!file.commit()) qWarning()<<"[paste-focus-smoke] could not save diagnostics";
        } else qWarning()<<"[paste-focus-smoke] could not open diagnostics";
    };
    record("before-receiver",PasteFocusDiagnostics::snapshot());
    const auto check = [&](const QString &name,bool ok) {
        checks.append(QJsonObject{{QStringLiteral("name"),name},{QStringLiteral("passed"),ok}});
        qInfo().noquote() << "[paste-focus-smoke]" << name << (ok ? "PASS" : "FAIL");
        if (!ok && system.value(QStringLiteral("status")).toString()!=QStringLiteral("prerequisite_failed"))
            system.insert(QStringLiteral("status"),QStringLiteral("failed"));
        return ok;
    };
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    const QString name = QStringLiteral("mypaste-p01b-") + QUuid::createUuid().toString(QUuid::Id128);
    if (!check(QStringLiteral("receiver-server"),server.listen(name))) return false;
    OwnedReceiver receiver;
    receiver.process.start(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("paste_receiver.exe")),
        {QStringLiteral("--test-profile"), QDir(RuntimeProfile::rootDir()).filePath(QStringLiteral("receiver-profile")),
         QStringLiteral("--test-system-clipboard"),QStringLiteral("--server"),name,
         QStringLiteral("--parent-process"),QString::number(GetCurrentProcessId())});
    if (!check(QStringLiteral("receiver-started"),receiver.process.waitForStarted(5000)
        && QTest::qWaitFor([&](){return server.hasPendingConnections();},5000))) return false;
    std::unique_ptr<QLocalSocket> socket(server.nextPendingConnection());
    QByteArray pending;
    QList<QJsonObject> messages;
    const auto collect = [&]() {
        pending.append(socket->readAll());
        while(pending.contains('\n')) {
            const int end = pending.indexOf('\n');
            messages.append(QJsonDocument::fromJson(pending.left(end)).object()); pending.remove(0,end+1);
        }
    };
    if (!check(QStringLiteral("receiver-ready"),QTest::qWaitFor([&](){collect();return !messages.isEmpty();},5000))) return false;
    const auto hello=messages.takeFirst();
    record("receiver-ready",hello);
    if(!check("receiver-handshake-protocol",hello.value("type").toString()==QStringLiteral("ready")
        && hello.value("protocolVersion").toInt()==2)) return false;
    const quintptr target=hello.value(QStringLiteral("target")).toString().toULongLong();
    const quintptr decoy=hello.value(QStringLiteral("decoy")).toString().toULongLong();
    DWORD process=0,decoyProcess=0;
    const DWORD targetThread=GetWindowThreadProcessId(reinterpret_cast<HWND>(target),&process);
    const DWORD decoyThread=GetWindowThreadProcessId(reinterpret_cast<HWND>(decoy),&decoyProcess);
    if (!check(QStringLiteral("receiver-owned-window"),target && decoy && process == receiver.process.processId()
        && decoyProcess==process && targetThread && targetThread==decoyThread
        && IsWindow(reinterpret_cast<HWND>(decoy)))) return false;
    const QString nonce=QUuid::createUuid().toString(QUuid::Id128);
    int commandId=0;
    const auto command = [&](const QString &action) {
        const int id=++commandId;
        QJsonObject request{{QStringLiteral("action"),action},{QStringLiteral("id"),id},
                            {QStringLiteral("nonce"),nonce},
                            {QStringLiteral("process"),QString::number(GetCurrentProcessId())}};
        socket->write(QJsonDocument(request).toJson(QJsonDocument::Compact)+'\n'); socket->flush();
        QJsonObject response;
        const bool replied=QTest::qWaitFor([&](){
            collect();
            for(int i=0;i<messages.size();++i) if(messages[i].value(QStringLiteral("id")).toInt()==id) {
                response=messages.takeAt(i);return true;
            }
            return false;
        },3000);
        if (!replied) qWarning() << "[paste-focus-smoke] receiver command timed out" << action << id;
        record("receiver-"+action,QJsonObject{{"replied",replied},{"native",response.value("native")},
            {"operation",response.value("operation")},{"commandAccepted",response.value("commandAccepted")},
            {"editorFocused",response.value("editorFocused")},
            {"inputEvents",response.value("inputEvents")},{"targetSummary",response.value("targetSummary")},
            {"decoySummary",response.value("decoySummary")},
            {"handshakeComplete",response.value("handshakeComplete")}});
        return response;
    };
    const auto fg = [](){return reinterpret_cast<quintptr>(GetForegroundWindow());};
    const auto ownedForeground=[&]() {
        DWORD currentProcess=0;
        const DWORD currentThread=GetWindowThreadProcessId(reinterpret_cast<HWND>(target),&currentProcess);
        return fg()==target && currentProcess==process && currentThread==targetThread;
    };
    if(!check("receiver-arm-start",command("arm").value("commandAccepted").toBool())) return false;
    qInfo().noquote()<<"[paste-focus-smoke] P01B_WAIT_START: 请在 MyPaste P01b synthetic paste target 窗口点击“开始验证”（120秒）；未握手不发送粘贴。";
    QJsonObject start;
    const bool startReceived=QTest::qWaitFor([&]() {
        collect();
        for(int i=0;i<messages.size();++i) if(messages[i].value("type").toString()==QStringLiteral("start")) {
            start=messages.takeAt(i); return true;
        }
        return socket->state()!=QLocalSocket::ConnectedState || receiver.process.state()==QProcess::NotRunning;
    },120000) && !start.isEmpty();
    record("start-event",start);
    const auto clickNative=start.value("clickNative").toObject();
    const auto clickedTarget=clickNative.value("target").toObject();
    const bool handshake=startReceived && start.value("nonce").toString()==nonce
        && start.value("accepted").toBool() && start.value("mouseRelease").toBool()
        && start.value("handshakeComplete").toBool() && start.value("editorFocused").toBool()
        && start.value("parentGrant").toObject().value("accepted").toBool()
        && clickedTarget.value("hwnd").toString()==QString::number(target)
        && clickedTarget.value("process").toString()==QString::number(process)
        && clickedTarget.value("thread").toString()==QString::number(targetThread)
        && clickNative.value("foreground").toObject().value("hwnd")==clickedTarget.value("hwnd")
        && ownedForeground();
    record("parent-start-recheck",PasteFocusDiagnostics::snapshot(reinterpret_cast<HWND>(target),reinterpret_cast<HWND>(decoy)));
    system.insert("startHandshake",start);
    if(!handshake) {
        system.insert("status","prerequisite_failed");
        system.insert("prerequisite",startReceived ? "receiver click/native-foreground handshake rejected"
                                                   : "receiver Start validation click was not received before timeout or disconnect");
        check("receiver-start-native-handshake",false); return false;
    }
    check("receiver-start-native-handshake",true);
    system.insert("startHandshakeVerified",true);
    qInfo()<<"[paste-focus-smoke] P01B_START_CONFIRMED: native foreground and click verified; starting ten rounds";
    QSignalSpy finished(&paste,&ClipboardPasteController::pastingFinished);
    QSignalSpy failed(&paste,&ClipboardPasteController::pastingFailed);
    QJsonArray rounds;
    for(int round=1;round<=10;++round) {
        if (!check(QStringLiteral("round-%1-prepare").arg(round),command(QStringLiteral("prepare")).value("commandAccepted").toBool())) return false;
        qInfo() << "[paste-focus-smoke] waiting for owned native receiver foreground, round" << round;
        if (!QTest::qWaitFor([&](){return fg()==target;},30000)) {
            record("round-foreground-timeout",PasteFocusDiagnostics::snapshot(reinterpret_cast<HWND>(target),reinterpret_cast<HWND>(decoy)));
            system.insert(QStringLiteral("status"),QStringLiteral("prerequisite_failed"));
            system.insert(QStringLiteral("prerequisite"),QStringLiteral("controlled receiver did not obtain native foreground"));
            check(QStringLiteral("round-%1-native-foreground-prerequisite").arg(round),false); return false;
        }
        if (!check(QStringLiteral("round-%1-grant-parent").arg(round),command(QStringLiteral("grant")).value("commandAccepted").toBool())) return false;
        panel.show(); panel.raise(); panel.activateWindow();
        const bool panelActivation=SetForegroundWindow(reinterpret_cast<HWND>(panel.winId()));
        record("panel-activation",QJsonObject{{"activationAccepted",panelActivation},
            {"panel",PasteFocusDiagnostics::window(reinterpret_cast<HWND>(panel.winId()))},
            {"native",PasteFocusDiagnostics::snapshot(reinterpret_cast<HWND>(target),reinterpret_cast<HWND>(decoy))}});
        if (!QTest::qWaitFor([&](){return fg()==quintptr(panel.winId());},3000)) {
            system.insert(QStringLiteral("status"),QStringLiteral("prerequisite_failed"));
            system.insert(QStringLiteral("prerequisite"),QStringLiteral("controlled panel did not obtain native foreground"));
            check(QStringLiteral("round-%1-panel-foreground-prerequisite").arg(round),false); return false;
        }
        if (!check(QStringLiteral("round-%1-export").arg(round),paste.setClipboard(item))) return false;
        const int before=finished.size(), beforeFailure=failed.size();
        panel.hide(); paste.pasteToTarget(WId(target));
        if (!check(QStringLiteral("round-%1-controller-finished").arg(round),QTest::qWaitFor([&](){return finished.size()>before;},4000)
            && !paste.isPasting() && failed.size()==beforeFailure)) return false;
        QJsonObject readback;
        const bool received=QTest::qWaitFor([&](){
            readback=command(QStringLiteral("read"));
            return readback.value(QStringLiteral("targetText")).toString()==item.getText();
        },4000);
        const bool decoyEmpty=readback.value(QStringLiteral("decoyText")).toString().isEmpty();
        rounds.append(QJsonObject{{QStringLiteral("round"),round},{QStringLiteral("readback"),received},
                                  {QStringLiteral("decoyEmpty"),decoyEmpty},
                                  {"targetSummary",readback.value("targetSummary")},
                                  {"decoySummary",readback.value("decoySummary")},
                                  {"inputEvents",readback.value("inputEvents")}});
        system.insert(QStringLiteral("rounds"),rounds);
        if (!check(QStringLiteral("round-%1-target-readback").arg(round),received && decoyEmpty)) return false;
        system.insert(QStringLiteral("pasteRounds"),round);
    }
    system.insert(QStringLiteral("targetReadbackVerified"),true);
    if(!check("decoy-prepare",command("prepare").value("commandAccepted").toBool())) return false;
    if(!check("decoy-target-foreground",QTest::qWaitFor(ownedForeground,3000))) return false;
    if(!check("decoy-grant-parent",command("grant").value("commandAccepted").toBool())) return false;
    panel.show(); panel.activateWindow(); SetForegroundWindow(reinterpret_cast<HWND>(panel.winId()));
    if (!check(QStringLiteral("decoy-panel-foreground"),QTest::qWaitFor([&](){return fg()==quintptr(panel.winId());},3000))) return false;
    SetLastError(ERROR_SUCCESS);
    const bool receiverGrant=AllowSetForegroundWindow(process);
    const DWORD receiverGrantError=receiverGrant ? ERROR_SUCCESS : GetLastError();
    record("decoy-grant-receiver",QJsonObject{{"accepted",receiverGrant},{"error",int(receiverGrantError)},
        {"process",QString::number(process)}});
    if(!check("decoy-grant-receiver",receiverGrant)) return false;
    const int beforeFailure=failed.size(), beforeFinished=finished.size();
    panel.hide(); paste.pasteToTarget(WId(target));
    const HWND decoyWindow=reinterpret_cast<HWND>(decoy);
    // Execute activation on the receiver's own input queue, after the request
    // starts and before this thread can dispatch any paste timer.
    DWORD_PTR activationResult=0;
    const bool activationProcessed=SendMessageTimeoutW(decoyWindow,PasteFocusDiagnostics::activateDecoyMessage,
        GetCurrentProcessId(),0,SMTO_BLOCK | SMTO_ABORTIFHUNG,3000,&activationResult)!=0;
    const bool activationAccepted=(activationResult & 1)!=0;
    const bool receiverConfirmed=(activationResult & 2)!=0;
    const quintptr foreground=fg();
    system.insert(QStringLiteral("foregroundChangeSetup"),QJsonObject{
        {QStringLiteral("activationAccepted"),activationAccepted},
        {QStringLiteral("activationProcessed"),activationProcessed},
        {QStringLiteral("receiverConfirmed"),receiverConfirmed},
        {QStringLiteral("method"),QStringLiteral("receiver-thread-synchronous-activation")},
        {QStringLiteral("expectedWindow"),QString::number(decoy)},
        {QStringLiteral("actualWindow"),QString::number(foreground)}});
    collect();
    for(int i=0;i<messages.size();++i) if(messages[i].value("type").toString()==QStringLiteral("decoy-activation")) {
        record("decoy-activation",messages.takeAt(i)); break;
    }
    record("decoy-parent-recheck",PasteFocusDiagnostics::snapshot(reinterpret_cast<HWND>(target),decoyWindow));
    if (!activationProcessed || !receiverConfirmed || foreground!=decoy) {
        system.insert(QStringLiteral("status"),QStringLiteral("prerequisite_failed"));
        system.insert(QStringLiteral("prerequisite"),QStringLiteral("controlled decoy did not obtain native foreground"));
        check(QStringLiteral("decoy-native-foreground"),false); return false;
    }
    check(QStringLiteral("decoy-native-foreground"),true);
    if (!check(QStringLiteral("foreground-change-rejected"),QTest::qWaitFor([&](){return finished.size()>beforeFinished;},4000)
        && failed.size()==beforeFailure+1 && failed.last()[0].toString()==QStringLiteral("ForegroundChanged") && !paste.isPasting())) return false;
    const auto rejected=command(QStringLiteral("read"));
    if (!check(QStringLiteral("rejected-paste-left-both-targets-empty"),!rejected.isEmpty()
        && rejected.value(QStringLiteral("targetText")).toString().isEmpty()
        && rejected.value(QStringLiteral("decoyText")).toString().isEmpty())) return false;
    system.insert(QStringLiteral("foregroundChangeRejected"),true);
    system.insert(QStringLiteral("status"),QStringLiteral("passed"));
    command(QStringLiteral("quit"));
    return true;
}
