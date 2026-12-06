// input: Synthetic persisted text, optional real local runtime and in-memory publication.
// output: Writing and real related-item navigation contracts plus bounded privacy/mapping/cancellation.
// pos: Isolated writing contracts, invoked before desktop host startup.
// update: Keep tests/writing/README.md and docs/verification/p17a-local-writing.md and p17b-local-related-items.md in sync.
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
#include <QCoreApplication>
#include <QDataStream>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QProcess>
#include <QPushButton>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#ifdef MPASTE_ENABLE_QUICK_UI
#include "quick/QuickPanelHost.h"
#include <QQuickItem>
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

bool replaceSyntheticMime(const QString &path,
                          const QList<QPair<QString, QByteArray>> &formats) {
    LocalSaver saver;
    const ClipboardItem item = saver.loadFromFileLight(path);
    if (item.getName().isEmpty()) return false;
    QFile file(path);
    const qint64 offset = static_cast<qint64>(item.mimeDataFileOffset());
    if (!file.open(QIODevice::ReadWrite) || !file.resize(offset) || !file.seek(offset)) return false;
    QDataStream out(&file);
    out << quint32(formats.size());
    QHash<QByteArray, quint32> blobs;
    for (const auto &format : formats) {
        const auto previous = blobs.constFind(format.second);
        if (previous != blobs.cend()) out << format.first << previous.value() << QByteArray();
        else {
            const quint32 index = blobs.size();
            blobs.insert(format.second, index);
            out << format.first << index << format.second;
        }
    }
    return out.status() == QDataStream::Ok && file.flush();
}

