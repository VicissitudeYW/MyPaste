// input: Detached icon pixels and, on Windows, the system copy of Notepad.
// output: Visible header icons and one shared, in-memory text fallback URL/accent.
// pos: Quick presentation only. Keep quick/README.md in sync.
#include "QuickCardIcons.h"
#include <algorithm>
#include <array>
#include <QDir>
#include <QtMath>
#ifdef Q_OS_WIN
#include <QBuffer>
#include <QFileInfo>
#include <QSet>
#include <qt_windows.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include "utils/PlatformRelated.h"
#endif

#ifdef Q_OS_WIN
namespace {
QString systemNotepadPath() {
    wchar_t systemDir[MAX_PATH];
    const UINT n = GetSystemDirectoryW(systemDir, MAX_PATH);
    if (!n || n >= MAX_PATH) return {};
    return QString::fromWCharArray(systemDir, int(n)) + QStringLiteral("\\notepad.exe");
}

struct NotepadIconData {
    QString url;
    QColor accent;
};

const NotepadIconData &notepadIconData() {
    static const NotepadIconData data = [] {
        const QImage icon = QuickCardIcons::visibleImage(
            WinUtils::getExecutableIconWin32(systemNotepadPath()).toImage());
        if (icon.isNull()) return NotepadIconData{};
        QBuffer png;
        if (!png.open(QIODevice::WriteOnly) || !icon.save(&png, "PNG")) return NotepadIconData{};
        return NotepadIconData{
            QStringLiteral("data:image/png;base64,") + QString::fromLatin1(png.data().toBase64()),
            QuickCardIcons::accentColor(icon)};
    }();
    return data;
}

QStringList historicalIconCandidatePaths() {
    QStringList paths{systemNotepadPath()};
    for (const QString &root : {qEnvironmentVariable("ProgramFiles"),
                                qEnvironmentVariable("ProgramFiles(x86)"),
                                qEnvironmentVariable("LOCALAPPDATA")}) {
        if (!root.isEmpty())
            paths.append(QDir(root).filePath(QStringLiteral("Microsoft/Edge/Application/msedge.exe")));
    }

    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W process{};
        process.dwSize = sizeof(process);
        if (Process32FirstW(snapshot, &process)) {
            do {
                // DeepSeek Harness supplies a multi-size icon group. Include its
                // live executable in the exact-frame upgrade set so old 32/48px
                // history can reuse the native large frame without guessing by name.
                const bool supported = _wcsicmp(process.szExeFile, L"Codex.exe") == 0
                    || _wcsicmp(process.szExeFile, L"DeepSeek Harness.exe") == 0;
                if (!supported) continue;
                HANDLE handle = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, process.th32ProcessID);
                if (!handle) continue;
                std::array<wchar_t, 32768> path{};
                DWORD length = DWORD(path.size());
                if (QueryFullProcessImageNameW(handle, 0, path.data(), &length) && length > 0)
                    paths.append(QString::fromWCharArray(path.data(), int(length)));
                CloseHandle(handle);
            } while (Process32NextW(snapshot, &process));
        }
        CloseHandle(snapshot);
    }

    QStringList uniquePaths;
    QSet<QString> seen;
    for (const QString &path : paths) {
        const QFileInfo info(path);
        const QString absolute = info.absoluteFilePath();
        const QString key = QDir::cleanPath(absolute).toCaseFolded();
        if (info.isFile() && !seen.contains(key)) {
            seen.insert(key);
            uniquePaths.append(absolute);
        }
    }
    return uniquePaths;
}

const QVector<WinUtils::ExecutableIconVariant> &historicalIconVariants() {
    static const QVector<WinUtils::ExecutableIconVariant> variants = [] {
        QVector<WinUtils::ExecutableIconVariant> result;
        for (const QString &path : historicalIconCandidatePaths())
            result += WinUtils::getExecutableIconVariantsWin32(path);
        return result;
    }();
    return variants;
}

QImage upgradeHistoricalIcon(const QImage &icon) {
    if (icon.isNull() || icon.width() > 64 || icon.height() > 64) return icon;
    const QImage source = icon.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    QImage match;
    for (const auto &variant : historicalIconVariants()) {
        if (variant.sourceFrame.size() != source.size()
            || variant.sourceFrame.convertToFormat(QImage::Format_ARGB32_Premultiplied) != source) continue;
        const QImage display = variant.displayImage.convertToFormat(QImage::Format_ARGB32_Premultiplied);
        if (match.isNull()) match = display;
        else if (match != display) return icon;
    }
    return match.isNull() ? icon : match;
}
}
#endif

void QuickCardIcons::prepareHistoricalIconVariants() {
#ifdef Q_OS_WIN
    historicalIconVariants();
#endif
}

QImage QuickCardIcons::visibleImage(QImage icon) {
#ifdef Q_OS_WIN
    icon = upgradeHistoricalIcon(icon);
#endif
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

QColor QuickCardIcons::accentColor(QImage icon) {
    if (icon.isNull()) return {};
    if (icon.width() > 32 || icon.height() > 32)
        icon = icon.scaled(QSize(32, 32), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    icon = icon.convertToFormat(QImage::Format_ARGB32);

    struct Bucket {
        qreal weight = 0;
        qreal red = 0;
        qreal green = 0;
        qreal blue = 0;
    };
    std::array<Bucket, 12> buckets{};
    for (int y = 0; y < icon.height(); ++y) {
        const auto *row = reinterpret_cast<const QRgb *>(icon.constScanLine(y));
        for (int x = 0; x < icon.width(); ++x) {
            const QColor pixel = QColor::fromRgba(row[x]);
            const qreal hue = pixel.hsvHueF();
            const qreal saturation = pixel.hsvSaturationF();
            const qreal value = pixel.valueF();
            if (pixel.alphaF() < 0.12 || saturation < 0.2 || value < 0.1 || hue < 0)
                continue;
            const int bucketIndex = qBound(0, qFloor(hue * buckets.size()), int(buckets.size()) - 1);
            auto &bucket = buckets[size_t(bucketIndex)];
            const qreal weight = pixel.alphaF() * saturation;
            bucket.weight += weight;
            bucket.red += pixel.redF() * weight;
            bucket.green += pixel.greenF() * weight;
            bucket.blue += pixel.blueF() * weight;
        }
    }

    const auto dominant = std::max_element(buckets.cbegin(), buckets.cend(),
        [](const Bucket &left, const Bucket &right) { return left.weight < right.weight; });
    if (dominant == buckets.cend() || dominant->weight < 1.5)
        return {};
    return QColor::fromRgbF(dominant->red / dominant->weight,
        dominant->green / dominant->weight, dominant->blue / dominant->weight);
}

QString QuickCardIcons::notepadIconUrl() {
#ifdef Q_OS_WIN
    return notepadIconData().url;
#else
    return {};
#endif
}

QColor QuickCardIcons::notepadIconAccentColor() {
#ifdef Q_OS_WIN
    return notepadIconData().accent;
#else
    return {};
#endif
}
