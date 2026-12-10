// input: QMimeData payloads containing image data in various formats.
// output: Decoded pixmaps, raw image bytes and bounded original-size hints.
// pos: Data-layer image decoding utilities extracted from ClipboardItem.
// update: If I change, update this header block and my folder README.md.
#ifndef MPASTE_CLIPBOARDITEMIMAGEDECODER_H
#define MPASTE_CLIPBOARDITEMIMAGEDECODER_H

#include <QByteArray>
#include <QPixmap>
#include <QString>

class QMimeData;

namespace ClipboardImageDecoder {

constexpr int kSizeHintBytes = 16 * 1024;
QSize boundedSizeHint(const QByteArray &bytes);

QPixmap decodePixmapFromMimeData(const QMimeData *mimeData);
void materializeCanonicalImage(QMimeData *mimeData, const QPixmap &pixmap);
QByteArray extractFastImagePayloadBytes(const QMimeData *mimeData, QString *formatOut = nullptr);
bool shouldSkipImageDecodeFormat(const QString &format);

} // namespace ClipboardImageDecoder

#endif // MPASTE_CLIPBOARDITEMIMAGEDECODER_H
