// input: Source-bound application OCR snapshots, view generations and explicit copy requests.
// output: Bounded OCR image URLs retained for unchanged snapshots, word maps and request-scoped copy feedback.
// pos: Quick OCR presentation and lifecycle; image preparation belongs to the application.
// update: Keep quick/README.md in sync.
#include "QuickPanelHost.h"

#include <QMimeData>
#include <algorithm>
#include <cmath>

#include "utils/OcrService.h"

namespace {
const QString kOcrImageKey = QStringLiteral("ocr-result");

QVariantList wordDetails(const ClipboardApplication::OcrPresentation &state, bool hasImage) {
    const auto &result = state.result;
    if (!hasImage || result.status != OcrService::Ready || state.fingerprint.isEmpty()
        || result.contentFingerprint != state.fingerprint || result.imageSize != state.image.size()
        || result.imageSha256.size() != 32) return {};
    QVariantList words;
    for (const auto &word : result.words) {
        if (word.start < 0 || word.length <= 0 || word.line < 0 || word.start > result.text.size()
            || word.length > result.text.size() - word.start || word.polygon.size() != 4
            || !std::all_of(word.polygon.cbegin(), word.polygon.cend(), [](const QPointF &point) {
                return std::isfinite(point.x()) && std::isfinite(point.y());
            })) continue;
        QVariantList polygon;
        for (const QPointF &point : word.polygon)
            polygon.append(QVariantMap{{QStringLiteral("x"), point.x()}, {QStringLiteral("y"), point.y()}});
        words.append(QVariantMap{{QStringLiteral("start"), word.start}, {QStringLiteral("length"), word.length},
                                 {QStringLiteral("line"), word.line}, {QStringLiteral("polygon"), polygon}});
    }
    return words;
}
}

bool QuickPanelHost::requestItemOcr(const QString &boardId, const QString &itemId) {
    return beginItemOcr(boardId, itemId, false);
}

bool QuickPanelHost::refreshItemOcr() {
    const QString boardId = ocrResult_.value(QStringLiteral("boardId")).toString();
    const QString itemId = ocrResult_.value(QStringLiteral("itemId")).toString();
    if (boardId.isEmpty() || itemId.isEmpty()) return false;
    return beginItemOcr(boardId, itemId, true);
}

bool QuickPanelHost::beginItemOcr(const QString &boardId, const QString &itemId, bool forceRefresh) {
    clearOcrResult();
    ocrResult_ = {{QStringLiteral("boardId"), boardId}, {QStringLiteral("itemId"), itemId},
                  {QStringLiteral("pending"), true}, {QStringLiteral("text"), QString()},
                  {QStringLiteral("error"), QString()}, {QStringLiteral("copyPending"), false},
                  {QStringLiteral("copied"), false}, {QStringLiteral("copyError"), QString()},
                  {QStringLiteral("imageUrl"), QString()}, {QStringLiteral("imageWidth"), 0},
                  {QStringLiteral("imageHeight"), 0}, {QStringLiteral("imageLoading"), false},
                  {QStringLiteral("imageError"), QString()}, {QStringLiteral("words"), QVariantList{}}};
    auto *board = activeBoard(boardId);
    const auto item = application_ ? application_->resolveItem(boardId, itemId) : ClipboardItem();
    if (!board || item.getName().isEmpty() || item.getContentType() != Image) {
        ocrResult_.insert(QStringLiteral("pending"), false);
        ocrResult_.insert(QStringLiteral("error"), tr("请选择可用的图片条目"));
        emit ocrResultChanged();
        return false;
    }
    ocrResultFingerprint_ = item.fingerprint();
    const quint64 generation = ocrResultGeneration_;
    const auto validateSource = [this, generation] {
        if (generation == ocrResultGeneration_ && !ocrSourceMatches()) clearOcrResult();
    };
    auto *model = board->model();
    ocrResultConnections_ = {
        connect(model, &QAbstractItemModel::dataChanged, this, validateSource),
        connect(model, &QAbstractItemModel::rowsAboutToBeRemoved, this,
                [this, board, itemId, generation](const QModelIndex &, int first, int last) {
            if (generation != ocrResultGeneration_) return;
            const int row = board->model()->rowForName(itemId);
            if (row >= first && row <= last) clearOcrResult();
        }),
        connect(model, &QAbstractItemModel::modelAboutToBeReset, this, &QuickPanelHost::clearOcrResult),
        connect(board, &QObject::destroyed, this, &QuickPanelHost::clearOcrResult),
        connect(model, &QObject::destroyed, this, &QuickPanelHost::clearOcrResult),
        connect(this, &QuickPanelHost::navigationBoardsChanged, this, validateSource)
    };
    emit ocrResultChanged();
    if (generation != ocrResultGeneration_ || !application_) return false;
    const bool accepted = application_->requestItemOcr(boardId, itemId, forceRefresh, generation);
    if (!accepted && generation == ocrResultGeneration_
        && ocrResult_.value(QStringLiteral("pending")).toBool()) {
        ocrResult_.insert(QStringLiteral("pending"), false);
        ocrResult_.insert(QStringLiteral("error"), tr("文字识别请求未能启动，请重试"));
        emit ocrResultChanged();
    }
    return accepted;
}

