// input: Synthetic persisted text, optional real local runtime and in-memory publication.
// output: Configuration, Quick entry, real inference, cancellation and guarded copy evidence.
// pos: Isolated writing contracts, invoked before desktop host startup.
// update: Keep tests/writing/README.md and docs/verification/p17a-local-writing.md in sync.
#include "LocalWritingContracts.h"
#include "app/ClipboardApplication.h"
#include "app/ClipboardBoardSession.h"
#include "app/LocalWritingService.h"
#include "data/LocalSaver.h"
#include "utils/ClipboardMonitor.h"
#include "utils/MPasteSettings.h"
#include "utils/RuntimeProfile.h"
#include "widget/LocalWritingSettingsDialog.h"
#include <QCheckBox>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QtTest>
#ifdef MPASTE_ENABLE_QUICK_UI
#include "quick/QuickPanelHost.h"
#include <QQuickWindow>
#endif

namespace {
class QuietMonitor final : public ClipboardMonitor {
public:
    void primeCurrentClipboard() override {}
    void disconnectMonitor() override {}
    void connectMonitor() override {}
    void setSelfPasteGuardFromMimeData(const QMimeData *) override {}
};

#ifdef Q_OS_WIN
class MemoryPublisher final : public ClipboardPasteController::PublicationBackend {
public:
    bool allowed = true;
    bool confirm = true;
    quint32 sequence = 1;
    std::unique_ptr<QMimeData> payload;
    bool enabled() const override { return allowed; }
    bool ownsClipboard() const override { return bool(payload); }
    WId foreground() const override { return WId(111); }
    WindowsPasteSession::Target identify(WId window) const override {
        return {quintptr(window), 71U, 8U};
    }
    quint32 clipboardSequence() const override { return sequence; }
    bool escapePressed() const override { return false; }
    bool publish(QMimeData *data) override {
        payload.reset(data);
        if (!confirm) { payload.reset(); return false; }
        ++sequence;
        return true;
    }
};
#endif

ClipboardItem plainItem(const QString &name, const QString &text) {
    QMimeData mime;
    mime.setText(text);
    ClipboardItem item(QPixmap(), &mime);
    item.setName(name);
    return item;
}

QByteArray fileBytes(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}
}

class LocalWritingContracts final : public QObject {
    Q_OBJECT
private slots:
    void configurationAndDisabledEntry() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QVERIFY(!RuntimeProfile::desktopIntegrationEnabled());
        ClipboardBoardSession history(QStringLiteral("writing-config-history"));
        ClipboardApplication application({{"history", &history}}, &history, nullptr,
                                         std::make_unique<QuietMonitor>());
        application.setCapturePaused(true);
        auto *service = application.localWritingService();
        QVERIFY(service);
        QVERIFY(!service->isEnabled());
        QString error;
        QVERIFY(service->configure(false, {}, {}, &error));
        QVERIFY(!service->configure(true, QStringLiteral("missing-engine.exe"),
                                    QStringLiteral("missing-model.gguf"), &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!service->isEnabled());
        QVERIFY(!service->requestRewrite(QStringLiteral("history"), QStringLiteral("missing"), 1));
        QVERIFY(!service->state().value("error").toString().isEmpty());
        QVERIFY(!service->copyResult(this));
        service->clear();
        QVERIFY(!service->state().value("pending").toBool());

        LocalWritingSettingsDialog dialog(service);
        QVERIFY(!dialog.findChildren<QLineEdit *>().isEmpty());
        QVERIFY(!dialog.findChildren<QCheckBox *>().isEmpty());
#ifdef MPASTE_ENABLE_QUICK_UI
        QTemporaryDir metadata;
        QuickPanelHost host(&application, nullptr, metadata.filePath("pinboards.json"));
        QVERIFY2(host.initialize(&error), qPrintable(error));
        auto *action = host.window()->findChild<QObject *>("polishItemTextMenuItem");
        auto *popup = host.window()->findChild<QObject *>("writingResultDialog");
        QVERIFY(action && popup);
        QVERIFY(!host.requestItemRewrite(QStringLiteral("history"), QStringLiteral("missing")));
        QVERIFY(!host.writingResult().value("error").toString().isEmpty());
        host.clearWritingResult();
        QVERIFY(host.writingResult().value("text").toString().isEmpty());
#endif
    }

