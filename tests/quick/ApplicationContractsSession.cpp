// input: Shared application fixtures and sessions, publication, capture and history lifecycle.
// output: ApplicationContracts slots for sessions, publication, capture and history lifecycle.
// pos: Isolated synthetic contracts; QTest registration stays in ApplicationContracts.h.
// update: Keep tests/quick/README.md and the relevant verification notes in sync.
#include "ApplicationContractsSupport.h"

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPanelVisibilityPolicyKeepsUnactivatedShowVisible() {
        QVERIFY(!QuickPanelVisibilityPolicy::shouldHideAfterInactive(false,false));
        QVERIFY(QuickPanelVisibilityPolicy::shouldHideAfterInactive(true,false));
        QVERIFY(!QuickPanelVisibilityPolicy::shouldHideAfterInactive(true,true));
    }

#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPanelVisibilityPolicyRejectsStaleHideFromPriorShow() {
        QVERIFY(QuickPanelVisibilityPolicy::isCurrentShowCycle(12,12));
        QVERIFY(!QuickPanelVisibilityPolicy::isCurrentShowCycle(11,12));
    }

#endif

    void ApplicationContracts::legacyHistoryVersionsReadAndRewriteToVersionSeven() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        LocalSaver saver;
        struct LegacyVersionExpectation {
            quint32 version;
            QString alias;
            bool pinned;
        };
        const QList<LegacyVersionExpectation> versions{
            {4,QString(),false},
            {5,QStringLiteral("legacy alias"),false},
            {6,QStringLiteral("legacy alias"),true}
        };

        for(const auto &expectation:versions) {
            const QString name=QStringLiteral("legacy-v%1").arg(expectation.version);
            const QString sourcePath=QDir(temporary.path()).filePath(name+QStringLiteral(".mpaste"));
            QVERIFY(writeLegacyPersistenceFixture(sourcePath,expectation.version,name,
                expectation.alias,expectation.pinned));

            ClipboardItem legacy=saver.loadFromFile(sourcePath);
            QVERIFY2(!legacy.getName().isEmpty(),qPrintable(QStringLiteral("v%1 did not load").arg(expectation.version)));
            QCOMPARE(legacy.getName(),name);
            QCOMPARE(legacy.getAlias(),expectation.alias);
            QCOMPARE(legacy.isPinned(),expectation.pinned);
            QVERIFY(legacy.getSourceApp().isEmpty());
            QCOMPARE(legacy.getText(),QStringLiteral("legacy text body"));
            QCOMPARE(legacy.getMimeData()->data(QStringLiteral("application/x-mpaste-p12")),
                     QByteArrayLiteral("legacy raw data"));

            legacy.setSourceApp(QStringLiteral("Migrated Source"));
            const QString migratedPath=QDir(temporary.path()).filePath(name+QStringLiteral("-v7.mpaste"));
            QVERIFY(saver.saveToFile(legacy,migratedPath));
            QVERIFY(LocalSaver::isCurrentFormatFile(migratedPath));

            const ClipboardItem migrated=saver.loadFromFile(migratedPath);
            QCOMPARE(migrated.getName(),name);
            QCOMPARE(migrated.getAlias(),expectation.alias);
            QCOMPARE(migrated.isPinned(),expectation.pinned);
            QCOMPARE(migrated.getSourceApp(),QStringLiteral("Migrated Source"));
            QCOMPARE(migrated.getText(),QStringLiteral("legacy text body"));
            QCOMPARE(migrated.getMimeData()->data(QStringLiteral("application/x-mpaste-p12")),
                     QByteArrayLiteral("legacy raw data"));
        }
    }

    void ApplicationContracts::startupPreservesEveryCopyWhileHistoryIndexBuilds() {
        const QString suffix=QUuid::createUuid().toString(QUuid::Id128);
        ClipboardBoardSession history(QStringLiteral("P12b-history-")+suffix);
        ClipboardBoardSession favorites(QStringLiteral("P12b-favorites-")+suffix);
        auto monitor=std::make_unique<BufferedCaptureMonitor>();
        auto *capture=monitor.get();
        ClipboardApplication application({{"history",&history},{"favorites",&favorites}},
                                         &history,&favorites,std::move(monitor));
        QSignalSpy loaded(history.service(),&ClipboardBoardService::deferredLoadCompleted);
        const QList<ClipboardItem> copies{
            sample(QStringLiteral("copy-one-")+suffix,QStringLiteral("first copied text")),
            sample(QStringLiteral("copy-two-")+suffix,QStringLiteral("second copied text")),
            sample(QStringLiteral("copy-three-")+suffix,QStringLiteral("third copied text"))
        };
        for(const auto &item:copies) capture->push(item);

        QVERIFY(!history.service()->isIndexReady());
        QCOMPARE(history.model()->rowCount(),0);
        application.loadFromSaveDir();

        QTRY_COMPARE(loaded.count(),1);
        QTRY_COMPARE(history.model()->rowCount(),copies.size());
        QCOMPARE(history.model()->itemAt(0).getName(),copies.at(2).getName());
        QCOMPARE(history.model()->itemAt(1).getName(),copies.at(1).getName());
        QCOMPARE(history.model()->itemAt(2).getName(),copies.at(0).getName());
        for(const auto &item:copies) {
            const int row=history.model()->rowForName(item.getName());
            QVERIFY(row>=0);
            QCOMPARE(history.model()->itemAt(row).getText(),item.getText());
            QTRY_VERIFY(QFileInfo::exists(history.service()->filePathForName(item.getName())));
        }
    }

    void ApplicationContracts::syntheticRenderHasReadableLatinAndChineseGlyphs() {
#ifdef Q_OS_WIN
        const QFontMetrics metrics(QApplication::font());
        QVERIFY(metrics.inFontUcs4('A'));
        QVERIFY(metrics.inFontUcs4(0x4e2d));
#else
        QSKIP("Windows synthetic typography contract");
#endif
    }

    void ApplicationContracts::hostSelectionRejectsUnavailableInvalidAndDuplicate() {
        QString error;
        QCOMPARE(selectUiHost({"app"},false,&error),QString("widgets"));
        QCOMPARE(selectUiHost({"app","--ui=quick"},true,&error),QString("quick"));
        QVERIFY(selectUiHost({"app","--ui=quick"},false,&error).isEmpty());
        QVERIFY(!error.isEmpty());
        QVERIFY(selectUiHost({"app","--ui=other"},true,&error).isEmpty());
        QVERIFY(selectUiHost({"app","--ui=widgets","--ui=quick"},true,&error).isEmpty());
        QVERIFY(selectUiHost({"app","--ui"},true,&error).isEmpty());
    }

    void ApplicationContracts::sharedSessionIdentityLifetimeAndPendingMetadata() {
        auto *board=new ClipboardBoardSession("P02-contract");
        QPointer<ClipboardBoardModel> model=board->model();
        QPointer<ClipboardBoardService> service=board->service();
        QVERIFY(board->appendLoaded(sample("a","first")));
        QVERIFY(!board->appendLoaded(sample("a","duplicate-name")));
        QVERIFY(board->appendLoaded(sample("b","second")));
        QCOMPARE(board->resolve("a").getText(),QString("first"));
        auto updated=board->resolve("a"); updated.setAlias("new-alias"); updated.setPinned(true);
        board->model()->updateItem(0,updated);
        board->applyPending("a",sample("a","first"));
        QCOMPARE(board->resolve("a").getAlias(),QString("new-alias"));
        QVERIFY(board->resolve("a").isPinned());
        board->model()->removeItemAt(0);
        board->applyPending("a",sample("a","late"));
        QVERIFY(board->resolve("a").getName().isEmpty());
        QCOMPARE(board->model()->rowCount(),1);
        delete board; QVERIFY(model.isNull()); QVERIFY(service.isNull());
    }

    void ApplicationContracts::widgetsBindsSharedSessionAndAppliesServiceCompletionOnce() {
        ScrollItemsWidget view("P02-widget-contract","#456789");
        auto *session=qobject_cast<ClipboardBoardSession*>(view.boardModel()->parent());
        QVERIFY(session);
        QCOMPARE(view.boardServiceRef(),session->service());
        QVERIFY(session->appendLoaded(sample("widget-a","before")));
        QSignalSpy changes(session->model(),&QAbstractItemModel::dataChanged);
        const auto completed=sample("widget-a","after");
        QVERIFY(QMetaObject::invokeMethod(session->service(),"pendingItemReady",Qt::DirectConnection,
            Q_ARG(QString,QString("widget-a")),Q_ARG(ClipboardItem,completed)));
        QCOMPARE(session->resolve("widget-a").getText(),QString("after"));
        QCOMPARE(changes.count(),1);
    }

    void ApplicationContracts::applicationUsesStableIdsAndRetainsMimeWithoutAWindow() {
        ClipboardBoardSession history("P02-app-history"),favorites("P02-app-favorites");
        QVERIFY(history.appendLoaded(sample("a","original")));
        QVERIFY(history.appendLoaded(sample("b","other")));
        const auto windowCount=QApplication::topLevelWidgets().size();
        ClipboardApplication application({{"history",&history},{"favorites",&favorites}},&history,&favorites);
        QCOMPARE(QApplication::topLevelWidgets().size(),windowCount);
        history.model()->moveItemToFront(1);
        auto item=application.resolveItem("history","a");
        QCOMPARE(item.getText(),QString("original"));
        QCOMPARE(item.getMimeData()->data("application/x-p02"),QByteArray("original-mime"));
        QVERIFY(application.resolveItem("missing","a").getName().isEmpty());
        QSignalSpy failed(&application,&ClipboardApplication::publicationFailed);
        bool published=false;
        QVERIFY(!application.requestItemClipboard("history","deleted",false,0,this,[&] { published=true; }));
        QVERIFY(application.requestItemClipboard("history","a",false,0,this,[&] { published=true; }));
        QTRY_COMPARE(failed.count(),1);
        QVERIFY(!published);
        QCOMPARE(history.model()->itemAt(0).getName(),QString("b"));
        history.model()->removeItemAt(1);
        QVERIFY(application.resolveItem("history","a").getName().isEmpty());
    }

    void ApplicationContracts::originalPublicationKeepsExactSource_data() {
        QTest::addColumn<QString>("state");
        QTest::addColumn<quint32>("version");
        for (const auto *state : {"missing", "corrupt", "no-origin", "resident"})
            QTest::newRow(state) << QString::fromLatin1(state) << quint32(7);
        for (quint32 version = 4; version <= 7; ++version)
            QTest::newRow(qPrintable(QStringLiteral("v%1-offset").arg(version)))
                << QStringLiteral("offset") << version;
    }

    void ApplicationContracts::originalPublicationKeepsExactSource() {
#ifdef Q_OS_WIN
        QFETCH(QString, state);
        QFETCH(quint32, version);
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QCOMPARE(QDir::cleanPath(MPasteSettings::getInst()->getSaveDir()),
            QDir::cleanPath(RuntimeProfile::dataDir()));
        class Monitor final : public ClipboardMonitor {
        public:
            void primeCurrentClipboard() override {}
            void disconnectMonitor() override {}
            void connectMonitor() override {}
            void setSelfPasteGuardFromMimeData(const QMimeData *) override {}
        };
        class Publisher final : public ClipboardPasteController::PublicationBackend {
        public:
            int calls = 0;
            quint32 sequence = 1;
            std::unique_ptr<QMimeData> payload;
            bool enabled() const override { return true; }
            WId foreground() const override { return WId(111); }
            WindowsPasteSession::Target identify(WId window) const override {
                return {quintptr(window), 71U, 8U};
            }
            quint32 clipboardSequence() const override { return sequence; }
            bool escapePressed() const override { return false; }
            bool publish(QMimeData *data) override {
                ++calls;
                payload.reset(data);
                ++sequence;
                return true;
            }
        };
        const auto readFile = [](const QString &path) {
            QFile file(path);
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
        };
        const QString token = QUuid::createUuid().toString(QUuid::Id128);
        const QString itemId = QStringLiteral("p08c-") + token;
        const QString boardId = QStringLiteral("origin");
        ClipboardBoardSession history(QStringLiteral("P08c-history-") + token);
        ClipboardBoardSession favorites(QStringLiteral("P08c-favorites-") + token);
        QMimeData sourceMime;
        sourceMime.setText(QStringLiteral("P08c original plain text"));
        if (state == "resident") {
            sourceMime.setHtml(QStringLiteral("<p><b>P08c</b> original plain text</p>"));
            sourceMime.setData(QStringLiteral("application/x-p08c-original"),
                QByteArrayLiteral("resident raw\0binary"));
        } else if (state == "offset") {
            sourceMime.setData(QStringLiteral("application/x-p08c-original"),
                QByteArrayLiteral("version seven raw payload"));
        }
        ClipboardItem original(QPixmap(), &sourceMime);
        original.setName(itemId);
        QString expectedText = sourceMime.text();
        auto expectedPayloads = exactMimePayloads(original);
        LocalSaver saver;
        const QString sourcePath = history.service()->filePathForName(itemId);
        QVERIFY(QDir().mkpath(QFileInfo(sourcePath).absolutePath()));
        if (version < 7) {
            QVERIFY(writeLegacyPersistenceFixture(sourcePath, version,
                QStringLiteral("legacy-header-name"), QStringLiteral("legacy alias"), true));
            expectedText = QStringLiteral("legacy text body");
            expectedPayloads = {{QStringLiteral("text/plain"), QByteArrayLiteral("legacy text body")},
                {QStringLiteral("application/x-mpaste-p12"), QByteArrayLiteral("legacy raw data")}};
        } else {
            QVERIFY(saver.saveToFile(original, sourcePath));
        }
        const QByteArray originalFileBytes = readFile(sourcePath);
        QVERIFY(!originalFileBytes.isEmpty());
        ClipboardItem source;
        if (state == "resident") source = original;
        else if (state == "no-origin") source = saver.loadFromRawDataLight(originalFileBytes, {});
        else source = saver.loadFromFileLight(sourcePath);
        QCOMPARE(source.getName(), itemId);
        QCOMPARE(source.isMimeDataLoaded(), state == "resident");
        if (state != "resident") QCOMPARE(source.getContentType(), Text);
        const QString expectedPath = state == "resident" || state == "no-origin" ? QString() : sourcePath;
        QCOMPARE(source.sourceFilePath(), expectedPath);
        const QByteArray sourceFingerprint = source.fingerprint();
        if (state == "offset") {
            const quint64 oldOffset = source.mimeDataFileOffset();
            if (version < 7) {
                QVERIFY(writeLegacyPersistenceFixture(sourcePath, version,
                    QStringLiteral("rewritten-header-") + QString(180, QLatin1Char('h')),
                    QStringLiteral("longer alias ") + QString(120, QLatin1Char('a')), true));
            } else {
                original.setAlias(QStringLiteral("longer alias ") + QString(180, QLatin1Char('a')));
                QVERIFY(saver.saveToFile(original, sourcePath));
            }
            const auto rewritten = saver.loadFromFileLight(sourcePath);
            QCOMPARE(rewritten.getName(), itemId);
            QVERIFY(rewritten.mimeDataFileOffset() != oldOffset);
            QCOMPARE(source.mimeDataFileOffset(), oldOffset);
        } else if (state == "missing") {
            QVERIFY(QFile::remove(sourcePath));
        } else if (state == "corrupt") {
            QFile damaged(sourcePath);
            QVERIFY(damaged.open(QIODevice::WriteOnly | QIODevice::Truncate));
            const QByteArray invalid = QByteArrayLiteral("P08c truncated source");
            QCOMPARE(damaged.write(invalid), qint64(invalid.size()));
            damaged.close();
        }
        QVERIFY(history.appendLoaded(sample("sentinel", "P08c before source")));
        QVERIFY(history.appendLoaded(source));
        QVERIFY(history.appendLoaded(sample("tail", "P08c after source")));
        const QStringList originalOrder = history.itemNamesInOrder();
        const int sourceRow = history.model()->rowForName(itemId);
        QVERIFY(sourceRow >= 0);

        const QString starredPath = QDir(RuntimeProfile::dataDir()).filePath("Stared/" + itemId + ".mpaste");
        const QString clipboardPath = QDir(RuntimeProfile::dataDir()).filePath("Clipboard/" + itemId + ".mpaste");
        QVERIFY(!QFileInfo::exists(starredPath) && !QFileInfo::exists(clipboardPath));
        const auto removeDecoys = qScopeGuard([&] { QFile::remove(starredPath); QFile::remove(clipboardPath); });
        QVERIFY(QDir().mkpath(QFileInfo(starredPath).absolutePath()));
        QVERIFY(QDir().mkpath(QFileInfo(clipboardPath).absolutePath()));
        const auto starredDecoy = sample(itemId, "P08c unrelated starred payload");
        const auto clipboardDecoy = sample(itemId, "P08c unrelated clipboard payload");
        QVERIFY(saver.saveToFile(starredDecoy, starredPath));
        QVERIFY(saver.saveToFile(clipboardDecoy, clipboardPath));
        QCOMPARE(saver.loadFromFile(starredPath).getNormalizedText(), starredDecoy.getNormalizedText());
        QCOMPARE(saver.loadFromFile(clipboardPath).getNormalizedText(), clipboardDecoy.getNormalizedText());
        const QByteArray starredBytes = readFile(starredPath);
        const QByteArray clipboardBytes = readFile(clipboardPath);
        QVERIFY(!starredBytes.isEmpty() && !clipboardBytes.isEmpty());
        QByteArray expectedSourceBytes = readFile(sourcePath);
        bool expectedSourceExists = QFileInfo::exists(sourcePath);
        auto backend = std::make_unique<Publisher>();
        auto *publisher = backend.get();
        QObject requestContext;
        int published = 0;
        const auto windowCount = QApplication::topLevelWidgets().size();
        ClipboardApplication application({{boardId, &history}, {"favorites", &favorites}}, &history,
            &favorites, std::make_unique<Monitor>(), nullptr, std::move(backend));
        QCOMPARE(QApplication::topLevelWidgets().size(), windowCount);
        QSignalSpy failed(&application, &ClipboardApplication::publicationFailed);
        const bool rejected = state == "missing" || state == "corrupt" || state == "no-origin";
        QVERIFY(application.requestItemClipboard(boardId, itemId, false, 0, &requestContext,
            [&] { ++published; }));
        if (rejected) {
            QTRY_COMPARE(failed.count(), 1);
            QCOMPARE(published, 0);
            QCOMPARE(publisher->calls, 0);
            QVERIFY(!publisher->payload);
            QCOMPARE(history.itemNamesInOrder(), originalOrder);
            QCOMPARE(history.model()->rowForName(itemId), sourceRow);
            const auto afterFailure = history.model()->itemAt(sourceRow);
            QCOMPARE(afterFailure.getName(), itemId);
            QCOMPARE(afterFailure.sourceFilePath(), expectedPath);
            QCOMPARE(afterFailure.fingerprint(), sourceFingerprint);
            QVERIFY(!afterFailure.isMimeDataLoaded());
            QCOMPARE(QFileInfo::exists(sourcePath), expectedSourceExists);
            QCOMPARE(readFile(sourcePath), expectedSourceBytes);
            QCOMPARE(readFile(starredPath), starredBytes);
            QCOMPARE(readFile(clipboardPath), clipboardBytes);
            if (state != "no-origin") {
                QFile restored(sourcePath);
                QVERIFY(restored.open(QIODevice::WriteOnly | QIODevice::Truncate));
                QCOMPARE(restored.write(originalFileBytes), qint64(originalFileBytes.size()));
                restored.close();
                expectedSourceBytes = originalFileBytes;
                expectedSourceExists = true;
                QVERIFY(application.requestItemClipboard(boardId, itemId, false, 0, &requestContext,
                    [&] { ++published; }));
                QTRY_COMPARE(published, 1);
            }
        } else {
            QTRY_COMPARE(published, 1);
        }
        QCoreApplication::processEvents();
        QCOMPARE(failed.count(), rejected ? 1 : 0);
        if (state == "no-origin") {
            QCOMPARE(published, 0);
            QCOMPARE(publisher->calls, 0);
        } else {
            QCOMPARE(published, 1);
            QCOMPARE(publisher->calls, 1);
            QVERIFY(publisher->payload);
            QCOMPARE(publisher->payload->text(), expectedText);
            for (auto format = expectedPayloads.cbegin(); format != expectedPayloads.cend(); ++format) {
                QVERIFY(publisher->payload->hasFormat(format.key()));
                QCOMPARE(publisher->payload->data(format.key()), format.value());
            }
            QVERIFY(!publisher->payload->hasFormat(QStringLiteral("application/x-p02")));
        }
        QCOMPARE(history.itemNamesInOrder(), originalOrder);
        QCOMPARE(history.model()->rowForName(itemId), sourceRow);
        const auto afterRequest = history.model()->itemAt(sourceRow);
        QCOMPARE(afterRequest.getName(), itemId);
        QCOMPARE(afterRequest.sourceFilePath(), expectedPath);
        QCOMPARE(afterRequest.fingerprint(), sourceFingerprint);
        QCOMPARE(afterRequest.isMimeDataLoaded(), state == "resident");
        QCOMPARE(QFileInfo::exists(sourcePath), expectedSourceExists);
        QCOMPARE(readFile(sourcePath), expectedSourceBytes);
        QCOMPARE(readFile(starredPath), starredBytes);
        QCOMPARE(readFile(clipboardPath), clipboardBytes);
        QCOMPARE(QApplication::topLevelWidgets().size(), windowCount);
#else
        QSKIP("Uses the Windows controller's in-memory publication boundary.");
#endif
    }

    void ApplicationContracts::pasteStackKeepsIndependentSnapshotsAndRestoresConsumedOrder() {
        ClipboardBoardSession history("P09-stack-history"),favorites("P09-stack-favorites");
        QVERIFY(history.appendLoaded(sample("a","first stack item")));
        QVERIFY(history.appendLoaded(sample("b","second stack item")));
        ClipboardApplication application({{"history",&history},{"favorites",&favorites}},&history,&favorites);
        auto *stack=application.pasteStack();
        QVERIFY(stack);
        QCOMPARE(application.addToPasteStack("history",{"a","b","a"}),3);
        QCOMPARE(stack->count(),3);

        const QString firstEntry=stack->entryIdAt(0);
        const QString secondEntry=stack->entryIdAt(1);
        const QString repeatedEntry=stack->entryIdAt(2);
        QVERIFY(!firstEntry.isEmpty());
        QVERIFY(firstEntry!=repeatedEntry);
        QVERIFY(stack->moveEntry(0,2));
        QCOMPARE(stack->entryIdAt(0),secondEntry);
        QVERIFY(stack->consumeEntry(secondEntry));
        QVERIFY(stack->canUndo());
        QVERIFY(stack->undoLastConsume());
        QVERIFY(!stack->canUndo());
        QCOMPARE(stack->entryIdAt(0),secondEntry);

        stack->reverseOrder();
        QCOMPARE(stack->entryIdAt(0),firstEntry);
        QCOMPARE(stack->entryIdAt(2),secondEntry);
        int sourceRow=-1;
        for(int row=0;row<history.model()->rowCount();++row) {
            if(history.model()->itemAt(row).getName()=="a") { sourceRow=row; break; }
        }
        QVERIFY(sourceRow>=0);
        history.model()->removeItemAt(sourceRow);
        QVERIFY(application.resolveItem("history","a").getName().isEmpty());
        QCOMPARE(stack->itemForEntryId(repeatedEntry).getMimeData()->text(),QString("first stack item"));
        QCOMPARE(stack->itemForEntryId(firstEntry).getMimeData()->text(),QString("first stack item"));
    }

    void ApplicationContracts::pasteStackDragConsumesOnlyAnAcceptedCopyAndCanBeUndone() {
        ClipboardBoardSession history("P09c-drag-history");
        QMimeData source;
        source.setText(QStringLiteral("队列拖出"));
        source.setHtml(QStringLiteral("<b>队列拖出</b>"));
        source.setData("application/x-mypaste-drag", QByteArray("stack-original"));
        ClipboardItem item(QPixmap(), &source);
        item.setName("stack-drag");
        QVERIFY(history.appendLoaded(item));
        ClipboardApplication application({{"history", &history}}, &history, nullptr);
        QCOMPARE(application.addToPasteStack("history", {"stack-drag", "stack-drag"}), 2);
        auto *stack = application.pasteStack();
        const QString first = stack->entryIdAt(0);
        const QString second = stack->entryIdAt(1);
        QVERIFY(first != second);
        const auto mime = application.beginPasteStackEntryDrag(first);
        QVERIFY(mime);
        QCOMPARE(mime->text(), source.text());
        QCOMPARE(mime->html(), source.html());
        QCOMPARE(mime->data("application/x-mypaste-drag"), QByteArray("stack-original"));
        QVERIFY(!application.beginPasteStackEntryDrag(second));
        QVERIFY(!application.finishPasteStackEntryDrag(second, Qt::CopyAction));
        QVERIFY(!application.finishPasteStackEntryDrag(first, Qt::IgnoreAction));
        QCOMPARE(stack->count(), 2);
        QVERIFY(!stack->canUndo());
        QVERIFY(application.beginPasteStackEntryDrag(second));
        QVERIFY(application.finishPasteStackEntryDrag(second, Qt::CopyAction));
        QCOMPARE(stack->count(), 1);
        QCOMPARE(stack->entryIdAt(0), first);
        QVERIFY(stack->undoLastConsume());
        QCOMPARE(stack->entryIdAt(1), second);
        QCOMPARE(history.model()->rowCount(), 1);
    }

    void ApplicationContracts::pasteStackCollectsOnlyOptedInLiveCopies() {
        ClipboardBoardSession history("P09b-history"), favorites("P09b-favorites");
        const ClipboardItem first = sample("live-a", "first copy");
        const ClipboardItem second = sample("live-b", "second copy");
        QVERIFY(history.appendLoaded(first));
        auto monitor = std::make_unique<InitialCaptureMonitor>();
        auto *captures = monitor.get();
        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}},
                                         &history, &favorites, std::move(monitor));
        auto *stack = application.pasteStack();
        QSignalSpy collectingChanged(&application, &ClipboardApplication::pasteStackCollectingChanged);
        emit captures->clipboardCopyCaptured(first, 0);
        QCOMPARE(stack->count(), 0);
        QCOMPARE(application.addToPasteStack("history", {"live-a"}), 1);
        application.setPasteStackCollecting(true);
        captures->primeCurrentClipboard();
        emit captures->clipboardCopyCaptured(first, 0);
        emit captures->clipboardCopyCaptured(second, 0);
        QCOMPARE(stack->count(), 3);
        const QString mime = QStringLiteral("application/x-mypaste-deferred");
        emit captures->clipboardMimeCompleted("live-a", {{mime, "extra"}});
        QVERIFY(!stack->itemForEntryId(stack->entryIdAt(0)).getMimeData()->hasFormat(mime));
        QCOMPARE(stack->itemForEntryId(stack->entryIdAt(1)).getMimeData()->data(mime), QByteArray("extra"));
        QCOMPARE(stack->itemForEntryId(stack->entryIdAt(2)).getText(), QString("second copy"));
        application.setPasteStackCollecting(false);
        emit captures->clipboardCopyCaptured(second, 0);
        QCOMPARE(stack->count(), 3);
        application.setPasteStackCollecting(true);
        application.clearPasteStack();
        QVERIFY(!application.isPasteStackCollecting());
        QCOMPARE(stack->count(), 0);
        QCOMPARE(collectingChanged.count(), 4);
    }

    void ApplicationContracts::recognizesStandaloneHexColorsWithoutChangingTextMime() {
        for (const QString &text : {QString("#1A2B3C"), QString("  1a2b3c  "), QString("#123456")}) {
            QMimeData mime;
            mime.setText(text);
            const ClipboardItem item(QPixmap(), &mime);
            const ClipboardItem light = ClipboardItem::createLightweight(QPixmap(), &mime);
            QCOMPARE(item.getContentType(), Color);
            QCOMPARE(light.getColor(), QColor(text.trimmed().startsWith('#') ? text.trimmed() : "#"+text.trimmed()));
            const std::unique_ptr<QMimeData> exported(ClipboardExportService::buildMimeData(item));
            QVERIFY(exported);
            QCOMPARE(exported->text(), text);
            QVERIFY(!exported->hasColor());
        }
        for (const QString &text : {QString("123456"), QString("#FFF"), QString("rgb(1,2,3)"), QString("color #1A2B3C")}) {
            QMimeData mime;
            mime.setText(text);
            QCOMPARE(ClipboardItem(QPixmap(), &mime).getContentType(), Text);
        }
    }

    void ApplicationContracts::applicationCreatesOwnedSessionForNewBoardId() {
        ClipboardBoardSession history("P07a-owned-history"),favorites("P07a-owned-favorites");
        QPointer<ClipboardBoardSession> historyGuard=&history,favoritesGuard=&favorites;
        QPointer<ClipboardBoardSession> created;
        QPointer<ClipboardBoardModel> model;
        QPointer<ClipboardBoardService> service;
        const QString boardId="79f9a2cf-4642-45d5-9e72-ed29d4f4c20a";
        {
            ClipboardApplication application({{"history",&history},{"favorites",&favorites}},&history,&favorites);
            created=application.createBoardSession(boardId);
            QVERIFY(created);
            QCOMPARE(created->parent(),&application);
            QCOMPARE(application.board(boardId),created.data());
            QVERIFY(application.boardIds().contains(boardId));
            QCOMPARE(created->getCategory(),boardId);
            QCOMPARE(application.board("history"),&history);
            QCOMPARE(application.board("favorites"),&favorites);
            QVERIFY(!history.parent()); QVERIFY(!favorites.parent());
            model=created->model(); service=created->service();
            QVERIFY(created->appendLoaded(sample("stable-a","custom original")));
            QVERIFY(created->appendLoaded(sample("stable-b","custom second")));
            created->model()->moveItemToFront(1);
            auto resolved=application.resolveItem(boardId,"stable-a");
            QCOMPARE(resolved.getText(),QString("custom original"));
            QCOMPARE(resolved.getMimeData()->data("application/x-p02"),QByteArray("original-mime"));
            QSignalSpy paste(&application,&ClipboardApplication::pasteRequested);
            emit created->doubleClicked(resolved);
            QCOMPARE(paste.count(),1);
            QCOMPARE(qvariant_cast<ClipboardItem>(paste.at(0).at(0)).getName(),QString("stable-a"));
            QCOMPARE(paste.at(0).at(1).toBool(),false);
            QCOMPARE(qvariant_cast<ClipboardBoardSession*>(paste.at(0).at(2)),created.data());
            QSignalSpy counts(&application,&ClipboardApplication::boardItemCountChanged);
            emit created->itemCountChanged(2);
            QCOMPARE(counts.count(),1);
            QCOMPARE(counts.at(0).at(0).toString(),boardId);
            QCOMPARE(counts.at(0).at(1).toInt(),2);
        }
        QVERIFY(created.isNull()); QVERIFY(model.isNull()); QVERIFY(service.isNull());
        QVERIFY(historyGuard); QVERIFY(favoritesGuard);
        QVERIFY(history.appendLoaded(sample("still-alive","external ownership retained")));
    }

    void ApplicationContracts::applicationRejectsDuplicateDynamicBoardIds() {
        ClipboardBoardSession history("P07a-reject-history"),favorites("P07a-reject-favorites");
        const QString existingId="13d3752b-0e0c-4c0c-b27b-91a81c98b083";
        ClipboardBoardSession existing(existingId);
        ClipboardApplication application({{"history",&history},{"favorites",&favorites},{existingId,&existing}},&history,&favorites);
        const QString boardId="79f9a2cf-4642-45d5-9e72-ed29d4f4c20a";
        auto *created=application.createBoardSession(boardId);
        QVERIFY(created);
        QVERIFY(!application.createBoardSession(boardId));
        QVERIFY(!application.createBoardSession(existingId));
        const QStringList invalidIds={QString(),"history","favorites","../escape","not-a-uuid",
            "00000000-0000-0000-0000-000000000000","{8be3a2cf-4642-45d5-9e72-ed29d4f4c20a}",
            "8BE3A2CF-4642-45D5-9E72-ED29D4F4C20A","8be3a2cf464245d59e72ed29d4f4c20a",
            " 8be3a2cf-4642-45d5-9e72-ed29d4f4c20a"};
        for(const auto &id:invalidIds) QVERIFY2(!application.createBoardSession(id),qPrintable(id));
        QCOMPARE(application.boardIds().size(),4);
        QCOMPARE(application.board(boardId),created);
        QCOMPARE(application.board(existingId),&existing);
        QCOMPARE(application.board("history"),&history);
        QCOMPARE(application.board("favorites"),&favorites);
        QVERIFY(!existing.parent());
        delete created;
        QVERIFY(!application.board(boardId));
        QVERIFY(application.createBoardSession(boardId));
    }

    void ApplicationContracts::applicationLoadsRegisteredCustomBoardFromItsOwnCategoryDirectory() {
        const auto suffix=QUuid::createUuid().toString(QUuid::Id128);
        const auto boardId=QUuid::createUuid().toString(QUuid::WithoutBraces);
        const auto secondId=QUuid::createUuid().toString(QUuid::WithoutBraces);
        ClipboardBoardSession history("P07a-load-history-"+suffix),favorites("P07a-load-favorites-"+suffix);
        history.service()->saveItemQuiet(sample("shared-id","history only"));
        favorites.service()->saveItemQuiet(sample("shared-id","favorites only"));
        {
            ClipboardBoardService saved(boardId),secondSaved(secondId);
            saved.saveItemQuiet(sample("shared-id","custom board only"));
            secondSaved.saveItemQuiet(sample("shared-id","second custom board only"));
            QVERIFY(QFileInfo::exists(saved.filePathForName("shared-id")));
            QVERIFY(QFileInfo::exists(secondSaved.filePathForName("shared-id")));
        }
        ClipboardApplication application({{"history",&history},{"favorites",&favorites}},&history,&favorites);
        auto *custom=application.createBoardSession(boardId);
        auto *second=application.createBoardSession(secondId);
        QVERIFY(custom); QVERIFY(second);
        QCOMPARE(custom->getCategory(),boardId);
        QCOMPARE(custom->service()->saveDir(),QDir::cleanPath(QDir(MPasteSettings::getInst()->getSaveDir()).filePath(boardId)));
        QCOMPARE(custom->model()->rowCount(),0);
        QCOMPARE(second->model()->rowCount(),0);
        QSignalSpy customLoaded(custom->service(),&ClipboardBoardService::deferredLoadCompleted);
        QSignalSpy secondLoaded(second->service(),&ClipboardBoardService::deferredLoadCompleted);
        QSignalSpy historyLoaded(history.service(),&ClipboardBoardService::deferredLoadCompleted);
        QSignalSpy favoritesLoaded(favorites.service(),&ClipboardBoardService::deferredLoadCompleted);
        QSignalSpy countChanges(&application,&ClipboardApplication::boardItemCountChanged);
        application.loadFromSaveDir();
        QTRY_COMPARE(customLoaded.count(),1);
        QTRY_COMPARE(secondLoaded.count(),1);
        QTRY_COMPARE(historyLoaded.count(),1);
        QTRY_COMPARE(favoritesLoaded.count(),1);
        QCOMPARE(custom->model()->rowCount(),1);
        QCOMPARE(second->model()->rowCount(),1);
        QCOMPARE(history.model()->rowCount(),1);
        QCOMPARE(favorites.model()->rowCount(),1);
        auto restored=application.resolveItem(boardId,"shared-id");
        restored.ensureMimeDataLoaded();
        QCOMPARE(restored.getText(),QString("custom board only"));
        QCOMPARE(restored.getMimeData()->data("application/x-p02"),QByteArray("original-mime"));
        for(const auto &expected:{qMakePair(secondId,QString("second custom board only")),
                qMakePair(QString("history"),QString("history only")),
                qMakePair(QString("favorites"),QString("favorites only"))}) {
            auto item=application.resolveItem(expected.first,"shared-id");
            item.ensureMimeDataLoaded();
            QCOMPARE(item.getText(),expected.second);
        }
        bool customCountForwarded=false;
        for(const auto &change:countChanges)
            if(change.at(0).toString()==boardId && change.at(1).toInt()==1) customCountForwarded=true;
        QVERIFY(customCountForwarded);
    }

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickHostRestoresCustomBoardOrderAndSelectsCreatedBoard() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString path=QDir(temporary.path()).filePath("pinboards.json");
        const QList<QuickBoardMetadata> persisted{
            {"AAAAAAAA-AAAA-4AAA-8AAA-AAAAAAAAAAAA",QStringLiteral("工作"),"#518FC8"},
            {"BBBBBBBB-BBBB-4BBB-8BBB-BBBBBBBBBBBB",QStringLiteral("稍后阅读"),"#69A77A"}};
        QuickBoardMetadataStore store(path);
        QString error;
        QVERIFY2(store.save(persisted,&error),qPrintable(error));

        ClipboardBoardSession history("Clipboard"),favorites("Stared");
        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites}},&history,&favorites);
        QuickPanelHost host(&application,nullptr,path);
        QCOMPARE(host.property("boardPalette").toStringList(),QuickBoardMetadataStore::colorPalette());
        QCOMPARE(host.selectedBoard(),QString("Clipboard"));
        const QString firstId="aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa";
        const QString secondId="bbbbbbbb-bbbb-4bbb-8bbb-bbbbbbbbbbbb";
        QVERIFY(application.board(firstId));
        QVERIFY(application.board(secondId));
        const auto restored=host.navigationBoards();
        QCOMPARE(restored.size(),4);
        QCOMPARE(restored.at(0).toMap().value("boardId").toString(),QString("Clipboard"));
        QCOMPARE(restored.at(1).toMap().value("boardId").toString(),QString("Stared"));
        QCOMPARE(restored.at(2).toMap(),QVariantMap({{"boardId",firstId},{"title",QStringLiteral("工作")},
            {"kind","board"},{"color","#518FC8"}}));
        QCOMPARE(restored.at(3).toMap(),QVariantMap({{"boardId",secondId},{"title",QStringLiteral("稍后阅读")},
            {"kind","board"},{"color","#69A77A"}}));

        QSignalSpy navigationChanged(&host,&QuickPanelHost::navigationBoardsChanged);
        QVERIFY(host.createBoard(QStringLiteral("研究资料"),QStringLiteral("#8071BD")));
        QCOMPARE(navigationChanged.count(),1);
        QCOMPARE(host.status(),QString());
        const auto navigation=host.navigationBoards();
        QCOMPARE(navigation.size(),5);
        const auto created=navigation.constLast().toMap();
        const QString createdId=created.value("boardId").toString();
        QCOMPARE(created.value("title").toString(),QStringLiteral("研究资料"));
        QCOMPARE(created.value("color").toString(),QString("#8071BD"));
        const QUuid createdUuid(createdId);
        QVERIFY(!createdUuid.isNull());
        QCOMPARE(createdUuid.toString(QUuid::WithoutBraces).toLower(),createdId);
        QCOMPARE(host.selectedBoard(),createdId);
        auto *createdSession=application.board(createdId);
        QVERIFY(createdSession);
        QVERIFY(createdSession->appendLoaded(sample("created-item","created board body")));
        QCOMPARE(host.displayModel()->rowCount(),1);
        QCOMPARE(host.displayModel()->index(0,0).data(ClipboardQuickModel::PreviewTextRole).toString(),
            QString("created board body"));

        QList<QuickBoardMetadata> saved;
        QVERIFY2(store.load(&saved,&error),qPrintable(error));
        QCOMPARE(saved.size(),3);
        QCOMPARE(saved.at(0).id,persisted.at(0).id);
        QCOMPARE(saved.at(1).id,persisted.at(1).id);
        QCOMPARE(saved.at(2).id,createdId);
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickHostSaveFailureKeepsNavigationAndSelectionUnchanged() {
        {
            QTemporaryDir rejectedTemporary;
            QVERIFY(rejectedTemporary.isValid());
            const QString rejectedPath=QDir(rejectedTemporary.path()).filePath("pinboards.json");
            const QByteArray rejectedBytes=QByteArrayLiteral("{not-json");
            QFile rejectedFile(rejectedPath);
            QVERIFY(rejectedFile.open(QIODevice::WriteOnly));
            QCOMPARE(rejectedFile.write(rejectedBytes),rejectedBytes.size());
            rejectedFile.close();
            ClipboardBoardSession rejectedHistory("Clipboard"),rejectedFavorites("Stared");
            ClipboardApplication rejectedApplication({{"Clipboard",&rejectedHistory},{"Stared",&rejectedFavorites}},
                &rejectedHistory,&rejectedFavorites);
            QuickPanelHost rejectedHost(&rejectedApplication,nullptr,rejectedPath);
            const auto rejectedNavigation=rejectedHost.navigationBoards();
            const auto rejectedSessions=rejectedApplication.boardIds();
            QVERIFY(!rejectedHost.status().isEmpty());
            QVERIFY(!rejectedHost.createBoard(QStringLiteral("不能覆盖损坏数据"),QStringLiteral("#E96766")));
            QCOMPARE(rejectedHost.navigationBoards(),rejectedNavigation);
            QCOMPARE(rejectedApplication.boardIds(),rejectedSessions);
            QVERIFY(rejectedFile.open(QIODevice::ReadOnly));
            QCOMPARE(rejectedFile.readAll(),rejectedBytes);
        }
#ifdef Q_OS_WIN
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString path=QDir(temporary.path()).filePath("pinboards.json");
        QuickBoardMetadataStore store(path);
        QString error;
        QVERIFY2(store.save({},&error),qPrintable(error));
        QFile metadata(path);
        QVERIFY(metadata.open(QIODevice::ReadOnly));
        const QByteArray original=metadata.readAll();
        metadata.close();

        ClipboardBoardSession history("Clipboard"),favorites("Stared");
        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites}},&history,&favorites);
        QuickPanelHost host(&application,nullptr,path);
        const QVariantList navigationBefore=host.navigationBoards();
        const QString selectedBefore=host.selectedBoard();
        auto *modelBefore=host.displayModel()->sourceModel();
        const QStringList sessionsBefore=application.boardIds();
        QSignalSpy navigationChanged(&host,&QuickPanelHost::navigationBoardsChanged);
        QSignalSpy boardChanged(&host,&QuickPanelHost::boardChanged);
        QVERIFY(!host.createBoard(QStringLiteral("剪贴板"),QStringLiteral("#E96766")));
        QVERIFY(!host.status().isEmpty());
        QCOMPARE(host.navigationBoards(),navigationBefore);
        QCOMPARE(application.boardIds(),sessionsBefore);

        const HANDLE locked=CreateFileW(reinterpret_cast<LPCWSTR>(path.utf16()),GENERIC_READ,
            FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        QVERIFY2(locked!=INVALID_HANDLE_VALUE,
            qPrintable(QStringLiteral("CreateFileW failed: %1").arg(GetLastError())));
        const auto closeLocked=qScopeGuard([locked] { CloseHandle(locked); });
        QVERIFY(!host.createBoard(QStringLiteral("不能出现"),QStringLiteral("#E96766")));
        QVERIFY(!host.status().isEmpty());
        QCOMPARE(host.navigationBoards(),navigationBefore);
        QCOMPARE(host.selectedBoard(),selectedBefore);
        QCOMPARE(host.displayModel()->sourceModel(),modelBefore);
        QCOMPARE(application.boardIds(),sessionsBefore);
        QCOMPARE(navigationChanged.count(),0);
        QCOMPARE(boardChanged.count(),0);
        QVERIFY(metadata.open(QIODevice::ReadOnly));
        QCOMPARE(metadata.readAll(),original);
#else
        QSKIP("Windows delete-sharing semantics are required for the commit-stage half of this contract");
#endif
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickHostRejectsBuiltinTitleMetadataBeforeRestoringAnyCustomBoard() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString path=QDir(temporary.path()).filePath("pinboards.json");
        QuickBoardMetadataStore store(path);
        QString error;
        const QList<QuickBoardMetadata> persisted{
            {"11111111-1111-4111-8111-111111111111",QStringLiteral("工作"),"#518FC8"},
            {"22222222-2222-4222-8222-222222222222",QStringLiteral("剪贴板"),"#69A77A"}};
        QVERIFY2(store.save(persisted,&error),qPrintable(error));
        QFile metadata(path);
        QVERIFY(metadata.open(QIODevice::ReadOnly));
        const QByteArray original=metadata.readAll();
        metadata.close();

        ClipboardBoardSession history("Clipboard"),favorites("Stared");
        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites}},&history,&favorites);
        QuickPanelHost host(&application,nullptr,path);
        QCOMPARE(host.navigationBoards().size(),2);
        QCOMPARE(host.navigationBoards().at(0).toMap().value("boardId").toString(),QString("Clipboard"));
        QCOMPARE(host.navigationBoards().at(1).toMap().value("boardId").toString(),QString("Stared"));
        QCOMPARE(host.boardIds(),QStringList({"Clipboard","Stared"}));
        QCOMPARE(application.boardIds(),QStringList({"Clipboard","Stared"}));
        QVERIFY(!application.board("11111111-1111-4111-8111-111111111111"));
        QVERIFY(!application.board("22222222-2222-4222-8222-222222222222"));
        QVERIFY(!host.status().isEmpty());

        QVERIFY(!host.createBoard(QStringLiteral("不能覆盖冲突文档"),QStringLiteral("#E96766")));
        QCOMPARE(host.navigationBoards().size(),2);
        QCOMPARE(application.boardIds(),QStringList({"Clipboard","Stared"}));
        QVERIFY(metadata.open(QIODevice::ReadOnly));
        QCOMPARE(metadata.readAll(),original);
    }

