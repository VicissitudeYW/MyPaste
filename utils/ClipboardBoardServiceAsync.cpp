// input: Depends on ClipboardBoardService.h, LocalSaver, ThumbnailBuilder, and Qt threading utilities.
// output: Tracked background tasks, checked async saves, cancellable keyword search, external text reads and complete-MIME related privacy checks.
// pos: utils layer board service implementation (async / background tasks).
// update: If I change, update this header block and my folder README.md.
#include "ClipboardBoardService.h"
#include "ClipboardBoardServiceInternal.h"
#include "data/CardPreviewMetrics.h"

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QMimeData>
#include <QMutexLocker>
#include <QPixmap>
#include <QPointer>
#include <QThread>
#include <QThreadPool>
#include <QTimer>
#include <QRunnable>
#include <QUrl>
#include <algorithm>
#include <utility>

#include "data/LocalSaver.h"
#include "utils/MPasteSettings.h"
#include "utils/ThumbnailBuilder.h"
#ifdef MPASTE_BUILD_TESTS
#include <QGuiApplication>
#include "utils/RuntimeProfile.h"
#endif

namespace {

struct PendingItemProcessingResult {
    QImage thumbnailImage;
    bool saveSucceeded = false;
};

bool isUnusedPendingSavePath(const QString &path, const QString &saveDirectory,
                            const QString &expectedName) {
    if (path.isEmpty() || expectedName.isEmpty()) return false;
#ifdef Q_OS_WIN
    if (expectedName.contains(QLatin1Char(':'))) return false;
#endif
    const QFileInfo target(path);
    return target.absolutePath() == saveDirectory
        && target.fileName() == expectedName + QStringLiteral(".mpaste")
        && !target.exists() && !target.isSymLink();
}

bool externalSourceFileMatches(const ClipboardBoardService::IndexedSourceSnapshot &source) {
    const QFileInfo info(source.meta.filePath);
    return info.exists() && info.isFile() && info.size() == source.fileSize
        && info.lastModified() == source.lastModified;
}

} // namespace

// --- Thread management ---

QThread *ClipboardBoardService::startTrackedThread(const std::function<void()> &task) {
    QThread *thread = QThread::create([task]() {
        task();
    });

    processingThreads_.append(thread);
    connect(thread, &QThread::finished, this, [this, thread]() {
        processingThreads_.removeAll(thread);
    });
    connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    thread->start();
    return thread;
}

void ClipboardBoardService::startThumbnailTask(const std::function<void()> &task) {
    if (!thumbnailTaskPool_) {
        task();
        return;
    }

    thumbnailTaskPool_->start(QRunnable::create([task]() {
        task();
    }));
}

void ClipboardBoardService::trackExclusiveThread(QThread *thread, QThread **slot) {
    if (!thread || !slot) {
        return;
    }

    *slot = thread;
    connect(thread, &QThread::finished, this, [slot, thread]() {
        if (*slot == thread) {
            *slot = nullptr;
        }
    });
}

// --- Async thumbnail / rich-text processing ---

void ClipboardBoardService::processPendingItemAsync(const ClipboardItem &item, const QString &expectedName) {
    processPendingItemInternal(item, expectedName, false, {});
}

void ClipboardBoardService::processPendingItemCheckedAsync(
    const ClipboardItem &item, std::function<void(bool, const ClipboardItem &)> completion) {
    processPendingItemInternal(item, item.getName(), true, std::move(completion));
}

