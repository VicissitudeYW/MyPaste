// input: Depends on ClipboardPasteController.h, ClipboardExportService, ClipboardMonitor, PlatformRelated, MPasteSettings.
// output: Confirms publication, recovers bounded Windows requests and owns checked paste sessions.
// pos: Widget-layer helper implementation.
// update: If I change, update this header block.
#include "ClipboardPasteController.h"
#include "utils/ClipboardMonitor.h"
#include "utils/ClipboardExportService.h"
#include "utils/MPasteSettings.h"
#include "utils/PlatformRelated.h"
#include "utils/RuntimeProfile.h"
#include "data/LocalSaver.h"

#include <QGuiApplication>
#include <QClipboard>
#include <QTimer>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QDebug>
#include <QPointer>
#include <QApplication>
#include <QWidget>
#include <QKeyEvent>
#ifdef Q_OS_WIN
#include <windows.h>
#include "utils/WindowsPasteSession.h"
#include <QMetaEnum>
#endif

namespace {

// rehydrateClipboardItem logic is now in ClipboardItem::rehydrate().

#ifndef Q_OS_WIN
QString elideLogText(QString text, int maxLen = 48) {
    text.replace(QLatin1Char('\n'), QLatin1Char(' '));
    text.replace(QLatin1Char('\r'), QLatin1Char(' '));
    if (text.size() > maxLen) {
        text.truncate(maxLen);
        text.append(QStringLiteral("..."));
    }
    return text;
}

QString itemSummary(const ClipboardItem &item) {
    return QStringLiteral("type=%1 fp=%2 text=\"%3\" htmlLen=%4 urlCount=%5")
        .arg(item.getContentType())
        .arg(QString::fromLatin1(item.fingerprint().toHex().left(12)))
        .arg(elideLogText(item.getNormalizedText()))
        .arg(item.getHtml().size())
        .arg(item.getNormalizedUrls().size());
}
#endif

} // anonymous namespace

