// input: A synthetic source application identity, Qt resources and native shell icon APIs.
// output: Real application icons for isolated Quick screenshots without hand-drawn glyphs.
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
#endif

QPixmap fixtureApplicationIcon(const QString &sourceApp) {
    if (sourceApp == QStringLiteral("MyPaste"))
        return QIcon(QStringLiteral(":/resources/resources/mpaste.svg")).pixmap(48, 48);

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
        const auto path = reinterpret_cast<LPCWSTR>(candidate.utf16());
        HICON icon = nullptr;
        if (ExtractIconExW(path, 0, &icon, nullptr, 1) < 1 || !icon) continue;
        const QPixmap pixmap = QPixmap::fromImage(QImage::fromHICON(icon));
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