#ifdef MPASTE_ENABLE_QUICK_UI
QQuickItem *visualItem(QQuickItem *parent, const QString &name) {
    if (!parent) return nullptr;
    if (parent->objectName() == name) return parent;
    for (auto *child : parent->childItems()) {
        if (auto *found = visualItem(child, name)) return found;
    }
    return nullptr;
}
#endif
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

    void relatedItemsPrivacyMappingAndCancellation() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QVERIFY(!RuntimeProfile::desktopIntegrationEnabled());
        auto *settings = MPasteSettings::getInst();
        const QStringList oldIgnored = settings->getIgnoredApps();
        const bool oldSkip = settings->isSkipSensitive();
        ClipboardBoardSession history(QStringLiteral("related-contract-history"));
        ClipboardBoardSession other(QStringLiteral("related-contract-other"));
        history.setRetainAfterHistoryExpiry(true);
        other.setRetainAfterHistoryExpiry(true);
        const QDateTime base = QDateTime::currentDateTime();
        const auto save = [&](const QString &id, const QString &text, int recency,
                              const QString &app = QStringLiteral("SyntheticEditor")) {
            ClipboardItem item = plainItem(id, text);
            item.setSourceApp(app);
            item.setTime(base.addSecs(recency));
            history.service()->saveItemQuiet(item);
            return history.service()->filePathForName(id);
        };
        const QString sourceId = QStringLiteral("related-source");
        const QString sourceText = QStringLiteral("Please find the meeting rescheduling instructions.");
        save(sourceId, sourceText, 100);
        save(QStringLiteral("related-unknown"), QStringLiteral("unknown source candidate"), 99, {});
        save(QStringLiteral("related-ignored"), QStringLiteral("ignored source candidate"), 98,
             QStringLiteral("BlockedEditor"));
        save(QStringLiteral("related-equal-source"), sourceText, 97);
        const auto sensitive = [&](const QString &id, int recency,
                                   const QList<QPair<QString, QByteArray>> &markers) {
            const QString body = QStringLiteral("synthetic sensitive %1").arg(id);
            const QString path = save(id, body, recency);
            QList<QPair<QString, QByteArray>> directory{{QStringLiteral("text/plain"), body.toUtf8()}};
            directory.append(markers);
            return replaceSyntheticMime(path, directory);
        };
        QVERIFY(sensitive(QStringLiteral("related-kde"), 96,
            {{QStringLiteral("application/x-synthetic-value"), QByteArrayLiteral("secret")},
             {QStringLiteral("x-kde-passwordManagerHint"), QByteArrayLiteral("secret")}}));
        QVERIFY(sensitive(QStringLiteral("related-history"), 95,
            {{QStringLiteral("application/x-synthetic-dword"), QByteArray(4, '\0')},
             {QStringLiteral("application/x-qt-windows-mime;value=\"CanIncludeInClipboardHistory\""), QByteArray(4, '\0')}}));
        QVERIFY(sensitive(QStringLiteral("related-exclude"), 94,
            {{QStringLiteral("ExcludeClipboardContentFromMonitorProcessing"), QByteArray()}}));
        QVERIFY(sensitive(QStringLiteral("related-viewer"), 93,
            {{QStringLiteral("application/x-qt-windows-mime;value=\"Clipboard Viewer Ignore\""), QByteArray()}}));
        for (int index = 0; index < 10; ++index) {
            const QString body = QStringLiteral("Candidate %1 can reschedule appointments. ").arg(index)
                + QString(600, QChar(0x4f1a));
            save(QStringLiteral("related-good-%1").arg(index), body, 80 - index * 2);
            if (index == 0) save(QStringLiteral("related-good-duplicate"), body, 79);
        }
        ClipboardItem elsewhere = plainItem(QStringLiteral("other-board-only"), QStringLiteral("cross-board candidate"));
        elsewhere.setSourceApp(QStringLiteral("SyntheticEditor"));
        other.service()->saveItemQuiet(elsewhere);
        history.loadFromSaveDirDeferred();
        other.loadFromSaveDirDeferred();
        QTRY_VERIFY(history.service()->isIndexReady() && other.service()->isIndexReady());
        QTRY_VERIFY(history.model()->rowForName(sourceId) >= 0);
        ClipboardBoardService::IndexedSourceSnapshot sourceSnapshot;
        QCOMPARE(history.service()->snapshotIndexedItem(sourceId, &sourceSnapshot),
                 ClipboardBoardService::ExternalAccessStatus::Ok);
        QCOMPARE(sourceSnapshot.meta.sourceApp, QStringLiteral("SyntheticEditor"));
        ClipboardApplication application({{"history", &history}, {"other", &other}}, &history,
            &other, std::make_unique<QuietMonitor>());
        application.setCapturePaused(true);
        auto *service = application.localWritingService();
        const auto restore = qScopeGuard([&] {
            service->setRelatedInferenceBoundaryForTest({});
            service->configure(false, false, {}, {});
            settings->setIgnoredApps(oldIgnored);
            settings->setSkipSensitive(oldSkip);
        });
        QString error;
        QVERIFY(service->configure(false, false, {}, {}, &error));
        QVERIFY(!service->isRelatedEnabled());
        QVERIFY(!service->requestRelatedItems("history", sourceId, 1));
        QCOMPARE(service->state().value("mode").toString(), QStringLiteral("related"));
        QVERIFY(!service->state().value("error").toString().isEmpty());
        settings->setIgnoredApps({QStringLiteral("BlockedEditor")});
        QTemporaryDir modelDirectory;
        QFile model(modelDirectory.filePath(QStringLiteral("synthetic.gguf")));
        QVERIFY(model.open(QIODevice::WriteOnly));
        QCOMPARE(model.write("GGUFsynthetic"), qint64(13));
        model.close();
        const QString engine = QCoreApplication::applicationFilePath();
        QVERIFY(service->configure(false, true, engine, model.fileName(), &error));
        QVERIFY(service->isRelatedEnabled() && !service->isEnabled());
        // The compatible P17a overload retains the independent related consent.
        QVERIFY(service->configure(false, engine, model.fileName(), &error));
        QVERIFY(service->isRelatedEnabled());
        QVERIFY(!service->configure(true, true, "missing-engine", "missing.gguf", &error));
        QVERIFY(service->isRelatedEnabled() && !service->isEnabled());
        LocalWritingSettingsDialog settingsDialog(service);
        auto *relatedCheckbox = settingsDialog.findChild<QCheckBox *>("localRelatedItemsEnabled");
        QVERIFY(relatedCheckbox && relatedCheckbox->isChecked());

        QJsonObject observedRequest;
        int dispatches = 0;
        bool hold = false;
        QString response = QStringLiteral("[2,1]");
        std::function<void(const QString &)> late;
        QVERIFY(service->setRelatedInferenceBoundaryForTest(
            [&](const QJsonObject &request, std::function<void(const QString &)> finish) {
                ++dispatches;
                observedRequest = request;
                if (hold) late = std::move(finish);
                else finish(response);
            }));
#ifdef MPASTE_ENABLE_QUICK_UI
        QTemporaryDir metadata;
        QuickPanelHost host(&application, nullptr, metadata.filePath("pinboards.json"));
        QVERIFY2(host.initialize(&error), qPrintable(error));
        host.selectBoard("history");
        host.showPanel();
        auto *menu = host.window()->findChild<QObject *>("itemContextMenu");
        auto *action = host.window()->findChild<QObject *>("findRelatedItemsMenuItem");
        auto *popup = host.window()->findChild<QObject *>("relatedItemsDialog");
        auto *start = host.window()->findChild<QObject *>("startRelatedItemsButton");
        QVERIFY(menu && action && popup && start);
        QVERIFY(menu->setProperty("sourceBoardId", QStringLiteral("history")));
        QVERIFY(menu->setProperty("itemId", sourceId));
        const QVariantMap target{{"boardId", QStringLiteral("history")}, {"itemId", sourceId}};
        QVERIFY(menu->setProperty("itemIds", QVariantList{target}));
        QVERIFY(menu->setProperty("contentType", int(Text)));
        QVERIFY(QMetaObject::invokeMethod(menu, "open", Qt::DirectConnection));
        QTRY_VERIFY(menu->property("opened").toBool());
        QVERIFY(action->property("visible").toBool());
        QVERIFY(menu->setProperty("contentType", int(Image)));
        QVERIFY(!action->property("visible").toBool());
        QVERIFY(menu->setProperty("contentType", int(Text)));
        QVERIFY(menu->setProperty("itemIds", QVariantList{target, target}));
        QVERIFY(!action->property("visible").toBool());
        QVERIFY(menu->setProperty("itemIds", QVariantList{target}));
        QVERIFY(QMetaObject::invokeMethod(action, "triggered", Qt::DirectConnection));
        QVERIFY(QMetaObject::invokeMethod(menu, "close", Qt::DirectConnection));
        QTRY_VERIFY(popup->property("visible").toBool());
        QCOMPARE(dispatches, 0);
        QVERIFY(!service->state().value("pending").toBool());
        QVERIFY(service->configure(false, false, engine, model.fileName(), &error));
        QTRY_VERIFY(!start->property("enabled").toBool());
        auto *disabledNotice = host.window()->findChild<QObject *>("relatedItemsDisabledNotice");
        QVERIFY(disabledNotice && disabledNotice->property("visible").toBool());
        QVERIFY(service->configure(false, true, engine, model.fileName(), &error));
        QTRY_VERIFY(start->property("enabled").toBool());
        QVERIFY(QMetaObject::invokeMethod(start, "clicked", Qt::DirectConnection));
        QTRY_COMPARE(dispatches, 1);
        QTRY_VERIFY(!service->state().value("pending").toBool());
