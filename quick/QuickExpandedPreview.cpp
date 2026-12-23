// input: Stable item identity, safe display data and bounded original image payloads.
// output: Expanded preview state with cancellable original-image decoding and a separate cache.
// pos: Quick host commands for the same-window preview.
// update: Keep quick/README.md in sync.
#include "QuickPanelHost.h"
#include "data/LocalSaver.h"

#include <QBuffer>
#include <QImageReader>
#include <QMimeData>
#include <QPixelFormat>
#include <QPixmap>
#include <QThread>

namespace {
constexpr qint64 kExpandedImageBytes = 64 * 1024 * 1024;
// Keep the existing LocalSaver preview reader's encoded-payload bound.
constexpr qsizetype kEncodedImageBytes = 160 * 1024 * 1024;
const QString kExpandedImageKey = QStringLiteral("expanded-preview");

enum class ExpandedImageError { None, Unavailable, EncodedTooLarge, UnknownSize, DecodedTooLarge, DecodeFailed };

struct ExpandedImageResult {
    QImage image;
    ExpandedImageError error = ExpandedImageError::None;
};

ExpandedImageResult snapshotExpandedImage(const QMimeData *mimeData) {
    if (!mimeData) return {};
    const QVariant value = mimeData->imageData();
    QImage image;
    if (value.metaType().id() == QMetaType::QImage) {
        image = qvariant_cast<QImage>(value);
    } else if (value.metaType().id() == QMetaType::QPixmap) {
        const QPixmap pixmap = qvariant_cast<QPixmap>(value);
        const qint64 rowBytes = ((qint64(pixmap.width()) * qMax(32, pixmap.depth()) + 31) / 32) * 4;
        if (rowBytes > 0 && pixmap.height() > kExpandedImageBytes / rowBytes)
            return {{}, ExpandedImageError::DecodedTooLarge};
        image = pixmap.toImage();
    }
    if (image.isNull()) return {};
    const qint64 rowBytes = image.bytesPerLine();
    if (rowBytes <= 0 || image.height() > kExpandedImageBytes / rowBytes
        || image.sizeInBytes() > kExpandedImageBytes)
        return {{}, ExpandedImageError::DecodedTooLarge};
    // Native image data has no encoded payload. Detach it on the GUI thread
    // so the worker receives independent pixels and no GUI-owned MIME object.
    image.detach();
    if (image.isNull()) return {{}, ExpandedImageError::Unavailable};
    return {std::move(image), ExpandedImageError::None};
}

ExpandedImageResult readExpandedImage(const QString &filePath, quint64 mimeOffset, QByteArray bytes) {
    if (QThread::currentThread()->isInterruptionRequested()) return {};
    if (bytes.isEmpty() && !filePath.isEmpty())
        LocalSaver::loadMimePayloads(filePath, mimeOffset, nullptr, &bytes);
    if (QThread::currentThread()->isInterruptionRequested()) return {};
    if (bytes.isEmpty()) return {{}, ExpandedImageError::Unavailable};
    if (bytes.size() > kEncodedImageBytes) return {{}, ExpandedImageError::EncodedTooLarge};

    QBuffer buffer(&bytes);
    if (!buffer.open(QIODevice::ReadOnly)) return {{}, ExpandedImageError::Unavailable};
    QImageReader reader(&buffer);
    reader.setDecideFormatFromContent(true);
    reader.setAutoTransform(true);
    const QSize size = reader.size();
    if (!size.isValid() || size.isEmpty()) return {{}, ExpandedImageError::UnknownSize};

    // Account for deep-colour and floating-point formats before allocating.
    // An unknown output format uses QImage's largest supported pixel depth.
    const QImage::Format format = reader.imageFormat();
    const int bitsPerPixel = format == QImage::Format_Invalid
        ? 128 : qMax(32, int(QImage::toPixelFormat(format).bitsPerPixel()));
    const qint64 rowBytes = ((qint64(size.width()) * bitsPerPixel + 31) / 32) * 4;
    if (rowBytes <= 0 || size.height() > kExpandedImageBytes / rowBytes)
        return {{}, ExpandedImageError::DecodedTooLarge};
    if (QThread::currentThread()->isInterruptionRequested()) return {};

    QImage image = reader.read();
    if (QThread::currentThread()->isInterruptionRequested()) return {};
    if (image.isNull()) return {{}, ExpandedImageError::DecodeFailed};
    if (image.sizeInBytes() > kExpandedImageBytes) return {{}, ExpandedImageError::DecodedTooLarge};
    return {std::move(image), ExpandedImageError::None};
}
}

