// input: Shared board sessions, stable identities and optional isolated publication backends.
// output: Capture, format-aware queue publication, local OCR indexing and history monitoring.
// pos: Application core; never constructs or references QWidget.
// update: Keep app/README.md and widget/README.md in sync.
#ifndef MPASTE_CLIPBOARD_APPLICATION_H
#define MPASTE_CLIPBOARD_APPLICATION_H

#include <QObject>
#include <QPair>
#include <QList>
#include <QHash>
#include <optional>
#include <memory>
#include <QPointer>
#include <QSet>
#include <qwindowdefs.h>

#include "data/ClipboardItem.h"
#include "app/ClipboardPasteController.h"
#include "ClipboardBoardSession.h"
#include "PasteStackSession.h"
#include "utils/OcrService.h"

class ClipboardMonitor;
class QTimer;
class ClipboardPasteController;
class CopySoundPlayer;
class SyncWatcher;
class ClipboardBoardSession;

/// Application-level orchestration extracted from MPasteWidget.
///
/// Owns all non-UI service objects (clipboard monitor, paste controller,
/// sound player, OCR service, sync watcher) and the wiring between them
/// and the board sessions. Existing sessions remain externally owned;
/// sessions created through createBoardSession() are owned by this object.
class ClipboardApplication : public QObject {
    Q_OBJECT

public:
    struct OcrPresentation {
        QString boardId;
        QString itemId;
        QByteArray fingerprint;
        quint64 viewGeneration = 0;
        OcrService::Result result;
        QImage image;
        bool imageLoading = false;
        QString imageError;
    };

    // Source of the accepted manual OCR request, also used by the Widgets result dialog.
    const ClipboardItem &lastOcrItem() const { return lastOcrItem_; }
    explicit ClipboardApplication(
        const QMap<QString, ClipboardBoardSession*> &boardWidgetMap,
        ClipboardBoardSession *clipboardWidget,
        ClipboardBoardSession *staredWidget,
        QObject *parent = nullptr);
    ClipboardApplication(const QMap<QString, ClipboardBoardSession*> &boards,
        ClipboardBoardSession *history, ClipboardBoardSession *favorites,
        std::unique_ptr<ClipboardMonitor> monitor, QObject *parent = nullptr
#ifdef Q_OS_WIN
        , std::unique_ptr<ClipboardPasteController::PublicationBackend> publication = {}
#endif
        );
    ~ClipboardApplication() override;

    ClipboardBoardSession *board(const QString &id) const { return boardWidgetMap_.value(id,nullptr); }
    QStringList boardIds() const { return boardWidgetMap_.keys(); }
    ClipboardBoardSession *createBoardSession(const QString &boardId);
    ClipboardItem resolveItem(const QString &boardId,const QString &itemId) const;
    PasteStackSession *pasteStack() const { return pasteStack_; }
    bool isPasteStackCollecting() const { return pasteStackCollecting_; }
    void setPasteStackCollecting(bool collecting);
    int addToPasteStack(const QString &boardId, const QStringList &itemIds);
    std::unique_ptr<QMimeData> beginPasteStackEntryDrag(const QString &entryId);
    bool finishPasteStackEntryDrag(const QString &entryId, Qt::DropAction action);
    bool isPasteStackEntryDragInProgress() const { return !stackDragEntryId_.isEmpty(); }
    bool startPasteStack(QStringList entryIds, WId target, QObject *host,
                         std::function<void()> hideHost, std::function<void(bool)> finished,
                         bool plainText = false);
    void clearPasteStack();
    bool requestItemClipboard(const QString &boardId,const QString &itemId,bool plainText,WId target,
                              QObject *context,std::function<void()> onPublished);
    bool requestItemOcr(const QString &boardId, const QString &itemId,
                        bool forceRefresh = false, quint64 viewGeneration = 0);
    void setHostVisible(bool visible);
    // --- Sealed interface (no internal objects exposed) ---
    bool copiedWhenHide() const { return copiedWhenHide_; }
    void clearCopiedWhenHide() { copiedWhenHide_ = false; }

    bool setClipboard(const ClipboardItem &item, bool plainText = false);
    void requestClipboard(const ClipboardItem &item, bool plainText, WId target,
                          QObject *context, std::function<void()> onPublished,
                          std::function<void()> onCancelled = {},
                          std::function<void()> onFailed = {});
    void cancelPublication();
    void pasteToTarget(WId targetWindow);
    void primeCurrentClipboard();
    bool isCapturePaused() const;
    void setCapturePaused(bool paused);
    bool pauseCaptureFor(int seconds);
    int captureSecondsRemaining() const;
    bool startHistoryOcr();
    void stopHistoryOcr();
    bool historyOcrRunning() const { return historyOcrRunning_; }
    QString historyOcrStatus() const;

    void loadFromSaveDir();
    void syncHistoryBoardsIncremental();
    void onWidgetShown();
    void setupSyncWatcher();

    // --- Board signal wiring ---
    void connectBoardSignals(ClipboardBoardSession *boardWidget);

signals:
    /// Board intent; the widget captures the target and waits for confirmed publication.
    void pasteRequested(const ClipboardItem &item, bool plainText, ClipboardBoardSession *reorderBoard);
    void publicationFailed();
    void capturePausedChanged(bool paused);
    void captureCountdownChanged();
    void captureStateSaveFailed();
    void pasteStackCollectingChanged();
    void historyOcrChanged();