#else
        QVERIFY(service->requestRelatedItems("history", sourceId, 2));
        QTRY_COMPARE(dispatches, 1);
        QTRY_VERIFY(!service->state().value("pending").toBool());
#endif
        QVERIFY2(service->state().value("error").toString().isEmpty(),
                 qPrintable(service->state().value("error").toString()));
        QCOMPARE(service->state().value("candidateCount").toInt(), 8);
        QVERIFY(service->state().value("skippedCount").toInt() >= 8);
        const auto user = observedRequest.value("messages").toArray().last().toObject().value("content").toString();
        const QJsonObject payload = QJsonDocument::fromJson(user.toUtf8()).object();
        QCOMPARE(payload.value("selected_text").toString(), sourceText);
        const QJsonArray offered = payload.value("candidates").toArray();
        QCOMPARE(offered.size(), 8);
        QSet<QString> excerpts;
        for (const auto &value : offered) {
            const QString excerpt = value.toObject().value("text").toString();
            QVERIFY(excerpt.toUtf8().size() <= 512);
            QVERIFY(excerpt.startsWith(QStringLiteral("Candidate ")));
            QVERIFY(!excerpts.contains(excerpt));
            excerpts.insert(excerpt);
        }
        const QVariantList results = service->state().value("relatedItems").toList();
        QCOMPARE(results.size(), 2);
        QCOMPARE(results.at(0).toMap().value("excerpt").toString(), offered.at(1).toObject().value("text").toString());
        QCOMPARE(results.at(1).toMap().value("excerpt").toString(), offered.at(0).toObject().value("text").toString());
        const QString resultId = results.first().toMap().value("itemId").toString();
        const quint64 view = service->state().value("viewGeneration").toULongLong();
        QVERIFY(service->relatedTargetCurrent(resultId, view));
        QVERIFY(!service->relatedTargetCurrent(resultId, view + 1));
        QVERIFY(!service->relatedTargetCurrent(sourceId, view));
        QVERIFY(!service->relatedTargetCurrent(QStringLiteral("other-board-only"), view));
        QVERIFY(!service->copyResult(this));
#ifdef MPASTE_ENABLE_QUICK_UI
        QTRY_VERIFY(visualItem(host.window()->contentItem(), "showRelatedItem:" + resultId));
        auto *go = visualItem(host.window()->contentItem(), "showRelatedItem:" + resultId);
        QVERIFY(QMetaObject::invokeMethod(go, "clicked", Qt::DirectConnection));
        QTRY_VERIFY(!popup->property("visible").toBool());
        QVERIFY(service->state().value("relatedItems").toList().isEmpty());