void ClipboardBoardService::processPendingItemInternal(
    const ClipboardItem &item, const QString &expectedName, bool checked,
    std::function<void(bool, const ClipboardItem &)> completion) {
    if (!checked && expectedName.isEmpty()) {
        return;
    }

    // Resolve settings and reserve the path before handing any work to the pool.
    checkSaveDir();
    const QString saveDirectory = QDir(saveDir()).absolutePath();
    const QString savePath = filePathForItem(item);
    QPointer<ClipboardBoardService> guard(this);
    if (checked && (!isUnusedPendingSavePath(savePath, saveDirectory, expectedName)
                    || isItemSavePending(expectedName))) {
        QMetaObject::invokeMethod(this, [guard, completion]() {
            if (guard && completion) completion(false, ClipboardItem());
        }, Qt::QueuedConnection);
        return;
    }

    const ContentType contentType = item.getContentType();
    const ClipboardPreviewKind previewKind = item.getPreviewKind();
    const ClipboardItem baseItem = item;
    const QByteArray imageBytes = (contentType == Image
            || contentType == Office
            || (contentType == RichText && previewKind == VisualPreview))
        ? item.imagePayloadBytesFast()
        : QByteArray();
    const QString richHtml = ((contentType == RichText && previewKind == VisualPreview)
            || contentType == Office)
        ? item.getHtml()
        : QString();
    const QSize imageSize = item.isMimeDataLoaded()
        && (contentType == Image || contentType == Office)
        ? item.getImagePixelSize()
        : QSize();
    const QString sourceFilePath = item.sourceFilePath();
    const quint64 mimeOffset = item.mimeDataFileOffset();
    const qreal thumbnailDpr = ThumbnailBuilder::maxScreenDevicePixelRatio();
    const int itemScale = MPasteSettings::getInst()->getItemScale();

    // Resolved here, on the GUI thread: the worker must not read settings, and
    // a delete that lands before the save reports back has to find this entry.
    if (!savePath.isEmpty()) {
        ++inFlightSavePaths_[savePath];
        cancelledSavePaths_.remove(savePath);
    }

    startThumbnailTask([guard, expectedName, contentType, previewKind, baseItem, imageBytes, richHtml, imageSize, sourceFilePath, mimeOffset, thumbnailDpr, itemScale, savePath, saveDirectory, checked, completion]() mutable {
        PendingItemProcessingResult result;
        QByteArray resolvedImageBytes = imageBytes;
        QString resolvedHtml = richHtml;
        if ((resolvedImageBytes.isEmpty() || resolvedHtml.isEmpty())
            && !sourceFilePath.isEmpty()
            && (contentType == Image
                || contentType == Office
                || (contentType == RichText && previewKind == VisualPreview))) {
            QString htmlPayload;
            QByteArray imagePayload;
            LocalSaver::loadMimePayloads(sourceFilePath,
                                         mimeOffset,
                                         ((contentType == RichText && previewKind == VisualPreview)
                                             || contentType == Office) ? &htmlPayload : nullptr,
                                         (contentType == Image
                                            || contentType == Office
                                            || (contentType == RichText && previewKind == VisualPreview)) ? &imagePayload : nullptr);
            if (resolvedHtml.isEmpty()) {
                resolvedHtml = htmlPayload;
            }
            if (resolvedImageBytes.isEmpty()) {
                resolvedImageBytes = imagePayload;
            }
        }

        // If createLightweight already produced a thumbnail for this item
        // (e.g. equation items rendering MathML, or any future fast-path
        // thumbnail), respect it. The async builders below are meant as
        // fallbacks for types that can't be rendered cheaply on the main
        // thread, not as overrides — otherwise the Office-with-HTML path
        // would clobber the MathML render with a QTextDocument screenshot
        // of the raw equation HTML, which is garbage.
        const bool alreadyHasThumbnail = baseItem.hasThumbnail();

        if (!alreadyHasThumbnail) {
            if ((contentType == Image || contentType == Office)
                && !resolvedImageBytes.isEmpty()) {
                result.thumbnailImage = ThumbnailBuilder::buildCardThumbnailImageFromBytes(resolvedImageBytes, thumbnailDpr, itemScale);
            } else if (contentType == Office
                       && !resolvedHtml.isEmpty()) {
                result.thumbnailImage = ThumbnailBuilder::buildRichTextThumbnailImageFromHtml(resolvedHtml, resolvedImageBytes, thumbnailDpr, itemScale);
            } else if (contentType == RichText
                       && previewKind == VisualPreview
                       && !resolvedHtml.isEmpty()) {
                result.thumbnailImage = ThumbnailBuilder::buildRichTextThumbnailImageFromHtml(resolvedHtml, resolvedImageBytes, thumbnailDpr, itemScale);
            }
        }

        // Save to disk in the worker thread.  Avoid QPixmap here — it
        // requires the GUI thread and would block the main event loop.
        const QString savedFilePath = savePath;
        if (guard && !savedFilePath.isEmpty()
            && (!checked || isUnusedPendingSavePath(savedFilePath, saveDirectory, expectedName))) {
            LocalSaver saver;
            result.saveSucceeded = saver.saveToFile(baseItem, savedFilePath, result.thumbnailImage);
        }

        if (guard) {
            QMetaObject::invokeMethod(guard.data(), [guard, expectedName, baseItem, result, thumbnailDpr, savedFilePath, checked, completion]() mutable {
                if (!guard) {
                    return;
                }

                // Deleted while the worker was saving: the worker has just
                // written the file back, so take it away again and stop here
                // rather than re-index and re-show the item.
                if (guard->finishInFlightSave(savedFilePath)) {
                    QFile::remove(savedFilePath);
                    if (checked) {
                        if (completion) completion(false, ClipboardItem());
                    } else {
                        guard->lastInternalWriteMs_ = QDateTime::currentMSecsSinceEpoch();
                        ++guard->internalWriteGen_;
                    }
                    return;
                }
                if (checked && !result.saveSucceeded) {
                    if (completion) completion(false, ClipboardItem());
                    return;
                }

                ClipboardItem preparedItem = baseItem;
                if (preparedItem.getName().isEmpty()) {
                    return;
                }

                if (!result.thumbnailImage.isNull()) {
                    QPixmap thumbnail = QPixmap::fromImage(result.thumbnailImage);
                    thumbnail.setDevicePixelRatio(qMax<qreal>(1.0, thumbnailDpr));
                    preparedItem.setThumbnail(thumbnail);
                    const QSize imageSize = preparedItem.getImagePixelSize();
                    if (ThumbnailBuilder::isVeryTallImage(imageSize)) {
                        qInfo().noquote() << QStringLiteral("[thumb-build] stage=ui name=%1 image=%2x%3 thumbPx=%4x%5 thumbLogical=%6x%7 thumbDpr=%8")
                            .arg(expectedName)
                            .arg(imageSize.width())
                            .arg(imageSize.height())
                            .arg(thumbnail.width())
                            .arg(thumbnail.height())
                            .arg(qRound(thumbnail.width() / qMax<qreal>(1.0, thumbnail.devicePixelRatio())))
                            .arg(qRound(thumbnail.height() / qMax<qreal>(1.0, thumbnail.devicePixelRatio())))
                            .arg(thumbnail.devicePixelRatio(), 0, 'f', 2);
                    }
                }

                // Update the service index from the saved file (lightweight)
                // and propagate sourceFilePath/mimeDataFileOffset so that
                // preview can read image data from disk after mimeData_ is
                // released.
                if (!savedFilePath.isEmpty()) {
                    LocalSaver indexSaver;
                    ClipboardItem lightItem = indexSaver.loadFromFileLight(savedFilePath);
                    if (checked && (lightItem.getName() != baseItem.getName()
                                    || lightItem.fingerprint() != baseItem.fingerprint())) {
                        if (completion) completion(false, ClipboardItem());
                        return;
                    }
                    if (!lightItem.getName().isEmpty()) {
                        const IndexedItemMeta meta = buildIndexedItemMeta(savedFilePath, lightItem);
                        const int existingIndex = guard->indexedFilePaths_.indexOf(savedFilePath);
                        if (existingIndex >= 0 && existingIndex < guard->indexedItems_.size()) {
                            guard->indexedItems_[existingIndex] = meta;
                        } else {
                            guard->indexedFilePaths_.prepend(savedFilePath);
                            guard->indexedItems_.prepend(meta);
                        }
                        preparedItem.setSourceFilePath(savedFilePath);
                        preparedItem.setMimeDataFileOffset(lightItem.mimeDataFileOffset());

                        // A big copy, a screenshot above all, needn't stay in
                        // memory now it is on disk: the row becomes what a page
                        // load gives, which reads its data back from the file
                        // when it is pasted, previewed or exported.
                        constexpr qint64 kKeepInMemoryBytes = 1024 * 1024;
                        qint64 payloadBytes = 0;
                        if (const QMimeData *mime = preparedItem.getMimeData()) {
                            for (const QString &format : mime->formats()) {
                                payloadBytes += mime->data(format).size();
                            }
                        }
                        if (payloadBytes > kKeepInMemoryBytes) {
                            if (preparedItem.hasThumbnail()) {
                                lightItem.setThumbnail(preparedItem.thumbnail());
                            }
                            preparedItem = lightItem;
                        }
                    }
                    guard->lastInternalWriteMs_ = QDateTime::currentMSecsSinceEpoch();
                    ++guard->internalWriteGen_;
                }

                if (checked) {
                    if (completion) completion(true, preparedItem);
                    if (!guard) return;
                    guard->updateTotalItemCount(guard->indexedItems_.size());
                    if (guard) emit guard->localPersistenceChanged();
                } else {
                    emit guard->pendingItemReady(expectedName, preparedItem);
                }
            }, Qt::QueuedConnection);
        }
    });
}

