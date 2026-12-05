// input: Original encoded image bytes or detached full-resolution native pixels.
// output: One rotated/flipped static PNG and thumbnail within the original-preview resource bounds.
// pos: Background value worker for shared board image edits.
// update: Keep utils/README.md in sync.
#include "ClipboardImageTransform.h"
#include "data/CardPreviewMetrics.h"

#include <QBuffer>
#include <QCoreApplication>
#include <QImageReader>
#include <QPixelFormat>
#include <QTransform>

namespace {
constexpr qint64 kDecodedImageBytes = 64 * 1024 * 1024;
constexpr qsizetype kEncodedImageBytes = 160 * 1024 * 1024;

QString imageTransformError(const char *message) {
    return QCoreApplication::translate("ClipboardImageTransform", message);
}

bool imageAllocationFits(const QSize &size, int bitsPerPixel) {
    if (size.isEmpty() || !size.isValid()) return false;
    const qint64 rowBytes = ((qint64(size.width()) * qMax(32, bitsPerPixel) + 31) / 32) * 4;
    return rowBytes > 0 && size.height() <= kDecodedImageBytes / rowBytes;
}
}

ClipboardImageTransformResult transformClipboardImage(
    const QByteArray &encodedImage,
    const QImage &nativeImage,
    ClipboardImageTransformOperation operation,
    const QSize &thumbnailPixelSize) {
    ClipboardImageTransformResult result;
    QImage original;
    if (!encodedImage.isEmpty()) {
        if (encodedImage.size() > kEncodedImageBytes) {
            result.error = imageTransformError("The original image exceeds the 160 MiB read limit.");
            return result;
        }
        QBuffer buffer;
        buffer.setData(encodedImage);
        if (!buffer.open(QIODevice::ReadOnly)) {
            result.error = imageTransformError("Unable to read the original image.");
            return result;
        }
        QImageReader reader(&buffer);
        reader.setDecideFormatFromContent(true);
        reader.setAutoTransform(true);
        const QSize sourceSize = reader.size();
        if (sourceSize.isEmpty() || !sourceSize.isValid()) {
            result.error = imageTransformError("Unable to determine the original image dimensions.");
            return result;
        }
        const QImage::Format format = reader.imageFormat();
        const int bitsPerPixel = format == QImage::Format_Invalid
            ? 128 : qMax(32, int(QImage::toPixelFormat(format).bitsPerPixel()));
        if (!imageAllocationFits(sourceSize, bitsPerPixel)) {
            result.error = imageTransformError("The decoded image exceeds the 64 MiB limit.");
            return result;
        }
        original = reader.read();
    } else {
        original = nativeImage;
    }
    if (original.isNull()) {
        result.error = imageTransformError("Unable to decode the original image.");
        return result;
    }
    if (original.sizeInBytes() > kDecodedImageBytes
        || !imageAllocationFits(original.size(), original.depth())) {
        result.error = imageTransformError("The decoded image exceeds the 64 MiB limit.");
        return result;
    }

    const bool rotates = operation == ClipboardImageTransformOperation::RotateClockwise
        || operation == ClipboardImageTransformOperation::RotateCounterclockwise;
    const QSize outputSize = rotates ? original.size().transposed() : original.size();
    if (!imageAllocationFits(outputSize, original.depth())) {
        result.error = imageTransformError("The transformed image exceeds the 64 MiB limit.");
        return result;
    }
    QImage transformed;
    switch (operation) {
    case ClipboardImageTransformOperation::RotateClockwise:
        transformed = original.transformed(QTransform().rotate(90), Qt::FastTransformation);
        break;
    case ClipboardImageTransformOperation::RotateCounterclockwise:
        transformed = original.transformed(QTransform().rotate(-90), Qt::FastTransformation);
        break;
    case ClipboardImageTransformOperation::FlipHorizontal:
        transformed = original.flipped(Qt::Horizontal);
        break;
    case ClipboardImageTransformOperation::FlipVertical:
        transformed = original.flipped(Qt::Vertical);
        break;
    default:
        result.error = imageTransformError("The image operation is not supported.");
        return result;
    }
    if (transformed.isNull() || transformed.sizeInBytes() > kDecodedImageBytes) {
        result.error = imageTransformError("Unable to transform the original image within the 64 MiB limit.");
        return result;
    }
    result.imageSize = transformed.size();
    if (transformed == original) {
        result.unchanged = true;
        return result;
    }

    result.thumbnail = cardPictureThumbnail(transformed, thumbnailPixelSize);
    if (result.thumbnail.isNull()) {
        result.error = imageTransformError("Unable to generate the image thumbnail.");
        return result;
    }
    QBuffer encoded(&result.png);
    if (!encoded.open(QIODevice::WriteOnly) || !transformed.save(&encoded, "PNG")
        || result.png.isEmpty() || result.png.size() > kEncodedImageBytes) {
        result.png.clear();
        result.error = imageTransformError("Unable to encode the transformed image as PNG.");
    }
    return result;
}