#endif
        // Strict output mapping rejects prose, foreign IDs, duplicates and fractions.
        for (const QString &invalid : {QStringLiteral("[99]"), QStringLiteral("[1,1]"),
                QStringLiteral("[1.5]"), QStringLiteral("[true]"), QStringLiteral("[1,2,3,4]"),
                QStringLiteral("```json\n[1]\n```"), QStringLiteral("[1] extra")}) {
            response = invalid;
            QVERIFY(service->requestRelatedItems("history", sourceId, 10));
            QTRY_VERIFY(!service->state().value("pending").toBool());
            QVERIFY(!service->state().value("error").toString().isEmpty());
            QVERIFY(service->state().value("relatedItems").toList().isEmpty());
        }
        response = QStringLiteral("[]");
        QVERIFY(service->requestRelatedItems("history", sourceId, 11));
        QTRY_VERIFY(!service->state().value("pending").toBool());
        QVERIFY(service->state().value("error").toString().isEmpty());
        QVERIFY(service->state().value("relatedItems").toList().isEmpty());

        // Cancel a real source-read request before delivery, then reject a held late response.
        const int beforeCancelledRead = dispatches;
        QVERIFY(service->requestRelatedItems("history", sourceId, 12));
        service->clear();
        QTest::qWait(20);
        QCOMPARE(dispatches, beforeCancelledRead);
        hold = true;
        QVERIFY(service->requestRelatedItems("history", sourceId, 13));
        QTRY_VERIFY(bool(late));
        const auto cancelledReply = std::move(late);
        late = {};
        service->clear();
        cancelledReply(QStringLiteral("[1]"));
        QTest::qWait(20);
        QVERIFY(service->state().value("relatedItems").toList().isEmpty());
        QVERIFY(!service->state().value("pending").toBool());

        QVERIFY(service->requestRelatedItems("history", sourceId, 14));
        QTRY_VERIFY(bool(late));
        const auto privacyReply = std::move(late);
        late = {};
        settings->setIgnoredApps({QStringLiteral("BlockedEditor"), QStringLiteral("SyntheticEditor")});
        QVERIFY(!service->state().value("pending").toBool());
        privacyReply(QStringLiteral("[1]"));
        QTest::qWait(20);
        QVERIFY(service->state().value("relatedItems").toList().isEmpty());
        settings->setIgnoredApps({QStringLiteral("BlockedEditor")});
        QVERIFY(service->requestRelatedItems("history", sourceId, 15));
        QTRY_VERIFY(bool(late));
        const auto sourceReply = std::move(late);
        late = {};
        QVERIFY(history.renameItem(sourceId, QStringLiteral("changed source alias"), &error));
        QVERIFY(!service->state().value("pending").toBool());
        sourceReply(QStringLiteral("[1]"));
        QTest::qWait(20);
        QVERIFY(service->state().value("relatedItems").toList().isEmpty());
        hold = false;
        response = QStringLiteral("[1]");
        QVERIFY(service->requestRelatedItems("history", sourceId, 16));
        QTRY_VERIFY(!service->state().value("pending").toBool());
        const auto fresh = service->state().value("relatedItems").toList();
        QVERIFY(!fresh.isEmpty());
        const QString changedTarget = fresh.first().toMap().value("itemId").toString();
        QVERIFY(service->relatedTargetCurrent(changedTarget, 16));
        QVERIFY(history.renameItem(changedTarget, QStringLiteral("changed target alias"), &error));
        QVERIFY(!service->relatedTargetCurrent(changedTarget, 16));
        QVERIFY(service->state().value("relatedItems").toList().isEmpty());
        QVERIFY(service->requestRelatedItems("history", sourceId, 17));
        QTRY_VERIFY(!service->state().value("pending").toBool());
        QVERIFY(service->configure(false, false, engine, model.fileName(), &error));
        QVERIFY(service->state().value("relatedItems").toList().isEmpty());
        QVERIFY(!service->relatedTargetCurrent(changedTarget, 17));
        QVERIFY(service->configure(false, true, engine, model.fileName(), &error));
        QVERIFY(!service->requestRelatedItems("history", QStringLiteral("related-unknown"), 18));
        QVERIFY(!service->requestRelatedItems("history", QStringLiteral("related-ignored"), 19));
        QVERIFY(service->requestRelatedItems("history", QStringLiteral("related-kde"), 20));
        QTRY_VERIFY(!service->state().value("pending").toBool());
        QVERIFY(!service->state().value("error").toString().isEmpty());

        const int beforeEmpty = dispatches;
        QVERIFY(service->requestRelatedItems("other", QStringLiteral("other-board-only"), 21));
        QTRY_VERIFY(!service->state().value("pending").toBool());
        QCOMPARE(dispatches, beforeEmpty);
        QCOMPARE(service->state().value("candidateCount").toInt(), 0);
        QVERIFY(service->state().value("error").toString().isEmpty());
        const QString largeId = QStringLiteral("related-over-source-budget");
        save(largeId, QString(2049, QLatin1Char('x')), 200);
        QVERIFY(service->requestRelatedItems("history", largeId, 22));
        QTRY_VERIFY(!service->state().value("pending").toBool());
        QVERIFY(service->state().value("error").toString().contains(QStringLiteral("2 KiB")));

        hold = true;
        QVERIFY(service->requestRelatedItems("history", sourceId, 23));
        QTRY_VERIFY(bool(late));
        const auto settingsReply = std::move(late);
        late = {};
        QVERIFY(service->configure(false, false, engine, model.fileName(), &error));
        settingsReply(QStringLiteral("[1]"));
        QTest::qWait(20);
        QVERIFY(service->state().value("relatedItems").toList().isEmpty());
        QVERIFY(service->configure(false, true, engine, model.fileName(), &error));
        QVERIFY(service->requestRelatedItems("history", sourceId, 24));
        QTRY_VERIFY(bool(late));
        const auto sensitivityReply = std::move(late);
        late = {};
        settings->setSkipSensitive(!oldSkip);
        QVERIFY(!service->state().value("pending").toBool());
        sensitivityReply(QStringLiteral("[1]"));
        QTest::qWait(20);
        QVERIFY(service->state().value("relatedItems").toList().isEmpty());
        settings->setSkipSensitive(oldSkip);
        QVERIFY(service->requestRelatedItems("history", sourceId, 25));
        QTRY_VERIFY(bool(late));
        const auto targetReply = std::move(late);
        late = {};
        // sourceApp-only changes participate in indexed snapshot equality.
        LocalSaver saver;
        ClipboardBoardService::IndexedSourceSnapshot targetSnapshot;
        QCOMPARE(history.service()->snapshotIndexedItem(changedTarget, &targetSnapshot),
                 ClipboardBoardService::ExternalAccessStatus::Ok);
        ClipboardItem changed = saver.loadFromFile(targetSnapshot.meta.filePath);
        changed.setSourceApp(QStringLiteral("BlockedEditor"));
        history.service()->saveItem(changed);
        QVERIFY(!history.service()->isIndexedSourceCurrent(targetSnapshot));
        QVERIFY(!service->state().value("pending").toBool());
        targetReply(QStringLiteral("[1]"));
        QTest::qWait(20);
        QVERIFY(service->state().value("relatedItems").toList().isEmpty());
        ClipboardItem pendingSource = saver.loadFromFile(history.service()->filePathForName(sourceId));
        history.service()->scheduleDeferredSave(pendingSource);
        QVERIFY(!service->requestRelatedItems("history", sourceId, 26));
        QVERIFY(!service->state().value("pending").toBool());

        // The ordinary reader retains its behavior, while the related reader
        // examines later directory entries and conservative marker values.
        QTemporaryDir rawDirectory;
        const QString rawPath = rawDirectory.filePath(QStringLiteral("synthetic.mpaste"));
        ClipboardItem raw = plainItem(QStringLiteral("synthetic"), QStringLiteral("safe saved snippet"));
        raw.setSourceApp(QStringLiteral("SyntheticEditor"));
        QVERIFY(saver.saveToFile(raw, rawPath));
        const quint64 rawOffset = saver.loadFromFileLight(rawPath).mimeDataFileOffset();
        const QString wrappedHistory = QStringLiteral("application/x-qt-windows-mime;value=\"CanIncludeInClipboardHistory\"");
        QVERIFY(replaceSyntheticMime(rawPath, {{QStringLiteral("text/plain"), QByteArrayLiteral("safe saved snippet")},
            {wrappedHistory, QByteArray::fromHex("01000000")}}));
        QCOMPARE(LocalSaver::readRelatedPlainTextBounded(rawPath, rawOffset, 512).status,
                 LocalSaver::PlainTextReadStatus::Ok);
        for (const QByteArray &marker : {QByteArray::fromHex("00000000"), QByteArray::fromHex("02000000"),
                                        QByteArray("ambiguous"), QByteArray(65, 'x')}) {
            QVERIFY(replaceSyntheticMime(rawPath, {{QStringLiteral("text/plain"), QByteArrayLiteral("safe saved snippet")},
                {QStringLiteral("application/x-synthetic-marker"), marker}, {wrappedHistory, marker}}));
            QCOMPARE(LocalSaver::readPlainTextBounded(rawPath, rawOffset, 512).status,
                     LocalSaver::PlainTextReadStatus::Ok);
            const auto rejected = LocalSaver::readRelatedPlainTextBounded(rawPath, rawOffset, 512);
            QCOMPARE(rejected.status, LocalSaver::PlainTextReadStatus::SensitiveContent);
            QVERIFY(rejected.text.isEmpty());
        }
        QFile malformed(rawPath);
        QVERIFY(malformed.open(QIODevice::ReadWrite));
        QVERIFY(malformed.resize(rawOffset) && malformed.seek(rawOffset));
        QDataStream malformedOut(&malformed);
        malformedOut << quint32(2) << QStringLiteral("text/plain") << quint32(0)
            << QByteArrayLiteral("safe saved snippet") << QStringLiteral("application/x-bad-reference")
            << quint32(50) << QByteArray();
        QVERIFY(malformed.flush());
        malformed.close();
        const auto malformedResult = LocalSaver::readRelatedPlainTextBounded(rawPath, rawOffset, 512);
        QCOMPARE(malformedResult.status, LocalSaver::PlainTextReadStatus::ReadFailed);
        QVERIFY(malformedResult.text.isEmpty());
        std::atomic_bool cancelled{true};
        QCOMPARE(LocalSaver::readRelatedPlainTextBounded(rawPath, rawOffset, 512, &cancelled).status,
                 LocalSaver::PlainTextReadStatus::Cancelled);
