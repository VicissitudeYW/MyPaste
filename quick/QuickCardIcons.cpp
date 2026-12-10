// input: Detached icon pixels and, on Windows, the system copy of Notepad.
// output: Visible header icons and one shared, in-memory text fallback URL.
// pos: Quick presentation only. Keep quick/README.md in sync.
#include "QuickCardIcons.h"
#include <algorithm>
#include <array>
#include <QtMath>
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
