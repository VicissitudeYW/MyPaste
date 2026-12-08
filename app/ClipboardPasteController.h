// input: Depends on ClipboardItem, QMimeData, and platform paste helpers.
// output: Provides export, confirmed clipboard publication and cancellable paste requests.
// pos: Shared application publication and paste controller, owned by ClipboardApplication.
// update: Keep this header block and app/README.md in sync.
#ifndef CLIPBOARDPASTECONTROLLER_H
#define CLIPBOARDPASTECONTROLLER_H

#include <QObject>
#include <QMimeData>
#include <QWindow>   // for WId
#include <memory>
#include <functional>
#include <QElapsedTimer>
#include <QPointer>
#include <QTimer>
#include "data/ClipboardItem.h"

class ClipboardMonitor;
#ifdef Q_OS_WIN
#include "utils/WindowsPasteSession.h"
#endif

class ClipboardPasteController : public QObject {
    Q_OBJECT

public:
#ifdef Q_OS_WIN
    // Takes ownership of mimeData on both outcomes, like QClipboard::setMimeData.
    struct PublicationBackend {
        virtual ~PublicationBackend() = default;
        virtual bool enabled() const = 0;
        virtual bool publish(QMimeData *mimeData) = 0;
        virtual bool ownsClipboard() const { return true; }
        virtual WindowsPasteSession::Target identify(WId window) const;
        virtual WId foreground() const;
        virtual quint32 clipboardSequence() const;
        virtual bool escapePressed() const;
    };
    ClipboardPasteController(ClipboardMonitor *monitor, std::unique_ptr<PublicationBackend> publication,
                             QObject *parent = nullptr);
#endif
    enum class PublicationResult { Published, Failed, Cancelled };
    using PublicationCompletion = std::function<void(quint64, PublicationResult)>;
    using PasteCompletion = std::function<void(bool)>;
    struct BatchTarget {
        WId window = 0;
#ifdef Q_OS_WIN
        WindowsPasteSession::Target identity;
#endif
    };
    BatchTarget captureBatchTarget(WId window) const;
    // Completion means publication was confirmed, never merely queued. target=0 is copy only.
    quint64 requestClipboard(const ClipboardItem &item, bool plainText, WId target,
                             QObject *context, PublicationCompletion completion,
                             const BatchTarget *batchTarget = nullptr, bool continuation = false);
    void cancelPublication();
    explicit ClipboardPasteController(ClipboardMonitor *monitor, QObject *parent = nullptr);
    ~ClipboardPasteController() override;

    /// Write the item's data to the system clipboard.  Returns true on success.
    bool setClipboard(const ClipboardItem &item, bool plainText = false);

    /// Paste to the previously-active window (hide, restore focus, Ctrl+V).
    void pasteToTarget(WId targetWindow, PasteCompletion completion = {},
                       bool requirePublishedPayload = false);
    void cancelPaste();

    bool isPasting() const { return isPasting_; }
    QByteArray lastPastedFingerprint() const { return lastPastedFingerprint_; }
    void clearLastPastedFingerprint() { lastPastedFingerprint_.clear(); }

signals:
    // Metadata only; observers can diagnose whether recovery actually made multiple attempts.
    void publicationAttemptFinished(quint64 requestId, int attempt, bool confirmed, qint64 nativeMs);
    void pastingStarted();
    void pastingFinished();
    void pastingFailed(const QString &reason);
    void pastingCancelled();

private:
    bool eventFilter(QObject *watched, QEvent *event) override;
    QMimeData *createPublicationMimeData(const ClipboardItem &item, bool plainText) const;
    QMimeData *createPlainTextMimeData(const ClipboardItem &item) const;
    void handleUrlsClipboard(QMimeData *mimeData, const ClipboardItem &item) const;
    void finishPaste(bool sent, const QString &reason = {}, bool cancelled = false);

    ClipboardMonitor *monitor_ = nullptr;
    bool isPasting_ = false;
    quint64 pasteGeneration_ = 0;
    PasteCompletion pasteCompletion_;
    QByteArray lastPastedFingerprint_;
#ifdef Q_OS_WIN
    WindowsPasteSession *windowsPaste_ = nullptr;
    std::unique_ptr<PublicationBackend> publication_;
    struct PublicationRequest {
        quint64 id = 0;
        std::unique_ptr<QMimeData> payload;
        QByteArray fingerprint;
        WindowsPasteSession::Target target, origin;
        quint32 sequence = 0;
        int attempts = 0;
        qint64 nextAttemptMs = 0;
        QElapsedTimer elapsed;
        QPointer<QObject> context;
        PublicationCompletion completion;
        bool continuation = false;
    };
    std::unique_ptr<PublicationRequest> pendingPublication_;
    QTimer publicationTimer_;
    quint64 nextRequestId_ = 0;
    quint64 monitorGeneration_ = 0;
    bool publishing_ = false;
    struct PublishedPayload {
        WindowsPasteSession::Target target;
        quint32 sequence = 0;
        bool continuation = false;
    } publishedPayload_;
    bool publishMimeData(QMimeData *mimeData, QByteArray fingerprint);
    void advancePublication();
    void finishPublication(PublicationResult result);
    bool publicationContextValid() const;
#else
    WId publishedContinuationTarget_ = 0;
#endif
};

#endif // CLIPBOARDPASTECONTROLLER_H