bool ClipboardBoardService::finishInFlightSave(const QString &filePath) {
    if (filePath.isEmpty()) {
        return false;
    }
    const bool cancelled = cancelledSavePaths_.contains(filePath);
    auto it = inFlightSavePaths_.find(filePath);
    if (it != inFlightSavePaths_.end() && --it.value() <= 0) {
        inFlightSavePaths_.erase(it);
        cancelledSavePaths_.remove(filePath);
    }
    return cancelled;
}

// --- Async thumbnail fetch ---

void ClipboardBoardService::requestThumbnailAsync(const QString &expectedName, const QString &filePath) {
    if (expectedName.isEmpty() || filePath.isEmpty()) {
        return;
    }

    const quint64 editGeneration = itemEditGenerations_.value(expectedName);
    QPointer<ClipboardBoardService> guard(this);
    startThumbnailTask([guard, expectedName, filePath, editGeneration]() mutable {
        LocalSaver saver;
        ClipboardItem loaded = saver.loadFromFileLight(filePath);
        ClipboardItem preparedItem = loaded;
        bool generatedThumbnail = false;
        bool refreshedRichText = false;
        bool attemptedRebuild = false;
        bool rebuildFailed = false;
        bool loadedPersistedThumbnail = false;
        const QString loadedNormalizedText = loaded.getNormalizedText();
        if (!loaded.getName().isEmpty()) {
            const ContentType type = loaded.getContentType();
            if (loaded.hasThumbnailHint() && loaded.thumbnail().isNull()) {
                ClipboardItem thumbnailItem = saver.loadFromFileLight(filePath, true);
                if (!thumbnailItem.getName().isEmpty() && !thumbnailItem.thumbnail().isNull()) {
                    preparedItem.setThumbnail(thumbnailItem.thumbnail());
                    loadedPersistedThumbnail = true;
                }
            }

            // A long strip or a very tall page saved before such pictures were
            // fitted whole: its thumbnail is a close-up of the middle. A fitted one
            // has transparent margins, so this is made again once only.
            const bool staleCloseUp = type == Image && !preparedItem.thumbnail().isNull() && [&]() {
                const QSize pictureSize = loaded.getImagePixelSize();
                const QImage stored = preparedItem.thumbnail().toImage();
                return pictureSize.isValid() && !cardPictureCovers(pictureSize, stored.size())
                    && qAlpha(stored.pixel(0, 0)) != 0;
            }();
            const bool shouldRebuild =
                (type == RichText && loaded.getPreviewKind() == VisualPreview)
                || staleCloseUp
                || (preparedItem.thumbnail().isNull()
                    && (type == Image
                        || type == Office));
            const bool alreadyFailed = [&]() {
                if (!guard) return false;
                QMutexLocker locker(&guard->failedFullLoadMutex_);
                return guard->failedFullLoadPaths_.contains(filePath);
            }();
            if (shouldRebuild && !alreadyFailed) {
                attemptedRebuild = true;
                if (type == RichText) {
                    QString htmlPayload;
                    QByteArray imagePayload;
                    if (LocalSaver::loadMimePayloads(filePath,
                                                     loaded.mimeDataFileOffset(),
                                                     &htmlPayload,
                                                     &imagePayload)
                        && !htmlPayload.isEmpty()) {
                        const qreal thumbnailDpr = ThumbnailBuilder::maxScreenDevicePixelRatio();
                        const int itemScale = MPasteSettings::getInst()->getItemScale();
                        const QImage thumbnailImage = ThumbnailBuilder::buildRichTextThumbnailImageFromHtml(htmlPayload,
                                                                                          imagePayload,
                                                                                          thumbnailDpr,
                                                                                          itemScale);
                        if (!thumbnailImage.isNull()) {
                            QPixmap thumbnail = QPixmap::fromImage(thumbnailImage);
                            thumbnail.setDevicePixelRatio(qMax<qreal>(1.0, thumbnailDpr));
                            preparedItem.setThumbnail(thumbnail);
                            generatedThumbnail = preparedItem.thumbnail().cacheKey() != loaded.thumbnail().cacheKey();
                            refreshedRichText = true;
                        }
                    }

                    if (!generatedThumbnail) {
                        ClipboardItem fullItem = saver.loadFromFile(filePath);
                        if (!fullItem.getName().isEmpty()) {
                            preparedItem = ThumbnailBuilder::prepareItemForDisplayAndSave(fullItem);
                            generatedThumbnail = !preparedItem.thumbnail().isNull()
                                && preparedItem.thumbnail().cacheKey() != loaded.thumbnail().cacheKey();
                            refreshedRichText = !preparedItem.thumbnail().isNull();
                        }
                    }

                    if (!generatedThumbnail && !refreshedRichText) {
                        rebuildFailed = true;
                    }
                } else if (type == Office) {
                    QString htmlPayload;
                    QByteArray imagePayload;
                    if (LocalSaver::loadMimePayloads(filePath,
                                                     loaded.mimeDataFileOffset(),
                                                     &htmlPayload,
                                                     &imagePayload)) {
                        const qreal thumbnailDpr = ThumbnailBuilder::maxScreenDevicePixelRatio();
                        const int itemScale = MPasteSettings::getInst()->getItemScale();
                        QImage thumbnailImage;
                        if (!imagePayload.isEmpty()) {
                            thumbnailImage = ThumbnailBuilder::buildCardThumbnailImageFromBytes(imagePayload,
                                                                                                thumbnailDpr,
                                                                                                itemScale);
                        }
                        if (thumbnailImage.isNull() && !htmlPayload.isEmpty()) {
                            thumbnailImage = ThumbnailBuilder::buildRichTextThumbnailImageFromHtml(htmlPayload,
                                                                                                   imagePayload,
                                                                                                   thumbnailDpr,
                                                                                                   itemScale);
                        }
                        if (!thumbnailImage.isNull()) {
                            QPixmap thumbnail = QPixmap::fromImage(thumbnailImage);
                            thumbnail.setDevicePixelRatio(qMax<qreal>(1.0, thumbnailDpr));
                            preparedItem.setThumbnail(thumbnail);
                            generatedThumbnail = preparedItem.thumbnail().cacheKey() != loaded.thumbnail().cacheKey();
                            refreshedRichText = !preparedItem.thumbnail().isNull();
                        }
                    }

                    if (!generatedThumbnail) {
                        ClipboardItem fullItem = saver.loadFromFile(filePath);
                        if (!fullItem.getName().isEmpty()) {
                            preparedItem = ThumbnailBuilder::prepareItemForDisplayAndSave(fullItem);
                            generatedThumbnail = !preparedItem.thumbnail().isNull()
                                && preparedItem.thumbnail().cacheKey() != loaded.thumbnail().cacheKey();
                            refreshedRichText = !preparedItem.thumbnail().isNull();
                        }
                    }

                    if (!generatedThumbnail && !refreshedRichText) {
                        rebuildFailed = true;
                    }
                } else {
                    ClipboardItem fullItem = saver.loadFromFile(filePath);
                    if (!fullItem.getName().isEmpty()) {
                        if (staleCloseUp) {
                            fullItem.setThumbnail(QPixmap());
                        }
                        preparedItem = ThumbnailBuilder::prepareItemForDisplayAndSave(fullItem);
                        generatedThumbnail = !preparedItem.thumbnail().isNull()
                            && preparedItem.thumbnail().cacheKey() != loaded.thumbnail().cacheKey();
                        refreshedRichText = type == RichText;
                    } else {
                        rebuildFailed = true;
                    }
                }
            } else if (shouldRebuild) {
                rebuildFailed = true;
            }
        }
        const QPixmap thumbnail = preparedItem.thumbnail();
        const bool shouldPersistPreparedItem = generatedThumbnail
            || (refreshedRichText && preparedItem.getNormalizedText() != loadedNormalizedText);
        const bool noThumbnailProgress = attemptedRebuild
            && thumbnail.isNull()
            && !generatedThumbnail
            && !refreshedRichText
            && !loadedPersistedThumbnail;

        if (guard) {
            QMetaObject::invokeMethod(guard.data(), [guard, expectedName, filePath, editGeneration, preparedItem, thumbnail, generatedThumbnail, refreshedRichText, shouldPersistPreparedItem, rebuildFailed, noThumbnailProgress]() {
                if (!guard) {
                    return;
                }
                if (guard->itemEditGenerations_.value(expectedName) != editGeneration) {
                    return;
                }
                if (rebuildFailed && !filePath.isEmpty()) {
                    QMutexLocker locker(&guard->failedFullLoadMutex_);
                    guard->failedFullLoadPaths_.insert(filePath);
                }
                if ((generatedThumbnail || refreshedRichText) && !preparedItem.getName().isEmpty()) {
                    // Emit the thumbnail immediately so the UI updates
                    // without any disk I/O on the main thread.  Persist
                    // the file later via a deferred call so the current
                    // event-loop iteration stays responsive.
                    emit guard->thumbnailReady(expectedName, thumbnail);
                    // The item may have been deleted, renamed or pinned since
                    // the worker read it. Gone: do not write it back. Still
                    // there: keep what the file says now for alias and pin.
                    if (shouldPersistPreparedItem && QFile::exists(filePath)) {
                        LocalSaver currentSaver;
                        const ClipboardItem current = currentSaver.loadFromFileLight(filePath);
                        if (!current.getName().isEmpty()) {
                            ClipboardItem toSave = preparedItem;
                            toSave.setAlias(current.getAlias());
                            toSave.setPinned(current.isPinned());
                            guard->saveItemQuiet(toSave);
                        }
                    }
                    return;
                }
                if (rebuildFailed || noThumbnailProgress) {
                    emit guard->thumbnailReady(expectedName, QPixmap());
                    return;
                }
                emit guard->thumbnailReady(expectedName, thumbnail);
            }, Qt::QueuedConnection);
        }
    });
}

