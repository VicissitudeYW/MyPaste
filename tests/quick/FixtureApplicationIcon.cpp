// input: A synthetic source application identity, Qt resources and native shell icon APIs.
// output: Real application icons for isolated Quick screenshots; Windows fixtures exercise the production window lookup.
// pos: Quick contract fixture support.
// update: Keep tests/quick/README.md and the matching visual slice report in sync.
#include "FixtureApplicationIcon.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QIcon>
#include <QImage>
#include <QPixmap>
#include <QStyle>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <shellapi.h>
#include "utils/PlatformRelated.h"

namespace {
QPixmap captureWindowIcon(HICON icon) {
    // A message-only window can lend a real icon without showing or activating any app.
    const HWND source = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0,
                                        HWND_MESSAGE, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!source) return {};
    SendMessageW(source, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(icon));
    const QImage expected = QPixmap::fromImage(QImage::fromHICON(icon)).toImage();
    const auto id = reinterpret_cast<WId>(source);
    const QPixmap first = PlatformRelated::getWindowIcon(id);
    const QPixmap second = PlatformRelated::getWindowIcon(id);
    SendMessageW(source, WM_SETICON, ICON_BIG, 0);
    DestroyWindow(source);
    if (expected.isNull() || first.toImage() != expected || second.toImage() != expected)
        return {};
    return first;
}

HICON makeNativeIcon(const QImage &source) {
    const QImage image = source.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    if (image.isNull()) return nullptr;
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = image.width();
    info.bmiHeader.biHeight = -image.height();
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void *pixels = nullptr;
    HBITMAP color = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    if (!color || !pixels) {
        if (color) DeleteObject(color);
        return nullptr;
    }
    for (int y = 0; y < image.height(); ++y)
        std::memcpy(static_cast<uchar *>(pixels) + y * image.bytesPerLine(), image.constScanLine(y),
            size_t(image.bytesPerLine()));
    HBITMAP mask = CreateBitmap(image.width(), image.height(), 1, 1, nullptr);
    ICONINFO iconInfo{};
    iconInfo.fIcon = TRUE;
    iconInfo.hbmColor = color;
    iconInfo.hbmMask = mask;
    const HICON icon = mask ? CreateIconIndirect(&iconInfo) : nullptr;
    DeleteObject(color);
    if (mask) DeleteObject(mask);
    return icon;
}
}
#endif

QPixmap fixtureApplicationIcon(const QString &sourceApp) {
    if (sourceApp == QStringLiteral("MyPaste"))
        return QIcon(QStringLiteral(":/resources/resources/mpaste.png")).pixmap(48, 48);

#ifdef Q_OS_WIN
    const QString windowsRoot = qEnvironmentVariable("WINDIR", "C:/Windows");
    const QString programFilesX86 = qEnvironmentVariable("ProgramFiles(x86)", "C:/Program Files (x86)");
    QStringList candidates;
    if (sourceApp == QStringLiteral("Notepad"))
        candidates << QDir(windowsRoot).filePath(QStringLiteral("System32/notepad.exe"));
    else if (sourceApp == QStringLiteral("Microsoft Edge"))
        candidates << QDir(qEnvironmentVariable("LOCALAPPDATA")).filePath(
                QStringLiteral("Microsoft/Edge/Application/msedge.exe"))
            << QDir(programFilesX86).filePath(QStringLiteral("Microsoft/Edge/Application/msedge.exe"))
            << QDir(qEnvironmentVariable("ProgramFiles", "C:/Program Files"))
                .filePath(QStringLiteral("Microsoft/Edge/Application/msedge.exe"));
    else if (sourceApp == QStringLiteral("File Explorer"))
        candidates << QDir(windowsRoot).filePath(QStringLiteral("explorer.exe"));

    for (const QString &candidate : candidates) {
        if (!QFileInfo(candidate).isFile()) continue;
        const QPixmap source = WinUtils::getExecutableIconWin32(candidate);
        HICON icon = makeNativeIcon(source.toImage());
        if (!icon) continue;
        const QPixmap pixmap = captureWindowIcon(icon);
        DestroyIcon(icon);
        if (!pixmap.isNull()) return pixmap;
    }
    return {};
#else
    const QHash<QString, QString> themeNames{
        {QStringLiteral("Notepad"), QStringLiteral("accessories-text-editor")},
        {QStringLiteral("Microsoft Edge"), QStringLiteral("web-browser")},
        {QStringLiteral("File Explorer"), QStringLiteral("system-file-manager")}
    };
    QIcon icon = QIcon::fromTheme(themeNames.value(sourceApp));
    if (icon.isNull()) icon = QIcon::fromTheme(QStringLiteral("application-x-executable"));
    if (icon.isNull()) icon = QApplication::style()->standardIcon(QStyle::SP_FileIcon);
    return icon.pixmap(48, 48);
#endif
}