bool QuickPanelHost::ocrSourceMatches() const {
    const QString boardId = ocrResult_.value(QStringLiteral("boardId")).toString();
    if (!activeBoard(boardId)) return false;
    const auto item = application_->resolveItem(boardId, ocrResult_.value(QStringLiteral("itemId")).toString());
    return !item.getName().isEmpty() && item.getContentType() == Image
        && item.fingerprint() == ocrResultFingerprint_;
}

void QuickPanelHost::applyOcrPresentation(const ClipboardApplication::OcrPresentation &state) {
    if (ocrResult_.isEmpty() || state.viewGeneration != ocrResultGeneration_
        || state.boardId != ocrResult_.value(QStringLiteral("boardId")).toString()
        || state.itemId != ocrResult_.value(QStringLiteral("itemId")).toString()) return;
    if (!ocrSourceMatches()) {
        clearOcrResult();
        return;
    }
    if (state.fingerprint != ocrResultFingerprint_) return;

    QString imageUrl;
    QString imageError = state.imageError;
    if (state.image.isNull()) {
        ocrImages_->remove(kOcrImageKey);
        ocrImageCacheKey_ = 0;
        ocrImageToken_.clear();
    } else {
        const qint64 sourceImageCacheKey = state.image.cacheKey();
        if (sourceImageCacheKey != ocrImageCacheKey_ || !ocrImages_->contains(ocrImageToken_)) {
            ocrImageToken_ = ocrImages_->publish(kOcrImageKey, state.image);
            ocrImageCacheKey_ = ocrImageToken_.isEmpty() ? 0 : sourceImageCacheKey;
        }
        if (ocrImageToken_.isEmpty()) imageError = tr("识别图片预览不可用");
        else imageUrl = QStringLiteral("image://ocr/") + ocrImageToken_;
    }
    ocrResult_.insert(QStringLiteral("pending"), state.result.status == OcrService::Pending);
    ocrResult_.insert(QStringLiteral("text"), state.result.text);
    ocrResult_.insert(QStringLiteral("error"), state.result.errorMessage);
    ocrResult_.insert(QStringLiteral("imageUrl"), imageUrl);
    ocrResult_.insert(QStringLiteral("imageWidth"), imageUrl.isEmpty() ? 0 : state.image.width());
    ocrResult_.insert(QStringLiteral("imageHeight"), imageUrl.isEmpty() ? 0 : state.image.height());
    ocrResult_.insert(QStringLiteral("imageLoading"), state.imageLoading && imageError.isEmpty());
    ocrResult_.insert(QStringLiteral("imageError"), imageError);
    ocrResult_.insert(QStringLiteral("words"), wordDetails(state, !imageUrl.isEmpty()));
    emit ocrResultChanged();
}

bool QuickPanelHost::copyOcrResult() {
    const QString text = ocrResult_.value(QStringLiteral("text")).toString();
    if (!application_ || text.isEmpty() || ocrResult_.value(QStringLiteral("pending")).toBool()
        || ocrResult_.value(QStringLiteral("copyPending")).toBool()) return false;
    if (!ocrSourceMatches()) {
        clearOcrResult();
        return false;
    }
    invalidateLinkAction();
    setStatus({});
    const quint64 generation = ocrResultGeneration_;
    ocrResult_.insert(QStringLiteral("copyPending"), true);
    ocrResult_.insert(QStringLiteral("copied"), false);
    ocrResult_.insert(QStringLiteral("copyError"), QString());
    emit ocrResultChanged();
    if (generation != ocrResultGeneration_ || !application_) return false;
    QMimeData mime;
    mime.setText(text);
    application_->requestClipboard(ClipboardItem(QPixmap(), &mime), true, WId(0), this,
        [this, generation] {
            if (generation != ocrResultGeneration_ || ocrResult_.isEmpty()) return;
            ocrResult_.insert(QStringLiteral("copyPending"), false);
            ocrResult_.insert(QStringLiteral("copied"), true);
            emit ocrResultChanged();
        },
        [this, generation] {
            if (generation != ocrResultGeneration_ || ocrResult_.isEmpty()) return;
            ocrResult_.insert(QStringLiteral("copyPending"), false);
            ocrResult_.insert(QStringLiteral("copyError"), tr("复制已取消，请重试"));
            emit ocrResultChanged();
        },
        [this, generation] {
            if (generation != ocrResultGeneration_ || ocrResult_.isEmpty()) return;
            ocrResult_.insert(QStringLiteral("copyPending"), false);
            ocrResult_.insert(QStringLiteral("copyError"), tr("剪贴板暂时不可用，请重试"));
            emit ocrResultChanged();
        });
    return true;
}

void QuickPanelHost::clearOcrResult() {
    ++ocrResultGeneration_;
    for (const auto &connection : ocrResultConnections_) disconnect(connection);
    ocrResultConnections_.clear();
    ocrImages_->remove(kOcrImageKey);
    ocrImageCacheKey_ = 0;
    ocrImageToken_.clear();
    ocrResultFingerprint_.clear();
    if (ocrResult_.value(QStringLiteral("copyPending")).toBool() && application_)
        application_->cancelPublication();
    if (ocrResult_.isEmpty()) return;
    ocrResult_.clear();
    emit ocrResultChanged();
}