// --- Async keyword search ---

#ifdef MPASTE_BUILD_TESTS
bool ClipboardBoardService::setKeywordSearchFileReadHookForTest(std::function<void()> hook) {
    if (!RuntimeProfile::isTest() || QGuiApplication::platformName() != QStringLiteral("offscreen"))
        return false;
    keywordSearchFileReadHookForTest_ = std::move(hook);
    return true;
}
#endif

void ClipboardBoardService::startAsyncKeywordSearch(const QList<QPair<QString, quint64>> &candidates,
                                                    const QString &keyword,
                                                    quint64 token,
                                                    std::shared_ptr<std::atomic_bool> cancelled) {
    if (candidates.isEmpty() || keyword.isEmpty()) {
        return;
    }

    QPointer<ClipboardBoardService> guard(this);
#ifdef MPASTE_BUILD_TESTS
    const auto fileReadHook = keywordSearchFileReadHookForTest_;
#endif
    QThread *thread = startTrackedThread([guard, candidates, keyword, token, cancelled
#ifdef MPASTE_BUILD_TESTS
                                         , fileReadHook
#endif
                                        ]() {
        QSet<QString> matchedNames;
        for (const auto &candidate : candidates) {
            if (cancelled && cancelled->load()) break;
            if (candidate.first.isEmpty()) {
                continue;
            }
            const bool matched = LocalSaver::mimeSectionContainsKeyword(candidate.first, candidate.second, keyword);
#ifdef MPASTE_BUILD_TESTS
            if (fileReadHook) fileReadHook();
#endif
            if (matched) {
                const QFileInfo info(candidate.first);
                matchedNames.insert(info.completeBaseName());
            }
        }

        if (guard) {
            QMetaObject::invokeMethod(guard.data(), [guard, matchedNames, token, cancelled]() {
                if (!guard) {
                    return;
                }
                emit guard->keywordMatched(cancelled && cancelled->load() ? QSet<QString>{} : matchedNames, token);
            }, Qt::QueuedConnection);
        }
    });
    trackExclusiveThread(thread, &keywordSearchThread_);
}

