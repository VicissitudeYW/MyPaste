// input: QuickPanelAcrylicBackdrop.h, WindowBlurHelper, WindowCaptureExclusion, Win32 DWM APIs.
// output: Implementation of the Windows-only QuickPanelAcrylicBackdrop helper.
// pos: Quick host Windows backdrop helper; update quick/README.md with behavior changes.
#include "QuickPanelAcrylicBackdrop.h"

#ifdef Q_OS_WIN
#include <dwmapi.h>
#include <QCoreApplication>
#include <QDebug>
#include "utils/WindowBlurHelper.h"
#include "utils/WindowCaptureExclusion.h"
#ifdef MPASTE_BUILD_TESTS
#include "utils/RuntimeProfile.h"
#endif

QuickPanelAcrylicBackdrop::QuickPanelAcrylicBackdrop(std::function<void()> scheduleUpdate)
    : scheduleUpdate_(std::move(scheduleUpdate)) {
    qApp->installNativeEventFilter(this);
}

QuickPanelAcrylicBackdrop::~QuickPanelAcrylicBackdrop() {
    qApp->removeNativeEventFilter(this);
    detach();
    if (ownsWindowClass_)
        UnregisterClassW(windowClassName(), GetModuleHandleW(nullptr));
}

void QuickPanelAcrylicBackdrop::sync(HWND panel, bool dark, bool excludeFromCapture) {
    if (!IsWindow(panel)) {
        hide();
        return;
    }
    if (panel_ != panel) {
        detach();
        panel_ = panel;
        WindowBlurHelper::disableBlurBehindNativeHandle(reinterpret_cast<WId>(panel));
    }
    if (IsIconic(panel) || !ensureWindow() || !updateCaptureAffinity(excludeFromCapture)) {
        hide();
        return;
    }
    RECT bounds{};
    if (!GetWindowRect(panel, &bounds) || bounds.right <= bounds.left
        || bounds.bottom <= bounds.top || !copyPanelRegion(panel)) {
        hide();
        return;
    }
#ifdef MPASTE_BUILD_TESTS
    const bool noBackdrop = RuntimeProfile::isTest()
        && !RuntimeProfile::systemClipboardEnabled()
        && qEnvironmentVariableIntValue("MPASTE_TEST_QUICK_NO_BACKDROP") == 1;
    const bool useSystemBackdrop = RuntimeProfile::isTest()
        && !RuntimeProfile::systemClipboardEnabled()
        && qEnvironmentVariableIntValue("MPASTE_TEST_QUICK_SYSTEM_BACKDROP") == 1;
    if (noBackdrop) {
        // Keep the diagnostic HWND visible with the same region and z-order,
        // while disabling Accent on this fresh test-only window.
        WindowBlurHelper::disableBlurBehindNativeHandle(reinterpret_cast<WId>(hwnd_));
    } else if (useSystemBackdrop) {
        if (!enableSystemBackdropForTest()) {
            hide();
            return;
        }
    } else
#endif
    {
#ifdef MPASTE_BUILD_TESTS
        bool acrylicReconfigured = false;
#endif
        if (!accentReady_ || accentDark_ != dark) {
            accentReady_ = WindowBlurHelper::enableBlurBehindNativeHandle(
                reinterpret_cast<WId>(hwnd_), dark);
            accentDark_ = dark;
#ifdef MPASTE_BUILD_TESTS
            acrylicReconfigured = accentReady_;
#endif
        }
        if (!accentReady_) {
            hide();
            return;
        }
#ifdef MPASTE_BUILD_TESTS
        if (acrylicReconfigured && RuntimeProfile::isTest()
            && !RuntimeProfile::systemClipboardEnabled()
            && qEnvironmentVariableIntValue(
                   "MPASTE_TEST_REAPPLY_QUICK_ACRYLIC_REGION") == 1
            && !copyPanelRegion(panel, true)) {
            hide();
            return;
        }
#endif
    }
    UINT flags = SWP_NOACTIVATE;
    const bool visible = IsWindowVisible(panel);
    if (visible != bool(IsWindowVisible(hwnd_)))
        flags |= visible ? SWP_SHOWWINDOW : SWP_HIDEWINDOW;
    RECT current{};
    if (GetWindowRect(hwnd_, &current) && EqualRect(&current, &bounds))
        flags |= SWP_NOMOVE | SWP_NOSIZE;
    if (GetWindow(panel, GW_HWNDNEXT) == hwnd_)
        flags |= SWP_NOZORDER;
    if (flags == (SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER)) return;
    if (!SetWindowPos(hwnd_, panel, bounds.left, bounds.top,
                      bounds.right - bounds.left, bounds.bottom - bounds.top, flags))
        hide();
}

void QuickPanelAcrylicBackdrop::hide() {
    if (hwnd_ && IsWindowVisible(hwnd_)) ShowWindow(hwnd_, SW_HIDE);
}

