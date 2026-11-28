// input: Depends on ClipboardItem, QMimeData, and platform paste helpers.
// output: Provides clipboard export, injectable publication boundary and Windows paste lifecycle.
// pos: Widget-layer helper owned by MPasteWidget.
// update: If I change, update this header block.
#ifndef CLIPBOARDPASTECONTROLLER_H
#define CLIPBOARDPASTECONTROLLER_H

#include <QObject>
#include <QMimeData>
#include <QWindow>   // for WId
#include <memory>
#include "data/ClipboardItem.h"

class ClipboardMonitor;
#ifdef Q_OS_WIN
class WindowsPasteSession;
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
    };
    ClipboardPasteController(ClipboardMonitor *monitor, std::unique_ptr<PublicationBackend> publication,
                             QObject *parent = nullptr);
#endif
    explicit ClipboardPasteController(ClipboardMonitor *monitor, QObject *parent = nullptr);
    ~ClipboardPasteController() override = default;

    /// Write the item's data to the system clipboard.  Returns true on success.
    bool setClipboard(const ClipboardItem &item, bool plainText = false);

    /// Paste to the previously-active window (hide, restore focus, Ctrl+V).
    void pasteToTarget(WId targetWindow);

    bool isPasting() const { return isPasting_; }
    QByteArray lastPastedFingerprint() const { return lastPastedFingerprint_; }
    void clearLastPastedFingerprint() { lastPastedFingerprint_.clear(); }

signals:
    void pastingStarted();
    void pastingFinished();
    void pastingFailed(const QString &reason);

private:
    QMimeData *createPlainTextMimeData(const ClipboardItem &item) const;
    void handleUrlsClipboard(QMimeData *mimeData, const ClipboardItem &item);

    ClipboardMonitor *monitor_ = nullptr;
    bool isPasting_ = false;
    QByteArray lastPastedFingerprint_;
#ifdef Q_OS_WIN
    WindowsPasteSession *windowsPaste_ = nullptr;
    std::unique_ptr<PublicationBackend> publication_;
#endif
};

#endif // CLIPBOARDPASTECONTROLLER_H
