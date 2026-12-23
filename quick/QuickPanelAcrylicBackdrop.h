// input: Native Quick panel HWND, theme dark flag, and capture-exclusion preference.
// output: Non-activating Windows Acrylic backdrop HWND synced to the panel's region and z-order.
// pos: Quick host Windows backdrop helper; update quick/README.md with behavior changes.
#ifndef MPASTE_QUICKPANELACRYLICBACKDROP_H
#define MPASTE_QUICKPANELACRYLICBACKDROP_H

#include <QtGlobal>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <QAbstractNativeEventFilter>
#include <QByteArray>
#include <functional>

class QuickPanelAcrylicBackdrop final : private QAbstractNativeEventFilter {
public:
    explicit QuickPanelAcrylicBackdrop(std::function<void()> scheduleUpdate);
    ~QuickPanelAcrylicBackdrop() override;

    void sync(HWND panel, bool dark, bool excludeFromCapture);
    void hide();
    void detach();
    quintptr nativeHandle() const { return reinterpret_cast<quintptr>(hwnd_); }

private:
    bool nativeEventFilter(const QByteArray &type, void *message, qintptr *) override;
    static const wchar_t *windowClassName() { return L"MyPasteQuickAcrylicBackdrop"; }
    static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    bool ensureWindow();
    bool updateCaptureAffinity(bool excluded);
    bool copyPanelRegion(HWND panelHwnd, bool forceRefresh = false);
#ifdef MPASTE_BUILD_TESTS
    bool enableSystemBackdropForTest();
#endif

    std::function<void()> scheduleUpdate_;
    HWND hwnd_ = nullptr;
    HWND panel_ = nullptr;
    bool ownsWindowClass_ = false;
    bool accentReady_ = false;
    bool accentDark_ = false;
#ifdef MPASTE_BUILD_TESTS
    bool systemBackdropAttempted_ = false;
    bool systemBackdropReady_ = false;
#endif
    bool captureExcluded_ = false;
    bool captureAffinityApplied_ = true;
};
#endif

#endif // MPASTE_QUICKPANELACRYLICBACKDROP_H
