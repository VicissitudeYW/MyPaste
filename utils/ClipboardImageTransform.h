// input: Original encoded image bytes or detached native pixels, an operation and thumbnail bounds.
// output: Bounded PNG pixels and a card thumbnail, with explicit no-op and error results.
// pos: Value-only image transform worker; no GUI objects or application ownership.
// update: Keep utils/README.md in sync.
#pragma once

#include <QByteArray>
#include <QImage>
#include <QSize>
#include <QString>

enum class ClipboardImageTransformOperation {
    RotateClockwise,
    RotateCounterclockwise,
    FlipHorizontal,
    FlipVertical
};

struct ClipboardImageTransformResult {
    QByteArray png;
    QImage thumbnail;
    QSize imageSize;
    bool unchanged = false;
    QString error;
};

ClipboardImageTransformResult transformClipboardImage(
    const QByteArray &encodedImage,
    const QImage &nativeImage,
    ClipboardImageTransformOperation operation,
    const QSize &thumbnailPixelSize);
