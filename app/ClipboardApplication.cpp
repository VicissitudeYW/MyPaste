// input: Boards, runtime profile, services and optional isolated publication backends.
// output: Capture, checked unfavorite coordination, publication, OCR and local service lifecycles.
// pos: Host-independent application orchestration shared by both UI hosts.
// update: Keep app/README.md and widget/README.md in sync.
#include "ClipboardApplication.h"
#include "LocalMcpService.h"
#include "LocalWritingService.h"
#include "FolderShareService.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QScopedValueRollback>
#include <QTimer>
#include <QThread>
#include <QUuid>
#include <algorithm>
#include <utility>

#include "widget/CopySoundPlayer.h"
#include "ClipboardBoardSession.h"
#include "widget/SyncWatcher.h"
#include "utils/ClipboardBoardService.h"
#include "utils/ClipboardExportService.h"
#include "widget/ClipboardPasteController.h"
#include "data/LocalSaver.h"
#include "utils/ClipboardMonitor.h"
#include "utils/MPasteSettings.h"
#include "utils/RuntimeProfile.h"
#include "utils/OcrService.h"

// OcrResultDialog class moved to MPasteWidget.cpp — the controller
// only emits ocrStarted/ocrCompleted/ocrFailed signals.

// ---------------------------------------------------------------------------
// Helper functions (moved from MPasteWidget.cpp)
// ---------------------------------------------------------------------------

namespace {

QString elideClipboardLogText(QString text, int maxLen = 48) {
    // Same rule as ClipboardMonitor's elideForLog: no clipboard text in the
    // log unless MPASTE_LOG_CLIPBOARD_TEXT=1 asks for it.
    static const bool logText = qEnvironmentVariableIntValue("MPASTE_LOG_CLIPBOARD_TEXT") != 0;
    if (!logText) {
        return QStringLiteral("<%1 chars>").arg(text.size());
    }
    text.replace(QLatin1Char('\n'), QLatin1Char(' '));
    text.replace(QLatin1Char('\r'), QLatin1Char(' '));
    if (text.size() > maxLen) {
        text.truncate(maxLen);
        text.append(QStringLiteral("..."));
    }
    return text;
}

QString widgetItemSummary(const ClipboardItem &item) {
    return QStringLiteral("type=%1 fp=%2 text=\"%3\" htmlLen=%4 urlCount=%5")
        .arg(item.getContentType())
        .arg(QString::fromLatin1(item.fingerprint().toHex().left(12)))
        .arg(elideClipboardLogText(item.getNormalizedText()))
        .arg(item.getHtml().size())
        .arg(item.getNormalizedUrls().size());
}

// rehydrateClipboardItem is now ClipboardItem::rehydrate().

bool hasUsableMimeData(ClipboardItem item) {
    const QMimeData *mimeData = item.getMimeData();
    return mimeData && !mimeData->formats().isEmpty();
}

bool ocrSourceMatches(ClipboardBoardSession *session, const QString &itemId,
                      const QByteArray &fingerprint) {
    if (!session) return false;
    const ClipboardItem loaded = session->resolve(itemId);
    if (!loaded.getName().isEmpty()) return loaded.fingerprint() == fingerprint;
    auto *service = session->service();
    const QString path = service->filePathForName(itemId);
    if (path.isEmpty() || !QFile::exists(path)) return false;
    const ClipboardItem disk = service->loadItemLight(path);
    return disk.getName() == itemId && disk.fingerprint() == fingerprint;
}

} // namespace

// ---------------------------------------------------------------------------
// Constructor / Destructor
// ---------------------------------------------------------------------------

ClipboardApplication::ClipboardApplication(
    const QMap<QString, ClipboardBoardSession*> &boardWidgetMap,
    ClipboardBoardSession *clipboardWidget,
    ClipboardBoardSession *staredWidget,
    QObject *parent)
    : ClipboardApplication(boardWidgetMap, clipboardWidget, staredWidget,
          std::make_unique<ClipboardMonitor>(), parent) {}

ClipboardApplication::ClipboardApplication(
    const QMap<QString, ClipboardBoardSession*> &boardWidgetMap,
    ClipboardBoardSession *clipboardWidget,
    ClipboardBoardSession *staredWidget,
    std::unique_ptr<ClipboardMonitor> monitor,
    QObject *parent
#ifdef Q_OS_WIN
    , std::unique_ptr<ClipboardPasteController::PublicationBackend> publication
#endif
    )
    : QObject(parent)

    , boardWidgetMap_(boardWidgetMap)
    , clipboardWidget_(clipboardWidget)
    , staredWidget_(staredWidget)
    , monitor_(monitor.release())
{
    pasteStack_ = new PasteStackSession(this);
#ifdef Q_OS_WIN
    initClipboard(std::move(publication));
#else
    initClipboard();
#endif
    initSound();

    for (auto *board : boardWidgetMap_.values()) {
        connectBoardSignals(board);
    }

    for (auto *session : boardWidgetMap_.values()) {
        connect(session,&QObject::destroyed,this,[this,session] {
            for(auto it=boardWidgetMap_.begin();it!=boardWidgetMap_.end();) {
                if(it.value()==session) it=boardWidgetMap_.erase(it); else ++it;
            }
            if(clipboardWidget_==session) clipboardWidget_=nullptr;
            if(staredWidget_==session) staredWidget_=nullptr;
        });
    }
    setupSyncWatcher();
    localMcpService_ = new LocalMcpService(this, this);
    localWritingService_ = new LocalWritingService(this, this);
    folderShareService_ = new FolderShareService(this, this);
}

