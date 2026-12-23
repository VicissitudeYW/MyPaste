// input: Shared application, monitor and isolated synthetic board sessions.
// output: Capture pause, pending callback and startup snapshot contracts without OS clipboard data.
// pos: Independent P13 regression helper called by the application contract suite.
// update: Keep tests/windows/README.md and utils/README.md in sync.
#ifndef MPASTE_CAPTURE_PAUSE_CONTRACT_H
#define MPASTE_CAPTURE_PAUSE_CONTRACT_H

#include <QCoreApplication>
#include <QMimeData>
#include <QSignalSpy>
#include <QUuid>
#include <QtTest/QTest>
#include "app/ClipboardApplication.h"
#include "app/ClipboardBoardSession.h"
#include "utils/ClipboardBoardService.h"
#include "utils/ClipboardMonitor.h"
#include "utils/MPasteSettings.h"
#include "utils/RuntimeProfile.h"

inline bool runCapturePauseContract() {
    if (!RuntimeProfile::isTest() || RuntimeProfile::systemClipboardEnabled()) return false;
    bool passed = true;
    const auto check = [&passed](const char *name, bool condition) {
        qInfo() << "[capture-pause-contract]" << name << (condition ? "PASS" : "FAIL");
        passed = passed && condition;
    };
    const auto item = [](const QString &name) {
        QMimeData mime;
        mime.setText(QStringLiteral("P13 synthetic ") + name);
        ClipboardItem result(QPixmap(), &mime);
        result.setName(name);
        return result;
    };

    ClipboardMonitor monitor;
    QSignalSpy updated(&monitor, &ClipboardMonitor::clipboardUpdated);
    QSignalSpy activity(&monitor, &ClipboardMonitor::clipboardActivityObserved);
    QSignalSpy completed(&monitor, &ClipboardMonitor::clipboardMimeCompleted);
    QSignalSpy paused(&monitor, &ClipboardMonitor::capturePausedChanged);
    const quint64 oldToken = monitor.captureToken_;
    monitor.stabilizeTimer_.start(60000);
    monitor.captureRestartPending_ = true;
    monitor.captureRestartIsLiveCopy_ = true;
    monitor.scheduleDeferredMimeCapture(QStringLiteral("queued-before-pause"), oldToken);
    monitor.setCapturePaused(true);
    monitor.setCapturePaused(true);
    monitor.connectMonitor();
    check("pause-idempotent-and-not-reconnected", monitor.isCapturePaused() && paused.count() == 1);
    check("pending-work-cancelled", !monitor.stabilizeTimer_.isActive()
        && !monitor.captureRestartPending_ && !monitor.captureRestartIsLiveCopy_
        && monitor.captureToken_ != oldToken);
    monitor.emitCapturedItem(item(QStringLiteral("paused")), 0, true, oldToken);
    monitor.clipboardChanged();
    monitor.primeCurrentClipboard();
    monitor.setCapturePaused(false);
    monitor.emitCapturedItem(item(QStringLiteral("late-old-generation")), 0, true, oldToken);
    QCoreApplication::processEvents();
    check("resume-does-not-replay-old-work", !monitor.isCapturePaused() && paused.count() == 2
        && updated.count() == 0 && activity.count() == 0 && completed.count() == 0
        && !monitor.startupCaptureAllowed_);
    monitor.emitCapturedItem(item(QStringLiteral("fresh-generation")), 0, true, monitor.captureToken_);
    check("fresh-generation-captured", updated.count() == 1);
    monitor.gnomeCaptureEpoch_ = 7;
    check("gnome-snapshot-rejects-older-epoch", !monitor.acceptsGnomeSnapshot(6));
    check("gnome-snapshot-accepts-current-epoch", monitor.acceptsGnomeSnapshot(7));
    monitor.setCapturePaused(true);
    check("gnome-snapshot-rejected-while-paused", !monitor.acceptsGnomeSnapshot(7));
    monitor.setCapturePaused(false);
    monitor.gnomeCaptureEpoch_ = 8;
    check("gnome-resume-rejects-pause-era-epoch", !monitor.acceptsGnomeSnapshot(7)
        && monitor.acceptsGnomeSnapshot(8));
#ifdef Q_OS_LINUX
    ClipboardMonitor gnomeMonitor;
    gnomeMonitor.gnomeCaptureEpoch_ = 8;
    QSignalSpy gnomeUpdated(&gnomeMonitor, &ClipboardMonitor::clipboardUpdated);
    QSignalSpy gnomeActivity(&gnomeMonitor, &ClipboardMonitor::clipboardActivityObserved);
    const QVariantMap syntheticFormats{{QStringLiteral("text/plain"),
                                        QByteArrayLiteral("P13 fresh GNOME epoch")}};
    gnomeMonitor.captureGnomeClipboard(syntheticFormats, 0, 7);
    check("late-gnome-snapshot-does-not-enter-monitor", gnomeUpdated.isEmpty()
        && gnomeActivity.isEmpty());
    gnomeMonitor.captureGnomeClipboard(syntheticFormats, 0, 8);
    check("current-gnome-snapshot-enters-monitor", gnomeUpdated.count() == 1
        && gnomeActivity.count() == 1);
#endif
    const auto pauseDuringDelivery = QObject::connect(&monitor, &ClipboardMonitor::clipboardCopyCaptured,
        &monitor, [&monitor](const ClipboardItem &, int) {
            monitor.setCapturePaused(true);
            monitor.setCapturePaused(false);
        });
    monitor.emitCapturedItem(item(QStringLiteral("pause-during-delivery")), 0, true, monitor.captureToken_);
    QObject::disconnect(pauseDuringDelivery);
    check("pause-during-delivery-invalidates-remaining-signals", updated.count() == 1);

    class SyntheticMonitor final : public ClipboardMonitor {
    public:
        int primes = 0;
        void primeCurrentClipboard() override { ++primes; }
    };
    const QString suffix = QUuid::createUuid().toString(QUuid::WithoutBraces);
    ClipboardBoardSession history(QStringLiteral("P13-history-") + suffix);
    ClipboardBoardSession favorites(QStringLiteral("P13-favorites-") + suffix);
    auto synthetic = std::make_unique<SyntheticMonitor>();
    auto *captures = synthetic.get();
    ClipboardApplication application({{QStringLiteral("history"), &history},
                                      {QStringLiteral("favorites"), &favorites}},
                                     &history, &favorites, std::move(synthetic));
    QSignalSpy applicationPaused(&application, &ClipboardApplication::capturePausedChanged);
    emit captures->clipboardUpdated(item(QStringLiteral("held-before-index")), 0);
    application.setPasteStackCollecting(true);
    application.setCapturePaused(true);
    application.setCapturePaused(true);
    emit captures->clipboardUpdated(item(QStringLiteral("ignored-while-paused")), 0);
    emit captures->clipboardCopyCaptured(item(QStringLiteral("ignored-stack-copy")), 0);
    application.setPasteStackCollecting(true);
    application.primeCurrentClipboard();
    check("application-pause-stops-all-collection", application.isCapturePaused()
        && !application.isPasteStackCollecting() && application.pasteStack()->count() == 0
        && history.model()->rowCount() == 0 && captures->primes == 0);
    application.setCapturePaused(false);
    QSignalSpy historyLoaded(history.service(), &ClipboardBoardService::deferredLoadCompleted);
    application.loadFromSaveDir();
    const bool loaded = QTest::qWaitFor([&history, &historyLoaded]() {
        return history.service()->isIndexReady() && historyLoaded.count() > 0;
    }, 3000);
    QCoreApplication::processEvents();
    check("late-initialization-does-not-capture-paused-content", loaded
        && history.model()->rowCount() == 0 && captures->primes == 0
        && applicationPaused.count() == 2 && !application.isPasteStackCollecting());
    const ClipboardItem fresh = item(QStringLiteral("fresh-after-resume"));
    application.setPasteStackCollecting(true);
    emit captures->clipboardCopyCaptured(fresh, 0);
    emit captures->clipboardUpdated(fresh, 0);
    check("resumed-live-copy-and-explicit-stack-collection", history.model()->rowCount() == 1
        && application.pasteStack()->count() == 1);
    application.setCapturePaused(true);
    emit captures->clipboardMimeCompleted(fresh.getName(), {{QStringLiteral("application/x-p13"), "ignored"}});
    check("paused-late-mime-ignored", !application.pasteStack()->itemForEntryId(
        application.pasteStack()->entryIdAt(0)).getMimeData()->hasFormat(QStringLiteral("application/x-p13")));
    check("manual-pause-has-no-deadline", application.captureSecondsRemaining() == -1);
    check("early-resume", application.pauseCaptureFor(300) && application.captureSecondsRemaining() > 295
        && application.pauseCaptureFor(0) && !application.isCapturePaused());
    check("start-short-pause", application.pauseCaptureFor(1) && application.isCapturePaused());
    emit captures->clipboardUpdated(item(QStringLiteral("timed-pause")), 0);
    check("timer-resumes-without-backfill", QTest::qWaitFor([&application] { return !application.isCapturePaused(); }, 3200)
        && history.model()->rowCount() == 1 && captures->primes == 0 && !application.isPasteStackCollecting());
    application.setCapturePaused(false);
    ClipboardBoardSession reopenedHistory(QStringLiteral("P13-reopened-") + suffix);
    auto reopenedMonitor = std::make_unique<SyntheticMonitor>();
    auto *reopenedCaptures = reopenedMonitor.get();
    ClipboardApplication reopened({{QStringLiteral("history"), &reopenedHistory}},
                                  &reopenedHistory, nullptr, std::move(reopenedMonitor));
    reopened.primeCurrentClipboard();
    check("reopen-skips-pause-era-content", !reopened.isCapturePaused() && reopenedCaptures->primes == 0
        && MPasteSettings::getInst()->waitForLiveCopy());
    emit reopenedCaptures->clipboardCopyCaptured(fresh, 0);
    check("live-copy-clears-reopen-guard", !MPasteSettings::getInst()->waitForLiveCopy());
    return passed;
}

#endif