quint64 ClipboardBoardService::requestExternalSearch(const QString &keyword, int limit) {
    const quint64 token = ++externalRequestToken_;
    auto cancelled = std::make_shared<std::atomic_bool>(false);
    externalRequests_.insert(token, cancelled);
    QTimer::singleShot(0, this, [this, token, cancelled, keyword, limit]() {
        if (!externalRequests_.contains(token)) return;
        ExternalSearchResult rejected;
        if (keyword.size() > 1024 || limit < 1 || limit > 50)
            rejected.status = ExternalAccessStatus::InvalidArgument;
        else if (!indexReady_) rejected.status = ExternalAccessStatus::IndexNotReady;
        else rejected.status = ExternalAccessStatus::Ok;
        if (rejected.status != ExternalAccessStatus::Ok) {
            externalRequests_.remove(token);
            emit externalSearchFinished(token, rejected);
            return;
        }
        const QList<IndexedItemMeta> candidates = indexedItems_;
        QSet<QString> pendingNames;
        QSet<QString> uniqueNames;
        for (const auto &meta : candidates) {
            if (meta.name.isEmpty() || uniqueNames.contains(meta.name)) {
                rejected.status = ExternalAccessStatus::SourceChanged;
                externalRequests_.remove(token);
                emit externalSearchFinished(token, rejected);
                return;
            }
            uniqueNames.insert(meta.name);
            if (isItemSavePending(meta.name)) pendingNames.insert(meta.name);
        }
        const QString directory = QDir(saveDir()).absolutePath();
        QPointer<ClipboardBoardService> guard(this);
        startTrackedThread([guard, candidates, pendingNames, directory, keyword, limit, token, cancelled]() {
            QList<IndexedItemMeta> ordered = candidates;
            std::sort(ordered.begin(), ordered.end(), [](const IndexedItemMeta &left,
                                                       const IndexedItemMeta &right) {
                return left.time == right.time ? left.name < right.name : left.time > right.time;
            });
            ExternalSearchResult result;
            result.status = ExternalAccessStatus::Ok;
            for (const auto &meta : ordered) {
                if (cancelled->load()) return;
                if (pendingNames.contains(meta.name)) {
                    result.status = ExternalAccessStatus::ItemSaving;
                    break;
                }
                const QFileInfo info(meta.filePath);
                if (meta.filePath.isEmpty() || info.absolutePath() != directory
                    || !info.exists() || !info.isFile()) {
                    result.status = ExternalAccessStatus::SourceChanged;
                    break;
                }
                IndexedSourceSnapshot source;
                source.meta = meta;
                source.fileSize = info.size();
                source.lastModified = info.lastModified();
                bool matched = keyword.isEmpty()
                    || meta.searchableText.contains(keyword, Qt::CaseInsensitive);
                if (!matched) {
                    bool readSucceeded = false;
                    matched = LocalSaver::mimeSectionContainsKeyword(
                        meta.filePath, meta.mimeDataOffset, keyword, &readSucceeded, cancelled.get());
                    if (cancelled->load()) return;
                    if (!readSucceeded) {
                        result.status = ExternalAccessStatus::ReadFailed;
                        break;
                    }
                }
                if (!externalSourceFileMatches(source)) {
                    result.status = ExternalAccessStatus::SourceChanged;
                    break;
                }
                if (!matched) continue;
                result.items.append(source);
                if (result.items.size() > limit) {
                    result.hasMore = true;
                    break;
                }
            }
            if (guard && !cancelled->load()) {
                QMetaObject::invokeMethod(guard.data(), [guard, token, result]() mutable {
                    if (!guard || !guard->externalRequests_.contains(token)) return;
                    guard->externalRequests_.remove(token);
                    if (result.status == ExternalAccessStatus::Ok) {
                        if (!guard->isIndexReady()) result.status = ExternalAccessStatus::IndexNotReady;
                        for (const auto &source : result.items) {
                            if (!guard->isIndexedSourceCurrent(source)) {
                                result.status = ExternalAccessStatus::SourceChanged;
                                break;
                            }
                        }
                    }
                    if (result.status != ExternalAccessStatus::Ok) {
                        result.items.clear();
                        result.hasMore = false;
                    } else if (result.hasMore) result.items.removeLast();
                    emit guard->externalSearchFinished(token, result);
                }, Qt::QueuedConnection);
            }
        });
    });
    return token;
}