ClipboardApplication::~ClipboardApplication() {
    delete folderShareService_;
    delete localWritingService_;
    delete localMcpService_;
    delete pasteController_; // Its pending publication cleanup still needs the monitor.
    delete monitor_;
}

ClipboardBoardSession *ClipboardApplication::createBoardSession(const QString &boardId) {
    const QUuid uuid(boardId);
    if (uuid.isNull() || uuid.toString(QUuid::WithoutBraces) != boardId
        || boardWidgetMap_.contains(boardId)) {
        return nullptr;
    }
    auto *session = new ClipboardBoardSession(boardId, this);
    boardWidgetMap_.insert(boardId, session);
    connectBoardSignals(session);
    connect(session, &QObject::destroyed, this, [this, boardId]() {
        boardWidgetMap_.remove(boardId);
    });
    return session;
}

// ---------------------------------------------------------------------------
// Init helpers
// ---------------------------------------------------------------------------

void ClipboardApplication::initClipboard(
#ifdef Q_OS_WIN
    std::unique_ptr<ClipboardPasteController::PublicationBackend> publication
#endif
    ) {
    if (!monitor_) monitor_ = new ClipboardMonitor();
#ifdef Q_OS_WIN
    if (publication) {
        pasteController_ = new ClipboardPasteController(monitor_, std::move(publication), this);
    } else {
        pasteController_ = new ClipboardPasteController(monitor_, this);
    }
#else
    pasteController_ = new ClipboardPasteController(monitor_, this);
#endif
    startupCaptureCancelled_ = monitor_->isCapturePaused();
    connect(monitor_, &ClipboardMonitor::capturePausedChanged, this, [this](bool paused) {
        if (paused) {
            startupCaptureCancelled_ = true;
            heldCaptures_.clear();
            setPasteStackCollecting(false);
        }
        emit capturePausedChanged(paused);
    });

    connect(monitor_, &ClipboardMonitor::clipboardActivityObserved,
            this, &ClipboardApplication::clipboardActivityObserved);
    connect(monitor_, &ClipboardMonitor::clipboardUpdated,
            this, &ClipboardApplication::clipboardUpdated);
    connect(monitor_, &ClipboardMonitor::clipboardCopyCaptured, this,
            [this](const ClipboardItem &item, int) {
        if (isCapturePaused() || !pasteStackCollecting_ || !clipboardWidget_ || pasteController_->isPasting()) return;
        const QByteArray lastPaste = pasteController_->lastPastedFingerprint();
        if (!lastPaste.isEmpty() && lastPaste == item.fingerprint()) return;
        pasteStack_->appendItem(clipboardWidget_->getCategory(), item.getName(), item, true);
    });
    connect(monitor_, &ClipboardMonitor::clipboardMimeCompleted,
            this, [this](const QString &itemName, const QMap<QString, QByteArray> &extraFormats) {
        if (isCapturePaused()) return;
        if (clipboardWidget_) clipboardWidget_->mergeDeferredMimeFormats(itemName, extraFormats);
        pasteStack_->mergeCapturedMime(itemName, extraFormats);
    });
}

void ClipboardApplication::initSound() {
    copySoundPlayer_ = new CopySoundPlayer(QStringLiteral(":/resources/resources/sound.wav"), this);
}

void ClipboardApplication::setupSyncWatcher() {
    if (RuntimeProfile::isTest()) return;
    const QString rootDir = QDir::cleanPath(MPasteSettings::getInst()->getSaveDir());
    if (rootDir.isEmpty()) {
        return;
    }

    if (!syncWatcher_) {
        syncWatcher_ = new SyncWatcher(this);
        connect(syncWatcher_, &SyncWatcher::syncRequested, this, [this]() {
            if (!hostVisible_) {
                syncWatcher_->setPendingReload();
                return;
            }
            syncHistoryBoardsIncremental();
        });
    }

    syncWatcher_->setBoardServices(
        clipboardWidget_ ? clipboardWidget_->boardServiceRef() : nullptr,
        staredWidget_ ? staredWidget_->boardServiceRef() : nullptr);

    const QStringList categoryDirs = {
        QDir::cleanPath(rootDir + QDir::separator() + MPasteSettings::CLIPBOARD_CATEGORY_NAME),
        QDir::cleanPath(rootDir + QDir::separator() + MPasteSettings::STAR_CATEGORY_NAME)
    };
    syncWatcher_->setup(rootDir, categoryDirs);
}

// ---------------------------------------------------------------------------
// Board signal wiring
// ---------------------------------------------------------------------------

