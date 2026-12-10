// input: Detached icon pixels and, on Windows, the system copy of Notepad.
// output: Visible header icons and one shared, in-memory text fallback URL.
// pos: Quick presentation only. Keep quick/README.md in sync.
#include "QuickCardIcons.h"
#include <algorithm>
#ifdef Q_OS_WIN
#include <QBuffer>
#include <qt_windows.h>
#include <shellapi.h>
#endif

QImage QuickCardIcons::visibleImage(QImage icon) {
    // Bound the display copy (also for old history with oversized icons).
    if (icon.width() > 256 || icon.height() > 256)
        icon = icon.scaled(256, 256, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    if (icon.isNull() || !icon.hasAlphaChannel()) return icon;
    const QImage alpha = icon.convertToFormat(QImage::Format_Alpha8);
    for (int y = 0; y < alpha.height(); ++y) {
        const uchar *row = alpha.constScanLine(y);
        if (std::any_of(row, row + alpha.width(), [](uchar a) { return a != 0; }))
            return icon;
    }
    return {};
}

QString QuickCardIcons::notepadIconUrl() {
#ifdef Q_OS_WIN
    static const QString url = []() -> QString {
        wchar_t systemDir[MAX_PATH];
        const UINT n = GetSystemDirectoryW(systemDir, MAX_PATH);
        if (!n || n >= MAX_PATH) return {};
        const auto path = (QString::fromWCharArray(systemDir, int(n)) + QStringLiteral("\\notepad.exe")).toStdWString();
        HICON handle = nullptr;
        if (ExtractIconExW(path.c_str(), 0, &handle, nullptr, 1) != 1 || !handle) return {};
        const QImage icon = QImage::fromHICON(handle);
        DestroyIcon(handle);
        QBuffer png;
        if (!png.open(QIODevice::WriteOnly) || !visibleImage(icon).save(&png, "PNG")) return {};
        return QStringLiteral("data:image/png;base64,") + QString::fromLatin1(png.data().toBase64());
    }();
    return url;
#else
    return {};
#endif
}
