// input: Depends on ClipboardBoardService.h, LocalSaver, and Qt IO utilities.
// output: Board persistence and main-file-first checked automatic expiry deletion.
// pos: utils layer board service implementation (IO / persistence).
// update: If I change, update this header block and my folder README.md.
#include "ClipboardBoardService.h"
#include "ClipboardBoardServiceInternal.h"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QTimer>
#include <QFile>
#include <QFileInfo>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#else
#include <cerrno>
#include <sys/stat.h>
#endif

#include "data/LocalSaver.h"
#include "utils/MPasteSettings.h"
#include "utils/OcrService.h"
#include "utils/ThumbnailBuilder.h"

namespace {
bool expiryPathExists(const QString &path, bool *exists) {
#ifdef Q_OS_WIN
    const QString nativePath = QDir::toNativeSeparators(path);
    const DWORD attributes = GetFileAttributesW(reinterpret_cast<LPCWSTR>(nativePath.utf16()));
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        const DWORD code = GetLastError();
        if (code != ERROR_FILE_NOT_FOUND && code != ERROR_PATH_NOT_FOUND) return false;
        *exists = false;
        return true;
    }
    if (attributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) return false;
#else
    const QByteArray encoded = QFile::encodeName(path);
    struct stat information{};
    if (::lstat(encoded.constData(), &information) != 0) {
        if (errno != ENOENT) return false;
        *exists = false;
        return true;
    }
    if (!S_ISREG(information.st_mode)) return false;
#endif
    *exists = true;
    return true;
}

bool removeExpiryFile(const QString &path) {
    bool exists = false;
    if (!expiryPathExists(path, &exists)) return false;
    if (!exists || QFile::remove(path)) return true;
    // Another writer may have removed it between inspection and deletion.
    return expiryPathExists(path, &exists) && !exists;
}
}

// --- Persistence ---

ClipboardItem ClipboardBoardService::prepareItemForSave(const ClipboardItem &source) const {
    return ThumbnailBuilder::prepareItemForDisplayAndSave(source);
}

void ClipboardBoardService::saveItem(const ClipboardItem &item) {
    const bool isNew = saveItemInternal(item);
    if (isNew) {
        updateTotalItemCount(indexedItems_.size());
    }
    emit localPersistenceChanged();
}

void ClipboardBoardService::saveItemQuiet(const ClipboardItem &item) {
    saveItemInternal(item);
    // No signals — caller is responsible for keeping UI in sync.
}

bool ClipboardBoardService::isItemSavePending(const QString &name) const {
    if (inFlightSavePaths_.contains(filePathForName(name))) {
        return true;
    }
    for (const ClipboardItem &item : pendingSaveQueue_) {
        if (item.getName() == name) {
            return true;
        }
    }
    return false;
}

bool ClipboardBoardService::saveItemChecked(const ClipboardItem &item, bool requireExisting,
                                          QString *errorMessage) {
    if (errorMessage) errorMessage->clear();
    const QString path = filePathForItem(item);
    if (item.getName().isEmpty() || QFileInfo(path).absolutePath() != QDir(saveDir()).absolutePath()
        || (requireExisting && !QFileInfo::exists(path))) {
        if (errorMessage) *errorMessage = tr("The item is no longer available.");
        return false;
    }
    if (isItemSavePending(item.getName())) {
        if (errorMessage) *errorMessage = tr("The item is still being saved. Please try again.");
        return false;
    }
    checkSaveDir();
    if (!saver_->saveToFile(item, path, QImage(), false)) {
        if (errorMessage) *errorMessage = tr("Unable to save the item. The previous content was kept.");
        return false;
    }
    lastInternalWriteMs_ = QDateTime::currentMSecsSinceEpoch();
    ++internalWriteGen_;
    ++itemEditGenerations_[item.getName()];
    refreshIndexedItemForPath(path);
    return true;
}

bool ClipboardBoardService::updateMetadataChecked(const ClipboardItem &item, QString *errorMessage) {
    if (errorMessage) errorMessage->clear();
    const QString path = filePathForItem(item);
    if (item.getName().isEmpty() || QFileInfo(path).absolutePath() != QDir(saveDir()).absolutePath()
        || !QFileInfo::exists(path)) {
        if (errorMessage) *errorMessage = tr("The item is no longer available.");
        return false;
    }
    if (isItemSavePending(item.getName())) {
        if (errorMessage) *errorMessage = tr("The item is still being saved. Please try again.");
        return false;
    }
    if (!saver_->updateMetadata(path, item.getAlias(), item.isPinned())) {
        if (errorMessage) *errorMessage = tr("Unable to save the item. The previous content was kept.");
        return false;
    }
    lastInternalWriteMs_ = QDateTime::currentMSecsSinceEpoch();
    ++internalWriteGen_;
    refreshIndexedItemForPath(path);
    return true;
}

void ClipboardBoardService::scheduleDeferredSave(const ClipboardItem &item) {
    // Replace any pending save for the same item, keep only the latest.
    for (int i = 0; i < pendingSaveQueue_.size(); ++i) {
        if (pendingSaveQueue_[i].getName() == item.getName()) {
            pendingSaveQueue_[i] = item;
            deferredSaveTimer_->start();
            return;
        }
    }
    pendingSaveQueue_.append(item);
    deferredSaveTimer_->start();
}