void ClipboardApplication::connectBoardSignals(ClipboardBoardSession *boardWidget) {
    connect(boardWidget->service(), &ClipboardBoardService::pendingItemReady,
            this, [this]() { flushPendingOcrPersistence(); });
    connect(boardWidget->service(), &ClipboardBoardService::localPersistenceChanged,
            this, [this]() { flushPendingOcrPersistence(); });
    connect(boardWidget->model(), &QAbstractItemModel::rowsRemoved,
            this, [this]() { flushPendingOcrPersistence(); });
    connect(boardWidget->model(), &QAbstractItemModel::modelReset,
            this, [this]() { flushPendingOcrPersistence(); });
    connect(boardWidget->model(), &QAbstractItemModel::dataChanged,
            this, [this]() { flushPendingOcrPersistence(); });
    const QString boardId = boardWidgetMap_.key(boardWidget);
    connect(boardWidget, &QObject::destroyed, this, [this, boardId]() {
        for (auto it = pendingOcrPersistence_.begin(); it != pendingOcrPersistence_.end();) {
            if (it.key().first == boardId || it->sourceBoardId == boardId) {
                it = pendingOcrPersistence_.erase(it);
            } else {
                ++it;
            }
        }
    });
    if (boardWidget == staredWidget_) {
        connect(boardWidget, &ClipboardBoardSession::itemEdited, this, [this] {
            const auto fingerprints = staredWidget_->loadAllFingerprints();
            for (auto *board : std::as_const(boardWidgetMap_)) {
                if (board && board != staredWidget_) board->setFavoriteFingerprints(fingerprints);
            }
        });
    }
    connect(boardWidget, &ClipboardBoardSession::doubleClicked,
            this, [this, boardWidget](const ClipboardItem &item) {
        emit pasteRequested(item, false, boardWidget);
    });

    connect(boardWidget, &ClipboardBoardSession::plainTextPasteRequested,
            this, [this](const ClipboardItem &item) {
        emit pasteRequested(item, true, nullptr);
    });

    connect(boardWidget, &ClipboardBoardSession::ocrRequested,
            this, [this, boardWidget](const ClipboardItem &item) {
        handleOcrRequest(boardWidget, item);
    });

    connect(boardWidget, &ClipboardBoardSession::itemCountChanged,
            this, [this, boardWidget](int count) {
        emit boardItemCountChanged(boardWidget->getCategory(), count);
    });

    connect(boardWidget, &ClipboardBoardSession::selectionStateChanged,
            this, [this, boardWidget]() {
        emit boardSelectionStateChanged(boardWidget->getCategory());
    });

    connect(boardWidget, &ClipboardBoardSession::pageStateChanged,
            this, [this, boardWidget](int, int) {
        emit boardPageStateChanged(boardWidget->getCategory());
    });

    connect(boardWidget, &ClipboardBoardSession::itemStared,
            this, [this](const ClipboardItem &item) {
        ClipboardItem updatedItem(item);
        if (!hasUsableMimeData(updatedItem)) {
            ClipboardItem rehydrated = ClipboardItem::rehydrate(updatedItem);
            if (!rehydrated.getName().isEmpty()) {
                updatedItem = rehydrated;
            }
        }
        staredWidget_->addAndSaveItem(updatedItem);
        clipboardWidget_->setItemFavorite(updatedItem, true);
    });

    connect(boardWidget, &ClipboardBoardSession::itemUnstared,
            this, [this, boardWidget](ClipboardItem item) {
        if (!staredWidget_) return;
        QString error;
        if (!staredWidget_->removeItemByContent(item, &error)) {
            if (!error.isEmpty()) qWarning() << "[unfavorite]" << error;
            return;
        }
        const QSet<ClipboardBoardSession *> affected{boardWidget, clipboardWidget_, staredWidget_};
        for (auto *board : affected) if (board) board->setItemFavorite(item, false);
    });

    connect(boardWidget, &ClipboardBoardSession::aliasChanged,
            this, [this, boardWidget](const QByteArray &fingerprint, const QString &alias) {
        for (auto *other : boardWidgetMap_.values()) {
            if (other && other != boardWidget) {
                other->syncAlias(fingerprint, alias);
            }
        }
    });

    connect(boardWidget, &ClipboardBoardSession::localPersistenceChanged,
            this, [this]() {
        if (syncWatcher_) {
            syncWatcher_->suppressReloadUntil(QDateTime::currentMSecsSinceEpoch() + 800);
        }
    });
}

// ---------------------------------------------------------------------------
// Clipboard slots
// ---------------------------------------------------------------------------

void ClipboardApplication::clipboardActivityObserved(int wId) {
    if (isCapturePaused() || pasteController_->isPasting()) {
        return;
    }
    copySoundPlayer_->playCopySoundIfNeeded(wId);
}

void ClipboardApplication::releaseHeldCapture() {
    if (heldCaptures_.isEmpty()) {
        return;
    }
    const auto heldCaptures = std::move(heldCaptures_);
    heldCaptures_.clear();
    for (const auto &capture : heldCaptures) {
        if (isCapturePaused()) {
            return;
        }
        clipboardUpdated(capture.first, capture.second);
    }
}