quint64 ClipboardBoardService::requestExternalPlainText(const QString &itemId, qint64 maxUtf8Bytes) {
    return requestPlainText(itemId, maxUtf8Bytes, false);
}

quint64 ClipboardBoardService::requestRelatedPlainText(const QString &itemId, qint64 maxUtf8Bytes) {
    return requestPlainText(itemId, maxUtf8Bytes, true);
}

quint64 ClipboardBoardService::requestPlainText(const QString &itemId, qint64 maxUtf8Bytes,
                                               bool checkRelatedPrivacy) {
    const quint64 token = ++externalRequestToken_;
    auto cancelled = std::make_shared<std::atomic_bool>(false);
    externalRequests_.insert(token, cancelled);
    ExternalPlainTextResult initial;
    initial.status = maxUtf8Bytes < 1 || maxUtf8Bytes > 65536
        ? ExternalAccessStatus::InvalidArgument : snapshotIndexedItem(itemId, &initial.source);
    QTimer::singleShot(0, this, [this, token, cancelled, initial, maxUtf8Bytes, checkRelatedPrivacy]() mutable {
        if (!externalRequests_.contains(token)) return;
        if (initial.status == ExternalAccessStatus::Ok && !isIndexedSourceCurrent(initial.source))
            initial.status = ExternalAccessStatus::SourceChanged;
        if (initial.status != ExternalAccessStatus::Ok) {
            externalRequests_.remove(token);
            emit externalPlainTextFinished(token, initial);
            return;
        }
        const IndexedSourceSnapshot source = initial.source;
        QPointer<ClipboardBoardService> guard(this);
        startTrackedThread([guard, token, source, maxUtf8Bytes, cancelled, checkRelatedPrivacy]() {
            ExternalPlainTextResult result;
            result.source = source;
            if (cancelled->load()) return;
            if (!externalSourceFileMatches(source)) result.status = ExternalAccessStatus::SourceChanged;
            else {
                const auto plain = checkRelatedPrivacy ? LocalSaver::readRelatedPlainTextBounded(
                    source.meta.filePath, source.meta.mimeDataOffset, maxUtf8Bytes, cancelled.get())
                    : LocalSaver::readPlainTextBounded(
                    source.meta.filePath, source.meta.mimeDataOffset, maxUtf8Bytes, cancelled.get());
                switch (plain.status) {
                case LocalSaver::PlainTextReadStatus::Ok:
                    result.status = ExternalAccessStatus::Ok;
                    result.text = plain.text;
                    result.truncated = plain.truncated;
                    result.sourcePayloadBytes = plain.sourcePayloadBytes;
                    break;
                case LocalSaver::PlainTextReadStatus::NoPlainText:
                    result.status = ExternalAccessStatus::NoPlainText;
                    break;
                case LocalSaver::PlainTextReadStatus::UnsupportedEncoding:
                    result.status = ExternalAccessStatus::UnsupportedEncoding;
                    break;
                case LocalSaver::PlainTextReadStatus::Cancelled:
                    return;
                case LocalSaver::PlainTextReadStatus::ReadFailed:
                    result.status = ExternalAccessStatus::ReadFailed;
                    break;
                case LocalSaver::PlainTextReadStatus::SensitiveContent:
                    result.status = ExternalAccessStatus::SensitiveContent;
                    break;
                }
                if (!externalSourceFileMatches(source)) result.status = ExternalAccessStatus::SourceChanged;
            }
            if (guard && !cancelled->load()) {
                QMetaObject::invokeMethod(guard.data(), [guard, token, result]() mutable {
                    if (!guard || !guard->externalRequests_.contains(token)) return;
                    guard->externalRequests_.remove(token);
                    if (!guard->isIndexedSourceCurrent(result.source))
                        result.status = ExternalAccessStatus::SourceChanged;
                    if (result.status != ExternalAccessStatus::Ok) {
                        result.text.clear();
                        result.truncated = false;
                        result.sourcePayloadBytes = 0;
                    }
                    emit guard->externalPlainTextFinished(token, result);
                }, Qt::QueuedConnection);
            }
        });
    });
    return token;
}

void ClipboardBoardService::cancelExternalRequest(quint64 token) {
    const auto request = externalRequests_.take(token);
    if (request) request->store(true);
}