QVariantMap QuickPanelHost::expandedPreview() const {
    if (!expandedPreviewModel_) return {};
    QVariantMap details = expandedPreviewModel_->expandedPreview(expandedPreviewId_);
    if (details.isEmpty()) return {};
    details.insert(QStringLiteral("boardId"), expandedPreviewBoardId_);
    details.insert(QStringLiteral("itemId"), expandedPreviewId_);
    details.insert(QStringLiteral("originalImageUrl"), expandedImageUrl_);
    details.insert(QStringLiteral("imageLoading"), expandedImageLoading_);
    details.insert(QStringLiteral("imageError"), expandedImageError_);
    details.insert(QStringLiteral("imageWidth"), expandedImageSize_.width());
    details.insert(QStringLiteral("imageHeight"), expandedImageSize_.height());
    if (details.value(QStringLiteral("contentType")).toInt() == int(Link) && application_) {
        const auto link = itemLinkActionDetails(expandedPreviewBoardId_, expandedPreviewId_);
        if (!link.value(QStringLiteral("canCopyUrl")).toBool()) return details;
        details.insert(QStringLiteral("linkUrl"), link.value(QStringLiteral("url")));
        details.insert(QStringLiteral("linkTitle"), link.value(QStringLiteral("title")).toString().left(512));
        details.insert(QStringLiteral("linkDomain"), link.value(QStringLiteral("domain")));
        const int row = expandedPreviewBoard_->model()->rowForName(expandedPreviewId_);
        if (row >= 0)
            details.insert(QStringLiteral("linkFaviconUrl"),
                expandedPreviewModel_->data(expandedPreviewModel_->index(row), ClipboardQuickModel::FaviconUrlRole));
    }
    return details;
}

bool QuickPanelHost::openExpandedPreview(const QString &itemId) {
    return openBoardExpandedPreview(selectedBoard_, itemId);
}

bool QuickPanelHost::openBoardExpandedPreview(const QString &boardId, const QString &itemId) {
    auto *model = models_.value(boardId);
    auto *board = activeBoard(boardId);
    if (!model || !board || model->expandedPreview(itemId).isEmpty()) return false;
    clearExpandedPreview();
    expandedPreviewModel_ = model;
    expandedPreviewBoard_ = board;
    expandedPreviewBoardId_ = boardId;
    expandedPreviewId_ = itemId;

    expandedPreviewConnections_ = {
        connect(model, &QAbstractItemModel::dataChanged, this,
                [this](const QModelIndex &first, const QModelIndex &last) {
            if (!expandedPreviewBoard_) return;
            const int row = expandedPreviewBoard_->model()->rowForName(expandedPreviewId_);
            if (row < 0) {
                clearExpandedPreview();
                return;
            }
            if (row < first.row() || row > last.row()) return;
            refreshExpandedPreviewImage();
            emit expandedPreviewChanged();
        }),
        connect(model, &QAbstractItemModel::rowsAboutToBeRemoved, this,
                [this](const QModelIndex &, int first, int last) {
            if (!expandedPreviewBoard_) return;
            const int row = expandedPreviewBoard_->model()->rowForName(expandedPreviewId_);
            if (row >= first && row <= last) clearExpandedPreview();
        }),
        connect(model, &QAbstractItemModel::modelAboutToBeReset, this, &QuickPanelHost::clearExpandedPreview),
        connect(model, &QObject::destroyed, this, &QuickPanelHost::clearExpandedPreview),
        connect(this, &QuickPanelHost::boardChanged, this, &QuickPanelHost::clearExpandedPreview)
    };
    model->ensurePreview(itemId);
    refreshExpandedPreviewImage();
    emit expandedPreviewChanged();
    return true;
}

