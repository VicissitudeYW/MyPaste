// input: Stable image item identity, a bounded pixel operation and the board persistence service.
// output: Asynchronous original-image transforms with exact-version checks and full-MIME undo.
// pos: Shared board session image edit orchestration on the GUI thread.
// update: Keep app/README.md in sync.
#include "ClipboardBoardSession.h"
#include "data/LocalSaver.h"
#include "utils/MPasteSettings.h"
#include "utils/ThumbnailBuilder.h"

#include <QMimeData>
#include <QPixmap>
#include <QThread>
#include <memory>

namespace {
constexpr qint64 kDecodedImageBytes = 64 * 1024 * 1024;

QImage detachedNativeImage(const QMimeData *mime, QString *error) {
    if (!mime) return {};
    const QVariant value = mime->imageData();
    QImage image;
    if (value.metaType().id() == QMetaType::QImage) {
        image = qvariant_cast<QImage>(value);
    } else if (value.metaType().id() == QMetaType::QPixmap) {
        const QPixmap pixmap = qvariant_cast<QPixmap>(value);
        const qint64 rowBytes = ((qint64(pixmap.width()) * qMax(32, pixmap.depth()) + 31) / 32) * 4;
        if (rowBytes <= 0 || pixmap.height() > kDecodedImageBytes / rowBytes) {
            *error = ClipboardBoardSession::tr("The decoded image exceeds the 64 MiB limit.");
            return {};
        }
        image = pixmap.toImage();
    }
    if (image.isNull()) return {};
    if (image.sizeInBytes() > kDecodedImageBytes) {
        *error = ClipboardBoardSession::tr("The decoded image exceeds the 64 MiB limit.");
        return {};
    }
    image.detach();
    return image;
}
}

bool ClipboardBoardSession::imageTransformBusy() const {
    return imageTransformBusy_;
}

bool ClipboardBoardSession::requestItemImageTransform(
    const QString &itemId, ClipboardImageTransformOperation operation, QString *errorMessage) {
    if (errorMessage) errorMessage->clear();
    if (imageTransformBusy_ || itemEditSaveInProgress_) {
        if (errorMessage) *errorMessage = tr("An image edit is still in progress. Please try again.");
        return false;
    }
    ClipboardItem visible = resolve(itemId);
    if (visible.getName().isEmpty()) {
        if (errorMessage) *errorMessage = tr("The item is no longer available.");
        return false;
    }
    if (service_->isItemSavePending(itemId)) {
        if (errorMessage) *errorMessage = tr("The item is still being saved. Please try again.");
        return false;
    }
    ClipboardItem original = service_->loadItemLight(service_->filePathForName(itemId), true);
    if (original.getName() != itemId) {
        if (errorMessage) *errorMessage = tr("Unable to read the original item.");
        return false;
    }
    // This reads the cached light type before raw materialization, which can
    // otherwise classify image formats by decoding them on the GUI thread.
    if (original.getContentType() != Image) {
        if (errorMessage) *errorMessage = tr("Only image items can be rotated or flipped.");
        return false;
    }
    const QByteArray modelRevision = itemMimeRevisionForEdit(visible);
    const QByteArray diskRevision = itemMimeRevisionForEdit(original);
    if (modelRevision.isEmpty() || diskRevision.isEmpty()) {
        if (errorMessage) *errorMessage = tr("Unable to read the original item.");
        return false;
    }
    const QByteArray encodedImage = original.imagePayloadBytesFast();
    QImage nativeImage;
    QString snapshotError;
    if (encodedImage.isEmpty()) {
        nativeImage = detachedNativeImage(original.getMimeData(), &snapshotError);
        if (nativeImage.isNull() && snapshotError.isEmpty())
            nativeImage = detachedNativeImage(visible.getMimeData(), &snapshotError);
        if (nativeImage.isNull()) {
            if (errorMessage) *errorMessage = snapshotError.isEmpty()
                ? tr("Unable to read the full-resolution original image.") : snapshotError;
            return false;
        }
    }

    const qreal thumbnailDpr = ThumbnailBuilder::maxScreenDevicePixelRatio();
    const QSize thumbnailPixelSize = ThumbnailBuilder::previewLogicalSize(
        MPasteSettings::getInst()->getItemScale()) * thumbnailDpr;
    const quint64 generation = ++imageTransformGeneration_;
    auto result = std::make_shared<ClipboardImageTransformResult>();
    auto *thread = QThread::create([result, encodedImage, nativeImage, operation, thumbnailPixelSize] {
        *result = transformClipboardImage(encodedImage, nativeImage, operation, thumbnailPixelSize);
    });
    thread->setObjectName(QStringLiteral("clipboardImageTransform"));
    // The worker owns values only and can finish after its session disappears.
    // Its independent finished connection still releases the QThread object.
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    connect(thread, &QThread::finished, this,
            [this, result, original, modelRevision, diskRevision, itemId, generation, thumbnailDpr] {
        if (generation != imageTransformGeneration_) return;
        auto finish = [this, &itemId](bool success, const QString &error = {}) {
            imageTransformBusy_ = false;
            emit imageTransformBusyChanged();
            emit itemImageTransformFinished(itemId, success, error);
        };
        if (!result->error.isEmpty()) {
            finish(false, result->error);
            return;
        }
        if (itemEditSaveInProgress_ || service_->isItemSavePending(itemId)) {
            finish(false, tr("The item is still being saved. Please try again."));
            return;
        }
        ClipboardItem currentVisible = resolve(itemId);
        ClipboardItem current = service_->loadItemLight(service_->filePathForName(itemId), true);
        if (currentVisible.getName() != itemId || current.getName() != itemId
            || itemMimeRevisionForEdit(currentVisible) != modelRevision
            || itemMimeRevisionForEdit(current) != diskRevision) {
            finish(false, tr("The image changed or was removed. Please try again with its current content."));
            return;
        }
        if (result->unchanged) {
            finish(true);
            return;
        }

        auto *mime = new QMimeData;
        mime->setData(QStringLiteral("image/png"), result->png);
        mime->setData(QStringLiteral("application/x-qt-image"), result->png);
        mime->setData(QStringLiteral("application/x-qt-windows-mime;value=\"PNG\""), result->png);
        ClipboardItem edited;
        edited.setMimeData(mime);
        edited.setName(current.getName());
        edited.setIcon(current.getIcon());
        edited.setTime(current.getTime());
        edited.setAlias(current.getAlias());
        edited.setPinned(current.isPinned());
        edited.setSourceApp(current.getSourceApp());
        edited.setTitle(current.getTitle());
        edited.setUrl(current.getUrl());
        edited.setFavicon(current.getFavicon());
        QPixmap thumbnail = QPixmap::fromImage(result->thumbnail);
        thumbnail.setDevicePixelRatio(thumbnailDpr);
        edited.setThumbnail(thumbnail);
        if (hasOtherMatchingItemForEdit(edited.fingerprint(), itemId)) {
            finish(false, tr("An item with matching content already exists."));
            return;
        }
        QString saveError;
        const bool saved = commitItemEdit(original, edited, &saveError);
        finish(saved, saveError);
    });
    imageTransformBusy_ = true;
    emit imageTransformBusyChanged();
    thread->start();
    return true;
}