#ifdef MPASTE_ENABLE_QUICK_UI
        host.hidePanel();
#endif
    }

    void realRelatedItemsQuickNavigationAndCancellation() {
#if defined(Q_OS_WIN) && defined(MPASTE_ENABLE_QUICK_UI)
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QVERIFY(!RuntimeProfile::desktopIntegrationEnabled());
        const QString engine = qEnvironmentVariable("MPASTE_WRITING_CONTRACT_ENGINE");
        const QString model = qEnvironmentVariable("MPASTE_WRITING_CONTRACT_MODEL");
        if (engine.isEmpty() || model.isEmpty()
            || !QFileInfo::exists(engine) || !QFileInfo::exists(model))
            QSKIP("Explicit existing real local engine/model files were not supplied");

        const QString artifact = QDir(RuntimeProfile::rootDir()).filePath("artifacts/writing-real-related-samples.json");
        QFile output(artifact);
        QVERIFY2(output.open(QIODevice::WriteOnly), qPrintable(output.errorString()));
        QJsonObject evidence{{"engine", engine}, {"model", model}, {"stage", "setup"}};
        QJsonArray observations;
        const auto writeEvidence = qScopeGuard([&] {
            evidence.insert("samples", observations);
            const QByteArray bytes = QJsonDocument(evidence).toJson();
            if (output.write(bytes) != bytes.size() || !output.flush())
                qWarning("Could not write real related-item evidence: %s", qPrintable(output.errorString()));
        });
        ClipboardBoardSession chinese(QStringLiteral("related-real-chinese"));
        ClipboardBoardSession english(QStringLiteral("related-real-english"));
        chinese.setRetainAfterHistoryExpiry(true);
        english.setRetainAfterHistoryExpiry(true);
        const QString chineseBoardId = MPasteSettings::CLIPBOARD_CATEGORY_NAME;
        const QString englishBoardId = MPasteSettings::STAR_CATEGORY_NAME;
        struct Sample {
            QString language;
            QString boardId;
            ClipboardBoardSession *board;
            QString source;
            QString related;
            QString unrelated;
            int relatedRecency;
            int unrelatedRecency;
        };
        const QList<Sample> samples{
            {QStringLiteral("zh"), chineseBoardId, &chinese,
             QStringLiteral("周六上午去图书馆还书，顺便借一本天文学入门书。"),
             QStringLiteral("图书馆周末九点开门，归还借阅图书后可以在科学区挑选天文读物。"),
             QStringLiteral("蛋糕烤箱预热到一百八十度，烘烤三十分钟后冷却。"), 10, 20},
            {QStringLiteral("en"), englishBoardId, &english,
             QStringLiteral("The team meeting has moved to Tuesday at 10 a.m. Please send the updated invitation."),
             QStringLiteral("Update the calendar invite for our Tuesday morning team meeting and notify all attendees."),
             QStringLiteral("Water the tomato plants every morning and add compost to the soil."), 20, 10}
        };
        const QDateTime base = QDateTime::currentDateTime().addSecs(-60);
        QList<QPair<QString, QByteArray>> originals;
        for (const auto &sample : samples) {
            const QString prefix = "related-real-" + sample.language + "-";
            QList<ClipboardItem> items{
                plainItem(prefix + "source", sample.source),
                plainItem(prefix + "related", sample.related),
                plainItem(prefix + "unrelated", sample.unrelated)};
            items[0].setTime(base.addSecs(30));
            items[1].setTime(base.addSecs(sample.relatedRecency));
            items[2].setTime(base.addSecs(sample.unrelatedRecency));
            for (auto &item : items) {
                item.setSourceApp(QStringLiteral("SyntheticEditor"));
                sample.board->service()->saveItemQuiet(item);
                const QString path = sample.board->service()->filePathForName(item.getName());
                originals.append({path, fileBytes(path)});
                QVERIFY(!originals.last().second.isEmpty());
            }
            sample.board->loadFromSaveDirDeferred();
        }
        evidence.insert("stage", "indexing");
        QTRY_VERIFY(chinese.service()->isIndexReady() && english.service()->isIndexReady());
        QTRY_COMPARE(chinese.model()->rowCount(), 3);
        QTRY_COMPARE(english.model()->rowCount(), 3);
        auto backend = std::make_unique<MemoryPublisher>();
        auto *publisher = backend.get();
        ClipboardApplication application({{chineseBoardId, &chinese}, {englishBoardId, &english}},
            &chinese, &english, std::make_unique<QuietMonitor>(), nullptr, std::move(backend));
        application.setCapturePaused(true);
        auto *service = application.localWritingService();
        QVERIFY(service);
        const auto stopService = qScopeGuard([&] {
            service->clear();
            service->configure(false, false, {}, {});
            bool stopped = true;
            for (auto *process : service->findChildren<QProcess *>()) {
                if (process->state() != QProcess::NotRunning && !process->waitForFinished(3000))
                    stopped = false;
            }
            evidence.insert("serviceCleanup", QJsonObject{{"ownedProcessesStopped", stopped},
                {"state", QJsonObject::fromVariantMap(service->state())}});
        });
        QString error;
        evidence.insert("stage", "configuration");
        QVERIFY2(service->configure(false, true, engine, model, &error), qPrintable(error));
        QTemporaryDir metadata;
        QVERIFY(metadata.isValid());
        QuickPanelHost host(&application, nullptr, metadata.filePath("pinboards.json"));
        const auto hidePanel = qScopeGuard([&] { host.hidePanel(); });
        QVERIFY2(host.initialize(&error), qPrintable(error));
        host.showPanel();
        QTRY_VERIFY(host.window()->isVisible() && host.presentationVisible());
        auto *menu = host.window()->findChild<QObject *>("itemContextMenu");
        auto *action = host.window()->findChild<QObject *>("findRelatedItemsMenuItem");
        auto *popup = host.window()->findChild<QObject *>("relatedItemsDialog");
        auto *start = host.window()->findChild<QObject *>("startRelatedItemsButton");
        auto *cards = visualItem(host.window()->contentItem(), "clipList");
        QVERIFY(menu && action && popup && start && cards);
        evidence.insert("stage", "samples");
        for (const auto &sample : samples) {
            const QString prefix = "related-real-" + sample.language + "-";
            const QString sourceId = prefix + "source";
            const QString relatedId = prefix + "related";
            const QString unrelatedId = prefix + "unrelated";
            QString stage = QStringLiteral("menu");
            QElapsedTimer elapsed;
            elapsed.start();
            QJsonObject observation{{"language", sample.language}, {"boardId", sample.boardId},
                {"sourceId", sourceId}, {"source", sample.source},
                {"relatedId", relatedId}, {"related", sample.related},
                {"unrelatedId", unrelatedId}, {"unrelated", sample.unrelated},
                {"relatedTime", base.addSecs(sample.relatedRecency).toString(Qt::ISODateWithMs)},
                {"unrelatedTime", base.addSecs(sample.unrelatedRecency).toString(Qt::ISODateWithMs)}};
            const auto recordSample = qScopeGuard([&] {
                observation.insert("stage", stage);
                observation.insert("elapsedMs", elapsed.elapsed());
                observation.insert("stateAtExit", QJsonObject::fromVariantMap(service->state()));
                observations.append(observation);
            });
            host.selectBoard(sample.boardId);
            QTRY_COMPARE(host.selectedBoard(), sample.boardId);
            QTRY_COMPARE(cards->property("count").toInt(), 3);
            const int sourceRow = sample.board->model()->rowForName(sourceId);
            QVERIFY(sourceRow >= 0);
            QVERIFY(cards->setProperty("currentIndex", sourceRow));
            QTRY_COMPARE(host.resultItemId(cards->property("currentIndex").toInt()), sourceId);
            QVERIFY(menu->setProperty("sourceBoardId", sample.boardId));
            QVERIFY(menu->setProperty("itemId", sourceId));
            const QVariantMap target{{"boardId", sample.boardId}, {"itemId", sourceId}};
            QVERIFY(menu->setProperty("itemIds", QVariantList{target}));
            QVERIFY(menu->setProperty("contentType", int(Text)));
            QVERIFY(QMetaObject::invokeMethod(menu, "open", Qt::DirectConnection));
            QTRY_VERIFY(menu->property("opened").toBool());
            QVERIFY(action->property("visible").toBool() && action->property("enabled").toBool());
            QVERIFY(QMetaObject::invokeMethod(action, "triggered", Qt::DirectConnection));
            QVERIFY(QMetaObject::invokeMethod(menu, "close", Qt::DirectConnection));
            QTRY_VERIFY(popup->property("visible").toBool());
            QCOMPARE(popup->property("sourceBoardId").toString(), sample.boardId);
            QCOMPARE(popup->property("itemId").toString(), sourceId);
            QVERIFY(!service->state().value("pending").toBool());
            QVERIFY(service->state().value("relatedItems").toList().isEmpty());
            QTRY_VERIFY(start->property("enabled").toBool());
            stage = QStringLiteral("real-request");
            elapsed.restart();
            QVERIFY(QMetaObject::invokeMethod(start, "clicked", Qt::DirectConnection));
            QVERIFY(service->state().value("pending").toBool());
            QTRY_VERIFY_WITH_TIMEOUT(!service->state().value("pending").toBool(), 110000);
            observation.insert("requestElapsedMs", elapsed.elapsed());
            const QVariantMap result = host.writingResult();
            observation.insert("responseState", QJsonObject::fromVariantMap(result));
            stage = QStringLiteral("response-checks");
            QVERIFY2(result.value("error").toString().isEmpty(), qPrintable(result.value("error").toString()));
            QCOMPARE(result.value("mode").toString(), QStringLiteral("related"));
            QCOMPARE(result.value("boardId").toString(), sample.boardId);
            QCOMPARE(result.value("itemId").toString(), sourceId);
            QCOMPARE(result.value("candidateCount").toInt(), 2);
            QCOMPARE(result.value("skippedCount").toInt(), 0);
            const quint64 view = result.value("viewGeneration").toULongLong();
            QVERIFY(view > 0);
            QVERIFY(service->relatedTargetCurrent(relatedId, view));
            const QVariantList results = result.value("relatedItems").toList();
            QCOMPARE(results.size(), 1);
            QCOMPARE(results.first().toMap().value("itemId").toString(), relatedId);
            QVERIFY(results.first().toMap().value("itemId").toString() != unrelatedId);
            QVERIFY(!publisher->payload);
            stage = QStringLiteral("navigation");
            QTRY_VERIFY(visualItem(host.window()->contentItem(), "showRelatedItem:" + relatedId));
            auto *go = visualItem(host.window()->contentItem(), "showRelatedItem:" + relatedId);
            QVERIFY(go->isVisible() && go->isEnabled());
            QSignalSpy located(popup, SIGNAL(itemLocated(int)));
            QVERIFY(located.isValid());
            QVERIFY(QMetaObject::invokeMethod(go, "clicked", Qt::DirectConnection));
            QTRY_COMPARE(located.count(), 1);
            const int locatedRow = located.first().at(0).toInt();
            QVERIFY(locatedRow >= 0);
            QCOMPARE(host.resultItemId(locatedRow), relatedId);
            QTRY_VERIFY(!popup->property("visible").toBool());
            QTRY_COMPARE(host.selectedBoard(), sample.boardId);
            QTRY_COMPARE(host.resultItemId(cards->property("currentIndex").toInt()), relatedId);
            observation.insert("navigation", QJsonObject{{"boardId", host.selectedBoard()},
                {"row", locatedRow}, {"itemLocatedSignalCount", located.count()},
                {"itemId", host.resultItemId(cards->property("currentIndex").toInt())},
                {"popupVisible", popup->property("visible").toBool()}});
            QVERIFY(service->state().value("relatedItems").toList().isEmpty());
            stage = QStringLiteral("complete");
        }

        evidence.insert("stage", "cancellation-menu");
        QJsonObject cancellation;
        const auto recordCancellation = qScopeGuard([&] {
            cancellation.insert("stateAtExit", QJsonObject::fromVariantMap(service->state()));
            evidence.insert("cancellation", cancellation);
        });
        const QString cancelSourceId = QStringLiteral("related-real-en-source");
        QVERIFY(menu->setProperty("sourceBoardId", englishBoardId));
        QVERIFY(menu->setProperty("itemId", cancelSourceId));
        const QVariantMap cancelTarget{{"boardId", englishBoardId}, {"itemId", cancelSourceId}};
        QVERIFY(menu->setProperty("itemIds", QVariantList{cancelTarget}));
        QVERIFY(menu->setProperty("contentType", int(Text)));
        QVERIFY(QMetaObject::invokeMethod(menu, "open", Qt::DirectConnection));
        QTRY_VERIFY(menu->property("opened").toBool());
        QVERIFY(QMetaObject::invokeMethod(action, "triggered", Qt::DirectConnection));
        QVERIFY(QMetaObject::invokeMethod(menu, "close", Qt::DirectConnection));
        QTRY_VERIFY(popup->property("visible").toBool());
        QTRY_VERIFY(start->property("enabled").toBool());
        QSignalSpy closed(popup, SIGNAL(closed()));
        QVERIFY(closed.isValid());
        evidence.insert("stage", "cancellation-same-call-stack");
        const bool invokedStart = QMetaObject::invokeMethod(start, "clicked", Qt::DirectConnection);
        const QVariantMap queued = service->state();
        const bool invokedClose = QMetaObject::invokeMethod(popup, "close", Qt::DirectConnection);
        const QVariantMap afterClose = service->state();
        cancellation.insert("beforeClose", QJsonObject::fromVariantMap(queued));
        cancellation.insert("immediatelyAfterClose", QJsonObject::fromVariantMap(afterClose));
        cancellation.insert("closedSignalCount", closed.count());
        QVERIFY(invokedStart && invokedClose);
        QVERIFY(queued.value("pending").toBool());
        QCOMPARE(queued.value("phase").toString(), LocalWritingService::tr("Reading selected text…"));
        QCOMPARE(queued.value("candidateCount").toInt(), 0);
        QCOMPARE(closed.count(), 1);
        QVERIFY(!afterClose.value("pending").toBool());
        QVERIFY(afterClose.value("relatedItems").toList().isEmpty());
        QVERIFY(!popup->property("visible").toBool());
        cancellation.insert("stage", "source-read-queued");
        QTest::qWait(20);
        cancellation.insert("afterEventDelivery", QJsonObject::fromVariantMap(service->state()));
        QVERIFY(!service->state().value("pending").toBool());
        QVERIFY(service->state().value("relatedItems").toList().isEmpty());
        QVERIFY(!publisher->payload);
        for (const auto &original : originals)
            QCOMPARE(fileBytes(original.first), original.second);
        evidence.insert("stage", "complete");
#else
        QSKIP("The real related-item/Quick contract currently targets the Windows runtime");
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
    QList<QByteArray> arguments{QByteArrayLiteral("writing-contracts"), QByteArrayLiteral("-o"), output};
    for (const QByteArray &function : qgetenv("MPASTE_WRITING_CONTRACTS_FILTER").split(','))
        if (!function.trimmed().isEmpty()) arguments.append(function.trimmed());
    QVector<char *> argv;
    for (QByteArray &argument : arguments) argv.append(argument.data());
    return QTest::qExec(&tests, argv.size(), argv.data());
}

#include "LocalWritingContracts.moc"