void QuickPanelAcrylicBackdrop::detach() {
    panel_ = nullptr;
    if (hwnd_) DestroyWindow(hwnd_);
    hwnd_ = nullptr;
    accentReady_ = false;
#ifdef MPASTE_BUILD_TESTS
    systemBackdropAttempted_ = false;
    systemBackdropReady_ = false;
#endif
}

bool QuickPanelAcrylicBackdrop::nativeEventFilter(const QByteArray &type, void *message, qintptr *) {
    if (!panel_ || type != "windows_generic_MSG") return false;
    const auto *msg = static_cast<const MSG *>(message);
    if (msg->hwnd != panel_) return false;
    if (msg->message == WM_DPICHANGED) {
        // Read the new native region after the Windows QPA updates its DPI.
        scheduleUpdate_();
    } else if (msg->message == WM_WINDOWPOSCHANGED) {
        const auto *position = reinterpret_cast<const WINDOWPOS *>(msg->lParam);
        // A pure z-order change need not produce a Qt move or resize event.
        if (position && !(position->flags & SWP_NOZORDER)) scheduleUpdate_();
    }
    return false;
}

LRESULT CALLBACK QuickPanelAcrylicBackdrop::windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_NCHITTEST: return HTTRANSPARENT;
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_ERASEBKGND: return 1;
    case WM_DPICHANGED: return 0; // Only the Quick HWND chooses geometry.
    case WM_PAINT: {
        PAINTSTRUCT paint{};
        BeginPaint(hwnd, &paint);
        EndPaint(hwnd, &paint);
        return 0;
    }
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

bool QuickPanelAcrylicBackdrop::ensureWindow() {
    if (hwnd_ && IsWindow(hwnd_)) return true;
    const HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.lpfnWndProc = &QuickPanelAcrylicBackdrop::windowProc;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = windowClassName();
    const ATOM atom = RegisterClassExW(&windowClass);
    if (atom) {
        ownsWindowClass_ = true;
    } else if (GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return false;
    } else {
        WNDCLASSEXW existing{};
        existing.cbSize = sizeof(existing);
        if (!GetClassInfoExW(instance, windowClassName(), &existing)
            || existing.lpfnWndProc != &QuickPanelAcrylicBackdrop::windowProc)
            return false;
    }
    hwnd_ = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        windowClassName(), L"", WS_POPUP, 0, 0, 1, 1,
        nullptr, nullptr, instance, nullptr);
    accentReady_ = false;
#ifdef MPASTE_BUILD_TESTS
    systemBackdropAttempted_ = false;
    systemBackdropReady_ = false;
#endif
    captureExcluded_ = false;
    captureAffinityApplied_ = true;
    return hwnd_ != nullptr;
}

bool QuickPanelAcrylicBackdrop::updateCaptureAffinity(bool excluded) {
    if (captureExcluded_ != excluded) {
        captureExcluded_ = excluded;
        captureAffinityApplied_ = WindowCaptureExclusion::applyToNativeWindow(
            reinterpret_cast<WId>(hwnd_), excluded);
    }
    return !excluded || captureAffinityApplied_;
}

bool QuickPanelAcrylicBackdrop::copyPanelRegion(HWND panelHwnd, bool forceRefresh) {
    HRGN source = CreateRectRgn(0, 0, 0, 0);
    if (!source) return false;
    const int sourceType = GetWindowRgn(panelHwnd, source);
    if (sourceType == ERROR || sourceType == NULLREGION) {
        DeleteObject(source);
        return false;
    }
    HRGN current = CreateRectRgn(0, 0, 0, 0);
    if (!current) {
        DeleteObject(source);
        return false;
    }
    const int currentType = GetWindowRgn(hwnd_, current);
    const bool alreadyMatches = currentType != ERROR && EqualRgn(source, current);
    DeleteObject(current);
    if (alreadyMatches && !forceRefresh) {
        DeleteObject(source);
        return true;
    }
    if (!SetWindowRgn(hwnd_, source, TRUE)) {
        DeleteObject(source);
        return false;
    }
    // SetWindowRgn takes ownership of source on success.
    return true;
}

#ifdef MPASTE_BUILD_TESTS
bool QuickPanelAcrylicBackdrop::enableSystemBackdropForTest() {
    if (systemBackdropAttempted_) return systemBackdropReady_;
    systemBackdropAttempted_ = true;
    WindowBlurHelper::disableBlurBehindNativeHandle(reinterpret_cast<WId>(hwnd_));
    // Windows 11 DWMWA_SYSTEMBACKDROP_TYPE / DWMSBT_TRANSIENTWINDOW.
    // Keep these private numeric values for SDKs whose dwmapi.h predates the API.
    const DWORD backdropType = 3;
    const HRESULT result = DwmSetWindowAttribute(hwnd_, 38, &backdropType,
                                                  sizeof(backdropType));
    systemBackdropReady_ = SUCCEEDED(result);
    if (!systemBackdropReady_)
        qWarning() << "Quick system Acrylic test setup failed, HRESULT="
                   << Qt::hex << static_cast<quint32>(result);
    return systemBackdropReady_;
}
#endif
#endif
