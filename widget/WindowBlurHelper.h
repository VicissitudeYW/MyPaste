// output: Shared native blur capability and lifecycle helpers for windows, menus and dialogs.
#ifndef MPASTE_WINDOWBLURHELPER_H
#define MPASTE_WINDOWBLURHELPER_H

#include <QWidget>
#include <QWindow>

namespace WindowBlurHelper {
    /// Enable acrylic blur behind a widget.
    /// Set extendFrame=false for popup menus to avoid DWM shadow.
    void enableBlurBehind(QWidget *widget, bool dark, bool extendFrame = true);

    /// Apply the same native acrylic backdrop to a QWindow surface.
    /// Set nativeWindowOutline=false to disable non-client shadow/border rendering
    /// when the window paints its own outline.
    /// Returns false when the platform or Windows composition API is unavailable.
    bool enableBlurBehind(QWindow *window, bool dark, bool extendFrame = true,
                          bool nativeWindowOutline = true);

    /// Apply Acrylic directly to a native HWND that is not owned by a Qt surface.
    /// The caller must provide its own paint/region lifecycle and keep the HWND
    /// non-activating if it is only a backdrop.
    bool enableBlurBehindNativeHandle(WId window, bool dark);

    /// Remove native Acrylic, corners, border and shadow from a self-painted window.
    void disableBlurBehindNativeHandle(WId window);

    /// Backdrop for a window that paints its own rounded body of `radius`, `inset`
    /// from its edges. Linux blurs exactly that shape. Windows gets no acrylic:
    /// DWM can only round it to 8 px, which would show past larger corners, so the
    /// window's painted per-pixel alpha alone gives the shape (no DWM corner or border).
    void enableShapedBackdrop(QWidget *widget, bool dark, qreal radius, qreal inset = 0);

    /// Attach native compositor blur to a window or popup; false means unsupported.
    bool enableNativeBlur(QWidget *widget);

    bool hasNativeBlur();
    /// Solid fallback only when neither Windows acrylic nor native Wayland blur is available.
    bool useOpaqueFallback();

}

#endif // MPASTE_WINDOWBLURHELPER_H
