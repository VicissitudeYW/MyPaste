// input: Native handles belonging to the controlled test processes.
// output: Metadata-only Windows foreground/session/desktop snapshots.
// pos: Test diagnostics; never reads window titles or system clipboard payloads.
// update: Keep tests/windows/README.md in sync.
#ifndef MPASTE_PASTE_FOCUS_DIAGNOSTICS_H
#define MPASTE_PASTE_FOCUS_DIAGNOSTICS_H
#include <QDateTime>
#include <QCryptographicHash>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <qt_windows.h>
namespace PasteFocusDiagnostics {
inline constexpr UINT activateDecoyMessage=WM_APP+0x41;
inline QString handle(HWND window) { return QString::number(reinterpret_cast<quintptr>(window)); }
inline QJsonObject stamp() {
    return {{"at",QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)},
            {"tickMs",QString::number(GetTickCount64())}};
}
inline QJsonObject textSummary(const QString &text) {
    return {{"length",text.size()},
        {"sha256",QString::fromLatin1(QCryptographicHash::hash(text.toUtf8(),QCryptographicHash::Sha256).toHex())}};
}
inline QJsonObject clipboard() {
    const DWORD before=GetClipboardSequenceNumber();
    const auto owner=GetClipboardOwner();
    const auto open=GetOpenClipboardWindow();
    const auto identity=[](HWND value) {
        DWORD process=0;
        const DWORD thread=value ? GetWindowThreadProcessId(value,&process) : 0;
        return QJsonObject{{"hwnd",handle(value)},{"process",QString::number(process)},{"thread",QString::number(thread)}};
    };
    const DWORD after=GetClipboardSequenceNumber();
    return {{"sequence",QString::number(before)},{"sequenceAfter",QString::number(after)},
        {"stableDuringSnapshot",before==after},{"owner",identity(owner)},{"openWindow",identity(open)}};
}
// No writes occur in append(). Editor event handlers only append bounded metadata.
class Journal {
public:
    explicit Journal(int limit=512) : capacity(limit) {}
    QJsonArray events;
    int dropped=0;
    void append(const QString &phase, QJsonObject details={}) {
        if(events.size()>=capacity) { ++dropped; return; }
        auto event=stamp(); event.insert("phase",phase); event.insert("details",details); events.append(event);
    }
    QJsonObject stats() const {
        return {{"capacity",capacity},{"dropped",dropped},{"completedSaves",saves},
            {"writeFailures",writeFailures},{"lastWriteMicros",QString::number(lastWriteMicros)},
            {"maxWriteMicros",QString::number(maxWriteMicros)}};
    }
    bool save(const QString &path, QJsonObject document={}) {
        QElapsedTimer timer; timer.start();
        document.insert("events",events);
        // The current write's cost is observable in the next snapshot/report.
        document.insert("ioThroughPreviousSave",stats());
        QSaveFile file(path);
        bool ok=file.open(QIODevice::WriteOnly);
        if(ok) {
            const auto bytes=QJsonDocument(document).toJson();
            ok=file.write(bytes)==bytes.size() && file.commit();
        }
        lastWriteMicros=timer.nsecsElapsed()/1000;
        maxWriteMicros=qMax(maxWriteMicros,lastWriteMicros);
        ++saves; if(!ok) ++writeFailures;
        return ok;
    }
private:
    int capacity, saves=0, writeFailures=0;
    qint64 lastWriteMicros=0, maxWriteMicros=0;
};
inline QJsonObject desktop(HDESK value) {
    if(!value) return {{"available",false},{"error",int(GetLastError())}};
    wchar_t name[256]{};
    DWORD needed=0;
    SetLastError(ERROR_SUCCESS);
    const bool ok=GetUserObjectInformationW(value,UOI_NAME,name,sizeof(name),&needed);
    const DWORD error=ok ? ERROR_SUCCESS : GetLastError();
    return {{"available",ok},{"name",ok ? QString::fromWCharArray(name) : QString()},
            {"error",int(error)}};
}
inline QJsonObject window(HWND value) {
    DWORD process=0,session=0;
    const DWORD thread=GetWindowThreadProcessId(value,&process);
    SetLastError(ERROR_SUCCESS);
    const bool sessionOk=process && ProcessIdToSessionId(process,&session);
    const DWORD error=sessionOk ? ERROR_SUCCESS : GetLastError();
    return {{"hwnd",handle(value)},{"process",QString::number(process)},{"thread",QString::number(thread)},
            {"valid",bool(IsWindow(value))},{"visible",bool(IsWindowVisible(value))},
            {"enabled",bool(IsWindowEnabled(value))},{"minimized",bool(IsIconic(value))},
            {"session",int(session)},{"sessionQueryOk",sessionOk},{"sessionError",int(error)}};
}
inline QJsonObject snapshot(HWND target=nullptr, HWND decoy=nullptr) {
    const DWORD thread=GetCurrentThreadId();
    DWORD session=0;
    SetLastError(ERROR_SUCCESS);
    const bool sessionOk=ProcessIdToSessionId(GetCurrentProcessId(),&session);
    const DWORD sessionError=sessionOk ? ERROR_SUCCESS : GetLastError();
    SetLastError(ERROR_SUCCESS);
    const auto threadDesktop=desktop(GetThreadDesktop(thread));
    SetLastError(ERROR_SUCCESS);
    const HDESK input=OpenInputDesktop(0,FALSE,DESKTOP_READOBJECTS);
    const auto inputDesktop=desktop(input);
    if(input) CloseDesktop(input);
    GUITHREADINFO gui{}; gui.cbSize=sizeof(gui);
    SetLastError(ERROR_SUCCESS);
    const bool guiOk=GetGUIThreadInfo(thread,&gui);
    const DWORD guiError=guiOk ? ERROR_SUCCESS : GetLastError();
    return {{"observedAt",QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)},
            {"process",QString::number(GetCurrentProcessId())},{"thread",QString::number(thread)},
            {"session",int(session)},{"sessionQueryOk",sessionOk},{"sessionError",int(sessionError)},
            {"threadDesktop",threadDesktop},{"inputDesktop",inputDesktop},
            {"foreground",window(GetForegroundWindow())},{"target",window(target)},{"decoy",window(decoy)},
            {"guiThread",QJsonObject{{"available",guiOk},{"error",int(guiError)},
                {"active",handle(gui.hwndActive)},{"focus",handle(gui.hwndFocus)},{"flags",int(gui.flags)}}}};
}
}
#endif
