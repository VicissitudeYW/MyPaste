// input: Native handles belonging to the controlled test processes.
// output: Metadata-only Windows foreground/session/desktop snapshots.
// pos: Test diagnostics; never reads window titles, editor text or clipboard.
// update: Keep tests/windows/README.md in sync.
#ifndef MPASTE_PASTE_FOCUS_DIAGNOSTICS_H
#define MPASTE_PASTE_FOCUS_DIAGNOSTICS_H
#include <QDateTime>
#include <QJsonObject>
#include <qt_windows.h>
namespace PasteFocusDiagnostics {
inline constexpr UINT activateDecoyMessage=WM_APP+0x41;
inline QString handle(HWND window) { return QString::number(reinterpret_cast<quintptr>(window)); }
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