    void realSelectedTextPreviewCopyAndCancellation() {
#if defined(Q_OS_WIN) && defined(MPASTE_ENABLE_QUICK_UI)
        const QString engine = qEnvironmentVariable("MPASTE_WRITING_CONTRACT_ENGINE");
        const QString model = qEnvironmentVariable("MPASTE_WRITING_CONTRACT_MODEL");
        if (engine.isEmpty() || model.isEmpty()) QSKIP("Explicit real local engine/model paths were not supplied");
        QVERIFY(QFileInfo::exists(engine) && QFileInfo::exists(model));
        ClipboardBoardSession history(QStringLiteral("writing-real-history"));
        ClipboardBoardSession favorites(QStringLiteral("writing-real-favorites"));
        history.setRetainAfterHistoryExpiry(true);
        favorites.setRetainAfterHistoryExpiry(true);
        const QStringList sources{
            QStringLiteral("我们已经在2026年12月5日完成了3个模块的开发工作，预算是1280元。请在周五以前查看报告 https://example.com/report 。"),
            QStringLiteral("We has finished 3 modules on 2026-12-05. The budget are USD 1280. Please review https://example.com/report by Friday.")};
        QStringList paths;
        QList<QByteArray> originals;
        for (int i = 0; i < sources.size(); ++i) {
            const QString id = QStringLiteral("writing-sample-%1").arg(i);
            history.service()->saveItemQuiet(plainItem(id, sources.at(i)));
            paths.append(history.service()->filePathForName(id));
            originals.append(fileBytes(paths.last()));
            QVERIFY(!originals.last().isEmpty());
        }
        history.loadFromSaveDirDeferred();
        favorites.loadFromSaveDirDeferred();
        QTRY_VERIFY(history.service()->isIndexReady() && favorites.service()->isIndexReady());
        auto backend = std::make_unique<MemoryPublisher>();
        auto *publisher = backend.get();
        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}},
            &history, &favorites, std::make_unique<QuietMonitor>(), nullptr, std::move(backend));
        application.setCapturePaused(true);
        auto *service = application.localWritingService();
        const auto disable = qScopeGuard([&] { service->configure(false, {}, {}); });
        QString error;
        QVERIFY2(service->configure(true, engine, model, &error), qPrintable(error));
        QTemporaryDir metadata;
        QuickPanelHost host(&application, nullptr, metadata.filePath("pinboards.json"));
        QVERIFY2(host.initialize(&error), qPrintable(error));
        host.selectBoard("history");
        host.showPanel();
        QJsonArray measurements;
        for (int i = 0; i < sources.size(); ++i) {
            const QString id = QStringLiteral("writing-sample-%1").arg(i);
            QElapsedTimer elapsed;
            elapsed.start();
            {
                auto *menu = host.window()->findChild<QObject *>("itemContextMenu");
                auto *action = host.window()->findChild<QObject *>("polishItemTextMenuItem");
                auto *popup = host.window()->findChild<QObject *>("writingResultDialog");
                QVERIFY(menu && action && popup);
                QVERIFY(menu->setProperty("sourceBoardId", QStringLiteral("history")));
                QVERIFY(menu->setProperty("itemId", id));
                const QVariantMap target{{"boardId", QStringLiteral("history")}, {"itemId", id}};
                QVERIFY(menu->setProperty("itemIds", QVariantList{target}));
                QVERIFY(QMetaObject::invokeMethod(menu, "open", Qt::DirectConnection));
                QTRY_VERIFY(menu->property("opened").toBool());
                QVERIFY(menu->setProperty("contentType", int(Image)));
                QVERIFY(!action->property("visible").toBool());
                QVERIFY(menu->setProperty("contentType", int(Text)));
                QVERIFY(menu->setProperty("itemIds", QVariantList{target, target}));
                QVERIFY(!action->property("visible").toBool());
                QVERIFY(menu->setProperty("itemIds", QVariantList{target}));
                QTRY_VERIFY(action->property("visible").toBool());
                QVERIFY(QMetaObject::invokeMethod(action, "triggered", Qt::DirectConnection));
                QVERIFY(QMetaObject::invokeMethod(menu, "close", Qt::DirectConnection));
                QTRY_VERIFY(popup->property("visible").toBool());
                QCOMPARE(popup->property("itemId").toString(), id);
                QTRY_COMPARE(service->state().value("itemId").toString(), id);
            }
            QTRY_VERIFY_WITH_TIMEOUT(!service->state().value("pending").toBool(), 110000);
            const QVariantMap result = host.writingResult();
            QVERIFY2(result.value("error").toString().isEmpty(), qPrintable(result.value("error").toString()));
            const QString text = result.value("text").toString();
            QVERIFY(!text.isEmpty());
            QVERIFY(text.contains(QStringLiteral("3")));
            QVERIFY(text.contains(QStringLiteral("1280")));
            QVERIFY(text.contains(QStringLiteral("https://example.com/report")));
            QVERIFY(!text.contains(QStringLiteral("<think>")));
            measurements.append(QJsonObject{{"sample", i}, {"elapsedMs", elapsed.elapsed()},
                {"input", sources.at(i)}, {"output", text}});
            QVERIFY(!publisher->payload);
            publisher->allowed = false;
            auto *copy = host.window()->findChild<QObject *>("copyWritingResultButton");
            QVERIFY(copy);
            QVERIFY(QMetaObject::invokeMethod(copy, "clicked", Qt::DirectConnection));
            QTRY_VERIFY(!host.writingResult().value("copyPending").toBool());
            QVERIFY(!host.writingResult().value("copyError").toString().isEmpty());
            QVERIFY(!publisher->payload);
            publisher->allowed = true;
            QVERIFY(QMetaObject::invokeMethod(copy, "clicked", Qt::DirectConnection));
            QTRY_VERIFY(host.writingResult().value("copied").toBool());
            QVERIFY(publisher->payload);
            QCOMPARE(publisher->payload->text(), text);
            QVERIFY(!publisher->payload->hasHtml() && !publisher->payload->hasUrls());
            QVERIFY(host.window()->isVisible());
            QCOMPARE(fileBytes(paths.at(i)), originals.at(i));
            publisher->payload.reset();
            auto *popup = host.window()->findChild<QObject *>("writingResultDialog");
            QVERIFY(popup);
            QCOMPARE(popup->property("polishedText").toString(), text);
            QVERIFY(!popup->property("copyFeedback").toString().isEmpty());
            if (i == 1) {
                // The retry button reuses the loaded model while the same preview remains open.
                auto *retry = host.window()->findChild<QObject *>("retryWritingResultButton");
                QVERIFY(retry);
                elapsed.restart();
                QVERIFY(QMetaObject::invokeMethod(retry, "clicked", Qt::DirectConnection));
                QTRY_VERIFY_WITH_TIMEOUT(!service->state().value("pending").toBool(), 65000);
                QVERIFY2(service->state().value("error").toString().isEmpty(),
                         qPrintable(service->state().value("error").toString()));
                QVERIFY(!popup->property("polishedText").toString().isEmpty());
                measurements.append(QJsonObject{{"sample", i}, {"warmRetry", true},
                    {"elapsedMs", elapsed.elapsed()}, {"output", popup->property("polishedText").toString()}});
            }
            QVERIFY(QMetaObject::invokeMethod(popup, "close", Qt::DirectConnection));
            QTRY_VERIFY(!popup->property("visible").toBool());
        }
        const QString artifact = QDir(RuntimeProfile::rootDir()).filePath("artifacts/writing-real-samples.json");
        QFile output(artifact);
        QVERIFY(output.open(QIODevice::WriteOnly));
        output.write(QJsonDocument(measurements).toJson());
        output.close();

        // Cancel while source loading is queued, then recover through the same public command.
        QVERIFY(host.requestItemRewrite("history", "writing-sample-0"));
        host.selectBoard("favorites");
        QVERIFY(!service->state().value("pending").toBool());
        host.selectBoard("history");
        QVERIFY(host.requestItemRewrite("history", "writing-sample-0"));
        QTRY_VERIFY_WITH_TIMEOUT(service->state().value("phase").toString().contains("Polishing", Qt::CaseInsensitive)
            || !service->state().value("pending").toBool(), 50000);
        host.hidePanel();
        QVERIFY(!service->state().value("pending").toBool());
        QTest::qWait(50);
        QVERIFY(service->state().value("text").toString().isEmpty());
        host.showPanel();
        QVERIFY(host.requestItemRewrite("history", "writing-sample-1"));
        QTRY_VERIFY_WITH_TIMEOUT(!service->state().value("pending").toBool(), 110000);
        QVERIFY2(service->state().value("error").toString().isEmpty(),
                 qPrintable(service->state().value("error").toString()));
        QVERIFY(!host.writingResult().value("text").toString().isEmpty());
        history.service()->deleteItemByPath(paths.at(1));
        QVERIFY(!service->copyResult(&host));
        QVERIFY(!publisher->payload);
        const QString largeId = QStringLiteral("writing-byte-budget");
        history.service()->saveItemQuiet(plainItem(largeId, QString(24577, QLatin1Char('a'))));
        QVERIFY(host.requestItemRewrite("history", largeId));
        QTRY_VERIFY(!service->state().value("pending").toBool());
        QVERIFY(service->state().value("error").toString().contains(QStringLiteral("24 KiB")));
        QVERIFY(service->state().value("text").toString().isEmpty());
        host.hidePanel();
#else
        QSKIP("The real copy/Quick contract currently targets the Windows runtime");
#endif
    }
};

int runLocalWritingContracts() {
    LocalWritingContracts tests;
    const QString directory = QDir(RuntimeProfile::rootDir()).filePath(QStringLiteral("artifacts"));
    QDir().mkpath(directory);
    QByteArray output = (directory + QStringLiteral("/writing-contracts.txt,txt")).toLocal8Bit();
    char program[] = "writing-contracts";
    char option[] = "-o";
    char *arguments[] = {program, option, output.data()};
    return QTest::qExec(&tests, 3, arguments);
}

#include "LocalWritingContracts.moc"