    /// OCR result ready — manual trigger only; auto-OCR is silent.
    void ocrCompleted(const QString &text);
    /// OCR failed or returned empty — manual trigger only.
    void ocrFailed(const QString &errorMessage);
    /// Manual OCR started — show loading indicator.
    void ocrStarted();
    void ocrItemStarted(const QString &boardId, const QString &itemId);
    void ocrItemCompleted(const QString &boardId, const QString &itemId, const QString &text);
    void ocrItemFailed(const QString &boardId, const QString &itemId, const QString &errorMessage);
    void ocrPresentationChanged(const ClipboardApplication::OcrPresentation &state);

    /// Forwarded from boards so MPasteWidget can update the status bar.
    void boardItemCountChanged(const QString &category, int count);
    void boardSelectionStateChanged(const QString &category);
    void boardPageStateChanged(const QString &category);

private slots:
    void clipboardActivityObserved(int wId);
    void clipboardUpdated(const ClipboardItem &item, int wId);

private:
    void initClipboard(
#ifdef Q_OS_WIN
        std::unique_ptr<ClipboardPasteController::PublicationBackend> publication = {}
#endif
        );
    void restoreCapturePause();
    qint64 captureDeadline_ = 0;
    QTimer *captureTimer_ = nullptr;
    void initSound();
    void ensureOcrService();
    bool handleOcrRequest(ClipboardBoardSession *boardWidget, const ClipboardItem &item,
                          bool forceRefresh = false, quint64 viewGeneration = 0);
    void startOcrRequest(ClipboardBoardSession *boardWidget, const ClipboardItem &item,
                         bool manual, quint64 generation, quint64 viewGeneration = 0);
    struct OcrRequest {
        QString boardId;
        QString itemId;
        QByteArray fingerprint;
        ClipboardItem source;
        bool manual = false;
        quint64 generation = 0;
        quint64 viewGeneration = 0;
        QImage image;
        QByteArray imageSha256;
    };
    struct PendingOcrPersistence {
        QString sourceBoardId;
        QString sourceItemId;
        QByteArray fingerprint;
        OcrService::Result result;
        quint64 generation = 0;
    };
    struct OcrImagePreparation {
        OcrRequest request;
        OcrService::Result cached;
    };
    void prepareOcrImage(const OcrRequest &request, const OcrService::Result &cached = {});
    void completeOcrImageRead(quint64 generation, const QByteArray &raw);
    void completeOcrImagePreparation(quint64 generation, const QImage &image, const QByteArray &digest);
    void finishOcrRequest(const QString &requestId, OcrService::Result result);
    void publishOcrPresentation(const OcrRequest &request, OcrService::Result result,
                                bool imageLoading = false, const QString &imageError = {});
    bool persistOcrResult(const OcrRequest &request, const OcrService::Result &result);
    bool flushPendingOcrPersistence(const QPair<QString, QString> &sourceTarget = {});
    void processNextHistoryImage();
    QList<QPair<QString, QByteArray>> historyOcrQueue_;
    bool historyOcrRunning_ = false;
    quint64 historyOcrRequest_ = 0;
    int historyOcrTotal_ = -1;
    int historyOcrReady_ = 0;
    int historyOcrFailed_ = 0;
    QHash<QString, OcrRequest> ocrRequests_;
    QHash<quint64, OcrImagePreparation> ocrImagePreparations_;
    QHash<QPair<QString, QString>, quint64> ocrItemGenerations_;
    QHash<QPair<QString, QString>, PendingOcrPersistence> pendingOcrPersistence_;
    QString manualOcrRequest_;
    quint64 ocrGeneration_ = 0;
    ClipboardItem lastOcrItem_;

    bool hostVisible_ = false;
    bool startupPrimeScheduled_ = false;
    bool startupCaptureCancelled_ = false;
    QMap<QString, ClipboardBoardSession*> boardWidgetMap_;
    ClipboardBoardSession *clipboardWidget_;
    // Captures that arrived before the saved history was indexed must be checked
    // against that history in arrival order instead of replacing one another.
    QList<QPair<ClipboardItem, int>> heldCaptures_;
    bool indexWaitOver_ = false;
    void releaseHeldCapture();
    ClipboardBoardSession *staredWidget_;
    PasteStackSession *pasteStack_ = nullptr;
    bool pasteStackCollecting_ = false;
    QString stackDragEntryId_;
    struct StackPaste {
        ClipboardPasteController::BatchTarget target;
        QPointer<QObject> host;
        QStringList entryIds;
        std::function<void()> hideHost;
        std::function<void(bool)> finished;
        bool continuation = false;
        bool plainText = false;
    };
    std::optional<StackPaste> stackPaste_;
    quint64 stackPasteGeneration_ = 0;
    bool stackHidingHost_ = false;
    void publishStackEntry(quint64 generation);
    void finishStackPaste(bool success);

    ClipboardMonitor *monitor_ = nullptr;
    ClipboardPasteController *pasteController_ = nullptr;
    CopySoundPlayer *copySoundPlayer_ = nullptr;
    OcrService *ocrService_ = nullptr;
    SyncWatcher *syncWatcher_ = nullptr;

    bool copiedWhenHide_ = false;
};

#endif // MPASTE_CLIPBOARD_APPLICATION_H