#endif

    void ApplicationContracts::startupCapturesCurrentContentOnceAfterHistoryIndexReady() {
        const auto suffix=QUuid::createUuid().toString(QUuid::Id128);
        ClipboardBoardSession history("P02-start-history-"+suffix),favorites("P02-start-favorites-"+suffix);
        auto monitor=std::make_unique<InitialCaptureMonitor>();
        auto *capture=monitor.get();
        bool primedBeforeIndex=false;
        capture->onPrime=[&] { primedBeforeIndex=!history.service()->isIndexReady(); };
        ClipboardApplication application({{"history",&history},{"favorites",&favorites}},&history,&favorites,std::move(monitor));
        QSignalSpy loaded(history.service(),&ClipboardBoardService::deferredLoadCompleted);
        QSignalSpy saved(history.service(),&ClipboardBoardService::pendingItemReady);
        application.loadFromSaveDir();
        QTRY_COMPARE(loaded.count(),1);
        QCOMPARE(capture->primes,1);
        QVERIFY(!primedBeforeIndex);
        QCOMPARE(history.model()->rowCount(),1);
        QCOMPARE(history.model()->itemAt(0).getText(),QString("content present before startup"));
        QTRY_COMPARE(saved.count(),1);
        application.loadFromSaveDir();
        QTRY_COMPARE(loaded.count(),2);
        QCOMPARE(capture->primes,1);
        QCOMPARE(history.model()->rowCount(),1);
    }

    void ApplicationContracts::captureUpgradePreservesIdentityAndMetadataInBothHosts() {
        ScrollItemsWidget view("P02-capture-widget","#456789");
        ClipboardBoardSession standalone("P02-capture-quick");
        auto seed=sample("stored","same body"); seed.setAlias("keep alias"); seed.setPinned(true);
        QVERIFY(view.boardSession()->appendLoaded(seed));
        QVERIFY(standalone.appendLoaded(seed));
        QMimeData rich; rich.setText("same body"); rich.setHtml("<b>same body</b>");
        ClipboardItem incoming(QPixmap(),&rich); incoming.setName("new-capture");
        QCOMPARE(incoming.fingerprint(),seed.fingerprint());
        QVERIFY(!view.boardSession()->addAndSaveItem(incoming));
        QVERIFY(!standalone.addAndSaveItem(incoming));
        for(auto *board:{view.boardSession(),&standalone}) {
            const auto item=board->resolve("stored");
            QCOMPARE(item.getHtml(),QString("<b>same body</b>"));
            QCOMPARE(item.getAlias(),QString("keep alias"));
            QVERIFY(item.isPinned());
            QCOMPARE(board->model()->rowCount(),1);
        }
    }

    void ApplicationContracts::duplicateAtFrontKeepsItsExistingTimestampInBothHosts() {
        ScrollItemsWidget view("P02-front-widget","#456789");
        ClipboardBoardSession standalone("P02-front-quick");
        auto seed=sample("front","already first");
        seed.setTime(QDateTime::fromString("2020-01-02T03:04:05Z",Qt::ISODate));
        QVERIFY(view.boardSession()->appendLoaded(seed)); QVERIFY(standalone.appendLoaded(seed));
        const auto incoming=sample("new-name","already first");
        for(auto *board:{view.boardSession(),&standalone}) {
            QVERIFY(!board->addAndSaveItem(incoming));
            QCOMPARE(board->resolve("front").getTime(),seed.getTime());
        }
    }

    void ApplicationContracts::favoriteStateSurvivesEvictionAndRecaptureInBothHosts() {
        auto *settings=MPasteSettings::getInst();
        const auto mode=settings->getHistoryViewMode();
        const auto restore=qScopeGuard([&] { settings->setHistoryViewMode(mode); });
        settings->setHistoryViewMode(MPasteSettings::ViewModeContinuous);
        ScrollItemsWidget view("P02-favorite-widget","#456789");
        ClipboardBoardSession standalone("P02-favorite-quick");
        const auto seed=sample("favorite","favorite content");
        QVERIFY(view.boardSession()->appendLoaded(seed)); QVERIFY(standalone.appendLoaded(seed));
        view.setItemFavorite(seed,true); standalone.setItemFavorite(seed,true);
        for(auto *board:{view.boardSession(),&standalone}) {
            board->model()->clear();
            QVERIFY(board->addOneItem(sample("recaptured","favorite content")));
            QVERIFY(board->model()->isFavorite(0));
        }
    }

    void ApplicationContracts::captureAppliesRetentionAndPreservesPinnedAndFavoritesInBothHosts() {
        auto *settings=MPasteSettings::getInst();
        const auto mode=settings->getHistoryViewMode();
        const auto value=settings->getHistoryRetentionValue();
        const auto unit=settings->getHistoryRetentionUnit();
        const auto restore=qScopeGuard([&] {
            settings->setHistoryViewMode(mode); settings->setHistoryRetentionValue(value);
            settings->setHistoryRetentionUnit(unit);
        });
        settings->setHistoryViewMode(MPasteSettings::ViewModeContinuous);
        settings->setHistoryRetentionValue(1); settings->setHistoryRetentionUnit(MPasteSettings::RetentionDays);
        const auto suffix=QUuid::createUuid().toString(QUuid::Id128);
        ScrollItemsWidget view("P02-retention-widget-"+suffix,"#456789");
        ClipboardBoardSession standalone("P02-retention-quick-"+suffix),favorites(MPasteSettings::STAR_CATEGORY_NAME);
        for(auto *board:{view.boardSession(),&standalone,&favorites}) {
            auto old=sample("expired-"+suffix,"expired content"); old.setTime(QDateTime::currentDateTime().addDays(-3));
            auto pinned=sample("pinned-"+suffix,"pinned content"); pinned.setTime(old.getTime()); pinned.setPinned(true);
            const auto recent=sample("recent-"+suffix,"recent content");
            for(const auto &item:{old,pinned,recent}) {
                board->service()->saveItemQuiet(item); QVERIFY(board->appendLoaded(item));
            }
            QVERIFY(board->addOneItem(sample("incoming-"+suffix,"incoming content")));
            const bool keepExpired=board==&favorites;
            QCOMPARE(QFileInfo::exists(board->service()->filePathForName(old.getName())),keepExpired);
            QCOMPARE(board->model()->rowForName(old.getName())>=0,keepExpired);
            QVERIFY(QFileInfo::exists(board->service()->filePathForName(pinned.getName())));
            QVERIFY(board->model()->rowForName(pinned.getName())>=0);
            QVERIFY(QFileInfo::exists(board->service()->filePathForName(recent.getName())));
        }
    }

    void ApplicationContracts::explicitDeletionCommitsActualResults_data() {
        QTest::addColumn<bool>("widgets");
        QTest::addColumn<bool>("paged");
        QTest::newRow("standalone") << false << false;
        QTest::newRow("widgets-continuous") << true << false;
        QTest::newRow("widgets-paged") << true << true;
    }

    void ApplicationContracts::explicitDeletionCommitsActualResults() {
#ifdef Q_OS_WIN
        QFETCH(bool, widgets);
        QFETCH(bool, paged);
        HistoryExpirySettings settings(paged);
        HistoryExpiryFixture fixture(widgets);
        auto *board = fixture.board;
        auto *service = fixture.service();
        const auto lockedItem = sample("explicit-locked", "synthetic explicit locked");
        const auto removable = sample("explicit-removable", "synthetic explicit removable");
        QVERIFY(fixture.put(lockedItem));
        QVERIFY(fixture.put(removable));
        const QString path = service->filePathForItem(lockedItem);
        HANDLE locked = CreateFileW(reinterpret_cast<LPCWSTR>(path.utf16()), GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        QVERIFY(locked != INVALID_HANDLE_VALUE);
        const auto closeLocked = qScopeGuard([&] {
            if (locked != INVALID_HANDLE_VALUE) CloseHandle(locked);
        });
        QVERIFY(!QFile::remove(path));
        QSignalSpy counts(service, &ClipboardBoardService::totalItemCountChanged);
        QSignalSpy persistence(service, &ClipboardBoardService::localPersistenceChanged);
        const quint64 generation = service->internalWriteGeneration();
        QString error;
        QStringList removedNames;
        QVERIFY(!board->removeItemByContent(lockedItem, &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!service->deleteItemByPath(path, &error));
        QVERIFY(!service->deleteItemByPathQuiet(path, &error));
        service->removeItemFile(path);
        QCOMPARE(counts.count(), 0);
        QCOMPARE(persistence.count(), 0);
        QCOMPARE(service->internalWriteGeneration(), generation);
        QCOMPARE(service->totalItemCount(), 2);
        QVERIFY(board->model()->rowForName(lockedItem.getName()) >= 0);
        QCOMPARE(ClipboardBoardActionService::removeItems(service, board->model(),
            {lockedItem, removable, removable}, &removedNames, &error), 1);
        QCOMPARE(removedNames, QStringList{removable.getName()});
        QCOMPARE(service->totalItemCount(), 1);
        QCOMPARE(counts.count(), 1);
        QCOMPARE(persistence.count(), 0);
        QVERIFY(QFileInfo::exists(path));
        QVERIFY(board->model()->rowForName(lockedItem.getName()) >= 0);
        CloseHandle(locked);
        locked = INVALID_HANDLE_VALUE;
        QVERIFY(board->removeItemByContent(lockedItem, &error));
        QVERIFY(error.isEmpty());
        QCOMPARE(service->totalItemCount(), 0);
        QVERIFY(!board->removeItemByContent(lockedItem));
        QVERIFY(!service->deleteItemByPath(path));
        QCOMPARE(counts.count(), 2);
        QCOMPARE(persistence.count(), 0);

        // Saving defers both the normal command and every public wrapper.
        const auto saving = sample("explicit-saving", "synthetic explicit saving");
        QVERIFY(fixture.put(saving));
        service->scheduleDeferredSave(saving);
        counts.clear();
        persistence.clear();
        const QString savingPath = service->filePathForItem(saving);
        QVERIFY(!board->removeItemByContent(saving, &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!service->deleteItemByPathQuiet(savingPath));
        QVERIFY(!service->deleteItemByPath(savingPath));
        service->removeItemFile(savingPath);
        QVERIFY(service->isItemSavePending(saving.getName()));
        QCOMPARE(counts.count(), 0);
        QCOMPARE(persistence.count(), 0);
        QVERIFY(board->model()->rowForName(saving.getName()) >= 0);
        QTRY_VERIFY(!service->isItemSavePending(saving.getName()));
        QVERIFY(board->removeItemByContent(saving));
        QCoreApplication::processEvents();
        QVERIFY(!QFileInfo::exists(savingPath));

        // A missing model row still resolves the actual differently named copy.
        auto copy = sample("actual-indexed-copy", "synthetic copied content");
        auto request = copy;
        request.setName("different-source-name");
        service->saveItem(copy);
        board->model()->clear();
        QVERIFY(board->model()->rowForName(copy.getName()) < 0);
        QVERIFY(ClipboardBoardActionService::removeItem(
            service, board->model(), request, &removedNames, &error));
        QCOMPARE(removedNames, QStringList{copy.getName()});
        QVERIFY(!QFileInfo::exists(service->filePathForItem(copy)));

        ClipboardBoardModel modelOnly;
        QCOMPARE(modelOnly.appendItem(copy, false), 0);
        QVERIFY(ClipboardBoardActionService::removeItem(
            nullptr, &modelOnly, request, &removedNames, &error));
        QCOMPARE(removedNames, QStringList{copy.getName()});
        QCOMPARE(modelOnly.rowCount(), 0);
        QVERIFY(!ClipboardBoardActionService::removeItem(nullptr, &modelOnly, request));
        QCOMPARE(modelOnly.appendItem(copy, false), 0);
        QCOMPARE(modelOnly.appendItem(removable, false), 1);
        QCOMPARE(ClipboardBoardActionService::removeItems(
            nullptr, &modelOnly, {request, request, removable}, &removedNames), 2);
        QCOMPARE(removedNames, (QStringList{copy.getName(), removable.getName()}));

        // Direct wrappers retain quiet/nonquiet notification and pending-only semantics.
        HistoryExpiryFixture wrappers;
        auto *wrapperService = wrappers.service();
        for (int i = 0; i < 4; ++i)
            QVERIFY(wrappers.put(sample(QStringLiteral("wrapper-%1").arg(i), QStringLiteral("wrapper body %1").arg(i))));
        wrappers.board->model()->clear();
        wrapperService->startAsyncLoad(1, 0);
        QTRY_VERIFY(wrapperService->isIndexReady() && wrappers.board->model()->rowCount() == 1);
        QSignalSpy wrapperCounts(wrapperService, &ClipboardBoardService::totalItemCountChanged);
        QSignalSpy wrapperPersistence(wrapperService, &ClipboardBoardService::localPersistenceChanged);
        QSignalSpy wrapperPending(wrapperService, &ClipboardBoardService::pendingCountChanged);
        QStringList pendingPaths;
        const QString loadedName = wrappers.board->model()->itemAt(0).getName();
        for (const auto &meta : wrapperService->indexedItemsMeta())
            if (meta.name != loadedName) pendingPaths.append(meta.filePath);
        QCOMPARE(pendingPaths.size(), 3);
        const QString pendingPath = pendingPaths.first();
        HANDLE pendingLock = CreateFileW(reinterpret_cast<LPCWSTR>(pendingPath.utf16()), GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        QVERIFY(pendingLock != INVALID_HANDLE_VALUE);
        const auto closePending = qScopeGuard([&] {
            if (pendingLock != INVALID_HANDLE_VALUE) CloseHandle(pendingLock);
        });
        QVERIFY(!QFile::remove(pendingPath));
        QVERIFY(!wrapperService->deletePendingItemByPath(pendingPath));
        QCOMPARE(wrapperCounts.count(), 0);
        QCOMPARE(wrapperPending.count(), 0);
        QCOMPARE(wrapperPersistence.count(), 0);
        CloseHandle(pendingLock);
        pendingLock = INVALID_HANDLE_VALUE;
        QVERIFY(wrapperService->deletePendingItemByPath(pendingPath));
        QVERIFY(!wrapperService->deletePendingItemByPath(pendingPath));
        QCOMPARE(wrapperPersistence.count(), 1);
        QVERIFY(wrapperService->deleteItemByPathQuiet(pendingPaths.at(1)));
        QCOMPARE(wrapperPersistence.count(), 1);
        QVERIFY(wrapperService->deleteItemByPath(pendingPaths.at(2)));
        QVERIFY(!wrapperService->deleteItemByPath(pendingPaths.at(2)));
        QCOMPARE(wrapperPersistence.count(), 2);
        wrapperService->removeItemFile(wrapperService->filePathForName(loadedName));
        wrapperService->removeItemFile(wrapperService->filePathForName(loadedName));
        QCOMPARE(wrapperPersistence.count(), 3);
        QCOMPARE(wrapperCounts.count(), 4);
        QCOMPARE(wrapperPending.count(), 3);
        QCOMPARE(wrapperService->totalItemCount(), 0);

        if (widgets) {
            HistoryExpiryFixture selection(true);
            auto *view = selection.view.get();
            auto *selectionService = selection.service();
            const auto now = QDateTime::currentDateTime();
            auto firstItem = sample("single-selection-a", "synthetic single selection A");
            auto middleItem = sample("single-selection-b", "synthetic single selection B");
            auto nextItem = sample("single-selection-c", "synthetic single selection C");
            firstItem.setTime(now);
            middleItem.setTime(now.addSecs(-1));
            nextItem.setTime(now.addSecs(-2));
            QList<ClipboardItem> insertionOrder{firstItem, middleItem, nextItem};
            // New paged index entries are prepended by saveItem.
            if (paged) std::reverse(insertionOrder.begin(), insertionOrder.end());
            for (const auto &item : insertionOrder) QVERIFY(selection.put(item));
            auto *list = view->findChild<QListView *>(QStringLiteral("boardListView"));
            QVERIFY(list);
            QCOMPARE(list->model()->rowCount(), 3);
            QCOMPARE(list->model()->index(0, 0).data(ClipboardBoardModel::NameRole).toString(), firstItem.getName());
            QCOMPARE(list->model()->index(1, 0).data(ClipboardBoardModel::NameRole).toString(), middleItem.getName());
            QCOMPARE(list->model()->index(2, 0).data(ClipboardBoardModel::NameRole).toString(), nextItem.getName());
            list->selectionModel()->setCurrentIndex(list->model()->index(0, 0), QItemSelectionModel::ClearAndSelect);
            const QString middlePath = selectionService->filePathForItem(middleItem);
            QVERIFY(QFileInfo::exists(middlePath));
            QSignalSpy selectionCounts(selectionService, &ClipboardBoardService::totalItemCountChanged);
            QSignalSpy selectionPersistence(selectionService, &ClipboardBoardService::localPersistenceChanged);
            QSignalSpy selectionViewCounts(view, &ScrollItemsWidget::itemCountChanged);
            QString selectionError;
            QVERIFY(view->removeItemByContent(middleItem, &selectionError));
            QVERIFY(selectionError.isEmpty());
            QVERIFY(!QFileInfo::exists(middlePath));
            QVERIFY(QFileInfo::exists(selectionService->filePathForItem(firstItem)));
            QVERIFY(QFileInfo::exists(selectionService->filePathForItem(nextItem)));
            QCOMPARE(selectionService->totalItemCount(), 2);
            QCOMPARE(selectionCounts.count(), 1);
            QCOMPARE(selectionPersistence.count(), 0);
            QCOMPARE(selectionViewCounts.count(), 1);
            QCOMPARE(list->model()->rowCount(), 2);
            QCOMPARE(list->currentIndex().data(ClipboardBoardModel::NameRole).toString(), nextItem.getName());
            const auto selectedRows = list->selectionModel()->selectedRows();
            QCOMPARE(selectedRows.size(), 1);
            QCOMPARE(selectedRows.first().data(ClipboardBoardModel::NameRole).toString(), nextItem.getName());
        }

        if (widgets && paged) {
            HistoryExpiryFixture pages(true);
            auto *view = pages.view.get();
            auto *pageService = pages.service();
            const auto now = QDateTime::currentDateTime();
            for (int i = 0; i < 55; ++i) {
                auto item = sample(QStringLiteral("page-%1").arg(i), QStringLiteral("explicit page body %1").arg(i));
                item.setTime(now.addSecs(-i));
                pageService->saveItemQuiet(item);
                QFile file(pageService->filePathForItem(item));
                QVERIFY(file.exists());
                QVERIFY(file.open(QIODevice::ReadWrite));
                QVERIFY(file.setFileTime(item.getTime(), QFileDevice::FileModificationTime));
                file.close();
            }
            view->loadFromSaveDir();
            QTRY_VERIFY(pageService->isIndexReady() && !view->boardIsLoading());
            auto *list = view->findChild<QListView *>(QStringLiteral("boardListView"));
            QVERIFY(list);
            QCOMPARE(list->model()->rowCount(), 50);
            const auto first = list->model()->index(0, 0);
            const auto failed = list->model()->index(49, 0);
            QCOMPARE(failed.data(ClipboardBoardModel::NameRole).toString(), QStringLiteral("page-49"));
            list->selectionModel()->setCurrentIndex(failed, QItemSelectionModel::ClearAndSelect);
            list->selectionModel()->select(first, QItemSelectionModel::Select);
            const QString failedPath = pageService->filePathForName("page-49");
            HANDLE pageLock = CreateFileW(reinterpret_cast<LPCWSTR>(failedPath.utf16()), GENERIC_READ,
                FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            QVERIFY(pageLock != INVALID_HANDLE_VALUE);
            const auto closePage = qScopeGuard([&] {
                if (pageLock != INVALID_HANDLE_VALUE) CloseHandle(pageLock);
            });
            QVERIFY(!QFile::remove(failedPath));
            const int failedRow = pages.board->model()->rowForName("page-49");
            pages.board->model()->setPreviewState(failedRow, ClipboardBoardModel::PreviewLoading);
            pages.board->setOcrPending("page-49", true);
            auto *delegate = static_cast<ClipboardCardDelegate *>(list->itemDelegate());
            QStyleOptionViewItem option;
            option.rect = QRect(0, 0, 240, 200);
            delegate->preRenderAll(list->model(), option);
            QVERIFY(delegate->isCardCached("page-49"));
            QSignalSpy pageCounts(pageService, &ClipboardBoardService::totalItemCountChanged);
            QTest::keyClick(list, Qt::Key_Delete);
            QCOMPARE(pageCounts.count(), 1);
            QCOMPARE(pageService->totalItemCount(), 54);
            QCOMPARE(list->model()->rowCount(), 50);
            QCOMPARE(list->currentIndex().data(ClipboardBoardModel::NameRole).toString(), QStringLiteral("page-49"));
            QCOMPARE(list->selectionModel()->selectedRows().size(), 1);
            QCOMPARE(list->model()->index(49, 0).data(ClipboardBoardModel::NameRole).toString(), QStringLiteral("page-50"));
            QCOMPARE(pages.board->model()->previewState(pages.board->model()->rowForName("page-49")),
                ClipboardBoardModel::PreviewLoading);
            QVERIFY(delegate->isCardCached("page-49"));
            QVERIFY(delegate->isOcrPending("page-49"));
            CloseHandle(pageLock);
            pageLock = INVALID_HANDLE_VALUE;
            QTest::keyClick(list, Qt::Key_Delete);
            QCOMPARE(pageService->totalItemCount(), 53);
            QVERIFY(!delegate->isOcrPending("page-49"));
            QVERIFY(!delegate->isCardCached("page-49"));
        }
#else
        QSKIP("Windows delete-sharing semantics are required for checked explicit deletion");
#endif
    }

    void ApplicationContracts::unfavoriteWaitsForCheckedCopyRemovalInBothHosts_data() {
        QTest::addColumn<bool>("widgets");
        QTest::addColumn<bool>("favoritesSource");
        QTest::newRow("standalone-history") << false << false;
        QTest::newRow("standalone-favorites") << false << true;
        QTest::newRow("widgets-history") << true << false;
        QTest::newRow("widgets-favorites") << true << true;
    }

    void ApplicationContracts::unfavoriteWaitsForCheckedCopyRemovalInBothHosts() {
#ifdef Q_OS_WIN
        QFETCH(bool, widgets);
        QFETCH(bool, favoritesSource);
        HistoryExpirySettings settings;
        HistoryExpiryFixture history(widgets);
        HistoryExpiryFixture favorites(widgets, MPasteSettings::STAR_CATEGORY_NAME);
        ClipboardApplication application({{"history", history.board}, {"favorites", favorites.board}},
            history.board, favorites.board, std::make_unique<BufferedCaptureMonitor>());
        const QString suffix = QUuid::createUuid().toString(QUuid::Id128);
        const auto sourceItem = sample("unfavorite-source-" + suffix, "synthetic unfavorite " + suffix);
        auto copy = sourceItem;
        copy.setName("unfavorite-copy-" + suffix);
        QVERIFY(history.put(sourceItem));
        QVERIFY(favorites.put(copy));
        history.board->setItemFavorite(sourceItem, true);
        favorites.board->setItemFavorite(copy, true);
        auto *source = favoritesSource ? favorites.board : history.board;
        const ClipboardItem request = favoritesSource ? copy : sourceItem;
        const QString path = favorites.service()->filePathForItem(copy);
        HANDLE locked = CreateFileW(reinterpret_cast<LPCWSTR>(path.utf16()), GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        QVERIFY(locked != INVALID_HANDLE_VALUE);
        const auto closeLocked = qScopeGuard([&] {
            if (locked != INVALID_HANDLE_VALUE) CloseHandle(locked);
        });
        QVERIFY(!QFile::remove(path));
        QSignalSpy counts(favorites.service(), &ClipboardBoardService::totalItemCountChanged);
        QSignalSpy requests(source, &ClipboardBoardSession::itemUnstared);
        QVERIFY(requests.isValid());
        QListView *sourceList = nullptr;
        QWidget *favoriteBar = nullptr;
        QToolButton *favoriteButton = nullptr;
        const auto hoverRequestedItem = [&] {
            const QPoint position = sourceList->visualRect(sourceList->currentIndex()).center();
            const QModelIndex hit = sourceList->indexAt(position);
            QMouseEvent move(QEvent::MouseMove, position, sourceList->viewport()->mapToGlobal(position),
                Qt::NoButton, Qt::NoButton, Qt::NoModifier);
            QCoreApplication::sendEvent(sourceList->viewport(), &move);
            return hit.data(ClipboardBoardModel::NameRole).toString();
        };
        ScrollItemsWidget *sourceView = favoritesSource ? favorites.view.get() : history.view.get();
        if (widgets) {
            sourceView->resize(900, 300);
            sourceView->show();
            sourceList = sourceView->findChild<QListView *>(QStringLiteral("boardListView"));
            QVERIFY(sourceList);
            const auto index = sourceList->model()->index(0, 0);
            sourceList->selectionModel()->setCurrentIndex(index, QItemSelectionModel::ClearAndSelect);
            bool menuTriggered = false;
            QTimer::singleShot(0, sourceView, [&] {
                auto *menu = sourceView->findChild<QMenu *>();
                if (!menu) return;
                const auto actions = menu->actions();
                if (actions.size() >= 2) {
                    actions.at(actions.size() - 2)->trigger();
                    menuTriggered = true;
                }
                menu->close();
            });
            emit sourceList->customContextMenuRequested(sourceList->visualRect(index).center());
            QVERIFY(menuTriggered);
            QCOMPARE(requests.count(), 1);
            QCOMPARE(qvariant_cast<ClipboardItem>(requests.last().at(0)).getName(), request.getName());
            QVERIFY(source->model()->isFavorite(source->model()->rowForName(request.getName())));
            QCOMPARE(hoverRequestedItem(), request.getName());
            favoriteBar = sourceView->findChild<QWidget *>(QStringLiteral("cardActionBar"));
            QVERIFY(favoriteBar);
            QVERIFY(favoriteBar->isVisible());
            const auto buttons = favoriteBar->findChildren<QToolButton *>(QString(), Qt::FindDirectChildrenOnly);
            QCOMPARE(buttons.size(), 5);
            favoriteButton = buttons.at(3);
            QVERIFY(favoriteButton->isEnabled());
            const QString tooltip = favoriteButton->toolTip();
            QTest::mouseClick(favoriteButton, Qt::LeftButton);
            QCOMPARE(favoriteButton->toolTip(), tooltip);
            QVERIFY(favoriteButton->isEnabled());
        } else {
            // The session path also resolves a copy absent from the current model.
            favorites.board->model()->clear();
            emit source->itemUnstared(request);
        }
        QCOMPARE(requests.count(), widgets ? 2 : 1);
        QCOMPARE(qvariant_cast<ClipboardItem>(requests.last().at(0)).getName(), request.getName());
        QCOMPARE(counts.count(), 0);
        QVERIFY(QFileInfo::exists(path));
        QVERIFY(source->favoriteFingerprints().contains(request.fingerprint()));
        QVERIFY(history.board->model()->isFavorite(history.board->model()->rowForName(sourceItem.getName())));
        QVERIFY(history.board->favoriteFingerprints().contains(sourceItem.fingerprint()));
        CloseHandle(locked);
        locked = INVALID_HANDLE_VALUE;
        favorites.service()->scheduleDeferredSave(copy);
        QVERIFY(favorites.service()->isItemSavePending(copy.getName()));
        if (widgets) {
            QCOMPARE(hoverRequestedItem(), request.getName());
            QVERIFY(favoriteBar->isVisible());
            QVERIFY(favoriteButton->isEnabled());
            QTest::mouseClick(favoriteButton, Qt::LeftButton);
        } else {
            emit source->itemUnstared(request);
        }
        QCOMPARE(requests.count(), widgets ? 3 : 2);
        QCOMPARE(qvariant_cast<ClipboardItem>(requests.last().at(0)).getName(), request.getName());
        QCOMPARE(counts.count(), 0);
        QVERIFY(QFileInfo::exists(path));
        QVERIFY(source->favoriteFingerprints().contains(request.fingerprint()));
        QVERIFY(history.board->favoriteFingerprints().contains(sourceItem.fingerprint()));
        QTRY_VERIFY(!favorites.service()->isItemSavePending(copy.getName()));
        if (widgets) {
            QCOMPARE(hoverRequestedItem(), request.getName());
            QVERIFY(favoriteBar->isVisible());
            QVERIFY(favoriteButton->isEnabled());
            QTest::mouseClick(favoriteButton, Qt::LeftButton);
        } else {
            emit source->itemUnstared(request);
        }
        QCOMPARE(requests.count(), widgets ? 4 : 3);
        QCOMPARE(qvariant_cast<ClipboardItem>(requests.last().at(0)).getName(), request.getName());
        QCOMPARE(counts.count(), 1);
        QVERIFY(!QFileInfo::exists(path));
        QVERIFY(!history.board->favoriteFingerprints().contains(sourceItem.fingerprint()));
        QVERIFY(!favorites.board->favoriteFingerprints().contains(sourceItem.fingerprint()));
        QVERIFY(!history.board->model()->isFavorite(history.board->model()->rowForName(sourceItem.getName())));
        emit source->itemUnstared(request);
        QCOMPARE(counts.count(), 1);

        // A batch keeps the locked copy and its source star independently.
        auto failedSource = sample("batch-failed-" + suffix, "synthetic unfavorite batch failed " + suffix);
        auto goodSource = sample("batch-good-" + suffix, "synthetic unfavorite batch good " + suffix);
        auto failedCopy = failedSource;
        auto goodCopy = goodSource;
        failedCopy.setName("batch-failed-copy-" + suffix);
        goodCopy.setName("batch-good-copy-" + suffix);
        QVERIFY(history.put(failedSource));
        QVERIFY(history.put(goodSource));
        QVERIFY(favorites.put(failedCopy));
        QVERIFY(favorites.put(goodCopy));
        history.board->setItemFavorite(failedSource, true);
        history.board->setItemFavorite(goodSource, true);
        favorites.board->setItemFavorite(failedCopy, true);
        favorites.board->setItemFavorite(goodCopy, true);
        const QString failedPath = favorites.service()->filePathForItem(failedCopy);
        HANDLE batchLock = CreateFileW(reinterpret_cast<LPCWSTR>(failedPath.utf16()), GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        QVERIFY(batchLock != INVALID_HANDLE_VALUE);
        const auto closeBatch = qScopeGuard([&] {
            if (batchLock != INVALID_HANDLE_VALUE) CloseHandle(batchLock);
        });
        QVERIFY(!QFile::remove(failedPath));
        if (widgets) {
            auto *list = favorites.view->findChild<QListView *>(QStringLiteral("boardListView"));
            QVERIFY(list);
            list->selectionModel()->clearSelection();
            for (int row = 0; row < list->model()->rowCount(); ++row) {
                const auto index = list->model()->index(row, 0);
                const auto name = index.data(ClipboardBoardModel::NameRole).toString();
                if (name == failedCopy.getName() || name == goodCopy.getName())
                    list->selectionModel()->select(index, QItemSelectionModel::Select);
            }
            QTest::keyClick(list, Qt::Key_Delete);
        } else {
            emit history.board->itemUnstared(failedSource);
            emit history.board->itemUnstared(goodSource);
        }
        QVERIFY(QFileInfo::exists(failedPath));
        QVERIFY(!QFileInfo::exists(favorites.service()->filePathForItem(goodCopy)));
        QVERIFY(history.board->favoriteFingerprints().contains(failedSource.fingerprint()));
        QVERIFY(!history.board->favoriteFingerprints().contains(goodSource.fingerprint()));
        CloseHandle(batchLock);
        batchLock = INVALID_HANDLE_VALUE;
        emit history.board->itemUnstared(failedSource);
        QVERIFY(!QFileInfo::exists(failedPath));
        QVERIFY(!history.board->favoriteFingerprints().contains(failedSource.fingerprint()));
#else
        QSKIP("Windows delete-sharing semantics are required for coordinated unfavorite");
#endif
    }

    void ApplicationContracts::checkedHistoryExpiryKeepsLockedItemsAndRetries_data() {
        QTest::addColumn<bool>("widgets");
        QTest::addColumn<bool>("paged");
        QTest::newRow("standalone") << false << false;
        QTest::newRow("widgets-continuous") << true << false;
        QTest::newRow("widgets-paged") << true << true;
    }

    void ApplicationContracts::checkedHistoryExpiryKeepsLockedItemsAndRetries() {
#ifdef Q_OS_WIN
        QFETCH(bool, widgets);
        QFETCH(bool, paged);
        HistoryExpirySettings settings(paged);
        HistoryExpiryFixture fixture(widgets);
        auto *board = fixture.board;
        auto *service = fixture.service();
        const auto lockedItem = HistoryExpiryFixture::expired("locked");
        const auto removable = HistoryExpiryFixture::expired("removable");
        auto pinned = HistoryExpiryFixture::expired("pinned");
        pinned.setPinned(true);
        const auto recent = sample("recent", "synthetic recent");
        for (const auto &item : {lockedItem, removable, pinned, recent}) QVERIFY(fixture.put(item));
        QCOMPARE(service->totalItemCount(), 4);
        QVERIFY(!service->isIndexReady());
        const QString path = service->filePathForItem(lockedItem);
        OcrService::Result ocr;
        ocr.status = OcrService::Ready;
        ocr.text = QStringLiteral("synthetic cached OCR");
        QVERIFY(OcrService::writeSidecar(path, ocr));
        QFile main(path), sidecar(OcrService::sidecarPath(path));
        QVERIFY(main.open(QIODevice::ReadOnly));
        const QByteArray original = main.readAll();
        main.close();
        QVERIFY(sidecar.open(QIODevice::ReadOnly));
        const QByteArray originalSidecar = sidecar.readAll();
        sidecar.close();

        HANDLE locked = CreateFileW(reinterpret_cast<LPCWSTR>(path.utf16()), GENERIC_READ,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        QVERIFY2(locked != INVALID_HANDLE_VALUE,
            qPrintable(QStringLiteral("CreateFileW failed: %1").arg(GetLastError())));
        const auto closeLocked = qScopeGuard([&] {
            if (locked != INVALID_HANDLE_VALUE) CloseHandle(locked);
        });
        QVERIFY(QFileInfo::exists(path));
        QVERIFY(!QFile::remove(path));

        QListView *list = nullptr;
        if (fixture.view) {
            list = fixture.view->findChild<QListView *>(QStringLiteral("boardListView"));
            QVERIFY(list);
            for (int row = 0; row < list->model()->rowCount(); ++row) {
                const QModelIndex index = list->model()->index(row, 0);
                if (index.data(ClipboardBoardModel::NameRole).toString() == lockedItem.getName())
                    list->selectionModel()->setCurrentIndex(index, QItemSelectionModel::ClearAndSelect);
            }
            QCOMPARE(list->currentIndex().data(ClipboardBoardModel::NameRole).toString(), lockedItem.getName());
        }
        QSignalSpy counts(service, &ClipboardBoardService::totalItemCountChanged);
        QSignalSpy persistence(service, &ClipboardBoardService::localPersistenceChanged);
        QSignalSpy pending(service, &ClipboardBoardService::pendingCountChanged);
        const quint64 generation = service->internalWriteGeneration();
        if (fixture.view) {
            // A scrolled history keeps its selected old item while a normal capture triggers trim.
            auto *bar = fixture.view->horizontalScrollbar();
            bar->setRange(0, 100);
            bar->setValue(100);
            const auto keepScrolled = connect(service, &ClipboardBoardService::totalItemCountChanged,
                fixture.view.get(), [&] {
                    auto *bar = fixture.view->horizontalScrollbar();
                    bar->setRange(0, 100);
                    bar->setValue(100);
                });
            const auto incoming = sample("incoming", "synthetic incoming");
            const quint64 beforeCapture = service->internalWriteGeneration();
            QVERIFY(board->addOneItem(incoming));
            QCOMPARE(service->internalWriteGeneration(), beforeCapture + 1);
            disconnect(keepScrolled);
        } else {
            const auto result = board->trimExpiredItemsChecked();
            QCOMPARE(result.removedPaths, QStringList{service->filePathForItem(removable)});
            QCOMPARE(result.failedPaths, QStringList{path});
            QVERIFY(result.deferredPaths.isEmpty());
            QVERIFY(result.sidecarCleanupFailedPaths.isEmpty());
            QCOMPARE(service->internalWriteGeneration(), generation + 1);
        }
        QCOMPARE(counts.count(), widgets && !paged ? 2 : 1);
        QCOMPARE(persistence.count(), 1);
        QCOMPARE(pending.count(), 0);
        QCOMPARE(service->totalItemCount(), widgets && !paged ? 4 : 3);
        QVERIFY(!QFileInfo::exists(service->filePathForItem(removable)));
        QVERIFY(board->model()->rowForName(removable.getName()) < 0);
        QVERIFY(service->containsFingerprint(lockedItem.fingerprint()));
        QVERIFY(board->model()->rowForName(lockedItem.getName()) >= 0);
        QVERIFY(board->model()->rowForName(pinned.getName()) >= 0);
        QVERIFY(board->model()->rowForName(recent.getName()) >= 0);
        if (list) QCOMPARE(list->currentIndex().data(ClipboardBoardModel::NameRole).toString(), lockedItem.getName());
        QVERIFY(main.open(QIODevice::ReadOnly));
        QCOMPARE(main.readAll(), original);
        main.close();
        QVERIFY(sidecar.open(QIODevice::ReadOnly));
        QCOMPARE(sidecar.readAll(), originalSidecar);
        sidecar.close();

        counts.clear();
        persistence.clear();
        const quint64 failedGeneration = service->internalWriteGeneration();
        const auto failed = board->trimExpiredItemsChecked();
        QCOMPARE(failed.failedPaths, QStringList{path});
        QVERIFY(failed.removedPaths.isEmpty());
        QCOMPARE(counts.count(), 0);
        QCOMPARE(persistence.count(), 0);
        QCOMPARE(service->internalWriteGeneration(), failedGeneration);
        if (list) QCOMPARE(list->currentIndex().data(ClipboardBoardModel::NameRole).toString(), lockedItem.getName());

        CloseHandle(locked);
        locked = INVALID_HANDLE_VALUE;
        const auto retried = board->trimExpiredItemsChecked();
        QCOMPARE(retried.removedPaths, QStringList{path});
        QVERIFY(retried.failedPaths.isEmpty());
        QVERIFY(!QFileInfo::exists(path));
        QVERIFY(!QFileInfo::exists(OcrService::sidecarPath(path)));
        QVERIFY(!service->containsFingerprint(lockedItem.fingerprint()));
        QVERIFY(board->model()->rowForName(lockedItem.getName()) < 0);
        QCOMPARE(counts.count(), 1);
        QCOMPARE(persistence.count(), 1);
        QCOMPARE(service->totalItemCount(), widgets && !paged ? 3 : 2);
        const quint64 removedGeneration = service->internalWriteGeneration();
        QVERIFY(board->trimExpiredItems().isEmpty());
        QCOMPARE(service->internalWriteGeneration(), removedGeneration);
        QCOMPARE(counts.count(), 1);

        ClipboardBoardSession restarted(service->category());
        restarted.loadFromSaveDirDeferred();
        QTRY_VERIFY(restarted.service()->isIndexReady());
        QVERIFY(restarted.model()->rowForName(lockedItem.getName()) < 0);
        QVERIFY(!restarted.service()->containsFingerprint(lockedItem.fingerprint()));
#else
        QSKIP("Windows delete-sharing semantics are required for the locked-file contract");
#endif
    }

    void ApplicationContracts::checkedHistoryExpiryRestoresLockedSelectionAcrossPages_data() {
        QTest::addColumn<int>("filterMode");
        QTest::newRow("unfiltered") << 0;
        QTest::newRow("keyword") << 1;
        QTest::newRow("type") << 2;
    }

    void ApplicationContracts::checkedHistoryExpiryRestoresLockedSelectionAcrossPages() {
#ifdef Q_OS_WIN
        QFETCH(int, filterMode);
        HistoryExpirySettings settings(true);
        HistoryExpiryFixture fixture(true);
        auto *view = fixture.view.get();
        auto *service = fixture.service();
        const QDateTime now = QDateTime::currentDateTime();
        QList<ClipboardItem> expiredItems;
        for (const QString &name : {QStringLiteral("removable"), QStringLiteral("locked-b"),
                                    QStringLiteral("locked-c"), QStringLiteral("locked-d")}) {
            auto item = sample(name, QStringLiteral("expiry-page-match ") + name);
            item.setTime(now.addDays(-3).addSecs(-expiredItems.size()));
            QVERIFY(fixture.put(item));
            expiredItems.append(item);
        }
        for (int i = 0; i < 49; ++i) {
            const QString name = QStringLiteral("recent-%1").arg(i);
            auto item = sample(name, QStringLiteral("expiry-page-match ") + name);
            item.setTime(now.addSecs(-i - 1));
            QVERIFY(fixture.put(item));
        }
        // Filtered positions must differ from positions in the complete index.
        const int excludedCount = filterMode == 0 ? 0 : 3;
        for (int i = 0; i < excludedCount; ++i) {
            QMimeData mime;
            mime.setColorData(QColor(100 + i, 110, 120));
            ClipboardItem item(QPixmap(), &mime);
            item.setName(QStringLiteral("excluded-%1").arg(i));
            item.setTime(now.addSecs(i + 1));
            QCOMPARE(item.getContentType(), Color);
            QVERIFY(fixture.put(item));
        }

        view->loadFromSaveDir();
        QTRY_VERIFY(service->isIndexReady() && !view->boardIsLoading());
        const QString keyword = filterMode == 1 ? QStringLiteral("expiry-page-match") : QString();
        const ContentType type = filterMode == 2 ? Text : All;
        if (filterMode == 1) view->filterByKeyword(keyword);
        if (filterMode == 2) view->filterByType(type);
        const QString selectedName = expiredItems.at(1).getName();
        QCOMPARE(service->filteredItemCount(type, keyword, {}), 53);
        QCOMPARE(service->filteredItemIndex(selectedName, All, {}, {}), 50 + excludedCount);
        QCOMPARE(service->filteredItemIndex(selectedName, type, keyword, {}), 50);
        view->setCurrentPageNumber(2);
        QCOMPARE(view->currentPageNumber(), 2);
        QCOMPARE(view->boardModel()->rowCount(), 3);
        auto *list = view->findChild<QListView *>(QStringLiteral("boardListView"));
        QVERIFY(list);
        const QModelIndex selected = list->model()->index(0, 0);
        QCOMPARE(selected.data(ClipboardBoardModel::NameRole).toString(), selectedName);
        list->selectionModel()->setCurrentIndex(selected, QItemSelectionModel::ClearAndSelect);

        QList<HANDLE> lockedFiles;
        const auto closeLocked = qScopeGuard([&] {
            for (HANDLE handle : lockedFiles) CloseHandle(handle);
        });
        for (int i = 1; i < expiredItems.size(); ++i) {
            const QString path = service->filePathForItem(expiredItems.at(i));
            HANDLE handle = CreateFileW(reinterpret_cast<LPCWSTR>(path.utf16()), GENERIC_READ,
                FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            QVERIFY2(handle != INVALID_HANDLE_VALUE,
                qPrintable(QStringLiteral("CreateFileW failed: %1").arg(GetLastError())));
            lockedFiles.append(handle);
            QVERIFY(!QFile::remove(path));
        }

        auto *bar = view->horizontalScrollbar();
        bar->setRange(0, 100);
        bar->setValue(100);
        QVERIFY(bar->value() > bar->minimum());
        QSignalSpy counts(service, &ClipboardBoardService::totalItemCountChanged);
        QVERIFY(view->addOneItem(sample("incoming", "expiry-page-match incoming")));

        QCOMPARE(counts.count(), 1);
        QCOMPARE(service->totalItemCount(), 52 + excludedCount);
        QCOMPARE(service->filteredItemCount(type, keyword, {}), 52);
        QCOMPARE(service->filteredItemIndex(selectedName, type, keyword, {}), 49);
        QCOMPARE(view->totalPageCount(), 2);
        QCOMPARE(view->currentPageNumber(), 1);
        QCOMPARE(list->currentIndex().data(ClipboardBoardModel::NameRole).toString(), selectedName);
        QCOMPARE(view->boardModel()->rowForName(selectedName), 49);
        QVERIFY(!QFileInfo::exists(service->filePathForItem(expiredItems.first())));
        for (int i = 1; i < expiredItems.size(); ++i) {
            QVERIFY(QFileInfo::exists(service->filePathForItem(expiredItems.at(i))));
            QVERIFY(service->containsFingerprint(expiredItems.at(i).fingerprint()));
        }
#else
        QSKIP("Windows delete-sharing semantics are required for the locked-file contract");
#endif
    }

    void ApplicationContracts::checkedHistoryExpiryHandlesMissingMainAndSidecarFailure() {
        HistoryExpirySettings settings;
        HistoryExpiryFixture fixture;
        auto *board = fixture.board;
        auto *service = fixture.service();
        const auto absent = HistoryExpiryFixture::expired("absent");
        QVERIFY(fixture.put(absent));
        const QString absentPath = service->filePathForItem(absent);
        OcrService::Result ocr;
        ocr.status = OcrService::Ready;
        ocr.text = QStringLiteral("synthetic sidecar");
        QVERIFY(OcrService::writeSidecar(absentPath, ocr));
        QVERIFY(QFile::remove(absentPath));
        QSignalSpy counts(service, &ClipboardBoardService::totalItemCountChanged);
        QSignalSpy persistence(service, &ClipboardBoardService::localPersistenceChanged);
        const auto result = board->trimExpiredItemsChecked();
        QCOMPARE(result.removedPaths, QStringList{absentPath});
        QVERIFY(result.failedPaths.isEmpty());
        QVERIFY(result.sidecarCleanupFailedPaths.isEmpty());
        QVERIFY(!QFileInfo::exists(OcrService::sidecarPath(absentPath)));
        QCOMPARE(service->totalItemCount(), 0);
        QCOMPARE(board->model()->rowCount(), 0);
        QCOMPARE(counts.count(), 1);
        QCOMPARE(persistence.count(), 1);
        QVERIFY(service->trimExpiredItems(settings.settings->historyRetentionCutoff()).isEmpty());
        QCOMPARE(counts.count(), 1);

        const auto sidecarBlocked = HistoryExpiryFixture::expired("sidecar-blocked");
        QVERIFY(fixture.put(sidecarBlocked));
        const QString sidecarBlockedPath = service->filePathForItem(sidecarBlocked);
        const QString sidecarDirectory = OcrService::sidecarPath(sidecarBlockedPath);
        QVERIFY(QDir().mkpath(sidecarDirectory));
        const auto cleanup = board->trimExpiredItemsChecked();
        QCOMPARE(cleanup.removedPaths, QStringList{sidecarBlockedPath});
        QCOMPARE(cleanup.sidecarCleanupFailedPaths, QStringList{sidecarBlockedPath});
        QVERIFY(cleanup.failedPaths.isEmpty());
        QVERIFY(!QFileInfo::exists(sidecarBlockedPath));
        QVERIFY(QFileInfo(sidecarDirectory).isDir());
        QCOMPARE(board->model()->rowCount(), 0);
        QCOMPARE(service->totalItemCount(), 0);

        const auto invalid = HistoryExpiryFixture::expired("inspection-failure");
        QVERIFY(fixture.put(invalid));
        const QString invalidPath = service->filePathForItem(invalid);
        QVERIFY(OcrService::writeSidecar(invalidPath, ocr));
        QVERIFY(QFile::remove(invalidPath));
        QVERIFY(QDir().mkpath(invalidPath));
        const quint64 generation = service->internalWriteGeneration();
        const auto invalidResult = board->trimExpiredItemsChecked();
        QCOMPARE(invalidResult.failedPaths, QStringList{invalidPath});
        QVERIFY(invalidResult.removedPaths.isEmpty());
        QVERIFY(QFileInfo::exists(OcrService::sidecarPath(invalidPath)));
        QCOMPARE(service->totalItemCount(), 1);
        QCOMPARE(service->internalWriteGeneration(), generation);
        QVERIFY(board->model()->rowForName(invalid.getName()) >= 0);

        ClipboardBoardSession retained(QStringLiteral("P12c-retained-") + QUuid::createUuid().toString(QUuid::Id128));
        retained.setRetainAfterHistoryExpiry(true);
        retained.service()->saveItem(absent);
        QVERIFY(retained.appendLoaded(absent));
        QVERIFY(retained.trimExpiredItemsChecked().removedPaths.isEmpty());
        QVERIFY(QFileInfo::exists(retained.service()->filePathForItem(absent)));
        ClipboardBoardSession favorites(MPasteSettings::STAR_CATEGORY_NAME);
        auto favorite = HistoryExpiryFixture::expired(QUuid::createUuid().toString(QUuid::Id128));
        favorites.service()->saveItem(favorite);
        QVERIFY(favorites.appendLoaded(favorite));
        QVERIFY(favorites.trimExpiredItemsChecked().removedPaths.isEmpty());
        QVERIFY(QFileInfo::exists(favorites.service()->filePathForItem(favorite)));
    }

    void ApplicationContracts::checkedHistoryExpiryDefersPendingAndInflightSaves_data() {
        QTest::addColumn<bool>("inFlight");
        QTest::newRow("pending-queue") << false;
        QTest::newRow("in-flight") << true;
    }

    void ApplicationContracts::checkedHistoryExpiryDefersPendingAndInflightSaves() {
        QFETCH(bool, inFlight);
        HistoryExpirySettings settings;
        HistoryExpiryFixture fixture;
        auto *board = fixture.board;
        auto *service = fixture.service();
        const auto item = HistoryExpiryFixture::expired("saving");
        QVERIFY(fixture.put(item));
        if (inFlight) service->processPendingItemAsync(item, item.getName());
        else service->scheduleDeferredSave(item);
        QVERIFY(service->isItemSavePending(item.getName()));
        const quint64 generation = service->internalWriteGeneration();
        QSignalSpy counts(service, &ClipboardBoardService::totalItemCountChanged);
        QSignalSpy persistence(service, &ClipboardBoardService::localPersistenceChanged);
        const QString path = service->filePathForItem(item);
        const auto deferred = board->trimExpiredItemsChecked();
        QCOMPARE(deferred.deferredPaths, QStringList{path});
        QVERIFY(deferred.removedPaths.isEmpty());
        QVERIFY(deferred.failedPaths.isEmpty());
        QCOMPARE(service->internalWriteGeneration(), generation);
        QCOMPARE(counts.count(), 0);
        QCOMPARE(persistence.count(), 0);
        QCOMPARE(service->totalItemCount(), 1);
        QVERIFY(board->model()->rowForName(item.getName()) >= 0);
        QVERIFY(QFileInfo::exists(path));
        QTRY_VERIFY(!service->isItemSavePending(item.getName()));
        const auto removed = board->trimExpiredItemsChecked();
        QCOMPARE(removed.removedPaths, QStringList{path});
        QCOMPARE(counts.count(), 1);
        QCOMPARE(persistence.count(), 1);
        QCOMPARE(service->totalItemCount(), 0);
        QCoreApplication::processEvents();
        QVERIFY(!QFileInfo::exists(path));
        QVERIFY(board->model()->rowForName(item.getName()) < 0);
        QVERIFY(!service->containsFingerprint(item.fingerprint()));
        QVERIFY(board->trimExpiredItems().isEmpty());
        QCOMPARE(counts.count(), 1);
    }

    void ApplicationContracts::checkedHistoryExpiryWaitsForIndexAndRawApplication() {
        HistoryExpirySettings settings;
        HistoryExpiryFixture scanner;
        auto *service = scanner.service();
        for (const QString &name : {QStringLiteral("scan-a"), QStringLiteral("scan-b"), QStringLiteral("scan-c")})
            QVERIFY(scanner.put(HistoryExpiryFixture::expired(name)));
        service->startAsyncLoad(1, 0);
        const auto synchronous = HistoryExpiryFixture::expired("scan-c");
        service->saveItem(synchronous);
        QVERIFY(service->waitForHistoryReadWorkersForTest());
        const auto queuedIndex = scanner.board->trimExpiredItemsChecked();
        QCOMPARE(queuedIndex.deferredPaths, QStringList{service->filePathForItem(synchronous)});
        QVERIFY(queuedIndex.removedPaths.isEmpty());
        bool blockedInsideFinal = false;
        connect(service, &ClipboardBoardService::indexReady, service, [&] {
            const auto applying = scanner.board->trimExpiredItemsChecked();
            blockedInsideFinal = applying.removedPaths.isEmpty() && applying.deferredPaths.size() == 3;
        });
        QTRY_VERIFY(service->isIndexReady());
        QVERIFY(blockedInsideFinal);
        const auto afterIndex = scanner.board->trimExpiredItemsChecked();
        QCOMPARE(afterIndex.removedPaths.size(), 3);
        QCOMPARE(service->totalItemCount(), 0);
        QCoreApplication::processEvents();
        QCOMPARE(service->indexedItemsMeta().size(), 0);
        QCOMPARE(scanner.board->model()->rowCount(), 0);

        HistoryExpiryFixture raw;
        service = raw.service();
        for (const QString &name : {QStringLiteral("raw-a"), QStringLiteral("raw-b"), QStringLiteral("raw-c")})
            QVERIFY(raw.put(HistoryExpiryFixture::expired(name)));
        service->startAsyncLoad(1, 0);
        QTRY_VERIFY(service->isIndexReady());
        QCOMPARE(service->pendingCount(), 2);
        service->startDeferredLoad(40);
        QVERIFY(service->waitForHistoryReadWorkersForTest());
        service->stopDeferredLoad();
        QCOMPARE(service->pendingCount(), 0);
        const auto queuedRaw = raw.board->trimExpiredItemsChecked();
        QCOMPARE(queuedRaw.deferredPaths.size(), 3);
        QVERIFY(queuedRaw.removedPaths.isEmpty());
        QCoreApplication::sendPostedEvents(service, QEvent::MetaCall);
        service->stopDeferredLoad();
        const auto bufferedRaw = raw.board->trimExpiredItemsChecked();
        QCOMPARE(bufferedRaw.deferredPaths.size(), 3);
        QVERIFY(bufferedRaw.removedPaths.isEmpty());
        int appliedBatches = 0;
        bool blockedInsideRaw = true;
        connect(service, &ClipboardBoardService::itemsLoaded, service, [&] {
            ++appliedBatches;
            const auto applying = raw.board->trimExpiredItemsChecked();
            blockedInsideRaw = blockedInsideRaw && applying.removedPaths.isEmpty()
                && applying.deferredPaths.size() == 3;
        });
        service->ensureAllItemsLoaded(40);
        QVERIFY(appliedBatches > 0);
        QVERIFY(blockedInsideRaw);
        const auto afterRaw = raw.board->trimExpiredItemsChecked();
        QCOMPARE(afterRaw.removedPaths.size(), 3);
        QCOMPARE(service->totalItemCount(), 0);
        QCoreApplication::processEvents();
        QCOMPARE(service->indexedItemsMeta().size(), 0);
        QCOMPARE(raw.board->model()->rowCount(), 0);
    }

    void ApplicationContracts::pagedInsertionRemainsVisibleBeforePersistenceCompletes() {
        auto *settings=MPasteSettings::getInst();
        const auto mode=settings->getHistoryViewMode();
        const auto restore=qScopeGuard([&] { settings->setHistoryViewMode(mode); });
        settings->setHistoryViewMode(MPasteSettings::ViewModePaged);
        ScrollItemsWidget view("P02-pending-page","#456789");
        QVERIFY(view.addOneItem(sample("pending-page","not persisted yet")));
        QCOMPARE(view.boardModel()->rowCount(),1);
        QCOMPARE(view.boardModel()->itemAt(0).getName(),QString("pending-page"));
    }

    void ApplicationContracts::secondPageCaptureIsNotClearedBeforePersistence() {
        auto *settings=MPasteSettings::getInst();
        const auto mode=settings->getHistoryViewMode();
        const auto restore=qScopeGuard([&] { settings->setHistoryViewMode(mode); });
        settings->setHistoryViewMode(MPasteSettings::ViewModePaged);
        ScrollItemsWidget view("P02-second-page-"+QUuid::createUuid().toString(QUuid::Id128),"#456789");
        auto *service=view.boardServiceRef();
        for(int i=0;i<55;++i) {
            auto item=sample(QString("seed-%1").arg(i),QString("page seed %1").arg(i));
            item.setTime(QDateTime::currentDateTime().addSecs(i-60));
            service->saveItemQuiet(item);
        }
        view.loadFromSaveDir();
        QTRY_VERIFY(service->isIndexReady() && !view.boardIsLoading());
        QCOMPARE(view.totalPageCount(),2);
        view.setCurrentPageNumber(2);
        QCOMPARE(view.currentPageNumber(),2);
        QCOMPARE(view.boardModel()->rowCount(),5);
        QSignalSpy completed(service,&ClipboardBoardService::pendingItemReady);
        QVERIFY(view.addAndSaveItem(sample("second-page-capture","new content on page two")));
        // This synchronous observation catches a reload from the pre-save index.
        QVERIFY(view.boardModel()->rowForName("second-page-capture")>=0);
        QCOMPARE(view.currentPageNumber(),2);
        QTRY_COMPARE(completed.count(),1);
        auto saved=service->loadItemLight(service->filePathForName("second-page-capture"));
        QCOMPARE(saved.getMimeData()->text(),QString("new content on page two"));
        QCOMPARE(saved.getMimeData()->data("application/x-p02"),QByteArray("original-mime"));
        view.setCurrentPageNumber(1);
        QVERIFY(view.boardModel()->rowForName("second-page-capture")>=0);
    }

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::cardDisplayMetadataDoesNotExposeUrlsOrLoadMime() {
        ClipboardBoardSession board("P02c-safe-card");
        QMimeData files; files.setUrls({QUrl::fromLocalFile("C:/private/client/<brief>.pdf"),QUrl::fromLocalFile("C:/private/notes.txt")});
        ClipboardItem file(QPixmap(),&files); file.setName("files");
        auto link=sample("link","https://person:secret@example.com/private?q=token");
        link.setUrl("https://person:secret@example.com/private?q=token");
        QVERIFY(board.appendLoaded(file)); QVERIFY(board.appendLoaded(link));
        ClipboardQuickModel model(&board);
        const auto names=model.roleNames();
        const int detail=names.key("displayDetail",-1),count=names.key("fileCount",-1);
        const int characters=names.key("characterCount",-1);
        QVERIFY2(detail>=0 && count>=0 && characters>=0,"Cards require display-only metadata roles");
        QCOMPARE(model.data(model.index(0),detail).toString(),QString("<brief>.pdf"));
        QCOMPARE(model.data(model.index(0),count).toInt(),2);
        QCOMPARE(model.data(model.index(1),detail).toString(),QString("example.com"));
        board.service()->saveItemQuiet(link);
        const auto path=board.service()->filePathForName("link");
        ClipboardBoardSession lazy("P02c-lazy");
        auto light=board.service()->loadItemLight(path); QVERIFY(!light.isMimeDataLoaded());
        QVERIFY(lazy.appendLoaded(light)); ClipboardQuickModel lazyModel(&lazy);
        QCOMPARE(lazyModel.data(lazyModel.index(0),detail).toString(),QString("example.com"));
        QCOMPARE(lazyModel.data(lazyModel.index(0),characters).toLongLong(),qint64(link.normalizedTextLength()));
        QVERIFY(!lazy.model()->itemPtrAt(0)->isMimeDataLoaded());
        const QString longBody = QString(2048, QChar(0x4e2d)) + QStringLiteral("🙂");
        auto longText = sample("long-card-metadata", longBody);
        board.service()->saveItemQuiet(longText);
        auto lightLongText = board.service()->loadItemLight(board.service()->filePathForName(longText.getName()));
        QVERIFY(!lightLongText.isMimeDataLoaded());
        QVERIFY(lazy.appendLoaded(lightLongText));
        QCOMPARE(lazyModel.data(lazyModel.index(1),characters).toLongLong(),qint64(longBody.size()));
        QCOMPARE(lazyModel.data(lazyModel.index(1),ClipboardQuickModel::PreviewTextRole).toString().size(),512);
        QVERIFY(!lazy.model()->itemPtrAt(1)->isMimeDataLoaded());
        ClipboardApplication application({{"Clipboard",&lazy}},&lazy,nullptr);
        QuickPanelHost host(&application);
        const auto displayNames=host.displayModel()->roleNames();
        QCOMPARE(displayNames.value(characters),QByteArray("characterCount"));
        const int boardRole=displayNames.key("resultBoardId",-1);
        QVERIFY(boardRole>=0 && boardRole!=characters);
        QCOMPARE(host.displayModel()->data(host.displayModel()->index(1,0),characters).toLongLong(),qint64(longBody.size()));
        QCOMPARE(host.displayModel()->data(host.displayModel()->index(1,0),boardRole).toString(),QString("Clipboard"));
        QVERIFY(!lazy.model()->itemPtrAt(1)->isMimeDataLoaded());
    }

#endif