bool ClipboardBoardService::saveItemInternal(const ClipboardItem &item) {
    lastInternalWriteMs_ = QDateTime::currentMSecsSinceEpoch();
    ++internalWriteGen_;
    checkSaveDir();
    const QString filePath = filePathForItem(item);
    const bool knownPath = indexedFilePaths_.contains(filePath);
    saver_->saveToFile(item, filePath);
    ClipboardItem lightItem = saver_->loadFromFileLight(filePath);
    if (!lightItem.getName().isEmpty()) {
        const IndexedItemMeta meta = buildIndexedItemMeta(filePath, lightItem);
        const int existingIndex = indexedFilePaths_.indexOf(filePath);
        if (existingIndex >= 0 && existingIndex < indexedItems_.size()) {
            indexedItems_[existingIndex] = meta;
        } else if (!filePath.isEmpty()) {
            indexedFilePaths_.prepend(filePath);
            indexedItems_.prepend(meta);
        }
    }
    return !knownPath && !filePath.isEmpty();
}

void ClipboardBoardService::removeItemFile(const QString &filePath) {
    if (filePath.isEmpty()) {
        return;
    }
    if (inFlightSavePaths_.contains(filePath)) {
        cancelledSavePaths_.insert(filePath);
    }
    saver_->removeItem(filePath);
    const int index = indexedFilePaths_.indexOf(filePath);
    if (index >= 0) {
        indexedFilePaths_.removeAt(index);
        if (index < indexedItems_.size()) {
            indexedItems_.removeAt(index);
        }
    }
    pendingLoadFilePaths_.removeAll(filePath);
    emit localPersistenceChanged();
}

void ClipboardBoardService::deleteItemByPath(const QString &filePath) {
    deleteItemByPathInternal(filePath);
    emit localPersistenceChanged();
}

void ClipboardBoardService::deleteItemByPathQuiet(const QString &filePath) {
    deleteItemByPathInternal(filePath);
}

bool ClipboardBoardService::removeExpiredItemFileChecked(const QString &filePath,
                                                        bool *sidecarCleanupFailed) {
    *sidecarCleanupFailed = false;
    const QFileInfo info(filePath);
    const QString name = info.completeBaseName();
    if (name.isEmpty() || filePath != filePathForName(name)
        || info.absolutePath() != QDir(saveDir()).absolutePath()
        || !indexedFilePaths_.contains(filePath)) return false;
    if (!removeExpiryFile(filePath)) return false;
    *sidecarCleanupFailed = !removeExpiryFile(OcrService::sidecarPath(filePath));
    return true;
}

void ClipboardBoardService::deleteItemByPathInternal(const QString &filePath) {
    if (filePath.isEmpty()) {
        return;
    }

    lastInternalWriteMs_ = QDateTime::currentMSecsSinceEpoch();
    ++internalWriteGen_;
    // A worker may still be writing this item; its result must not bring it back.
    if (inFlightSavePaths_.contains(filePath)) {
        cancelledSavePaths_.insert(filePath);
    }
    saver_->removeItem(filePath);
    const int index = indexedFilePaths_.indexOf(filePath);
    if (index >= 0) {
        indexedFilePaths_.removeAt(index);
        if (index < indexedItems_.size()) {
            indexedItems_.removeAt(index);
        }
    }
    const int pendingIndex = pendingLoadFilePaths_.indexOf(filePath);
    if (pendingIndex >= 0) {
        pendingLoadFilePaths_.removeAt(pendingIndex);
    }
    totalItemCount_ = qMax(0, totalItemCount_ - 1);
}

bool ClipboardBoardService::deletePendingItemByPath(const QString &filePath) {
    if (filePath.isEmpty()) {
        return false;
    }

    const int pendingIndex = pendingLoadFilePaths_.indexOf(filePath);
    if (pendingIndex < 0) {
        return false;
    }

    const int index = indexedFilePaths_.indexOf(filePath);
    if (index >= 0) {
        indexedFilePaths_.removeAt(index);
        if (index < indexedItems_.size()) {
            indexedItems_.removeAt(index);
        }
    }
    pendingLoadFilePaths_.removeAt(pendingIndex);
    saver_->removeItem(filePath);
    emit localPersistenceChanged();
    emit pendingCountChanged(pendingLoadFilePaths_.size());
    decrementTotalItemCount();
    return true;
}

QString ClipboardBoardService::filePathForItem(const ClipboardItem &item) const {
    return filePathForName(item.getName());
}

QString ClipboardBoardService::filePathForName(const QString &name) const {
    if (name.isEmpty()) {
        return QString();
    }
    return QDir::cleanPath(saveDir() + QDir::separator() + name + ".mpaste");
}

ClipboardItem ClipboardBoardService::loadItemLight(const QString &filePath, bool includeThumbnail) {
    return saver_->loadFromFileLight(filePath, includeThumbnail);
}