void QuickPanelHost::invalidateExpandedPreviewImage() {
    ++expandedImageGeneration_;
    if (expandedImageThread_) expandedImageThread_->requestInterruption();
    expandedImageThread_.clear();
    expandedImages_->remove(kExpandedImageKey);
    expandedImageUrl_.clear();
    expandedImageError_.clear();
    expandedImageSize_ = QSize(0, 0);
    expandedImageLoading_ = false;
}

void QuickPanelHost::refreshExpandedPreviewImage() {
    if (!expandedPreviewBoard_) return;
    const auto *model = expandedPreviewBoard_->model();
    const auto *item = model->itemPtrAt(model->rowForName(expandedPreviewId_));
    if (!item) return;
    const int contentType = int(item->getContentType());
    const QByteArray fingerprint = item->fingerprint();
    // Thumbnail completion changes display roles too. Reload only if the
    // original content changed, rather than restarting on every notification.
    if (contentType == expandedImageContentType_ && fingerprint == expandedImageFingerprint_) return;
    invalidateExpandedPreviewImage();
    expandedImageContentType_ = contentType;
    expandedImageFingerprint_ = fingerprint;
    if (contentType != int(Image)) return;

    // Lightweight captures can already own encoded image data before their
    // asynchronous save completes. This accessor never triggers lazy loading.
    const QByteArray imageBytes = item->imagePayloadBytesFast();
    const ExpandedImageResult snapshot = item->isMimeDataLoaded() && imageBytes.isEmpty()
        ? snapshotExpandedImage(item->getMimeData()) : ExpandedImageResult{};
    const QString filePath = item->sourceFilePath().isEmpty()
        ? expandedPreviewBoard_->service()->filePathForName(expandedPreviewId_) : item->sourceFilePath();
    const quint64 mimeOffset = item->mimeDataFileOffset();
    const quint64 generation = expandedImageGeneration_;
    auto result = std::make_shared<ExpandedImageResult>(snapshot);
    auto *thread = QThread::create([result, filePath, mimeOffset, imageBytes] {
        if (!result->image.isNull() || result->error != ExpandedImageError::None) return;
        *result = readExpandedImage(filePath, mimeOffset, imageBytes);
    });
    thread->setObjectName(QStringLiteral("quickExpandedImageLoader"));
    thread->setParent(this);
    expandedImageThread_ = thread;
    expandedImageLoading_ = true;
    connect(thread, &QThread::finished, this, [this, thread, result, generation] {
        thread->deleteLater();
        if (generation != expandedImageGeneration_ || !expandedPreviewBoard_ || !expandedPreviewModel_) return;
        expandedImageThread_.clear();
        expandedImageLoading_ = false;
        if (!result->image.isNull()) {
            const QString token = expandedImages_->publish(kExpandedImageKey, result->image);
            if (!token.isEmpty()) {
                expandedImageUrl_ = QStringLiteral("image://expanded/") + token;
                expandedImageSize_ = result->image.size();
            } else {
                expandedImageError_ = tr("原图超过预览缓存上限，正在显示缩略图");
            }
        } else {
            switch (result->error) {
            case ExpandedImageError::EncodedTooLarge:
                expandedImageError_ = tr("原图文件超过读取上限，正在显示缩略图");
                break;
            case ExpandedImageError::UnknownSize:
                expandedImageError_ = tr("无法确认原图尺寸，正在显示缩略图");
                break;
            case ExpandedImageError::DecodedTooLarge:
                expandedImageError_ = tr("原图解码后超过 64 MiB，正在显示缩略图");
                break;
            default:
                expandedImageError_ = tr("原图预览不可用，正在显示缩略图");
                break;
            }
        }
        emit expandedPreviewChanged();
    });
    thread->start();
}

void QuickPanelHost::clearExpandedPreview() {
    const bool hadPreview = !expandedPreviewId_.isEmpty();
    for (const auto &connection : expandedPreviewConnections_) disconnect(connection);
    expandedPreviewConnections_.clear();
    invalidateExpandedPreviewImage();
    expandedPreviewModel_.clear();
    expandedPreviewBoard_.clear();
    expandedPreviewBoardId_.clear();
    expandedPreviewId_.clear();
    expandedImageFingerprint_.clear();
    expandedImageContentType_ = -1;
    if (hadPreview) emit expandedPreviewChanged();
}
