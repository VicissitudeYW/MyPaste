// input: Qt top-level window lifecycle events, native app window handles and MPasteSettings.
// output: Best-effort Windows screen-capture exclusion for app-owned windows.
// pos: utils 层中的窗口捕获可见性策略实现。
// update: 修改本文件时，同步更新文件头注释与所属目录 README.md。
#include "WindowCaptureExclusion.h"

#include "MPasteSettings.h"

#include <QCoreApplication>
#include <QDebug>
#include <QEvent>
#include <QGuiApplication>
#include <QPlatformSurfaceEvent>
#include <QWindow>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

WindowCaptureExclusion::WindowCaptureExclusion(QObject *parent)
    : QObject(parent) {
    if (auto *application = QCoreApplication::instance()) {
        application->installEventFilter(this);
    }

    connect(MPasteSettings::getInst(), &MPasteSettings::excludeFromCaptureChanged,
            this, [this](bool) { applyToOpenWindows(); });
}

bool WindowCaptureExclusion::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::Show) {
        applyToWindow(watched);
    } else if (event->type() == QEvent::PlatformSurface) {
        const auto *surfaceEvent = static_cast<QPlatformSurfaceEvent *>(event);
        if (surfaceEvent->surfaceEventType() == QPlatformSurfaceEvent::SurfaceCreated) {
            applyToWindow(watched);
        }
    }

    return QObject::eventFilter(watched, event);
}

void WindowCaptureExclusion::applyToOpenWindows() {
    for (QWindow *window : QGuiApplication::allWindows()) {
        applyToWindow(window);
    }
}

void WindowCaptureExclusion::applyToWindow(QObject *windowObject) {
#ifdef Q_OS_WIN
    auto *window = qobject_cast<QWindow *>(windowObject);
    if (!window || !window->handle()) {
        return;
    }

    applyToNativeWindow(window->winId(), MPasteSettings::getInst()->isExcludeFromCapture());
#else
    Q_UNUSED(windowObject);
#endif
}

#ifdef Q_OS_WIN
bool WindowCaptureExclusion::applyToNativeWindow(WId window, bool excluded) {
    constexpr DWORD excludeFromCapture = 0x00000011;
    const DWORD affinity = excluded ? excludeFromCapture : WDA_NONE;
    if (SetWindowDisplayAffinity(reinterpret_cast<HWND>(window), affinity)) return true;
    qWarning().noquote() << QStringLiteral("[window-capture] SetWindowDisplayAffinity failed, error=%1")
                                .arg(GetLastError());
    return false;
}
#endif