void ClipboardApplication::clipboardUpdated(const ClipboardItem &nItem, int wId) {
    if (isCapturePaused() || !clipboardWidget_ || pasteController_->isPasting()) {
        return;
    }

    const QByteArray pastedFp = pasteController_->lastPastedFingerprint();
    if (!pastedFp.isEmpty() && nItem.fingerprint() == pastedFp) {
        pasteController_->clearLastPastedFingerprint();
        qInfo().noquote() << QStringLiteral("[clipboard-widget] clipboardUpdated suppressed echo wId=%1 fp=%2")
            .arg(wId)
            .arg(QString::fromLatin1(pastedFp.toHex().left(12)));
        return;
    }

    ClipboardBoardService *service = clipboardWidget_->boardServiceRef();
    if (service && !service->isIndexReady() && !indexWaitOver_) {
        // Without the index a copy of something already saved looks new and
        // would be saved twice; hold captures in order until the index is in.
        const bool armed = !heldCaptures_.isEmpty();
        heldCaptures_.append(qMakePair(nItem, wId));
        if (!armed) {
            connect(service, &ClipboardBoardService::indexReady, this,
                    &ClipboardApplication::releaseHeldCapture, Qt::SingleShotConnection);
            // A history that never finishes indexing must not swallow captures.
            QTimer::singleShot(4000, this, [this]() {
                indexWaitOver_ = true;
                releaseHeldCapture();
            });
        }
        qInfo().noquote() << QStringLiteral("[clipboard-widget] capture held until the history is indexed fp=%1")
            .arg(QString::fromLatin1(nItem.fingerprint().toHex().left(12)));
        return;
    }

    const bool added = clipboardWidget_->addAndSaveItem(nItem);
    qInfo().noquote() << QStringLiteral("[clipboard-widget] clipboardUpdated wId=%1 isPasting=%2 added=%3 %4")
        .arg(wId)
        .arg(pasteController_->isPasting())
        .arg(added)
        .arg(widgetItemSummary(nItem));

    if (added) {
        copiedWhenHide_ = true;

        // Auto OCR for image items when enabled.
        const ContentType ct = nItem.getContentType();
        if ((ct == Image || ct == Office)
            && MPasteSettings::getInst()->isAutoOcr()) {
            auto *bs = clipboardWidget_->boardServiceRef();
            const QString fp = bs ? bs->filePathForName(nItem.getName()) : QString();
            const OcrService::Result cached = OcrService::readSidecar(fp);
            const bool cacheMatches = cached.contentFingerprint.isEmpty()
                || cached.contentFingerprint == nItem.fingerprint();
            if (!fp.isEmpty() && (cached.status == OcrService::None || !cacheMatches)) {
                startOcrRequest(clipboardWidget_, nItem, false, ++ocrGeneration_);
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Loading / sync
// ---------------------------------------------------------------------------

void ClipboardApplication::loadFromSaveDir() {
    // Start the starred board load first.  Once its async index build
    // completes, read the fingerprints and apply them to the clipboard
    // board so favorite markers are always based on the fresh index.
    if (!staredWidget_ || !clipboardWidget_) return;
    if (!startupPrimeScheduled_) {
        startupPrimeScheduled_ = true;
        connect(clipboardWidget_->service(), &ClipboardBoardService::deferredLoadCompleted,
                this, &ClipboardApplication::primeCurrentClipboard, Qt::SingleShotConnection);
    }
    staredWidget_->loadFromSaveDirDeferred();

    auto *starService = staredWidget_->boardServiceRef();
    if (starService) {
        connect(starService, &ClipboardBoardService::deferredLoadCompleted, this, [this]() {
            clipboardWidget_->setFavoriteFingerprints(staredWidget_->loadAllFingerprints());
        }, Qt::SingleShotConnection);
    }

    clipboardWidget_->loadFromSaveDirDeferred();
    for (auto *session : boardWidgetMap_.values()) {
        if (session && session != clipboardWidget_ && session != staredWidget_) {
            session->loadFromSaveDirDeferred();
        }
    }
}

void ClipboardApplication::syncHistoryBoardsIncremental() {
    if (clipboardWidget_) clipboardWidget_->syncFromDiskIncremental();
    if (staredWidget_) staredWidget_->syncFromDiskIncremental();
}

void ClipboardApplication::onWidgetShown() {
    if (syncWatcher_ && syncWatcher_->checkPendingReload()) {
        syncHistoryBoardsIncremental();
    }
}

// ---------------------------------------------------------------------------
// Sealed interface delegations
// ---------------------------------------------------------------------------

bool ClipboardApplication::setClipboard(const ClipboardItem &item, bool plainText) {
    cancelPublication();
    return pasteController_->setClipboard(item, plainText);
}

void ClipboardApplication::requestClipboard(const ClipboardItem &item, bool plainText, WId target,
        QObject *context, std::function<void()> onPublished, std::function<void()> onCancelled,
        std::function<void()> onFailed) {
    cancelPublication();
    const QPointer<ClipboardApplication> owner(this);
    pasteController_->requestClipboard(item, plainText, target, context,
        [owner, onPublished=std::move(onPublished), onCancelled=std::move(onCancelled),
         onFailed=std::move(onFailed)](
                quint64, ClipboardPasteController::PublicationResult result) {
            if (!owner) return;
            if (result == ClipboardPasteController::PublicationResult::Published) {
                if (onPublished) onPublished();
            } else if (result == ClipboardPasteController::PublicationResult::Failed) {
                if (onFailed) onFailed();
                if (owner) emit owner->publicationFailed();
            } else if (result == ClipboardPasteController::PublicationResult::Cancelled) {
                if (onCancelled) onCancelled();
            }
        });
}

void ClipboardApplication::cancelPublication() {
    if (stackHidingHost_) return;
    if (stackPaste_) {
        finishStackPaste(false);
        pasteController_->cancelPaste();
    }
    pasteController_->cancelPublication();
}

std::unique_ptr<QMimeData> ClipboardApplication::beginPasteStackEntryDrag(const QString &entryId) {
    if (entryId.isEmpty() || isPasteStackEntryDragInProgress() || stackPaste_) return {};

    const ClipboardItem item = pasteStack_->itemForEntryId(entryId);
    std::unique_ptr<QMimeData> mime(ClipboardExportService::buildMimeData(item));
    if (mime) stackDragEntryId_ = entryId;
    return mime;
}

bool ClipboardApplication::finishPasteStackEntryDrag(const QString &entryId, Qt::DropAction action) {
    if (!isPasteStackEntryDragInProgress() || stackDragEntryId_ != entryId) return false;

    const QString draggedEntryId = std::exchange(stackDragEntryId_, QString());
    return action == Qt::CopyAction && pasteStack_->consumeEntry(draggedEntryId);
}

bool ClipboardApplication::startPasteStack(QStringList entryIds, WId target, QObject *host,
        std::function<void()> hideHost, std::function<void(bool)> finished) {
    if (!host || entryIds.isEmpty() || stackPaste_ || isPasteStackEntryDragInProgress()
        || (!target && entryIds.size() > 1)) return false;
    const auto captured = pasteController_->captureBatchTarget(target);
    if (target && !captured.window) return false;
    setPasteStackCollecting(false);
    stackPaste_.emplace(StackPaste{captured, host, std::move(entryIds), std::move(hideHost),
                                   std::move(finished)});
    publishStackEntry(++stackPasteGeneration_);
    return true;
}

void ClipboardApplication::publishStackEntry(quint64 generation) {
    if (generation != stackPasteGeneration_ || !stackPaste_) return;
    if (!stackPaste_->host) {
        finishStackPaste(false);
        return;
    }
    const QString entryId = stackPaste_->entryIds.first();
    const ClipboardItem item = pasteStack_->itemForEntryId(entryId);
    if (item.getName().isEmpty()) {
        finishStackPaste(false);
        return;
    }
    const auto target = stackPaste_->target;
    pasteController_->requestClipboard(item, false, target.window, this,
        [this, generation, entryId, target](quint64, ClipboardPasteController::PublicationResult result) {
            if (generation != stackPasteGeneration_ || !stackPaste_) return;
            if (!stackPaste_->host || result != ClipboardPasteController::PublicationResult::Published) {
                finishStackPaste(false);
                return;
            }
            if (!stackPaste_->continuation && stackPaste_->hideHost) {
                const auto hideHost = stackPaste_->hideHost;
                const QScopedValueRollback<bool> hiding(stackHidingHost_, true);
                hideHost();
            }
            if (generation != stackPasteGeneration_ || !stackPaste_) return;

            const auto complete = [this, generation, entryId](bool sent) {
                if (generation != stackPasteGeneration_ || !stackPaste_) return;
                if (!sent || !stackPaste_->host) {
                    finishStackPaste(false);
                    return;
                }
                pasteStack_->consumeEntry(entryId);
                if (generation != stackPasteGeneration_ || !stackPaste_) return;
                stackPaste_->entryIds.removeFirst();
                if (stackPaste_->entryIds.isEmpty()) {
                    finishStackPaste(true);
                    return;
                }
                stackPaste_->continuation = true;
                // Delivery is asynchronous in the target. Give it time to read the clipboard
                // before replacing the payload with the next item.
                QTimer::singleShot(150, this, [this, generation] { publishStackEntry(generation); });
            };
            if (target.window) pasteController_->pasteToTarget(target.window, complete, true);
            else complete(true);
        }, target.window ? &target : nullptr, stackPaste_->continuation);
}

void ClipboardApplication::finishStackPaste(bool success) {
    auto command = std::exchange(stackPaste_, std::nullopt);
    ++stackPasteGeneration_;
    if (command && command->host && command->finished) command->finished(success);
}

void ClipboardApplication::clearPasteStack() {
    setPasteStackCollecting(false);
    if (stackPaste_) cancelPublication();
    pasteStack_->clear();
}

void ClipboardApplication::setPasteStackCollecting(bool collecting) {
    if (pasteStackCollecting_ == collecting
        || (collecting && (isCapturePaused() || !clipboardWidget_ || stackPaste_))) return;
    pasteStackCollecting_ = collecting;
    emit pasteStackCollectingChanged();
}

void ClipboardApplication::pasteToTarget(WId targetWindow) {
    pasteController_->pasteToTarget(targetWindow);
}

void ClipboardApplication::primeCurrentClipboard() {
    if (!isCapturePaused() && !startupCaptureCancelled_) monitor_->primeCurrentClipboard();
}

bool ClipboardApplication::isCapturePaused() const {
    return monitor_->isCapturePaused();
}

void ClipboardApplication::setCapturePaused(bool paused) {
    monitor_->setCapturePaused(paused);
}

// ---------------------------------------------------------------------------
// OCR
// ---------------------------------------------------------------------------

void ClipboardApplication::ensureOcrService() {
    if (ocrService_) {
        return;
    }
    ocrService_ = new OcrService(this);
    connect(ocrService_, &OcrService::ocrFinished,
            this, &ClipboardApplication::finishOcrRequest);
}

void ClipboardApplication::publishOcrPresentation(const OcrRequest &request,
        OcrService::Result result, bool imageLoading, const QString &imageError) {
    if (request.fingerprint.isEmpty() || result.contentFingerprint != request.fingerprint
        || request.image.isNull() || result.imageSize != request.image.size()
        || request.imageSha256.size() != 32 || result.imageSha256 != request.imageSha256) {
        result.words.clear();
    }
    OcrPresentation state;
    state.boardId = request.boardId;
    state.itemId = request.itemId;
    state.fingerprint = request.fingerprint;
    state.viewGeneration = request.viewGeneration;
    state.result = std::move(result);
    state.image = request.image;
    state.imageLoading = imageLoading;
    state.imageError = imageError;
    emit ocrPresentationChanged(state);
}

void ClipboardApplication::finishOcrRequest(const QString &requestId, OcrService::Result result) {
    auto pending = ocrRequests_.find(requestId);
    if (pending == ocrRequests_.end()) return;
    const OcrRequest request = pending.value();
    ocrRequests_.erase(pending);
    auto *sourceBoard = board(request.boardId);
    if (sourceBoard) {
        const bool stillPending = std::any_of(ocrRequests_.cbegin(), ocrRequests_.cend(),
            [&request](const OcrRequest &other) {
                return other.boardId == request.boardId && other.itemId == request.itemId;
            });
        sourceBoard->setOcrPending(request.itemId, stillPending);
    }
    if (ocrItemGenerations_.value(qMakePair(request.boardId, request.itemId)) != request.generation) {
        if (manualOcrRequest_ == requestId) manualOcrRequest_.clear();
        return;
    }
    qInfo() << "[ocr] finished request=" << requestId
            << "status=" << result.status << "textLen=" << result.text.length();
    QString error;
    if (!ocrSourceMatches(sourceBoard, request.itemId, request.fingerprint)) {
        error = tr("The source item changed or was removed during recognition.");
    } else if (result.status != OcrService::Ready || result.text.isEmpty()) {
        error = result.errorMessage.isEmpty()
            ? tr("No text recognized in this image.") : result.errorMessage;
    }
    result.contentFingerprint = request.fingerprint;
    if (!error.isEmpty()) {
        result.status = OcrService::Failed;
        result.errorMessage = error;
        result.text.clear();
        result.words.clear();
        publishOcrPresentation(request, result);
        emit ocrItemFailed(request.boardId, request.itemId, error);
        if (request.manual) {
            lastOcrItem_ = request.source;
            emit ocrFailed(error);
        }
    } else {
        persistOcrResult(request, result);
        publishOcrPresentation(request, result);
        emit ocrItemCompleted(request.boardId, request.itemId, result.text);
        if (request.manual) {
            lastOcrItem_ = request.source;
            emit ocrCompleted(result.text);
        }
    }
    if (manualOcrRequest_ == requestId) manualOcrRequest_.clear();
}

void ClipboardApplication::persistOcrResult(const OcrRequest &request, const OcrService::Result &result) {
    const PendingOcrPersistence pending{
        request.boardId, request.itemId, request.fingerprint, result, request.generation};
    for (auto it = boardWidgetMap_.cbegin(); it != boardWidgetMap_.cend(); ++it) {
        auto *session = it.value();
        QSet<QString> itemIds;
        if (it.key() == request.boardId) itemIds.insert(request.itemId);
        if (const auto *meta = session->service()->indexedItemForFingerprint(request.fingerprint)) {
            itemIds.insert(meta->name);
        }
        const int row = session->model()->rowForFingerprint(request.fingerprint);
        if (const auto *copy = session->model()->itemPtrAt(row)) itemIds.insert(copy->getName());
        for (const QString &itemId : std::as_const(itemIds)) {
            pendingOcrPersistence_.insert(qMakePair(it.key(), itemId), pending);
        }
    }
    flushPendingOcrPersistence();
}

void ClipboardApplication::flushPendingOcrPersistence() {
    QList<QPair<QPointer<ClipboardBoardService>, QString>> changedPaths;
    const auto targets = pendingOcrPersistence_.keys();
    for (const auto &target : targets) {
        const PendingOcrPersistence pending = pendingOcrPersistence_.value(target);
        const auto source = qMakePair(pending.sourceBoardId, pending.sourceItemId);
        auto *session = board(target.first);
        if (ocrItemGenerations_.value(source) != pending.generation
            || !ocrSourceMatches(board(pending.sourceBoardId), pending.sourceItemId, pending.fingerprint)
            || !ocrSourceMatches(session, target.second, pending.fingerprint)) {
            pendingOcrPersistence_.remove(target);
            continue;
        }
        auto *service = session->service();
        const QString path = service->filePathForName(target.second);
        if (!QFile::exists(path)) continue;
        const ClipboardItem disk = service->loadItemLight(path);
        if (disk.getName() != target.second || disk.fingerprint() != pending.fingerprint) continue;
        OcrService::Result result = pending.result;
        result.contentFingerprint = pending.fingerprint;
        if (OcrService::writeSidecar(path, result)) {
            pendingOcrPersistence_.remove(target);
            changedPaths.append(qMakePair(QPointer<ClipboardBoardService>(service), path));
        }
    }
    // Refresh only after removing successful entries so persistence signals can
    // safely re-enter this function without writing the same sidecar again.
    for (const auto &changed : std::as_const(changedPaths)) {
        if (changed.first) changed.first->refreshIndexedItemForPath(changed.second);
    }
}

void ClipboardApplication::startOcrRequest(ClipboardBoardSession *boardWidget,
        const ClipboardItem &item, bool manual, quint64 generation, quint64 viewGeneration) {
    const QString boardId = boardWidgetMap_.key(boardWidget);
    const QString requestId = item.getName() + QLatin1Char(':') + QString::number(generation);
    ocrItemGenerations_.insert(qMakePair(boardId, item.getName()), generation);
    flushPendingOcrPersistence();
    OcrRequest request;
    request.boardId = boardId;
    request.itemId = item.getName();
    request.fingerprint = item.fingerprint();
    request.source = item;
    request.manual = manual;
    request.generation = generation;
    request.viewGeneration = viewGeneration;
    ocrRequests_.insert(requestId, request);
    if (manual) manualOcrRequest_ = requestId;
    boardWidget->setOcrPending(item.getName(), true);
    emit ocrItemStarted(boardId, item.getName());
    if (manual) emit ocrStarted();
    OcrService::Result result;
    result.status = OcrService::Pending;
    result.contentFingerprint = request.fingerprint;
    publishOcrPresentation(request, result, true);
    prepareOcrImage(request);
}

void ClipboardApplication::prepareOcrImage(const OcrRequest &request, const OcrService::Result &cached) {
    ocrImagePreparations_.insert(request.generation, {request, cached});
    auto *source = board(request.boardId);
    const QString path = source ? source->service()->filePathForName(request.itemId) : QString();
    const quint64 generation = request.generation;
    const QPointer<ClipboardApplication> guard(this);
    // Only paths and bytes cross this worker boundary. ClipboardItem owns QPixmaps.
    QThread *thread = QThread::create([guard, generation, path]() {
        QFile file(path);
        QByteArray raw;
        if (!path.isEmpty() && file.open(QIODevice::ReadOnly)) raw = file.readAll();
        if (guard) {
            QMetaObject::invokeMethod(guard.data(), [guard, generation, raw]() {
                if (guard) guard->completeOcrImageRead(generation, raw);
            }, Qt::QueuedConnection);
        }
    });
    connect(thread, &QThread::finished, thread, &QThread::deleteLater);
    thread->start();
}

void ClipboardApplication::completeOcrImageRead(quint64 generation, const QByteArray &raw) {
    const auto preparation = ocrImagePreparations_.constFind(generation);
    if (preparation == ocrImagePreparations_.cend()) return;
    const OcrRequest request = preparation->request;
    if (ocrItemGenerations_.value(qMakePair(request.boardId, request.itemId)) != generation
        || !ocrSourceMatches(board(request.boardId), request.itemId, request.fingerprint)) {
        completeOcrImagePreparation(generation, {}, {});
        return;
    }
    // Keep the full getImage() MIME order and orientation. Its QPixmap decoding stays on GUI.
    QImage image;
    if (!raw.isEmpty()) {
        LocalSaver saver;
        ClipboardItem disk = saver.loadFromRawData(raw);
        if (disk.fingerprint() == request.fingerprint) image = disk.getImage().toImage();
    }
    if (image.isNull() || (image.width() <= 64 && image.height() <= 64)) {
        ClipboardItem memory(request.source);
        memory.ensureMimeDataLoaded();
        const QImage memoryImage = memory.getImage().toImage();
        if (!memoryImage.isNull() && memoryImage.width() > image.width()) image = memoryImage;
    }
    if (image.isNull()) image = request.source.thumbnail().toImage();
    const QPointer<ClipboardApplication> guard(this);
    QThread *thread = QThread::create([guard, generation, image]() {
        const QByteArray digest = OcrService::imageDigest(image);
        if (guard) {
            QMetaObject::invokeMethod(guard.data(), [guard, generation, image, digest]() {
                if (guard) guard->completeOcrImagePreparation(generation, image, digest);
            }, Qt::QueuedConnection);
        }
    });
    connect(thread, &QThread::finished, thread, &QThread::deleteLater);
    thread->start();
}

void ClipboardApplication::completeOcrImagePreparation(quint64 generation,
        const QImage &image, const QByteArray &digest) {
    auto preparation = ocrImagePreparations_.find(generation);
    if (preparation == ocrImagePreparations_.end()) return;
    OcrRequest request = preparation->request;
    const OcrService::Result cached = preparation->cached;
    ocrImagePreparations_.erase(preparation);
    const QString requestId = request.itemId + QLatin1Char(':') + QString::number(generation);
    if (ocrItemGenerations_.value(qMakePair(request.boardId, request.itemId)) != generation) {
        if (cached.status != OcrService::Ready) finishOcrRequest(requestId, {});
        return;
    }
    const bool sourceMatches = ocrSourceMatches(board(request.boardId), request.itemId, request.fingerprint);
    request.image = image;
    request.imageSha256 = digest;
    if (cached.status == OcrService::Ready) {
        if (!sourceMatches) {
            OcrService::Result failed;
            failed.status = OcrService::Failed;
            failed.errorMessage = tr("The source item changed or was removed during recognition.");
            publishOcrPresentation(request, failed);
            return;
        }
        QString imageError;
        if (image.isNull()) {
            imageError = tr("No image data available for OCR.");
        } else if (!cached.words.isEmpty()
                   && (cached.contentFingerprint != request.fingerprint
                       || cached.imageSize != image.size() || cached.imageSha256 != digest)) {
            imageError = tr("The image does not match the saved word positions. Recognize it again to refresh highlights.");
        }
        publishOcrPresentation(request, cached, false, imageError);
        return;
    }
    auto pending = ocrRequests_.find(requestId);
    if (pending == ocrRequests_.end()) return;
    pending->image = image;
    pending->imageSha256 = digest;
    if (!sourceMatches || image.isNull()) {
        OcrService::Result failed;
        failed.status = OcrService::Failed;
        failed.errorMessage = tr("No image data available for OCR.");
        finishOcrRequest(requestId, failed);
        return;
    }
    OcrService::Result waiting;
    waiting.status = OcrService::Pending;
    waiting.contentFingerprint = request.fingerprint;
    publishOcrPresentation(request, waiting);
    ensureOcrService();
    ocrService_->requestOcr(requestId, image);
}

bool ClipboardApplication::requestItemOcr(const QString &boardId, const QString &itemId,
        bool forceRefresh, quint64 viewGeneration) {
    auto *session = board(boardId);
    const ClipboardItem item = resolveItem(boardId, itemId);
    if (!session || item.getName().isEmpty()) {
        OcrRequest request;
        request.boardId = boardId;
        request.itemId = itemId;
        request.viewGeneration = viewGeneration;
        OcrService::Result failed;
        failed.status = OcrService::Failed;
        failed.errorMessage = tr("The source item is no longer available.");
        publishOcrPresentation(request, failed);
        emit ocrItemFailed(boardId, itemId, failed.errorMessage);
        return false;
    }
    return handleOcrRequest(session, item, forceRefresh, viewGeneration);
}

bool ClipboardApplication::handleOcrRequest(ClipboardBoardSession *boardWidget, const ClipboardItem &item,
        bool forceRefresh, quint64 viewGeneration) {
    const QString boardId = boardWidgetMap_.key(boardWidget);
    const QString itemId = item.getName();
    const bool itemPending = std::any_of(ocrRequests_.cbegin(), ocrRequests_.cend(),
        [&boardId, &itemId](const OcrRequest &other) {
            return other.boardId == boardId && other.itemId == itemId;
        });
    if (!manualOcrRequest_.isEmpty() || itemPending) {
        OcrRequest request;
        request.boardId = boardId;
        request.itemId = itemId;
        request.fingerprint = item.fingerprint();
        request.viewGeneration = viewGeneration;
        OcrService::Result failed;
        failed.status = OcrService::Failed;
        failed.errorMessage = tr("Another text recognition request is still running.");
        publishOcrPresentation(request, failed);
        emit ocrItemFailed(boardId, itemId, failed.errorMessage);
        return false;
    }
    QScopedValueRollback<QString> manualGuard(manualOcrRequest_, QStringLiteral("preparing"));
    const quint64 generation = ++ocrGeneration_;
    ocrItemGenerations_.insert(qMakePair(boardId, itemId), generation);
    flushPendingOcrPersistence();
    lastOcrItem_ = item;
    // Check sidecar cache.
    if (!forceRefresh) {
        auto *bs = boardWidget->boardServiceRef();
        if (bs) {
            const QString fp = bs->filePathForName(item.getName());
            const OcrService::Result cached = OcrService::readSidecar(fp);
            const ClipboardItem disk = QFile::exists(fp) ? bs->loadItemLight(fp) : ClipboardItem();
            if (cached.status == OcrService::Ready && !cached.text.isEmpty()
                && disk.getName() == itemId && disk.fingerprint() == item.fingerprint()
                && (cached.contentFingerprint.isEmpty() || cached.contentFingerprint == item.fingerprint())) {
                OcrRequest request;
                request.boardId = boardId;
                request.itemId = itemId;
                request.fingerprint = item.fingerprint();
                request.source = item;
                request.manual = true;
                request.generation = generation;
                request.viewGeneration = viewGeneration;
                publishOcrPresentation(request, cached, true);
                emit ocrItemCompleted(boardId, itemId, cached.text);
                emit ocrCompleted(cached.text);
                prepareOcrImage(request, cached);
                return true;
            }
        }
    }
    startOcrRequest(boardWidget, item, true, generation, viewGeneration);
    manualGuard.commit();
    return true;
}

// showOcrResultDialog moved to MPasteWidget — the controller only emits signals.

ClipboardItem ClipboardApplication::resolveItem(const QString &boardId,const QString &itemId) const {
    const auto *session=board(boardId);
    return session ? session->resolve(itemId) : ClipboardItem();
}

int ClipboardApplication::addToPasteStack(const QString &boardId, const QStringList &itemIds) {
    if (!pasteStack_ || !board(boardId)) {
        return 0;
    }

    int added = 0;
    for (const QString &itemId : itemIds) {
        const ClipboardItem item = resolveItem(boardId, itemId);
        if (pasteStack_->appendItem(boardId, itemId, item)) {
            ++added;
        }
    }
    return added;
}

bool ClipboardApplication::requestItemClipboard(const QString &boardId,const QString &itemId,bool plainText,
        WId target,QObject *context,std::function<void()> onPublished) {
    if(!context) return false;
    const auto snapshot=resolveItem(boardId,itemId);
    if(snapshot.getName().isEmpty()) return false;
    requestClipboard(snapshot,plainText,target,context,std::move(onPublished));
    return true;
}
void ClipboardApplication::setHostVisible(bool visible) {
    hostVisible_=visible;
    for(auto *session:boardWidgetMap_) session->setVisibleHint(visible);
    if(visible) onWidgetShown();
}