#ifdef Q_OS_WIN
WindowsPasteSession::Target ClipboardPasteController::PublicationBackend::identify(WId window) const {
    auto hwnd = reinterpret_cast<HWND>(window);
    if (!IsWindow(hwnd) || !IsWindowVisible(hwnd) || !IsWindowEnabled(hwnd)
        || GetAncestor(hwnd, GA_ROOT) != hwnd) return {};
    DWORD process = 0;
    const DWORD thread = GetWindowThreadProcessId(hwnd, &process);
    return thread && process ? WindowsPasteSession::Target{quintptr(window), process, thread}
                             : WindowsPasteSession::Target{};
}
WId ClipboardPasteController::PublicationBackend::foreground() const {
    return reinterpret_cast<WId>(GetForegroundWindow());
}
quint32 ClipboardPasteController::PublicationBackend::clipboardSequence() const {
    return GetClipboardSequenceNumber();
}
bool ClipboardPasteController::PublicationBackend::escapePressed() const {
    return (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
}
namespace {
class QtPublicationBackend : public ClipboardPasteController::PublicationBackend {
public:
    bool enabled() const override { return RuntimeProfile::systemClipboardEnabled(); }
    bool publish(QMimeData *mimeData) override {
        auto *clipboard=QGuiApplication::clipboard();
        const QPointer<QMimeData> expected(mimeData);
        clipboard->setMimeData(mimeData);
        return expected && clipboard->ownsClipboard() && clipboard->mimeData()==expected.data();
    }
};
}
ClipboardPasteController::ClipboardPasteController(ClipboardMonitor *monitor, QObject *parent)
    : ClipboardPasteController(monitor,std::make_unique<QtPublicationBackend>(),parent) {}
ClipboardPasteController::ClipboardPasteController(ClipboardMonitor *monitor,
    std::unique_ptr<PublicationBackend> publication, QObject *parent)
    : QObject(parent), monitor_(monitor), publication_(std::move(publication))
#else
ClipboardPasteController::ClipboardPasteController(ClipboardMonitor *monitor, QObject *parent)
    : QObject(parent)
    , monitor_(monitor)
#endif
{
#ifdef Q_OS_WIN
    publicationTimer_.setInterval(15);
    publicationTimer_.setTimerType(Qt::PreciseTimer);
    connect(&publicationTimer_, &QTimer::timeout, this, &ClipboardPasteController::advancePublication);
    qApp->installEventFilter(this);
    windowsPaste_ = PlatformRelated::createWindowsPasteSession(this);
    connect(windowsPaste_, &WindowsPasteSession::completed, this, [this](WindowsPasteSession::Result result) {
        isPasting_ = false;
        const QString reason = QString::fromLatin1(QMetaEnum::fromType<WindowsPasteSession::Result>().valueToKey(int(result)));
        qInfo() << "[paste-controller] Windows paste completed" << reason;
        if (result != WindowsPasteSession::Result::Sent && result != WindowsPasteSession::Result::Cancelled)
            emit pastingFailed(reason);
        emit pastingFinished();
    });
#endif
}

ClipboardPasteController::~ClipboardPasteController() {
#ifdef Q_OS_WIN
    qApp->removeEventFilter(this);
    publicationTimer_.stop();
    if (monitor_ && (pendingPublication_ || !lastPastedFingerprint_.isEmpty())) {
        monitor_->setSelfPasteGuardFromMimeData(nullptr);
        monitor_->connectMonitor();
    }
#endif
}

bool ClipboardPasteController::eventFilter(QObject *watched, QEvent *event) {
#ifdef Q_OS_WIN
    if (pendingPublication_ && ((watched == pendingPublication_->context
         && (event->type() == QEvent::Hide || event->type() == QEvent::Close
             || event->type() == QEvent::WindowDeactivate))
        || (event->type() == QEvent::KeyPress
            && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape))) {
        cancelPublication();
    }
#endif
    return QObject::eventFilter(watched, event);
}

QMimeData *ClipboardPasteController::createPlainTextMimeData(const ClipboardItem &item) const {
    QString plainText;
    const QList<QUrl> normalizedUrls = item.getNormalizedUrls();

    if (item.getContentType() == File && !normalizedUrls.isEmpty()) {
        QStringList urls;
        for (const QUrl &url : normalizedUrls) {
            urls << (url.isLocalFile() ? url.toLocalFile() : url.toString());
        }
        plainText = urls.join(QLatin1Char('\n'));
    }

    if (plainText.isEmpty()) {
        plainText = item.getNormalizedText();
    }

    if (plainText.isEmpty() && item.getMimeData() && item.getMimeData()->hasHtml()) {
        plainText = item.getHtml();
        static const QRegularExpression tagRe(QStringLiteral("<[^>]*>"));
        plainText.replace(tagRe, QString());
        plainText = plainText.trimmed();
    }

    if (plainText.isEmpty() && !normalizedUrls.isEmpty()) {
        QStringList urls;
        for (const QUrl &url : normalizedUrls) {
            urls << (url.isLocalFile() ? url.toLocalFile() : url.toString());
        }
        plainText = urls.join(QLatin1Char('\n'));
    }

    if (plainText.isEmpty() && item.getMimeData() && item.getMimeData()->hasColor()) {
        plainText = item.getColor().name(QColor::HexRgb);
    }

    if (plainText.isEmpty()) {
        return nullptr;
    }

    auto *mimeData = new QMimeData;
    mimeData->setText(plainText);
    mimeData->setData("text/plain;charset=utf-8", plainText.toUtf8());
    return mimeData;
}

QMimeData *ClipboardPasteController::createPublicationMimeData(const ClipboardItem &item, bool plainText) const {
    QMimeData *mimeData = plainText ? createPlainTextMimeData(item)
                                    : ClipboardExportService::buildMimeData(item);
    if (!mimeData && !plainText) {
        const ClipboardItem rehydrated = ClipboardItem::rehydrate(item);
        if (!rehydrated.getName().isEmpty()) {
            mimeData = ClipboardExportService::buildMimeData(rehydrated);
            if (!mimeData) {
                mimeData = createPlainTextMimeData(rehydrated);
            }
        }
    }
    if (mimeData) {
        bool hasPayload = false;
        if (mimeData->hasText() && !mimeData->text().isEmpty()) {
            hasPayload = true;
        } else if (mimeData->hasHtml() && !mimeData->html().isEmpty()) {
            hasPayload = true;
        } else if (mimeData->hasUrls() && !mimeData->urls().isEmpty()) {
            hasPayload = true;
        } else if (mimeData->hasColor()) {
            hasPayload = true;
        } else if (mimeData->hasImage()) {
            const QVariant imageData = mimeData->imageData();
            hasPayload = imageData.isValid() && !imageData.isNull();
        } else {
            for (const QString &format : mimeData->formats()) {
                if (!mimeData->data(format).isEmpty()) {
                    hasPayload = true;
                    break;
                }
            }
        }

        if (!hasPayload) {
            delete mimeData;
            mimeData = createPlainTextMimeData(item);
        }
    }
    if (mimeData && !plainText) {
        const QString normalizedText = item.getNormalizedText();
        const bool hasText = mimeData->hasText() && !mimeData->text().isEmpty();
        const bool hasHtml = mimeData->hasHtml() && !mimeData->html().isEmpty();
        const bool hasUrls = mimeData->hasUrls() && !mimeData->urls().isEmpty();
        if (!normalizedText.isEmpty() && !hasText && !hasHtml && !hasUrls) {
            mimeData->setText(normalizedText);
            mimeData->setData("text/plain;charset=utf-8", normalizedText.toUtf8());
        }
    }
    if (!mimeData) {
        return nullptr;
    }

    if (!plainText && item.getContentType() == File) {
        handleUrlsClipboard(mimeData, item);
    }
    return mimeData;
}

bool ClipboardPasteController::setClipboard(const ClipboardItem &item, bool plainText) {
#ifdef Q_OS_WIN
    cancelPublication();
    windowsPaste_->cancel();
    publishedTarget_ = {};
    ++monitorGeneration_;
    lastPastedFingerprint_.clear();
    monitor_->setSelfPasteGuardFromMimeData(nullptr);
    if (!publication_ || !publication_->enabled()) { monitor_->connectMonitor(); return false; }
    return publishMimeData(createPublicationMimeData(item, plainText), item.fingerprint());
#else
    if (!RuntimeProfile::systemClipboardEnabled()) return false;
    qInfo().noquote() << QStringLiteral("[clipboard-widget] setClipboard begin plainText=%1 %2")
        .arg(plainText).arg(itemSummary(item));
    monitor_->disconnectMonitor();
    QMimeData *mimeData = createPublicationMimeData(item, plainText);
    if (!mimeData) { monitor_->connectMonitor(); return false; }

    lastPastedFingerprint_ = item.fingerprint();
    // Arm the self-paste echo guard on the ACTUAL mimeData we're about
    // to write.  Both sides use computeEchoSignature() on live
    // QMimeData, guaranteeing the signature matches when the monitor
    // sees the echo.
    monitor_->setSelfPasteGuardFromMimeData(mimeData);
    QGuiApplication::clipboard()->setMimeData(mimeData);
#ifdef Q_OS_LINUX
    if (QGuiApplication::platformName().startsWith(QStringLiteral("wayland")))
        QGuiApplication::sync(); // Publish selection before hiding the focused surface.
#endif
    qInfo() << "[clipboard-widget] setClipboard wrote system clipboard";
    QTimer::singleShot(200, this, [this]() {
        qInfo() << "[clipboard-widget] reconnect monitor after self clipboard write";
        monitor_->connectMonitor();
    });
    return true;
#endif
}

quint64 ClipboardPasteController::requestClipboard(const ClipboardItem &item, bool plainText,
        WId target, QObject *context, PublicationCompletion completion) {
#ifdef Q_OS_WIN
    cancelPublication();
    windowsPaste_->cancel();
    publishedTarget_ = {};
    ++monitorGeneration_;
    lastPastedFingerprint_.clear();
    monitor_->setSelfPasteGuardFromMimeData(nullptr);
    monitor_->connectMonitor();
    auto request = std::make_unique<PublicationRequest>();
    request->id = ++nextRequestId_;
    request->context = context;
    request->completion = std::move(completion);
    request->elapsed.start();
    if (publication_ && publication_->enabled()) {
        request->origin = publication_->identify(publication_->foreground());
        request->target = target ? publication_->identify(target) : WindowsPasteSession::Target{};
        request->sequence = publication_->clipboardSequence();
        // A requested invalid target must not silently turn into a copy-only request.
        if (target && (!request->target.window
            || request->target.process == QCoreApplication::applicationPid())) {
            request->origin = {};
        } else {
            request->payload.reset(createPublicationMimeData(item, plainText));
            request->fingerprint = item.fingerprint();
        }
    }
    const quint64 id = request->id;
    pendingPublication_ = std::move(request);
    publicationTimer_.start();
    QTimer::singleShot(0, this, &ClipboardPasteController::advancePublication);
    return id;
#else
    Q_UNUSED(target);
    const bool published = setClipboard(item, plainText);
    if (context && completion) completion(0, published ? PublicationResult::Published : PublicationResult::Failed);
    return 0;
#endif
}

void ClipboardPasteController::cancelPublication() {
#ifdef Q_OS_WIN
    if (pendingPublication_) finishPublication(PublicationResult::Cancelled);
#endif
}

#ifdef Q_OS_WIN
bool ClipboardPasteController::publishMimeData(QMimeData *mimeData, QByteArray fingerprint) {
    const quint64 generation = ++monitorGeneration_;
    lastPastedFingerprint_.clear();
    if (!mimeData) {
        monitor_->setSelfPasteGuardFromMimeData(nullptr);
        monitor_->connectMonitor();
        return false;
    }
    monitor_->disconnectMonitor();
    monitor_->setSelfPasteGuardFromMimeData(mimeData);
    publishing_ = true;
    // Qt owns and can delete the MIME on either outcome. Never reuse it.
    const bool published = publication_->publish(mimeData);
    publishing_ = false;
    if (generation != monitorGeneration_) return false; // Cancelled inside a native call.
    if (!published) {
        monitor_->setSelfPasteGuardFromMimeData(nullptr);
        monitor_->connectMonitor();
        qWarning() << "[clipboard-widget] setClipboard failed: Windows clipboard publication not owned";
        return false;
    }
    lastPastedFingerprint_ = fingerprint;
    qInfo() << "[clipboard-widget] setClipboard wrote system clipboard";
    QTimer::singleShot(200, this, [this, generation]() {
        if (generation == monitorGeneration_) monitor_->connectMonitor();
    });
    return true;
}

bool ClipboardPasteController::publicationContextValid() const {
    const auto &request = *pendingPublication_;
    if (!request.context || !request.origin.window || publication_->escapePressed()) return false;
    const auto foreground = publication_->foreground();
    if (quintptr(foreground) != request.origin.window
        || !(publication_->identify(foreground) == request.origin)) return false;
    if (request.target.window
        && !(publication_->identify(WId(request.target.window)) == request.target)) return false;
    return true;
}

void ClipboardPasteController::advancePublication() {
    if (!pendingPublication_ || publishing_) return;
    if (!publication_ || !publication_->enabled() || !pendingPublication_->payload) {
        finishPublication(PublicationResult::Failed); return;
    }
    if (!publicationContextValid()
        || publication_->clipboardSequence() != pendingPublication_->sequence) {
        finishPublication(PublicationResult::Cancelled); return;
    }
    auto &request = *pendingPublication_;
    if (request.elapsed.elapsed() >= 600) { finishPublication(PublicationResult::Failed); return; }
    if (request.elapsed.elapsed() < request.nextAttemptMs) return;

    // Clone the materialized export, including typed image/color payloads, for every attempt.
    auto *mimeData = new QMimeData;
    for (const QString &format : request.payload->formats())
        mimeData->setData(format, request.payload->data(format));
    if (request.payload->hasImage()) mimeData->setImageData(request.payload->imageData());
    if (request.payload->hasColor()) mimeData->setColorData(request.payload->colorData());
    const quint64 id = request.id;
    const auto target = request.target;
    ++request.attempts;
    const int attempt = request.attempts;
    QElapsedTimer nativeElapsed;
    nativeElapsed.start();
    const bool published = publishMimeData(mimeData, request.fingerprint);
    // Native calls can dispatch events, including cancel/replace. The old reference may be gone.
    if (!pendingPublication_ || pendingPublication_->id != id) return;
    qInfo() << "[publication-request] id" << id << "attempt" << pendingPublication_->attempts
            << "elapsedMs" << pendingPublication_->elapsed.elapsed() << "confirmed" << published
            << "nativeMs" << nativeElapsed.elapsed();
    emit publicationAttemptFinished(id, attempt, published, nativeElapsed.elapsed());
    if (!pendingPublication_ || pendingPublication_->id != id) return;
    if (!publicationContextValid()) { finishPublication(PublicationResult::Cancelled); return; }
    if (pendingPublication_->elapsed.elapsed() >= 600) { finishPublication(PublicationResult::Failed); return; }
    if (published) {
        publishedTarget_ = target;
        finishPublication(PublicationResult::Published); return;
    }
    if (publication_->clipboardSequence() != pendingPublication_->sequence) {
        finishPublication(PublicationResult::Cancelled); return;
    }
    if (pendingPublication_->attempts >= 4) { finishPublication(PublicationResult::Failed); return; }
    const int intervals[] = {50, 100, 200};
    pendingPublication_->nextAttemptMs = pendingPublication_->elapsed.elapsed()
        + intervals[pendingPublication_->attempts - 1];
}

void ClipboardPasteController::finishPublication(PublicationResult result) {
    publicationTimer_.stop();
    auto finished = std::move(pendingPublication_); // Terminal before a callback hides its window.
    if (result != PublicationResult::Published) {
        ++monitorGeneration_;
        publishedTarget_ = {};
        lastPastedFingerprint_.clear();
        monitor_->setSelfPasteGuardFromMimeData(nullptr);
        monitor_->connectMonitor();
    }
    qInfo() << "[publication-request] complete id" << finished->id << "result" << int(result);
    if (!finished->context || !finished->completion) return;
    if (result == PublicationResult::Cancelled) {
        // Replacement callbacks cannot reenter request setup halfway through.
        QTimer::singleShot(0, finished->context, [id=finished->id, callback=std::move(finished->completion)]() {
            callback(id, PublicationResult::Cancelled);
        });
    } else {
        finished->completion(finished->id, result);
    }
}
#endif

void ClipboardPasteController::handleUrlsClipboard(QMimeData *mimeData, const ClipboardItem &item) const {
    if (!mimeData) {
        return;
    }

    const QList<QUrl> normalizedUrls = item.getNormalizedUrls();
    if (normalizedUrls.isEmpty()) {
        return;
    }

    bool files = true;
    for (const QUrl &url : normalizedUrls) {
        if (!url.isLocalFile() || !QFileInfo::exists(url.toLocalFile())) {
            files = false;
            break;
        }
    }

    if (files) {
        QByteArray nautilus("x-special/nautilus-clipboard\n");
        QByteArray byteArray("copy\n");
        QStringList plainTextLines;
        for (const QUrl &url : normalizedUrls) {
            byteArray.append(url.toEncoded()).append('\n');
            plainTextLines << url.toLocalFile();
        }
        mimeData->setData("x-special/gnome-copied-files", byteArray);
        nautilus.append(byteArray);
        mimeData->setData("COMPOUND_TEXT", nautilus);
        const QString plainText = plainTextLines.join(QLatin1Char('\n'));
        mimeData->setText(plainText);
        mimeData->setData("text/plain;charset=utf-8", plainText.toUtf8());
    }
    mimeData->setUrls(normalizedUrls);
}

void ClipboardPasteController::pasteToTarget(WId targetWindow) {
#ifdef Q_OS_WIN
    windowsPaste_->cancel();
#endif
    if (!RuntimeProfile::systemClipboardEnabled()) return;
    qInfo().noquote() << QStringLiteral("[paste-controller] pasteToTarget targetWindow=%1 isAutoPaste=%2")
        .arg(quintptr(targetWindow))
        .arg(MPasteSettings::getInst()->isAutoPaste());
    if (!MPasteSettings::getInst()->isAutoPaste()) {
        qInfo() << "[paste-controller] auto-paste disabled, abort";
        return;
    }

    isPasting_ = true;
    emit pastingStarted();

#ifdef Q_OS_WIN
    const auto expectedTarget = publishedTarget_;
    publishedTarget_ = {};
    if (expectedTarget.window) {
        windowsPaste_->start(expectedTarget, MPasteSettings::getInst()->getPasteShortcutMode());
    } else {
        windowsPaste_->start(quintptr(targetWindow), MPasteSettings::getInst()->getPasteShortcutMode());
    }
#else

    auto finishPaste = [this]() {
        qInfo() << "[paste-controller] finishPaste -> triggerPasteShortcut";
        PlatformRelated::triggerPasteShortcut(MPasteSettings::getInst()->getPasteShortcutMode());
        QTimer::singleShot(200, this, [this]() {
            isPasting_ = false;
            emit pastingFinished();
        });
    };

    auto restoreFocusAndPaste = [this, targetWindow, finishPaste]() {
        qInfo().noquote() << QStringLiteral("[paste-controller] restoreFocusAndPaste targetWindow=%1")
            .arg(quintptr(targetWindow));
        if (targetWindow) {
            PlatformRelated::activateWindow(targetWindow);
            QTimer::singleShot(100, this, finishPaste);
            return;
        }

        QTimer::singleShot(0, this, finishPaste);
    };

    restoreFocusAndPaste();
#endif
}
