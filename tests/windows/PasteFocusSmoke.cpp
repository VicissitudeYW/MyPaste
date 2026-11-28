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
#include <QSignalSpy>
#include <QUuid>
#include <QtTest/QTest>
#include <qt_windows.h>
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
         QStringLiteral("--test-system-clipboard"),QStringLiteral("--server"),name});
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
    const quintptr target=hello.value(QStringLiteral("target")).toString().toULongLong();
    const quintptr decoy=hello.value(QStringLiteral("decoy")).toString().toULongLong();
    DWORD process=0;
    GetWindowThreadProcessId(reinterpret_cast<HWND>(target),&process);
    if (!check(QStringLiteral("receiver-owned-window"),target && decoy && process == receiver.process.processId()
        && IsWindow(reinterpret_cast<HWND>(decoy)))) return false;
    int commandId=0;
    const auto command = [&](const QString &action) {
        const int id=++commandId;
        QJsonObject request{{QStringLiteral("action"),action},{QStringLiteral("id"),id},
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
        return response;
    };
    const auto fg = [](){return reinterpret_cast<quintptr>(GetForegroundWindow());};
    QSignalSpy finished(&paste,&ClipboardPasteController::pastingFinished);
    QSignalSpy failed(&paste,&ClipboardPasteController::pastingFailed);
    QJsonArray rounds;
    for(int round=1;round<=10;++round) {
        if (!check(QStringLiteral("round-%1-prepare").arg(round),!command(QStringLiteral("prepare")).isEmpty())) return false;
        qInfo() << "[paste-focus-smoke] waiting for owned native receiver foreground, round" << round;
        if (!QTest::qWaitFor([&](){return fg()==target;},30000)) {
            system.insert(QStringLiteral("status"),QStringLiteral("prerequisite_failed"));
            system.insert(QStringLiteral("prerequisite"),QStringLiteral("controlled receiver did not obtain native foreground"));
            check(QStringLiteral("round-%1-native-foreground-prerequisite").arg(round),false); return false;
        }
        if (!check(QStringLiteral("round-%1-grant-parent").arg(round),!command(QStringLiteral("grant")).isEmpty())) return false;
        panel.show(); panel.raise(); panel.activateWindow();
        SetForegroundWindow(reinterpret_cast<HWND>(panel.winId()));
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
                                  {QStringLiteral("decoyEmpty"),decoyEmpty}});
        system.insert(QStringLiteral("rounds"),rounds);
        if (!check(QStringLiteral("round-%1-target-readback").arg(round),received && decoyEmpty)) return false;
        system.insert(QStringLiteral("pasteRounds"),round);
    }
    system.insert(QStringLiteral("targetReadbackVerified"),true);
    command(QStringLiteral("prepare")); command(QStringLiteral("grant"));
    panel.show(); panel.activateWindow(); SetForegroundWindow(reinterpret_cast<HWND>(panel.winId()));
    if (!check(QStringLiteral("decoy-panel-foreground"),QTest::qWaitFor([&](){return fg()==quintptr(panel.winId());},3000))) return false;
    const int beforeFailure=failed.size(), beforeFinished=finished.size();
    panel.hide(); paste.pasteToTarget(WId(target));
    const HWND decoyWindow=reinterpret_cast<HWND>(decoy);
    const bool activationAccepted=SetForegroundWindow(decoyWindow);
    // Cross-thread activation is asynchronous. Let the receiver process its
    // activation before checking foreground, without dispatching the parent's
    // paste timer in the meantime. WM_NULL has no effect on either editor.
    DWORD_PTR ignored=0;
    const bool activationProcessed=SendMessageTimeoutW(decoyWindow,WM_NULL,0,0,
        SMTO_BLOCK | SMTO_ABORTIFHUNG,3000,&ignored)!=0;
    const quintptr foreground=fg();
    system.insert(QStringLiteral("foregroundChangeSetup"),QJsonObject{
        {QStringLiteral("activationAccepted"),activationAccepted},
        {QStringLiteral("activationProcessed"),activationProcessed},
        {QStringLiteral("expectedWindow"),QString::number(decoy)},
        {QStringLiteral("actualWindow"),QString::number(foreground)}});
    if (!activationProcessed || foreground!=decoy) {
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
