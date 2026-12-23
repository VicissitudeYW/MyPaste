// input: Shared application fixtures and selection, editing, menus, previews and OCR contracts.
// output: ApplicationContracts slots for selection, editing, menus, previews and OCR contracts.
// pos: Isolated synthetic contracts; QTest registration stays in ApplicationContracts.h.
// update: Keep tests/quick/README.md and the relevant verification notes in sync.
#include "ApplicationContractsSupport.h"

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickClipboardPreferencesAndFloatingQueue() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        ClipboardBoardSession history("clip-history"), favorites("clip-favorites");
        QVERIFY(history.appendLoaded(sample("queue-item", "first synthetic entry")));
        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}}, &history, &favorites);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        auto *window = host.window();
        QVERIFY(window);
        host.showPanel();
        QTRY_VERIFY(window->isExposed());
        const auto previous = host.clipboardPreferences();
        const auto restore = qScopeGuard([&] {
            host.setClipboardPreferences(previous.value("plain").toBool(), previous.value("control").toBool(),
                previous.value("automaticOcr").toBool(), previous.value("shortcuts").toBool());
            host.hidePanel();
        });
        emit host.clipboardSettingsRequested();
        auto *settings = window->findChild<QObject *>("clipboardSettings");
        QVERIFY(settings);
        QTRY_VERIFY(settings->property("opened").toBool());
        auto *tokens = window->property("presentationTokens").value<QObject *>();
        auto *settingsSurface = settings->findChild<QQuickItem *>("clipboardSettingsSurface");
        QVERIFY(tokens && settingsSurface);
        QCOMPARE(settingsSurface->property("radius").toDouble(),
            tokens->property("formRadius").toDouble());
        QCOMPARE(settingsSurface->property("color").value<QColor>(),
            tokens->property("formSurface").value<QColor>());
        const QDir artifacts(QDir(RuntimeProfile::rootDir()).filePath("artifacts"));
        QVERIFY(QDir().mkpath(artifacts.path()));
        auto *plain = settings->findChild<QQuickItem *>("clipboardOption_plain");
        QVERIFY(plain);
        const auto fullyShown = [](QQuickItem *surface, QQuickItem *button) {
            const QRectF bounds = button->mapRectToScene(QRectF(QPointF(), button->size()));
            return !bounds.isEmpty() && visibleSceneRect(button) == bounds && visibleSceneRect(surface).contains(bounds);
        };
        QTRY_COMPARE(settings->property("opacity").toReal(), qreal(1));
        QTRY_COMPARE(settingsSurface->width(), qreal(qMin(452, window->width() - 16)));
        QTRY_VERIFY(fullyShown(settingsSurface, plain));
        QVERIFY(window->grabWindow().save(artifacts.filePath("clipboard-settings.png")));
        auto *confirmation = settings->findChild<QObject *>("clearHistoryConfirmation");
        QVERIFY(confirmation);
        QVERIFY(QMetaObject::invokeMethod(confirmation, "open"));
        QTRY_VERIFY(confirmation->property("opened").toBool());
        auto *confirmationSurface = settings->findChild<QQuickItem *>("clearHistoryConfirmationSurface");
        QVERIFY(confirmationSurface);
        QCOMPARE(confirmationSurface->property("radius").toDouble(),
            tokens->property("formRadius").toDouble());
        QCOMPARE(confirmationSurface->property("color").value<QColor>(),
            tokens->property("formSurface").value<QColor>());
        auto *cancel = confirmation->findChild<QQuickItem *>("cancelClearHistoryButton");
        auto *confirm = confirmation->findChild<QQuickItem *>("confirmClearHistoryButton");
        QVERIFY(cancel && confirm);
        QTRY_COMPARE(confirmation->property("opacity").toReal(), qreal(1));
        QTRY_COMPARE(confirmationSurface->width(), qreal(qMin(360, window->width() - 16)));
        QTRY_VERIFY(fullyShown(confirmationSurface, cancel) && fullyShown(confirmationSurface, confirm)
                    && !visibleSceneRect(cancel).intersects(visibleSceneRect(confirm)));
        QVERIFY(window->grabWindow().save(artifacts.filePath("clear-history-confirmation.png")));
        clickQuickItem(window, cancel);
        QTRY_VERIFY(!confirmation->property("visible").toBool());
        clickQuickItem(window, plain);
        QTRY_COMPARE(host.clipboardPreferences().value("plain").toBool(), !previous.value("plain").toBool());
        QVERIFY(host.setClipboardPreferences(true, true, true, true));
        QSettings stored(RuntimeProfile::settingsFile(), QSettings::IniFormat);
        QVERIFY(stored.value("paste/plainTextByDefault").toBool());
        QCOMPARE(stored.value("paste/numberModifier").toString(), QStringLiteral("Ctrl"));
        QVERIFY(stored.value("paste/stackShortcuts").toBool());
        QVERIFY(stored.value("ocr/autoOcr").toBool());
        QVERIFY(QMetaObject::invokeMethod(settings, "close"));
        QCOMPARE(application.addToPasteStack("history", {"queue-item", "queue-item"}), 2);
        host.setStackTextMode(2);
        QCOMPARE(host.stackTextMode(), 2);
        host.hidePanel();
        emit host.floatingStackRequested();
        QQuickWindow *floating = nullptr;
        for (auto *candidate : QGuiApplication::topLevelWindows()) {
            if (candidate->objectName() == "floatingPasteStack") floating = qobject_cast<QQuickWindow *>(candidate);
        }
        QVERIFY(floating);
        QTRY_VERIFY(floating->isVisible() && !window->isVisible());
        QVERIFY(floating->flags().testFlag(Qt::WindowDoesNotAcceptFocus));
        QVERIFY(!floating->transientParent());
        auto *floatingSurface = visualItem(floating->contentItem(), "floatingStackSurface");
        auto *floatingTitle = visualItem(floating->contentItem(), "floatingStackTitle");
        QVERIFY(floatingSurface && floatingTitle);
        QCOMPARE(floatingSurface->property("radius").toDouble(),
            tokens->property("stackRadius").toDouble());
        QCOMPARE(floatingSurface->property("color").value<QColor>(),
            tokens->property("stackSurface").value<QColor>());
        QCOMPARE(floatingTitle->property("font").value<QFont>().weight(), int(QFont::Medium));
        auto *entries = visualItem(floating->contentItem(), "floatingStackList");
        QVERIFY(entries);
        QTRY_COMPARE(entries->property("count").toInt(), 2);
        auto *collect = visualItem(floating->contentItem(), "floatingCollect");
        QVERIFY(collect);
        clickQuickItem(floating, collect);
        QTRY_VERIFY(application.isPasteStackCollecting());
        QVERIFY(host.pauseCaptureFor(300));
        QVERIFY(host.capturePaused() && !application.isPasteStackCollecting());
        QVERIFY(host.pauseCaptureFor(0));
        floating->close();
        QTRY_VERIFY(!floating->isVisible());
        QCOMPARE(host.pasteStackCount(), 0);
        QCOMPARE(host.stackTextMode(), 0);
    }

#ifdef Q_OS_WIN
    void ApplicationContracts::quickFloatingStackConfirmsEachConsumption() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QVERIFY(!RuntimeProfile::desktopIntegrationEnabled());
        const bool native = QGuiApplication::platformName() == QStringLiteral("windows");
        if (native) {
            const QString expected = qEnvironmentVariable("MPASTE_FOCUS_TEST_DESKTOP");
            if (expected.isEmpty()) QSKIP("Native Stack focus requires an isolated MyPaste-Focus- desktop.");
            QVERIFY(expected.startsWith(QStringLiteral("MyPaste-Focus-")));
            wchar_t actual[128]{};
            DWORD required = 0;
            QVERIFY(GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME,
                                              actual, sizeof(actual), &required));
            QCOMPARE(QString::fromWCharArray(actual), expected);
        }
        class Publisher final : public ClipboardPasteController::PublicationBackend {
        public:
            WId active = WId(111);
            quint32 sequence = 1;
            bool accept = false;
            QStringList attempts;
            bool enabled() const override { return true; }
            WId foreground() const override { return active; }
            WindowsPasteSession::Target identify(WId window) const override {
                return {quintptr(window), quint32(QCoreApplication::applicationPid()) + 1U, 8U};
            }
            quint32 clipboardSequence() const override { return sequence; }
            bool escapePressed() const override { return false; }
            bool publish(QMimeData *data) override {
                const std::unique_ptr<QMimeData> payload(data);
                attempts.append(payload->text());
                if (accept) ++sequence;
                return accept;
            }
        };
        auto *settings = MPasteSettings::getInst();
        const bool previous = settings->isAutoPaste();
        const auto restore = qScopeGuard([&] { settings->setAutoPaste(previous); });
        settings->setAutoPaste(false);
        ClipboardBoardSession history("stack-copy-history"), favorites("stack-copy-favorites");
        QVERIFY(history.appendLoaded(sample("first", "第一条合成文本")));
        QVERIFY(history.appendLoaded(sample("second", "第二条合成文本")));
        auto backend = std::make_unique<Publisher>();
        auto *publisher = backend.get();
        int completions = 0;
        bool success = true;
        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}}, &history,
            &favorites, std::make_unique<BufferedCaptureMonitor>(), nullptr, std::move(backend));
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        QCOMPARE(application.addToPasteStack("history", {"first", "second"}), 2);
        auto *stack = application.pasteStack();
        const QString first = stack->entryIdAt(0);
        const QString second = stack->entryIdAt(1);
        QVERIFY(!first.isEmpty() && !second.isEmpty() && first != second);
        QLineEdit target;
        HWND targetWindow = nullptr;
        if (native) {
            target.show();
            target.activateWindow();
            target.setFocus();
            targetWindow = reinterpret_cast<HWND>(target.winId());
            QTRY_COMPARE(GetActiveWindow(), targetWindow);
            QTRY_COMPARE(GetFocus(), targetWindow);
        }
        emit host.floatingStackRequested();
        QQuickWindow *floating = nullptr;
        for (auto *candidate : QGuiApplication::topLevelWindows()) {
            if (candidate->objectName() == "floatingPasteStack") floating = qobject_cast<QQuickWindow *>(candidate);
        }
        QVERIFY(floating);
        QTRY_VERIFY(floating->isVisible() && !host.window()->isVisible());
        QTRY_COMPARE(floating->opacity(), qreal(1));
        auto *entries = visualItem(floating->contentItem(), "floatingStackList");
        QVERIFY(entries);
        QTRY_COMPARE(entries->property("count").toInt(), 2);
        auto *next = visualItem(floating->contentItem(), "floatingNext");
        QVERIFY(next);
        QTRY_VERIFY(next->isEnabled() && !visibleSceneRect(next).isEmpty());
        if (native) {
            const HWND stackWindow = reinterpret_cast<HWND>(floating->winId());
            QVERIFY(GetWindowLongPtrW(stackWindow, GWL_EXSTYLE) & WS_EX_NOACTIVATE);
            QCOMPARE(SendMessageW(stackWindow, WM_MOUSEACTIVATE, reinterpret_cast<WPARAM>(stackWindow),
                                  MAKELPARAM(HTCLIENT, WM_LBUTTONDOWN)), LRESULT(MA_NOACTIVATE));
            QCOMPARE(GetActiveWindow(), targetWindow);
            QCOMPARE(GetFocus(), targetWindow);
        }
        const QDir artifacts(QDir(RuntimeProfile::rootDir()).filePath("artifacts"));
        QVERIFY(QDir().mkpath(artifacts.path()));
        QVERIFY(floating->grabWindow().save(artifacts.filePath("floating-stack.png")));
        clickQuickItem(floating, next);
        QTRY_VERIFY(host.statusIsError());
        QVERIFY(!publisher->attempts.isEmpty());
        QCOMPARE(publisher->attempts.last(), QStringLiteral("第一条合成文本"));
        QCOMPARE(stack->count(), 2);
        QCOMPARE(stack->entryIdAt(0), first);
        QVERIFY(!stack->canUndo());
        if (native) {
            QCOMPARE(GetActiveWindow(), targetWindow);
            QCOMPARE(GetFocus(), targetWindow);
        }
        publisher->accept = true;
        publisher->attempts.clear();
        QVERIFY(host.pasteNextFromStack());
        publisher->active = WId(222);
        QTRY_VERIFY(host.statusIsError());
        QVERIFY(publisher->attempts.isEmpty());
        QCOMPARE(stack->entryIdAt(0), first);
        QVERIFY(!stack->canUndo());
        clickQuickItem(floating, next);
        QTRY_COMPARE(stack->count(), 1);
        QCOMPARE(publisher->attempts, QStringList{QStringLiteral("第一条合成文本")});
        QCOMPARE(stack->entryIdAt(0), second);
        QVERIFY(host.undoPasteStackConsumption());
        QCOMPARE(stack->entryIdAt(0), first);
        QCOMPARE(stack->entryIdAt(1), second);
        QVERIFY(!stack->canUndo());
        QVERIFY(application.startPasteStack({first, second}, publisher->active, &host, {},
            [&](bool sent) { success = sent; ++completions; }));
        QTRY_COMPARE(completions, 1);
        QVERIFY(!success);
        QCOMPARE(publisher->attempts.size(), 2);
        QCOMPARE(publisher->attempts.last(), QStringLiteral("第一条合成文本"));
        QCOMPARE(stack->count(), 2);
        QCOMPARE(stack->entryIdAt(0), first);
        QCOMPARE(stack->entryIdAt(1), second);
        QVERIFY(!stack->canUndo());
        if (native) {
            QCOMPARE(GetActiveWindow(), targetWindow);
            QCOMPARE(GetFocus(), targetWindow);
        }
    }
#endif

    void ApplicationContracts::focusedSearchRoutesShiftEnterToPlainTextCommand() {
        ClipboardBoardSession board("P02-key-command");
        QVERIFY(board.appendLoaded(sample("command-item","keyboard command")));
        QVERIFY(board.appendLoaded(sample("second-command-item","second keyboard command")));
        QMimeData richMime;
        richMime.setHtml("<b>rich command</b>");
        ClipboardItem richItem(QPixmap(),&richMime);
        richItem.setName("rich-command-item");
        QVERIFY(richItem.getContentType()==RichText);
        QVERIFY(board.appendLoaded(richItem));
        QMimeData linkMime;
        linkMime.setUrls({QUrl("https://example.com/path")});
        ClipboardItem linkItem(QPixmap(),&linkMime);
        linkItem.setName("link-command-item");
        QCOMPARE(linkItem.getContentType(),Link);
        QVERIFY(board.appendLoaded(linkItem));
        QString combined;
        const QStringList selectedIds{QStringLiteral("link-command-item"),QStringLiteral("rich-command-item"),
            QStringLiteral("second-command-item"),QStringLiteral("command-item")};
        QVERIFY(QMetaObject::invokeMethod(&board,"combinedPlainTextForItems",Qt::DirectConnection,
            Q_RETURN_ARG(QString,combined),Q_ARG(QStringList,selectedIds)));
        QCOMPARE(combined,QStringLiteral("keyboard command\n\nsecond keyboard command\n\nrich command\n\nhttps://example.com/path"));
        ClipboardQuickModel model(&board);
        QSortFilterProxyModel filter;
        filter.setFilterRole(ClipboardQuickModel::PreviewTextRole);
        filter.setSourceModel(&model);
        QScopedPointer<QObject> probe;
        QQmlApplicationEngine engine;
        QQmlComponent probeComponent(&engine);
        probeComponent.setData(selectionCommandProbeSource(),QUrl());
        probe.reset(probeComponent.create());
        QVERIFY2(probe,qPrintable(probeComponent.errorString()));
        probe->setProperty("boardPalette",QStringList{QStringLiteral("#E96766")});
        probe->setProperty("itemModel",QVariant::fromValue<QObject*>(&filter));
        probe->setProperty("uiFontFamily",QApplication::font().family());
        probe->setProperty("navigationBoards",QVariantList{
            QVariantMap{{"boardId","history"},{"title",QStringLiteral("历史")},{"kind","history"},{"color","#4a90e2"}},
            QVariantMap{{"boardId","favorites"},{"title",QStringLiteral("收藏")},{"kind","favorites"},{"color","#fc9867"}}});
        QSignalSpy commands(probe.data(),SIGNAL(pasteCommand(QString,bool)));
        QVERIFY(commands.isValid());
        engine.rootContext()->setContextProperty("panel",probe.data());
        engine.load(QUrl("qrc:/p02/qml/Main.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window=qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        QVERIFY(window); window->show();
        auto *search=window->findChild<QQuickItem*>("searchField"); QVERIFY(search);
        auto *cards=visualItem(window->contentItem(),"clipList"); QVERIFY(cards);
        QTRY_COMPARE(cards->property("count").toInt(), model.rowCount());
        search->forceActiveFocus();
        QTRY_VERIFY(search->hasActiveFocus());
        QKeyEvent altDigit(QEvent::KeyPress, Qt::Key_1, Qt::AltModifier);
        QCoreApplication::sendEvent(window, &altDigit);
        QCOMPARE(commands.count(),0);
        QCOMPARE(search->property("text").toString(), QString());
        QTest::keyClick(window,Qt::Key_Return,Qt::ShiftModifier);
        QTRY_COMPARE(commands.count(),1);
        QCOMPARE(commands.at(0).at(0).toString(),QString("command-item"));
        QCOMPARE(commands.at(0).at(1).toBool(),true);
        QTest::keyClick(window,Qt::Key_Return);
        QTRY_COMPARE(commands.count(),2);
        QCOMPARE(commands.at(1).at(1).toBool(),false);
        QTest::keyClick(window,Qt::Key_A);
        auto *clear=visualItem(window->contentItem(),"clearSearchButton"); QVERIFY(clear);
        QTRY_VERIFY(visibleSceneRect(clear).width()>10);
        clickQuickItem(window,clear);
        QTRY_VERIFY(search->hasActiveFocus());
        QTest::keyClick(window,Qt::Key_Return,Qt::ShiftModifier);
        QTRY_COMPARE(commands.count(),3);
        QCOMPARE(commands.at(2).at(1).toBool(),true);
        cards->forceActiveFocus();
        QTRY_VERIFY(cards->hasActiveFocus());
        QTest::keyClick(window,Qt::Key_1,Qt::AltModifier);
        QTRY_COMPARE(commands.count(),4);
        QCOMPARE(commands.at(3).at(0).toString(),QStringLiteral("command-item"));
        QCOMPARE(commands.at(3).at(1).toBool(),false);
        QTest::keyClick(window,Qt::Key_2,Qt::AltModifier|Qt::ShiftModifier);
        QTRY_COMPARE(commands.count(),5);
        QCOMPARE(commands.at(4).at(0).toString(),QStringLiteral("second-command-item"));
        QCOMPARE(commands.at(4).at(1).toBool(),true);
        QTest::keyClick(window,Qt::Key_9,Qt::AltModifier);
        QCOMPARE(commands.count(),5);
        QInputMethodEvent shortcutComposition(QStringLiteral("中"),{});
        QCoreApplication::sendEvent(search,&shortcutComposition);
        QVERIFY(search->property("inputMethodComposing").toBool());
        QTest::keyClick(window,Qt::Key_1,Qt::AltModifier);
        QCOMPARE(commands.count(),5);
        QInputMethodEvent finishComposition;
        finishComposition.setCommitString(QString());
        QCoreApplication::sendEvent(search,&finishComposition);
        QTRY_VERIFY(!search->property("inputMethodComposing").toBool());
        QQuickItem *alphaCard=nullptr,*betaCard=nullptr;
        QTRY_VERIFY((alphaCard=visualItem(cards,"clipboardCard:command-item")));
        QTRY_VERIFY((betaCard=visualItem(cards,"clipboardCard:second-command-item")));
        QSignalSpy alphaSelection(alphaCard,SIGNAL(selectionToggleRequested(QString)));
        QVERIFY(alphaSelection.isValid());
        QTest::mouseClick(window,Qt::LeftButton,Qt::ControlModifier,
            visibleSceneRect(alphaCard).center().toPoint());
        QCOMPARE(alphaSelection.count(),1);
        QTest::mouseClick(window,Qt::LeftButton,Qt::ControlModifier,
            visibleSceneRect(betaCard).center().toPoint());
        cards->forceActiveFocus();
        QTest::keyClick(window,Qt::Key_Return);
        QTRY_COMPARE(probe->property("multiPasteCallCount").toInt(),1);
        QStringList requestedIds;
        for(const auto &id:probe->property("lastMultiPasteIds").toList())
            requestedIds.append(id.toString());
        std::sort(requestedIds.begin(),requestedIds.end());
        QCOMPARE(requestedIds,QStringList({QStringLiteral("command-item"),QStringLiteral("second-command-item")}));
        // Keep the pre-existing keyboard-navigation assertions on their original current item.
        cards->setProperty("currentIndex",0);
        // Viewport measurement is deferred after the model/layout updates;
        // wait for the real delegate before exercising the unchanged click.
        QQuickItem *favorite=nullptr;
        QTRY_VERIFY((favorite=visualItem(window->contentItem(),"boardButton:favorites")));
        clickQuickItem(window,favorite);
        QTRY_COMPARE(probe->property("selectedBoard").toString(),QString("favorites"));
        QTRY_VERIFY(search->hasActiveFocus());
        QTest::keyClick(window,Qt::Key_Return);
        QTRY_COMPARE(commands.count(),6);
        QCOMPARE(commands.at(5).at(0).toString(),QString("command-item"));
        QCOMPARE(commands.at(5).at(1).toBool(),false);
        QInputMethodEvent composing(QStringLiteral("中"),{});
        QCoreApplication::sendEvent(search,&composing);
        QVERIFY(search->property("inputMethodComposing").toBool());
        QTest::keyClick(window,Qt::Key_Return,Qt::ShiftModifier);
        QTest::keyClick(window,Qt::Key_Enter,Qt::KeypadModifier);
        QVERIFY(search->hasActiveFocus());
        QCOMPARE(commands.count(),6);

        QInputMethodEvent searchCommit;
        searchCommit.setCommitString(QStringLiteral("keyboard"));
        QCoreApplication::sendEvent(search,&searchCommit);
        QTRY_COMPARE(probe->property("searchQuery").toString(),QStringLiteral("keyboard"));
        QTRY_COMPARE(cards->property("count").toInt(),2);
        QVERIFY(cards->setProperty("currentIndex",1));
        QTest::keyClick(window,Qt::Key_Return);
        QCOMPARE(commands.count(),6);
        QVERIFY(cards->hasActiveFocus());
        QCOMPARE(cards->property("currentIndex").toInt(),1);
        QKeyEvent repeatedReturn(QEvent::KeyPress,Qt::Key_Return,Qt::NoModifier,QStringLiteral("\r"),true);
        QCoreApplication::sendEvent(window,&repeatedReturn);
        QCOMPARE(commands.count(),6);
        QTest::keyClick(window,Qt::Key_Enter,Qt::KeypadModifier);
        QTRY_COMPARE(commands.count(),7);
        QCOMPARE(commands.at(6).at(0).toString(),QStringLiteral("second-command-item"));
        QCOMPARE(commands.at(6).at(1).toBool(),false);

        search->forceActiveFocus();
        QVERIFY(cards->setProperty("currentIndex",-1));
        QTest::keyClick(window,Qt::Key_Enter,Qt::KeypadModifier);
        QCOMPARE(commands.count(),7);
        QVERIFY(cards->hasActiveFocus());
        QCOMPARE(cards->property("currentIndex").toInt(),0);
        QTest::keyClick(window,Qt::Key_Return);
        QTRY_COMPARE(commands.count(),8);
        QCOMPARE(commands.at(7).at(0).toString(),QStringLiteral("command-item"));
        QCOMPARE(commands.at(7).at(1).toBool(),false);

        search->forceActiveFocus();
        QTest::keyClick(window,Qt::Key_Enter,Qt::KeypadModifier|Qt::ShiftModifier);
        QTRY_COMPARE(commands.count(),9);
        QCOMPARE(commands.at(8).at(1).toBool(),true);
        QVERIFY(search->hasActiveFocus());
        QVERIFY(search->setProperty("text",QStringLiteral("no matching result")));
        QTRY_COMPARE(cards->property("count").toInt(),0);
        QTest::keyClick(window,Qt::Key_Return);
        QVERIFY(search->hasActiveFocus());
        QCOMPARE(commands.count(),9);
        QVERIFY(search->setProperty("text",QString()));
        QTRY_COMPARE(cards->property("count").toInt(),model.rowCount());
        QVERIFY(probe->setProperty("clipboardPreferences", QVariantMap{{"plain",true},{"control",true}}));
        cards->forceActiveFocus();
        QTest::keyPress(window, Qt::Key_Control);
        QTRY_VERIFY(window->property("numberHints").toBool());
        QQuickItem *badge = nullptr;
        QTRY_VERIFY((badge = visualItem(cards, "pasteNumberHint:0")) && badge->isVisible());
        QTest::keyRelease(window, Qt::Key_Control);
        QTRY_VERIFY(!window->property("numberHints").toBool());
        QTest::keyClick(window, Qt::Key_1, Qt::AltModifier);
        QCOMPARE(commands.count(), 9);
        QTest::keyClick(window, Qt::Key_1, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_2, Qt::ControlModifier | Qt::ShiftModifier);
        QCOMPARE(commands.count(), 11);
        QVERIFY(commands.at(9).at(1).toBool());
        QVERIFY(!commands.at(10).at(1).toBool());
    }

#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickSelectionRangesFollowStableDisplayedIdentities() {
        QTest::failOnWarning(QRegularExpression(".*(Binding loop detected|ReferenceError|TypeError|Unable to assign).*"));
        const QString category = "P05f-ranges-" + QUuid::createUuid().toString(QUuid::Id128);
        ClipboardBoardSession history(category), favorites(category + "-favorites");
        QStringList ids;
        for (int row = 0; row < 18; ++row) {
            const QString id = row == 0 ? QStringLiteral("shared") : QString("range-%1").arg(row);
            ids.append(id);
            QMimeData mime;
            if (row == 1) {
                QImage image(2, 2, QImage::Format_ARGB32);
                image.fill(Qt::blue);
                mime.setImageData(image);
            } else if (row == 2) {
                mime.setHtml("<b>match rich text</b>");
            } else if (row == 3) {
                mime.setUrls({QUrl::fromLocalFile(QDir(RuntimeProfile::rootDir()).filePath("synthetic.txt"))});
            } else if (row == 4) {
                mime.setColorData(QColor("#337799"));
            } else if (row == 5) {
                mime.setUrls({QUrl("https://example.com/match")});
            } else if (row == 6) {
                mime.setData("application/x-qt-windows-mime;value=\"Word.Document\"", "synthetic Office");
            } else {
                mime.setText(QString("match text %1").arg(row));
            }
            ClipboardItem item(QPixmap(), &mime);
            item.setName(id);
            item.setAlias(QString("match row %1").arg(row));
            QVERIFY(history.appendLoaded(item));
        }
        QVERIFY(favorites.appendLoaded(sample("shared", "match independent favorite")));
        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}}, &history, &favorites);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        host.selectBoard("history");
        host.showPanel();
        auto *window = host.window();
        auto *cards = visualItem(window->contentItem(), "clipList");
        auto *search = visualItem(window->contentItem(), "searchField");
        QVERIFY(cards && search);
        window->resize(700, 360);
        QTRY_COMPARE(cards->property("count").toInt(), 18);
        const auto selected = [window]() {
            QStringList result;
            const auto entries = window->property("selectedItemIds").value<QJSValue>().toVariant().toList();
            for (const auto &value : entries) {
                const auto entry = value.toMap();
                result.append(entry.value("boardId").toString() + '/' + entry.value("itemId").toString());
            }
            return result;
        };
        const auto identity = [window](const char *property) {
            return window->property(property).value<QJSValue>().toVariant().toMap();
        };
        const auto request = [window](const char *method, const QString &board, const QString &id) {
            return QMetaObject::invokeMethod(window, method, Q_ARG(QVariant, board), Q_ARG(QVariant, id));
        };
        const auto snapshot = host.selectionEntries();
        QCOMPARE(snapshot.size(), 18);
        const QList<int> expectedTypes{Text, Image, RichText, File, Color, Link, Office, Text};
        for (int row = 0; row < snapshot.size(); ++row) {
            const auto entry = snapshot.at(row).toMap();
            QCOMPARE(entry.keys(), QStringList({"alias", "boardId", "contentType", "itemId"}));
            QCOMPARE(entry.value("alias").toString(), QString("match row %1").arg(row));
            QCOMPARE(entry.value("boardId").toString(), QString("history"));
            QCOMPARE(entry.value("itemId").toString(), ids.at(row));
            if (row < expectedTypes.size()) QCOMPARE(entry.value("contentType").toInt(), expectedTypes.at(row));
        }
        const QStringList firstRange{"history/shared", "history/range-2", "history/range-3",
                                     "history/range-5", "history/range-7"};
        QVERIFY(request("chooseSelectionItem", "history", ids.at(0)));
        QVERIFY(request("selectRangeItem", "history", ids.at(7)));
        QCOMPARE(selected(), firstRange);
        QCOMPARE(cards->property("currentIndex").toInt(), 7);
        QVERIFY(request("chooseSelectionItem", "history", ids.at(7)));
        QVERIFY(request("selectRangeItem", "history", ids.at(0)));
        QCOMPARE(selected(), firstRange);
        QTest::keyClick(window, Qt::Key_Right, Qt::ShiftModifier);
        QCOMPARE(cards->property("currentIndex").toInt(), 1);
        QCOMPARE(selected(), firstRange.mid(1));
        QTest::keyClick(window, Qt::Key_Right, Qt::ShiftModifier);
        QCOMPARE(cards->property("currentIndex").toInt(), 2);
        QCOMPARE(selected(), firstRange.mid(1));
        QTest::keyClick(window, Qt::Key_Left, Qt::ShiftModifier);
        QTest::keyClick(window, Qt::Key_Left, Qt::ShiftModifier);
        QCOMPARE(selected(), firstRange);
        QVERIFY(request("toggleSelectedItem", "history", ids.at(7)));
        QCOMPARE(identity("selectionAnchor").value("itemId").toString(), ids.at(7));
        QVERIFY(!selected().contains("history/range-7"));
        QVERIFY(request("selectRangeItem", "history", ids.at(5)));
        QCOMPARE(selected(), QStringList({"history/range-5", "history/range-7"}));
        QVERIFY(request("chooseSelectionItem", "history", ids.first()));
        QVERIFY(request("selectRangeItem", "history", ids.last()));
        QStringList allEligible = firstRange;
        for (int row = 8; row < ids.size(); ++row) allEligible.append("history/" + ids.at(row));
        QCOMPARE(selected(), allEligible);
        QCOMPARE(cards->property("currentIndex").toInt(), 17);
        cards->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QCOMPARE(selected(), allEligible);
        QCOMPARE(identity("selectionAnchor").value("itemId").toString(), ids.first());
        QVERIFY(history.model()->insertItem(0, sample("inserted", "match inserted"), false) >= 0);
        QTRY_COMPARE(cards->property("currentIndex").toInt(), 18);
        QCOMPARE(selected(), allEligible);
        QVERIFY(history.model()->moveItemToRow(history.model()->rowForName(ids.last()), 0));
        QTRY_COMPARE(cards->property("currentIndex").toInt(), 0);
        allEligible.removeLast();
        allEligible.prepend("history/" + ids.last());
        QTRY_COMPARE(selected(), allEligible);
        QVERIFY(history.model()->removeItemAt(history.model()->rowForName(ids.first())));
        QTRY_VERIFY(identity("selectionAnchor").isEmpty());
        QVERIFY(!selected().contains("history/shared"));
        QTest::keyClick(window, Qt::Key_Right, Qt::ShiftModifier);
        QCOMPARE(selected(), QStringList({"history/range-17", "history/inserted"}));
        QCOMPARE(identity("selectionAnchor").value("itemId").toString(), ids.last());
        QVERIFY(history.model()->removeItemAt(history.model()->rowForName("inserted")));
        QTRY_VERIFY(identity("selectionLead").isEmpty());
        QCOMPARE(selected(), QStringList({"history/range-17"}));
        // A removed lead falls back to the surviving current row on the next operation.
        const int current = cards->property("currentIndex").toInt();
        const auto beforeShift = host.selectionEntries();
        QVERIFY(current >= 0 && current < beforeShift.size());
        QTest::keyClick(window, Qt::Key_Right, Qt::ShiftModifier);
        QCOMPARE(identity("selectionAnchor").value("itemId").toString(), ids.last());
        const int target = qMin(current + 1, int(beforeShift.size()) - 1);
        QCOMPARE(identity("selectionLead").value("itemId"), beforeShift.at(target).toMap().value("itemId"));
        search->setProperty("text", "match");
        QTRY_COMPARE(host.filterText(), QString("match"));
        QVERIFY(selected().isEmpty());
        QVERIFY(identity("selectionAnchor").isEmpty());
        QVERIFY(identity("selectionLead").isEmpty());
        QVERIFY(history.appendLoaded(sample("shared", "match restored history")));
        host.setGlobalSearchEnabled(true);
        QTRY_COMPARE(host.selectionEntries().size(), history.model()->rowCount() + 1);
        QVERIFY(request("toggleSelectedItem", "history", "shared"));
        QVERIFY(request("toggleSelectedItem", "favorites", "shared"));
        const QStringList globalSelection = selected();
        QCOMPARE(globalSelection.size(), 2);
        QVERIFY(globalSelection.contains("history/shared") && globalSelection.contains("favorites/shared"));
        QVERIFY(favorites.model()->removeItemAt(0));
        QTRY_COMPARE(selected(), QStringList({"history/shared"}));
        QTRY_VERIFY(identity("selectionAnchor").isEmpty());
        QVERIFY(identity("selectionLead").isEmpty());
        host.setSearchFilters(Text, {}, QuickBoardSearchFilter::AnyTime);
        QVERIFY(selected().isEmpty());
        cards->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QVERIFY(!selected().isEmpty());
        host.selectBoard("favorites");
        QVERIFY(selected().isEmpty());
        QVERIFY(identity("selectionAnchor").isEmpty() && identity("selectionLead").isEmpty());
        host.hidePanel();
        QTRY_VERIFY(!window->isVisible());

        // Capture only the normal consumption request arguments at the QML boundary.
        ClipboardBoardSession commandHistory(category + "-commands"), commandFavorites(category + "-command-favorites");
        QVERIFY(commandHistory.appendLoaded(sample("shared", "first command")));
        QVERIFY(commandHistory.appendLoaded(sample("tail", "second command")));
        QVERIFY(commandFavorites.appendLoaded(sample("shared", "independent command")));
        ClipboardApplication commandApplication({{"history", &commandHistory}, {"favorites", &commandFavorites}},
                                                &commandHistory, &commandFavorites);
        QuickPanelHost commandHost(&commandApplication);
        commandHost.selectBoard("history");
        QScopedPointer<QObject> probe;
        QQmlApplicationEngine engine;
        QQmlComponent component(&engine);
        component.setData(selectionCommandProbeSource(), QUrl());
        probe.reset(component.create());
        QVERIFY2(probe, qPrintable(component.errorString()));
        probe->setProperty("itemModel", QVariant::fromValue<QObject *>(commandHost.displayModel()));
        probe->setProperty("selectionSnapshot", commandHost.selectionEntries());
        probe->setProperty("navigationBoards", commandHost.navigationBoards());
        probe->setProperty("boardPalette", commandHost.boardPalette());
        probe->setProperty("uiFontFamily", QApplication::font().family());
        engine.rootContext()->setContextProperty("panel", probe.data());
        engine.load(QUrl("qrc:/p02/qml/Main.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *commandWindow = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(commandWindow);
        commandWindow->show();
        commandWindow->requestActivate();
        auto *commandCards = visualItem(commandWindow->contentItem(), "clipList");
        QVERIFY(commandCards);
        QTRY_COMPARE(commandCards->property("count").toInt(), 2);
        QTRY_VERIFY(commandWindow->isActive());
        commandCards->forceActiveFocus();
        QTRY_VERIFY(commandCards->hasActiveFocus());
        QTest::keyClick(commandWindow, Qt::Key_A, Qt::ControlModifier);
        QCOMPARE(commandWindow->property("selectedItemIds").value<QJSValue>().toVariant().toList().size(), 2);
        QTest::keyClick(commandWindow, Qt::Key_Return);
        QCOMPARE(probe->property("multiPasteCallCount").toInt(), 1);
        QCOMPARE(probe->property("lastMultiPasteIds").value<QJSValue>().toVariant().toStringList(),
                 QStringList({"shared", "tail"}));
        commandHost.setGlobalSearchEnabled(true);
        commandHost.setSearchFilters(Text, {}, QuickBoardSearchFilter::AnyTime);
        probe->setProperty("selectionSnapshot", commandHost.selectionEntries());
        probe->setProperty("globalSearchEnabled", true);
        probe->setProperty("searchFiltersActive", true);
        QTRY_COMPARE(commandCards->property("count").toInt(), 3);
        commandCards->forceActiveFocus();
        QTRY_VERIFY(commandCards->hasActiveFocus());
        QTest::keyClick(commandWindow, Qt::Key_A, Qt::ControlModifier);
        QCOMPARE(commandWindow->property("selectedItemIds").value<QJSValue>().toVariant().toList().size(), 3);
        QTest::keyClick(commandWindow, Qt::Key_Return);
        QCOMPARE(probe->property("multiPasteCallCount").toInt(), 2);
        QVariantList expectedRequest;
        for (const auto &value : commandHost.selectionEntries()) {
            const auto entry = value.toMap();
            expectedRequest.append(QVariantMap{{"boardId", entry.value("boardId")}, {"itemId", entry.value("itemId")}});
        }
        QCOMPARE(probe->property("lastMultiPasteEntries").value<QJSValue>().toVariant().toList(), expectedRequest);
        commandWindow->hide();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickSelectionKeysRespectTextFocusImeAndPopupScope() {
        const QString category = "P05f-keys-" + QUuid::createUuid().toString(QUuid::Id128);
        ClipboardBoardSession history(category);
        for (int row = 0; row < 4; ++row)
            QVERIFY(history.appendLoaded(sample(QString("key-%1").arg(row), QString("match text %1").arg(row))));
        ClipboardApplication application({{"history", &history}}, &history, nullptr);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        host.showPanel();
        auto *window = host.window();
        auto *cards = visualItem(window->contentItem(), "clipList");
        auto *search = visualItem(window->contentItem(), "searchField");
        auto *toolbar = visualItem(window->contentItem(), "panelToolbar");
        QVERIFY(cards && search && toolbar);
        const auto currentId = [cards]() {
            const auto *current = cards->property("currentItem").value<QObject *>();
            return current ? current->property("stableId").toString() : QString();
        };
        QSignalSpy selectionPrunes(window, SIGNAL(selectionPruneScheduledChanged()));
        QVERIFY(selectionPrunes.isValid());
        window->resize(1000, 360);
        QTRY_COMPARE(cards->property("count").toInt(), 4);
        const auto selected = [window]() {
            return window->property("selectedItemIds").value<QJSValue>().toVariant().toList();
        };
        const auto request = [window](const char *method, const QString &id) {
            return QMetaObject::invokeMethod(window, method,
                Q_ARG(QVariant, QString("history")), Q_ARG(QVariant, id));
        };
        QVERIFY(request("chooseSelectionItem", "key-0"));
        cards->forceActiveFocus();
        QTRY_VERIFY(cards->hasActiveFocus());
        QQuickItem *second = nullptr;
        QTRY_VERIFY((second = visualItem(cards, "clipboardCard:key-1")));
        auto *viewport = visualItem(second, "cardContentViewport");
        QVERIFY(viewport);
        QTRY_VERIFY(visibleSceneRect(viewport).width() > 20);
        QSignalSpy chosenIntent(second, SIGNAL(chosen()));
        QSignalSpy activatedIntent(second, SIGNAL(activated()));
        QVERIFY(chosenIntent.isValid() && activatedIntent.isValid());
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
            visibleSceneRect(viewport).center().toPoint());
        QTRY_COMPARE(chosenIntent.count(), 1);
        QCOMPARE(cards->property("currentIndex").toInt(), 1);
        QVERIFY(selected().isEmpty());
        QTest::mouseDClick(window, Qt::LeftButton, Qt::NoModifier,
            visibleSceneRect(viewport).center().toPoint());
        QTRY_COMPARE(activatedIntent.count(), 1);
        QVERIFY(request("chooseSelectionItem", "key-0"));
        cards->forceActiveFocus();
        QTRY_VERIFY(cards->hasActiveFocus());
        QSignalSpy rangeIntent(second, SIGNAL(selectionRangeRequested(QString)));
        QVERIFY(rangeIntent.isValid());
        QTest::mouseClick(window, Qt::LeftButton, Qt::ShiftModifier,
            visibleSceneRect(viewport).center().toPoint());
        QCOMPARE(rangeIntent.count(), 1);
        QCOMPARE(selected().size(), 2);
        QCOMPARE(cards->property("currentIndex").toInt(), 1);
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QCOMPARE(selected().size(), 4);
        const auto all = selected();
        for (const auto modifiers : {Qt::ControlModifier | Qt::ShiftModifier,
                                     Qt::AltModifier | Qt::ShiftModifier,
                                     Qt::KeypadModifier | Qt::ShiftModifier}) {
            QTest::keyClick(window, Qt::Key_Right, modifiers);
            QCOMPARE(selected(), all);
            QCOMPARE(cards->property("currentIndex").toInt(), 1);
        }
        QTest::keyClick(window, Qt::Key_Right);
        QVERIFY(selected().isEmpty());
        QCOMPARE(cards->property("currentIndex").toInt(), 2);
        QTest::keyClick(window, Qt::Key_Right, Qt::ShiftModifier);
        QCOMPARE(selected().size(), 2);
        QTest::keyClick(window, Qt::Key_Right, Qt::ShiftModifier);
        QCOMPARE(selected().size(), 2);
        QCOMPARE(cards->property("currentIndex").toInt(), 3);
        QTest::keyClick(window, Qt::Key_Left, Qt::ShiftModifier);
        QCOMPARE(selected().size(), 1);
        const auto beforeIme = selected();
        const int beforeImeCurrent = cards->property("currentIndex").toInt();
        QInputMethodEvent preedit(QStringLiteral("中"), {});
        QCoreApplication::sendEvent(search, &preedit);
        QVERIFY(toolbar->property("selectionInputPending").toBool());
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_Left, Qt::ShiftModifier);
        QCOMPARE(selected(), beforeIme);
        QCOMPARE(cards->property("currentIndex").toInt(), beforeImeCurrent);
        QInputMethodEvent commit;
        commit.setCommitString("match");
        QCoreApplication::sendEvent(search, &commit);
        const auto afterCommit = selected();
        const int afterCommitCurrent = cards->property("currentIndex").toInt();
        if (toolbar->property("searchText").toString() != host.filterText()) {
            QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
            QTest::keyClick(window, Qt::Key_Right, Qt::ShiftModifier);
            QCOMPARE(selected(), afterCommit);
            QCOMPARE(cards->property("currentIndex").toInt(), afterCommitCurrent);
        }
        QTRY_COMPARE(host.filterText(), QString("match"));
        cards->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QCOMPARE(selected().size(), 4);
        const auto beforeTextFocus = selected();
        search->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QCOMPARE(search->property("selectedText").toString(), QString("match"));
        QTest::keyClick(window, Qt::Key_Left, Qt::ShiftModifier);
        QCOMPARE(selected(), beforeTextFocus);
        cards->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_N, Qt::ControlModifier);
        auto *editor = window->findChild<QObject *>("itemEditorDialog");
        QVERIFY(editor);
        QTRY_VERIFY(editor->property("visible").toBool());
        auto *body = editor->findChild<QQuickItem *>("itemEditorBodyField");
        QVERIFY(body);
        QVERIFY(body->setProperty("text", "editable synthetic text"));
        body->forceActiveFocus();
        QTest::keyClick(body->window(), Qt::Key_A, Qt::ControlModifier);
        QCOMPARE(body->property("selectedText").toString(), QString("editable synthetic text"));
        QTest::keyClick(body->window(), Qt::Key_Left, Qt::ShiftModifier);
        QCOMPARE(selected(), beforeTextFocus);
        QVERIFY(QMetaObject::invokeMethod(window, "selectAllItems"));
        QVERIFY(QMetaObject::invokeMethod(window, "moveSelection", Q_ARG(QVariant, 1), Q_ARG(QVariant, true)));
        QCOMPARE(selected(), beforeTextFocus);
        QTest::keyClick(body->window(), Qt::Key_Escape);
        QTRY_VERIFY(!editor->property("visible").toBool());
        QTRY_VERIFY(!window->property("selectionPruneScheduled").toBool());
        selectionPrunes.clear();
        QVERIFY(search->setProperty("text", "no matching result"));
        QTRY_COMPARE(cards->property("count").toInt(), 0);
        QTRY_VERIFY(selectionPrunes.count() >= 2);
        QTRY_VERIFY(!window->property("selectionPruneScheduled").toBool());
        cards->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_Right, Qt::ShiftModifier);
        QVERIFY(selected().isEmpty());
        QCOMPARE(cards->property("currentIndex").toInt(), -1);
        QVERIFY(!cards->property("currentItem").value<QObject *>());

        selectionPrunes.clear();
        QVERIFY(search->setProperty("text", "match"));
        QTRY_COMPARE(host.filterText(), QString("match"));
        QTRY_COMPARE(cards->property("count").toInt(), 4);
        QTRY_VERIFY(selectionPrunes.count() >= 2);
        QTRY_VERIFY(!window->property("selectionPruneScheduled").toBool());
        QCOMPARE(cards->property("currentIndex").toInt(), 0);
        QTRY_COMPARE(currentId(), QString("key-0"));
        QVERIFY(selected().isEmpty());
        QVERIFY(window->property("selectionAnchor").value<QJSValue>().toVariant().toMap().isEmpty());
        QVERIFY(window->property("selectionLead").value<QJSValue>().toVariant().toMap().isEmpty());

        QVERIFY(QMetaObject::invokeMethod(window, "clearSelectedItems"));
        QVERIFY(cards->setProperty("currentIndex", 2));
        QTRY_COMPARE(currentId(), QString("key-2"));
        auto renamed = history.resolve("key-1");
        renamed.setAlias("match alias with valid current");
        selectionPrunes.clear();
        QVERIFY(history.model()->updateItem(history.model()->rowForName("key-1"), renamed));
        QTRY_VERIFY(selectionPrunes.count() >= 2);
        QTRY_VERIFY(!window->property("selectionPruneScheduled").toBool());
        QCOMPARE(cards->property("currentIndex").toInt(), 2);
        QTRY_COMPARE(currentId(), QString("key-2"));
        QVERIFY(selected().isEmpty());
        QVERIFY(window->property("selectionAnchor").value<QJSValue>().toVariant().toMap().isEmpty());
        QVERIFY(window->property("selectionLead").value<QJSValue>().toVariant().toMap().isEmpty());

        QVERIFY(request("chooseSelectionItem", "key-2"));
        const QVariantMap expectedLead{{"boardId", "history"}, {"itemId", "key-2"}};
        QCOMPARE(window->property("selectionLead").value<QJSValue>().toVariant().toMap(), expectedLead);
        renamed.setAlias("match alias with valid lead");
        selectionPrunes.clear();
        QVERIFY(history.model()->updateItem(history.model()->rowForName("key-1"), renamed));
        QTRY_VERIFY(selectionPrunes.count() >= 2);
        QTRY_VERIFY(!window->property("selectionPruneScheduled").toBool());
        QCOMPARE(window->property("selectionLead").value<QJSValue>().toVariant().toMap(), expectedLead);
        QCOMPARE(cards->property("currentIndex").toInt(), 2);
        QTRY_COMPARE(currentId(), QString("key-2"));
        host.hidePanel();
        QVERIFY(QMetaObject::invokeMethod(window, "selectAllItems"));
        QVERIFY(selected().isEmpty());
        QVERIFY(window->property("selectionAnchor").value<QJSValue>().toVariant().toMap().isEmpty());
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickEditKeysUseStableItemTargets() {
        const QString category = "P05g-targets-" + QUuid::createUuid().toString(QUuid::Id128);
        ClipboardBoardSession history(category), favorites(category + "-favorites");
        QMimeData plainMime, richMime;
        const QByteArray plainBytes("  match survivor original\r\nexact bytes  ");
        plainMime.setData("text/plain", plainBytes);
        plainMime.setData("text/plain;charset=utf-8", plainBytes);
        richMime.setText("match independent rich body");
        richMime.setHtml("<p><b>match independent rich body</b></p>");
        ClipboardItem plain(QPixmap(), &plainMime), rich(QPixmap(), &richMime);
        plain.setName("shared"); plain.setAlias("match history alias");
        rich.setName("shared"); rich.setAlias("match favorite alias");
        history.service()->saveItemQuiet(plain);
        favorites.service()->saveItemQuiet(rich);
        QMimeData tailMime;
        tailMime.setText("match removable target");
        ClipboardItem tail(QPixmap(), &tailMime);
        tail.setName("tail");
        history.service()->saveItemQuiet(tail);
        QSignalSpy historyLoaded(history.service(), &ClipboardBoardService::deferredLoadCompleted);
        QSignalSpy favoritesLoaded(favorites.service(), &ClipboardBoardService::deferredLoadCompleted);
        history.loadFromSaveDirDeferred(); favorites.loadFromSaveDirDeferred();
        QTRY_VERIFY(history.service()->isIndexReady() && favorites.service()->isIndexReady());
        QTRY_COMPARE(historyLoaded.count(), 1);
        QTRY_COMPARE(favoritesLoaded.count(), 1);
        QTRY_COMPARE(history.model()->rowCount(), 2);
        QTRY_COMPARE(favorites.model()->rowCount(), 1);
        QTemporaryDir metadata;
        QVERIFY(metadata.isValid());
        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}}, &history, &favorites);
        QuickPanelHost host(&application, nullptr, metadata.filePath("pinboards.json"));
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        host.selectBoard("history"); host.showPanel();
        auto *window = host.window(); window->resize(1200, 360);
        auto *cards = visualItem(window->contentItem(), "clipList");
        auto *search = visualItem(window->contentItem(), "searchField");
        auto *editor = window->findChild<QObject *>("itemEditorDialog");
        auto *title = window->findChild<QQuickItem *>("itemEditorTitleField");
        auto *body = window->findChild<QQuickItem *>("itemEditorBodyField");
        auto *save = window->findChild<QQuickItem *>("saveItemEditorButton");
        auto *cancel = window->findChild<QQuickItem *>("cancelItemEditorButton");
        auto *menu = window->findChild<QObject *>("itemContextMenu");
        QVERIFY(cards && search && editor && title && body && save && cancel && menu);
        const auto rowFor = [&host](const QString &board, const QString &id) {
            const auto entries = host.selectionEntries();
            for (int row = 0; row < entries.size(); ++row) {
                const auto entry = entries.at(row).toMap();
                if (entry.value("boardId").toString() == board && entry.value("itemId").toString() == id)
                    return row;
            }
            return -1;
        };
        const auto queueEdit = [window, cards](const QString &action, const QString &board, const QString &id) {
            const QVariantMap identity{{"boardId", board}, {"itemId", id}};
            return QMetaObject::invokeMethod(window, "requestItemEdit", Qt::DirectConnection,
                Q_ARG(QVariant, action), Q_ARG(QVariant, identity),
                Q_ARG(QVariant, QVariant::fromValue(cards)), Q_ARG(QVariant, true));
        };
        const QString path = history.service()->filePathForName("shared");
        const QString favoritePath = favorites.service()->filePathForName("shared");
        LocalSaver saver;
        QTRY_COMPARE(cards->property("count").toInt(), 2);
        QVERIFY(cards->setProperty("currentIndex", rowFor("history", "shared")));
        cards->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_F2);
        QTRY_VERIFY(editor->property("opened").toBool());
        QCOMPARE(editor->property("operation").toString(), QString("rename"));
        QCOMPARE(editor->property("sourceBoardId").toString(), QString("history"));
        QCOMPARE(editor->property("itemId").toString(), QString("shared"));
        QCOMPARE(title->property("text").toString(), plain.getAlias());
        QVERIFY(title->setProperty("text", "match renamed alias"));
        clickQuickItem(window, save);
        QTRY_VERIFY(!editor->property("visible").toBool());
        QTRY_VERIFY(cards->hasActiveFocus());
        QCOMPARE(saver.loadFromFile(path).getAlias(), QString("match renamed alias"));
        QCOMPARE(favorites.resolve("shared").getAlias(), rich.getAlias());

        QTest::keyClick(window, Qt::Key_E, Qt::ControlModifier);
        QTRY_VERIFY(editor->property("opened").toBool());
        QCOMPARE(editor->property("operation").toString(), QString("text"));
        QVERIFY(body->property("text").toString().contains("match survivor original"));
        QVERIFY(body->setProperty("text", "match survivor edited body"));
        clickQuickItem(window, save);
        QTRY_VERIFY(!editor->property("visible").toBool());
        QTRY_VERIFY(cards->hasActiveFocus());
        QVERIFY(history.canUndoItemEdit("shared"));
        QCOMPARE(saver.loadFromFile(path).getMimeData()->text(), QString("match survivor edited body"));
        QTest::keyClick(window, Qt::Key_Z, Qt::ControlModifier);
        QTRY_VERIFY(!history.canUndoItemEdit("shared"));
        auto restored = saver.loadFromFileLight(path);
        QVERIFY(LocalSaver::loadMimeSection(path, restored.mimeDataFileOffset(), restored, false, true));
        QStringList actualFormats = restored.getMimeData()->formats(), expectedFormats = plainMime.formats();
        actualFormats.sort(); expectedFormats.sort();
        QCOMPARE(actualFormats, expectedFormats);
        for (const auto &format : expectedFormats)
            QCOMPARE(restored.getMimeData()->data(format), plainMime.data(format));
        QCOMPARE(restored.getAlias(), QString("match renamed alias"));
        QCOMPARE(restored.getName(), QString("shared"));
        QCOMPARE(restored.getTime(), plain.getTime());

        QVERIFY(search->setProperty("text", "match"));
        host.setGlobalSearchEnabled(true);
        QTRY_COMPARE(host.selectionEntries().size(), 3);
        QVERIFY(QMetaObject::invokeMethod(window, "toggleSelectedItem",
            Q_ARG(QVariant, QString("favorites")), Q_ARG(QVariant, QString("shared"))));
        QVERIFY(cards->setProperty("currentIndex", rowFor("history", "shared")));
        cards->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_E, Qt::ControlModifier);
        QTRY_VERIFY(editor->property("opened").toBool());
        QCOMPARE(editor->property("sourceBoardId").toString(), QString("favorites"));
        QCOMPARE(editor->property("itemId").toString(), QString("shared"));
        QCOMPARE(editor->property("operation").toString(), QString("richText"));
        QVERIFY(editor->property("textEditingAllowed").toBool());
        clickQuickItem(window, cancel);
        QTRY_VERIFY(cards->hasActiveFocus());
        QVERIFY(QMetaObject::invokeMethod(window, "clearSelectedItems"));

        // Menus capture the clicked identity and the focus preceding the popup.
        for (const auto &actionName : {"renameItemMenuItem", "editItemTextMenuItem", "undoItemEditMenuItem"}) {
            const bool undoAction = QString::fromLatin1(actionName) == "undoItemEditMenuItem";
            const bool renameAction = QString::fromLatin1(actionName) == "renameItemMenuItem";
            if (undoAction) {
                const auto details = host.itemEditorData("favorites", "shared");
                QVERIFY(host.editItemRichText("favorites", "shared", "<p>match changed menu body</p>",
                    details.value("editRevision").toString()));
                QVERIFY(favorites.canUndoItemEdit("shared"));
            }
            if (renameAction) {
                QVERIFY(QMetaObject::invokeMethod(window, "toggleSelectedItem",
                    Q_ARG(QVariant, QString("favorites")), Q_ARG(QVariant, QString("shared"))));
                QVERIFY(QMetaObject::invokeMethod(window, "toggleSelectedItem",
                    Q_ARG(QVariant, QString("history")), Q_ARG(QVariant, QString("shared"))));
            }
            QVERIFY(cards->setProperty("currentIndex", rowFor("favorites", "shared")));
            QQuickItem *favoriteCard = nullptr;
            QTRY_VERIFY((favoriteCard = cards->property("currentItem").value<QQuickItem *>()));
            QTRY_COMPARE(favoriteCard->property("sourceBoardId").toString(), QString("favorites"));
            QVERIFY(cards->setProperty("currentIndex", rowFor("history", "shared")));
            search->forceActiveFocus();
            QTRY_VERIFY(search->hasActiveFocus());
            clickQuickItem(window, favoriteCard, Qt::RightButton);
            QTRY_VERIFY(menu->property("opened").toBool());
            QCOMPARE(menu->property("sourceBoardId").toString(), QString("favorites"));
            QCOMPARE(menu->property("returnFocusItem").value<QQuickItem *>(), search);
            auto *action = window->findChild<QQuickItem *>(actionName);
            QVERIFY(action && action->isEnabled() && action->isVisible());
            auto *menuShortcut = action->findChild<QObject *>("menuItemShortcut");
            QVERIFY(menuShortcut);
            QTRY_VERIFY(menuShortcut->property("enabled").toBool());
            action->forceActiveFocus();
            QTRY_VERIFY(action->hasActiveFocus());
            if (renameAction)
                QCOMPARE(menu->property("itemIds").value<QJSValue>().toVariant().toList().size(), 2);
            auto *menuWindow = action->window();
            QVERIFY(menuWindow && menuWindow != window);
            const Qt::Key key = renameAction ? Qt::Key_F2 : undoAction ? Qt::Key_Z : Qt::Key_E;
            const auto modifiers = renameAction ? Qt::NoModifier : Qt::ControlModifier;
            QSignalSpy shortcutActivated(menuShortcut, SIGNAL(activated()));
            QSignalSpy shortcutAmbiguous(menuShortcut, SIGNAL(activatedAmbiguously()));
            QVERIFY(shortcutActivated.isValid());
            QVERIFY(shortcutAmbiguous.isValid());
            const auto describeObject = [](const QObject *object) {
                return object ? QStringLiteral("%1/%2")
                    .arg(QString::fromLatin1(object->metaObject()->className()), object->objectName())
                    : QStringLiteral("<none>");
            };
            QStringList keyEvents;
            struct KeyRouteObserver final : QObject {
                QStringList *events = nullptr;
                bool eventFilter(QObject *watched, QEvent *event) override {
                    if (event->type() == QEvent::Shortcut) {
                        const auto *shortcutEvent = static_cast<QShortcutEvent *>(event);
                        events->append(QStringLiteral("Shortcut target=%1 id=%2 ambiguous=%3")
                            .arg(watched->objectName()).arg(shortcutEvent->shortcutId())
                            .arg(shortcutEvent->isAmbiguous()));
                    } else if (event->type() == QEvent::ShortcutOverride
                        || event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease) {
                        const auto *keyEvent = static_cast<QKeyEvent *>(event);
                        events->append(QStringLiteral("%1 target=%2 key=%3 modifiers=%4 acceptedBefore=%5")
                            .arg(QString::fromLatin1(QMetaEnum::fromType<QEvent::Type>()
                                .valueToKey(event->type())))
                            .arg(watched->objectName()).arg(keyEvent->key())
                            .arg(static_cast<int>(keyEvent->modifiers())).arg(keyEvent->isAccepted()));
                    }
                    return false;
                }
            } keyObserver;
            keyObserver.events = &keyEvents;
            qApp->installEventFilter(&keyObserver);
            const auto removeKeyObserver = qScopeGuard([&] { qApp->removeEventFilter(&keyObserver); });
            const auto routeState = [&] {
                const auto *focused = menuWindow->activeFocusItem();
                const auto appFocusWindow = QGuiApplication::focusWindow();
                return QStringLiteral("appState=%1 appFocus=%2 panelActive=%3 menuActive=%4 menuFocus=%5 shortcutActivated=%6 shortcutAmbiguous=%7 events=[%8]")
                    .arg(static_cast<int>(QGuiApplication::applicationState()))
                    .arg(describeObject(appFocusWindow))
                    .arg(window->isActive()).arg(menuWindow->isActive())
                    .arg(describeObject(focused))
                    .arg(shortcutActivated.count()).arg(shortcutAmbiguous.count())
                    .arg(keyEvents.join(QStringLiteral(" | ")));
            };
            const QString beforeKey = routeState();
            QTest::keyClick(menuWindow, key, modifiers);
            QTRY_VERIFY2(shortcutActivated.count() == 1,
                qPrintable(QStringLiteral("key=%1 %2 before={%3} after={%4}")
                    .arg(QKeySequence(QKeyCombination(modifiers, key)).toString())
                    .arg(QString::fromLatin1(actionName)).arg(beforeKey, routeState())));
            QTRY_VERIFY2(!menu->property("visible").toBool(),
                qPrintable(QStringLiteral("shortcut activated but menu remained visible: %1")
                    .arg(routeState())));
            QCOMPARE(shortcutAmbiguous.count(), 0);
            if (undoAction) {
                QTRY_VERIFY(!favorites.canUndoItemEdit("shared"));
                QTRY_VERIFY(search->hasActiveFocus());
                QVERIFY(!editor->property("visible").toBool());
                continue;
            }
            QTRY_VERIFY(editor->property("opened").toBool());
            QCOMPARE(editor->property("sourceBoardId").toString(), QString("favorites"));
            QCOMPARE(editor->property("itemId").toString(), QString("shared"));
            if (QString::fromLatin1(actionName) == "renameItemMenuItem")
                QCOMPARE(title->property("text").toString(), rich.getAlias());
            else
                QCOMPARE(editor->property("operation").toString(), QString("richText"));
            QCOMPARE(editor->property("returnFocusItem").value<QQuickItem *>(), search);
            clickQuickItem(window, cancel);
            QTRY_VERIFY(!editor->property("visible").toBool());
            QTRY_VERIFY2(search->hasActiveFocus(), qPrintable(QString(
                "action=%1 windowActive=%2 popupOpen=%3 focus=%4")
                .arg(QString::fromLatin1(actionName))
                .arg(window->isActive())
                .arg(window->property("popupOpen").toBool())
                .arg(window->activeFocusItem() ? window->activeFocusItem()->objectName() : "<none>")));
            if (renameAction)
                QVERIFY(QMetaObject::invokeMethod(window, "clearSelectedItems"));
        }
        auto restoredRich = saver.loadFromFileLight(favoritePath);
        QVERIFY(LocalSaver::loadMimeSection(favoritePath, restoredRich.mimeDataFileOffset(), restoredRich, false, true));
        for (const auto &format : richMime.formats())
            QCOMPARE(restoredRich.getMimeData()->data(format), richMime.data(format));

        // Synchronous mutations precede callLater, so row changes cannot redirect the request.
        cards->forceActiveFocus();
        QVERIFY(queueEdit("rename", "history", "shared"));
        const int beforeMove = history.model()->rowForName("shared");
        QVERIFY(history.model()->moveItemToRow(beforeMove, 1 - beforeMove));
        QVERIFY(history.model()->rowForName("shared") != beforeMove);
        QTRY_VERIFY(editor->property("opened").toBool());
        QCOMPARE(editor->property("sourceBoardId").toString(), QString("history"));
        QCOMPARE(editor->property("itemId").toString(), QString("shared"));
        QCOMPARE(title->property("text").toString(), QString("match renamed alias"));
        clickQuickItem(window, cancel);
        QTRY_VERIFY(cards->hasActiveFocus());
        QSignalSpy opened(editor, SIGNAL(opened()));
        QVERIFY(opened.isValid());
        QVERIFY(queueEdit("rename", "history", "tail"));
        QVERIFY(history.model()->removeItemAt(history.model()->rowForName("tail")));
        QVERIFY(queueEdit("rename", "history", "shared"));
        QTRY_VERIFY(editor->property("opened").toBool());
        QCOMPARE(opened.count(), 1);
        QCOMPARE(editor->property("itemId").toString(), QString("shared"));
        clickQuickItem(window, cancel);
        QTRY_VERIFY(cards->hasActiveFocus());
        opened.clear();
        QVERIFY(queueEdit("rename", "favorites", "shared"));
        QVERIFY(search->setProperty("text", "survivor"));
        QCOMPARE(rowFor("favorites", "shared"), -1);
        QVERIFY(queueEdit("rename", "history", "shared"));
        QTRY_VERIFY(editor->property("opened").toBool());
        QCOMPARE(opened.count(), 1);
        QCOMPARE(editor->property("sourceBoardId").toString(), QString("history"));
        QCOMPARE(title->property("text").toString(), QString("match renamed alias"));
        clickQuickItem(window, cancel);
        QTRY_VERIFY(cards->hasActiveFocus());
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickEditKeysRespectFocusImeAndSelection() {
        QTest::failOnWarning(QRegularExpression(".*(Binding loop detected|ReferenceError|TypeError|Unable to assign).*"));
        const QString category = "P05g-gates-" + QUuid::createUuid().toString(QUuid::Id128);
        ClipboardBoardSession history(category);
        QVERIFY(history.appendLoaded(sample("command-item", "match first body")));
        QVERIFY(history.appendLoaded(sample("second-command-item", "match second body")));
        QMimeData imageMime;
        QImage image(2, 2, QImage::Format_RGB32); image.fill(Qt::blue);
        imageMime.setImageData(image);
        ClipboardItem imageItem(QPixmap(), &imageMime); imageItem.setName("image-item");
        QVERIFY(history.appendLoaded(imageItem));
        ClipboardQuickModel model(&history);
        QSortFilterProxyModel filter;
        filter.setFilterRole(ClipboardQuickModel::PreviewTextRole); filter.setSourceModel(&model);
        QScopedPointer<QObject> probe;
        QQmlApplicationEngine engine;
        QQmlComponent component(&engine);
        component.setData(selectionCommandProbeSource(), QUrl());
        probe.reset(component.create());
        QVERIFY2(probe, qPrintable(component.errorString()));
        probe->setProperty("itemModel", QVariant::fromValue<QObject *>(&filter));
        probe->setProperty("boardPalette", QStringList{QStringLiteral("#E96766")});
        probe->setProperty("selectionSnapshot", QVariantList{
            QVariantMap{{"boardId", "history"}, {"itemId", "command-item"}, {"contentType", int(Text)}, {"alias", "first alias"}},
            QVariantMap{{"boardId", "history"}, {"itemId", "second-command-item"}, {"contentType", int(Text)}, {"alias", "second alias"}},
            QVariantMap{{"boardId", "history"}, {"itemId", "image-item"}, {"contentType", int(Image)}, {"alias", "image alias"}}});
        probe->setProperty("navigationBoards", QVariantList{QVariantMap{
            {"boardId", "history"}, {"title", "history"}, {"kind", "history"}, {"color", "#4a90e2"}}});
        probe->setProperty("uiFontFamily", QApplication::font().family());
        engine.rootContext()->setContextProperty("panel", probe.data());
        engine.load(QUrl("qrc:/p02/qml/Main.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window); window->show();
        auto *cards = visualItem(window->contentItem(), "clipList");
        auto *search = visualItem(window->contentItem(), "searchField");
        auto *toolbar = visualItem(window->contentItem(), "panelToolbar");
        auto *editor = window->findChild<QObject *>("itemEditorDialog");
        auto *title = window->findChild<QQuickItem *>("itemEditorTitleField");
        auto *body = window->findChild<QQuickItem *>("itemEditorBodyField");
        QVERIFY(cards && search && toolbar && editor && title && body);
        QTRY_COMPARE(cards->property("count").toInt(), 3);
        QSignalSpy opened(editor, SIGNAL(opened()));
        QVERIFY(opened.isValid());
        const auto editKeys = [window, editor] {
            auto *content = editor->property("contentItem").value<QQuickItem *>();
            auto *targetWindow = editor->property("visible").toBool() && content && content->window()
                ? content->window() : window;
            QTest::keyClick(targetWindow, Qt::Key_F2);
            QTest::keyClick(targetWindow, Qt::Key_E, Qt::ControlModifier);
            QTest::keyClick(targetWindow, Qt::Key_Z, Qt::ControlModifier);
            QCoreApplication::processEvents();
        };
        const auto commandCounts = [&probe, &opened] {
            return QList<int>{opened.count(), probe->property("editorReadCount").toInt(),
                probe->property("itemUndoCount").toInt()};
        };
        cards->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_F2);
        QTRY_VERIFY(editor->property("opened").toBool());
        QCOMPARE(title->property("text").toString(), QString("first alias"));
        QCOMPARE(probe->property("editorReadCount").toInt(), 0);
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(cards->hasActiveFocus());
        QTest::keyClick(window, Qt::Key_E, Qt::ControlModifier);
        QTRY_VERIFY(editor->property("opened").toBool());
        QCOMPARE(probe->property("editorReadCount").toInt(), 1);
        QTRY_VERIFY(body->hasActiveFocus());
        const QString initialText = body->property("text").toString();
        QTest::keyClick(body->window(), Qt::Key_End, Qt::ControlModifier);
        QTest::keyClick(body->window(), Qt::Key_X);
        QTRY_COMPARE(body->property("text").toString(), initialText + 'x');
        QTest::keyClick(body->window(), Qt::Key_Z, Qt::ControlModifier);
        QTRY_COMPARE(body->property("text").toString(), initialText);
        QCOMPARE(probe->property("itemUndoCount").toInt(), 0);
        const auto editorCounts = commandCounts();
        editKeys();
        QCOMPARE(commandCounts(), editorCounts);
        QVERIFY(editor->property("visible").toBool());
        QTest::keyClick(body->window(), Qt::Key_Escape);
        QTRY_VERIFY(cards->hasActiveFocus());

        const auto noCommands = commandCounts();
        search->forceActiveFocus();
        editKeys();
        QCOMPARE(commandCounts(), noCommands);
        cards->forceActiveFocus();
        for (const auto modifiers : {Qt::ShiftModifier, Qt::AltModifier, Qt::KeypadModifier}) {
            QTest::keyClick(window, Qt::Key_F2, modifiers);
            QTest::keyClick(window, Qt::Key_E, Qt::ControlModifier | modifiers);
            QTest::keyClick(window, Qt::Key_Z, Qt::ControlModifier | modifiers);
        }
        for (const auto key : {Qt::Key_F2, Qt::Key_E, Qt::Key_Z}) {
            QKeyEvent repeated(QEvent::KeyPress, key,
                key == Qt::Key_F2 ? Qt::NoModifier : Qt::ControlModifier, QString(), true);
            QCoreApplication::sendEvent(window, &repeated);
        }
        QCoreApplication::processEvents();
        QCOMPARE(commandCounts(), noCommands);
        QInputMethodEvent composing(QStringLiteral("中"), {});
        QCoreApplication::sendEvent(search, &composing);
        QVERIFY(toolbar->property("selectionInputPending").toBool());
        editKeys();
        QCOMPARE(commandCounts(), noCommands);
        QInputMethodEvent finish;
        QCoreApplication::sendEvent(search, &finish);
        QTRY_VERIFY(!toolbar->property("selectionInputPending").toBool());
        QCoreApplication::processEvents();
        // Deliberately hold the host query behind the displayed search field.
        QVERIFY(probe->setProperty("searchQuery", "uncommitted host query"));
        QVERIFY(toolbar->property("searchText").toString() != probe->property("searchQuery").toString());
        editKeys();
        QCOMPARE(commandCounts(), noCommands);
        QVERIFY(probe->setProperty("searchQuery", ""));
        QTest::keyClick(window, Qt::Key_N, Qt::ControlModifier);
        QTRY_VERIFY(editor->property("opened").toBool());
        const auto popupCounts = commandCounts();
        editKeys();
        QCOMPARE(commandCounts(), popupCounts);
        QCOMPARE(editor->property("operation").toString(), QString("create"));
        QTest::keyClick(body->window(), Qt::Key_Escape);
        QTRY_VERIFY(cards->hasActiveFocus());

        QVERIFY(QMetaObject::invokeMethod(window, "toggleSelectedItem",
            Q_ARG(QVariant, QString("history")), Q_ARG(QVariant, QString("command-item"))));
        QVERIFY(QMetaObject::invokeMethod(window, "toggleSelectedItem",
            Q_ARG(QVariant, QString("history")), Q_ARG(QVariant, QString("second-command-item"))));
        const auto multiCounts = commandCounts();
        editKeys();
        QCOMPARE(commandCounts(), multiCounts);
        QVERIFY(QMetaObject::invokeMethod(window, "toggleSelectedItem",
            Q_ARG(QVariant, QString("history")), Q_ARG(QVariant, QString("second-command-item"))));
        QVERIFY(cards->setProperty("currentIndex", 1));
        QTest::keyClick(window, Qt::Key_E, Qt::ControlModifier);
        QTRY_VERIFY(editor->property("opened").toBool());
        QCOMPARE(editor->property("itemId").toString(), QString("command-item"));
        QTest::keyClick(body->window(), Qt::Key_Escape);
        QTRY_VERIFY(cards->hasActiveFocus());
        QVERIFY(QMetaObject::invokeMethod(window, "clearSelectedItems"));
        QVERIFY(cards->setProperty("currentIndex", 2));
        QVERIFY(probe->setProperty("imageEditBusy", true));
        const auto busyCounts = commandCounts();
        QTest::keyClick(window, Qt::Key_E, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_Z, Qt::ControlModifier);
        QCoreApplication::processEvents();
        QCOMPARE(commandCounts(), busyCounts);
        QVERIFY(probe->setProperty("imageEditBusy", false));
        QTest::keyClick(window, Qt::Key_Z, Qt::ControlModifier);
        QTRY_COMPARE(probe->property("itemUndoCount").toInt(), 1);
        const auto undoTarget = probe->property("lastUndoTarget").value<QJSValue>().toVariant().toMap();
        QCOMPARE(undoTarget.value("boardId").toString(), QString("history"));
        QCOMPARE(undoTarget.value("itemId").toString(), QString("image-item"));
        QVERIFY(search->setProperty("text", "no matching result"));
        QTRY_COMPARE(cards->property("count").toInt(), 0);
        QTRY_COMPARE(cards->property("currentIndex").toInt(), -1);
        cards->forceActiveFocus();
        const auto emptyCounts = commandCounts();
        editKeys();
        QCOMPARE(commandCounts(), emptyCounts);
        QVERIFY(!editor->property("visible").toBool());
        window->hide();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickItemMenuKeepsIconAndLabelColumns() {
        QTest::failOnWarning(QRegularExpression(".*(Binding loop detected|ReferenceError|TypeError).*"));
        auto *settings = MPasteSettings::getInst();
        const auto originalTheme = settings->getThemeMode();
        const auto restoreTheme = qScopeGuard([&] { settings->setThemeMode(originalTheme); });
        const QDir artifacts(QDir(RuntimeProfile::rootDir()).filePath("artifacts"));
        QVERIFY(QDir().mkpath(artifacts.path()));
        for (const bool dark : {false, true}) {
            settings->setThemeMode(dark ? MPasteSettings::ThemeDark : MPasteSettings::ThemeLight);
            ClipboardBoardSession history("P04ar-menu-" + QUuid::createUuid().toString(QUuid::Id128));
            QMimeData mime;
            mime.setText("Synthetic menu sample");
            mime.setHtml("<p>Synthetic <b>menu</b> sample</p>");
            ClipboardItem item(QPixmap(), &mime);
            item.setName("menu-rich-item");
            history.service()->saveItem(item);
            QVERIFY(QFileInfo::exists(history.service()->filePathForName(item.getName())));
            QVERIFY(history.appendLoaded(item));
            QTemporaryDir metadata;
            QVERIFY(metadata.isValid());
            ClipboardApplication application({{"history", &history}}, &history, nullptr);
            QuickPanelHost host(&application, nullptr, metadata.filePath("pinboards.json"));
            QString error;
            QVERIFY2(host.initialize(&error), qPrintable(error));
            QVERIFY2(host.createBoard(QStringLiteral("菜单目标看板"), "#8071BD"), qPrintable(host.status()));
            const QString targetId = host.navigationBoards().constLast().toMap().value("boardId").toString();
            host.selectBoard("history");
            const auto persistedDetails = host.itemEditorData("history", item.getName());
            QVERIFY2(persistedDetails.value("canEditRichText").toBool(),
                qPrintable(persistedDetails.value("error").toString()));
            host.showPanel();
            const auto closePanel = qScopeGuard([&] { host.hidePanel(); });
            auto *window = host.window();
            auto *cards = visualItem(window->contentItem(), "clipList");
            auto *menu = window->findChild<QObject *>("itemContextMenu");
            auto *boardMenu = window->findChild<QObject *>("boardContextMenu");
            QVERIFY(cards && menu && boardMenu);
            QTRY_COMPARE(cards->property("count").toInt(), 1);
            QQuickItem *card = nullptr;
            QTRY_VERIFY((card = cards->property("currentItem").value<QQuickItem *>()));
            clickQuickItem(window, card, Qt::RightButton);
            QTRY_VERIFY(menu->property("opened").toBool());
            QCOMPARE(menu->property("sourceBoardId").toString(), QString("history"));
            QCOMPARE(menu->property("itemId").toString(), item.getName());
            QVERIFY(!boardMenu->property("actionColumns").toBool());
            const QMap<QString, QString> hints{{"renameItemMenuItem", "F2"},
                {"editItemTextMenuItem", "Ctrl+E"}, {"undoItemEditMenuItem", "Ctrl+Z"},
                {"expandedPreviewMenuItem", ""}, {"saveItemToFileMenuItem", ""},
                {"addItemsToPasteStackMenuItem", ""}};
            QQuickWindow *menuWindow = nullptr;
            QList<QQuickItem *> menuIcons;
            qreal labelLeft = -1;
            for (auto it = hints.cbegin(); it != hints.cend(); ++it) {
                auto *action = window->findChild<QQuickItem *>(it.key());
                QVERIFY(action && action->isVisible());
                auto *content = action->property("contentItem").value<QQuickItem *>();
                QVERIFY(content);
                auto *icon = visualItem(content, "menuActionIcon");
                auto *label = visualItem(content, "menuActionLabel");
                auto *hint = visualItem(content, "menuActionShortcut");
                QVERIFY(icon && label && hint && icon->isVisible() && label->isVisible());
                menuIcons.append(icon);
                menuWindow = action->window();
                QVERIFY(menuWindow && menuWindow != window);
                QVERIFY(!icon->property("name").toString().isEmpty());
                const auto iconRect = icon->mapRectToItem(action, icon->boundingRect());
                const auto labelRect = label->mapRectToItem(action, label->boundingRect());
                QVERIFY(iconRect.right() + 8 <= labelRect.left());
                QVERIFY(labelRect.width() + 0.5 >= label->implicitWidth());
                if (labelLeft < 0) labelLeft = labelRect.left();
                QVERIFY(qAbs(labelLeft - labelRect.left()) < 0.5);
                QCOMPARE(hint->property("text").toString(), it.value());
                QCOMPARE(hint->isVisible(), !it.value().isEmpty());
                if (hint->isVisible()) {
                    const auto hintRect = hint->mapRectToItem(action, hint->boundingRect());
                    QVERIFY(labelRect.right() + 20 <= hintRect.left());
                    QVERIFY(qAbs(hintRect.right() - (action->width()
                        - action->property("rightPadding").toDouble())) < 0.5);
                }
            }
            QImage menuFrame;
            QString missingIcon;
            const auto iconsPainted = [&] {
                menuFrame = menuWindow->grabWindow();
                if (menuFrame.isNull()) return false;
                const qreal sx = qreal(menuFrame.width()) / menuWindow->width();
                const qreal sy = qreal(menuFrame.height()) / menuWindow->height();
                for (auto *icon : menuIcons) {
                    const auto rect = icon->mapRectToScene(icon->boundingRect());
                    const auto pixels = QRectF(rect.x() * sx, rect.y() * sy,
                        rect.width() * sx, rect.height() * sy).toAlignedRect().intersected(menuFrame.rect());
                    if (pixels.isEmpty()) return false;
                    const auto background = menuFrame.pixelColor(pixels.left(), pixels.center().y());
                    int inkPixels = 0;
                    for (int y = pixels.top(); y <= pixels.bottom(); ++y)
                        for (int x = pixels.left(); x <= pixels.right(); ++x) {
                            const auto pixel = menuFrame.pixelColor(x, y);
                            if (qAbs(pixel.red() - background.red())
                                + qAbs(pixel.green() - background.green())
                                + qAbs(pixel.blue() - background.blue()) > 60) ++inkPixels;
                        }
                    if (inkPixels < 10) {
                        missingIcon = icon->property("name").toString();
                        return false;
                    }
                }
                return true;
            };
            QTRY_VERIFY2(iconsPainted(), qPrintable("Missing painted menu icon: " + missingIcon));
            auto *edit = window->findChild<QQuickItem *>("editItemTextMenuItem");
            auto *undo = window->findChild<QQuickItem *>("undoItemEditMenuItem");
            QVERIFY(edit && undo && !undo->isEnabled());
            QSignalSpy triggered(edit, SIGNAL(triggered()));
            QVERIFY(triggered.isValid());
            edit->forceActiveFocus();
            QTRY_VERIFY(edit->property("highlighted").toBool());
            auto *editIcon = visualItem(edit->property("contentItem").value<QQuickItem *>(), "menuActionIcon");
            auto *tokens = window->property("presentationTokens").value<QObject *>();
            QVERIFY(tokens && editIcon);
            QCOMPARE(editIcon->property("color").value<QColor>(), tokens->property("highlightedText").value<QColor>());
            const QString theme = dark ? "dark" : "light";
            QTRY_VERIFY(iconsPainted());
            QVERIFY(menuFrame.save(artifacts.filePath("p04ar-menu-" + theme + ".png")));
            // The submenu heading is created by the parent menu delegate; inspect it
            // after resolving the submenu object, then verify its arrow slot.
            auto *submenu = window->findChild<QObject *>("addItemToBoardMenu");
            QVERIFY(submenu);
            QQuickItem *heading = nullptr;
            for (auto *candidate : window->findChildren<QQuickItem *>()) {
                const auto candidateSubmenu = candidate->property("subMenu").value<QObject *>();
                if (candidateSubmenu && (candidateSubmenu == submenu
                    || candidateSubmenu->objectName() == QStringLiteral("addItemToBoardMenu"))) {
                    heading = candidate;
                    break;
                }
            }
            QVERIFY2(heading, "submenu delegate was not created");
            auto *headingContent = heading->property("contentItem").value<QQuickItem *>();
            auto *headingLabel = visualItem(headingContent, "menuActionLabel");
            auto *arrow = heading->property("arrow").value<QQuickItem *>();
            QVERIFY(headingLabel && arrow && arrow->isVisible());
            QVERIFY(headingLabel->mapRectToItem(heading, headingLabel->boundingRect()).right()
                + 7 <= arrow->x());
            QVERIFY(QMetaObject::invokeMethod(submenu, "open"));
            QTRY_VERIFY(submenu->property("opened").toBool());
            auto *target = window->findChild<QQuickItem *>("addItemToBoardMenuItem:" + targetId);
            QVERIFY(target && target->property("actionColumns").toBool());
            const QPointer<QQuickWindow> submenuWindow = target->window();
            QVERIFY(QMetaObject::invokeMethod(submenu, "close"));
            QTRY_VERIFY(!submenu->property("visible").toBool());
            restoreOffscreenPopupFocus(menuWindow, submenuWindow);
            if (QGuiApplication::platformName() == QStringLiteral("offscreen"))
                QTRY_COMPARE(QGuiApplication::focusWindow(), menuWindow);
            edit->forceActiveFocus();
            QTRY_VERIFY(edit->hasActiveFocus());
            QTRY_VERIFY(edit->property("highlighted").toBool());
            QTest::keyClick(menuWindow, Qt::Key_Space);
            QTRY_COMPARE(triggered.count(), 1);
            QTRY_VERIFY(!menu->property("visible").toBool());
            auto *editor = window->findChild<QObject *>("itemEditorDialog");
            auto *editorBody = window->findChild<QQuickItem *>("itemEditorBodyField");
            QVERIFY(editor && editorBody);
            QTRY_VERIFY(editor->property("opened").toBool());
            QCOMPARE(editor->property("operation").toString(), QString("richText"));
            QCOMPARE(editor->property("sourceBoardId").toString(), QString("history"));
            QCOMPARE(editor->property("itemId").toString(), item.getName());
            QTest::keyClick(editorBody->window(), Qt::Key_Escape);
            QTRY_VERIFY(!editor->property("visible").toBool());
            QCOMPARE(history.resolve(item.getName()).getMimeData()->html(), mime.html());
        }
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickFloatingSurfacesFitWorkAreaAndCloseWithPanel() {
        QTest::failOnWarning(QRegularExpression(".*Binding loop detected.*"));
        auto *settings = MPasteSettings::getInst();
        const auto originalTheme = settings->getThemeMode();
        const auto restoreTheme = qScopeGuard([&] {
            settings->setThemeMode(originalTheme);
            settings->saveSettings();
        });
        const QDir artifacts(QDir(RuntimeProfile::rootDir()).filePath("artifacts"));
        QVERIFY(QDir().mkpath(artifacts.path()));
        for (bool dark : {false, true}) {
            settings->setThemeMode(dark ? MPasteSettings::ThemeDark : MPasteSettings::ThemeLight);
            const QString theme = dark ? "dark" : "light";
            ClipboardBoardSession history("P04z-floating-" + QUuid::createUuid().toString(QUuid::Id128));
            QMimeData mime;
            mime.setText("Format sample\nA second line of editable text.");
            mime.setHtml("<p>Format sample</p><p>A second line of editable text.</p>");
            ClipboardItem item(QPixmap(), &mime);
            item.setName("floating-rich-item");
            item.setAlias(QStringLiteral("气泡编辑样本"));
            history.service()->saveItemQuiet(item);
            history.loadFromSaveDirDeferred();
            QTRY_VERIFY(history.service()->isIndexReady());
            QTRY_COMPARE(history.model()->rowCount(), 1);
            QFile originalFile(history.service()->filePathForName(item.getName()));
            QVERIFY(originalFile.open(QIODevice::ReadOnly));
            const QByteArray originalBytes = originalFile.readAll();
            originalFile.close();
            ClipboardApplication application({{"history", &history}}, &history, nullptr);
            QuickPanelHost host(&application);
            QString error;
            QVERIFY2(host.initialize(&error), qPrintable(error));
            host.showPanel();
            auto *window = host.window();
            const auto closePanel = qScopeGuard([&] { host.hidePanel(); });
            QTRY_VERIFY(!host.availableWorkArea().isEmpty());
            QCOMPARE(host.availableWorkArea(), window->screen()->availableGeometry());
            auto *cards = visualItem(window->contentItem(), "clipList");
            auto *editor = window->findChild<QObject *>("itemEditorDialog");
            auto *body = window->findChild<QQuickItem *>("itemEditorBodyField");
            auto *editorHeader = window->findChild<QQuickItem *>("itemEditorHeader");
            auto *cancel = window->findChild<QQuickItem *>("cancelItemEditorButton");
            auto *save = window->findChild<QQuickItem *>("saveItemEditorButton");
            auto *preview = window->findChild<QObject *>("expandedPreviewDialog");
            QVERIFY(cards && editor && body && editorHeader && cancel && save && preview);
            QTRY_COMPARE(cards->property("count").toInt(), 1);
            cards->forceActiveFocus();
            QTest::keyClick(window, Qt::Key_E, Qt::ControlModifier);
            QTRY_VERIFY(editor->property("opened").toBool());
            QTRY_VERIFY(body->window() && body->window() != window);
            auto *editorWindow = body->window();
            auto *editorContent = editor->property("contentItem").value<QQuickItem *>();
            QVERIFY(editorContent);
            QPointer<QQuickWindow> ownedEditorWindow(editorWindow);
            QTRY_VERIFY(host.availableWorkArea().adjusted(7, 7, -7, -7).contains(editorWindow->geometry()));
            QVERIFY(editorWindow->height() > window->height());
            QVERIFY(editorWindow->y() < window->y());
            QCOMPARE(editor->property("sourceBoardId").toString(), QString("history"));
            QCOMPARE(editor->property("itemId").toString(), item.getName());
            QTRY_COMPARE(editor->property("richTextEditing").toBool(), true);
            QTRY_COMPARE(editor->property("pasteReferenceStyle").toBool(), !dark);
            QCOMPARE(editor->property("dim").toBool(), dark);
            const QString revision = editor->property("editRevision").toString();
            QVERIFY(!revision.isEmpty());
            QTRY_VERIFY(body->hasActiveFocus());
            QTRY_VERIFY(qAbs(editorHeader->height() - 32.0) < 0.5);
            QTest::keyClick(editorWindow, Qt::Key_Tab);
            QTRY_VERIFY(cancel->hasActiveFocus());
            QTest::keyClick(editorWindow, Qt::Key_Tab);
            QTRY_VERIFY(save->hasActiveFocus());
            QTest::keyClick(editorWindow, Qt::Key_Tab);
            QTRY_VERIFY(body->hasActiveFocus());
            QTest::keyClick(editorWindow, Qt::Key_Backtab, Qt::ShiftModifier);
            QTRY_VERIFY(save->hasActiveFocus());
            body->forceActiveFocus();
            QVERIFY(QMetaObject::invokeMethod(body, "selectAll", Qt::DirectConnection));
            const QStringList formatButtons{
                "itemEditorBoldButton", "itemEditorItalicButton",
                "itemEditorUnderlineButton", "itemEditorStrikeoutButton"};
            for (const auto &name : formatButtons) {
                auto *button = visualItem(editorContent, name);
                QVERIFY2(button && button->isVisible() && button->isEnabled(), qPrintable(name));
                clickQuickItem(window, button);
                QTRY_VERIFY(button->property("checked").toBool());
            }
            QTextDocument formatted;
            formatted.setHtml(body->property("text").toString());
            const QTextCursor selected = formatted.find("Format sample");
            QVERIFY(!selected.isNull());
            QCOMPARE(selected.charFormat().fontWeight(), int(QFont::Bold));
            QVERIFY(selected.charFormat().fontItalic());
            QVERIFY(selected.charFormat().fontUnderline());
            QVERIFY(selected.charFormat().fontStrikeOut());
            QCOMPARE(editor->property("editRevision").toString(), revision);
            QVERIFY(editorWindow->grabWindow().save(artifacts.filePath("p04z-editor-" + theme + ".png")));
            const QRect combined = window->geometry().united(editorWindow->geometry());
            QImage composition(combined.size() * window->devicePixelRatio(), QImage::Format_ARGB32_Premultiplied);
            composition.setDevicePixelRatio(window->devicePixelRatio());
            composition.fill(Qt::transparent);
            {
                QPainter painter(&composition);
                painter.drawImage(window->position() - combined.topLeft(), window->grabWindow());
                painter.drawImage(editorWindow->position() - combined.topLeft(), editorWindow->grabWindow());
            }
            QVERIFY(composition.save(artifacts.filePath("p04z-editor-panel-" + theme + ".png")));

            body->forceActiveFocus();
            QInputMethodEvent composing(QStringLiteral("编"), {});
            QCoreApplication::sendEvent(body, &composing);
            QTRY_VERIFY(editor->property("inputMethodComposing").toBool());
            for (const auto &name : formatButtons)
                QVERIFY(!visualItem(editorContent, name)->isEnabled());
            QInputMethodEvent finish;
            QCoreApplication::sendEvent(body, &finish);
            QTRY_VERIFY(!editor->property("inputMethodComposing").toBool());
            // A parent-local negative origin also exercises a short work area without moving the desktop.
            const QRectF shortGlobal(QPointF(host.availableWorkArea().topLeft()), QSizeF(720, 220));
            const QRectF shortArea = shortGlobal.translated(-window->position());
            QVERIFY(shortArea.x() < 0 || shortArea.y() < 0);
            QVERIFY(editor->setProperty("availableWorkArea", shortArea));
            QTRY_VERIFY(shortGlobal.adjusted(7, 7, -7, -7).contains(QRectF(editorWindow->geometry())));
            QTRY_VERIFY(qAbs(editorHeader->height() - 28.0) < 0.5);
            QTRY_VERIFY(editor->property("compact").toBool());
            QCOMPARE(editor->property("pasteReferenceStyle").toBool(), false);
            QCOMPARE(editor->property("dim").toBool(), true);
            QTRY_VERIFY(visibleSceneRect(body).height() >= 12);
            QTRY_VERIFY(visibleSceneRect(cancel).height() >= 20);
            QTRY_VERIFY(visibleSceneRect(save).height() >= 20);
            QVERIFY(editorWindow->grabWindow().save(artifacts.filePath("p04z-editor-short-" + theme + ".png")));
            host.hidePanel();
            QTRY_VERIFY(!editor->property("visible").toBool());
            QTRY_VERIFY(!ownedEditorWindow || !ownedEditorWindow->isVisible());
            QTRY_VERIFY(editor->property("sourceBoardId").toString().isEmpty());
            QVERIFY(originalFile.open(QIODevice::ReadOnly));
            QCOMPARE(originalFile.readAll(), originalBytes);
            originalFile.close();

            host.showPanel();
            QTRY_VERIFY(window->isVisible() && window->isActive() && host.presentationVisible());
            cards->forceActiveFocus();
            QTRY_VERIFY(cards->hasActiveFocus());
            QTest::keyClick(window, Qt::Key_Space);
            QTRY_VERIFY2(preview->property("opened").toBool(), qPrintable(QString("active=%1 focus=%2 popup=%3 current=%4")
                .arg(window->isActive()).arg(window->activeFocusItem() ? window->activeFocusItem()->objectName() : QString())
                .arg(window->property("popupOpen").toBool()).arg(cards->property("currentIndex").toInt())));
            auto *previewBody = preview->findChild<QQuickItem *>("expandedPreviewBody");
            auto *previewSurface = preview->findChild<QQuickItem *>("expandedPreviewSurface");
            auto *previewBodySurface = preview->findChild<QQuickItem *>("expandedPreviewBodySurface");
            auto *tokens = window->property("presentationTokens").value<QObject *>();
            QVERIFY(previewBody && previewSurface && previewBodySurface && tokens
                && previewBody->window() && previewBody->window() != window);
            QTRY_VERIFY(preview->property("pasteReferenceStyle").toBool() == !dark);
            QCOMPARE(previewSurface->property("color").value<QColor>(),
                tokens->property(dark ? "floatingSurface" : "expandedPreviewSurface").value<QColor>());
            QCOMPARE(previewBodySurface->property("color").value<QColor>(),
                tokens->property(dark ? "card" : "expandedPreviewBody").value<QColor>());
            QPointer<QQuickWindow> ownedPreviewWindow(previewBody->window());
            QTRY_VERIFY(host.availableWorkArea().adjusted(7, 7, -7, -7).contains(ownedPreviewWindow->geometry()));
            auto *previewScroll = preview->findChild<QQuickItem *>("expandedPreviewScrollView");
            QVERIFY(previewScroll);
            QTRY_VERIFY(ownedPreviewWindow->height() >= 120 && ownedPreviewWindow->height() < 260);
            QTRY_VERIFY(previewBody->property("contentHeight").toReal() > 0
                && previewScroll->height() >= previewBody->property("contentHeight").toReal() - 1);
            QCOMPARE(previewBody->property("text").toString(), item.getNormalizedText());
            QVERIFY(previewBody->property("readOnly").toBool());
            QVERIFY(ownedPreviewWindow->grabWindow().save(artifacts.filePath("p04z-preview-" + theme + ".png")));
            host.hidePanel();
            QTRY_VERIFY(!preview->property("visible").toBool());
            QTRY_VERIFY(!ownedPreviewWindow || !ownedPreviewWindow->isVisible());
            QVERIFY(host.expandedPreview().isEmpty());
        }
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickSpaceOpensReadOnlyPreviewAndRestoresCardFocus() {
        ClipboardBoardSession history("P05c-preview-history");
        auto item = sample("preview", QString(600, 'x') + QStringLiteral("\n预览正文 <b>纯文本</b>").repeated(100));
        item.setAlias(QStringLiteral("预览条目"));
        QVERIFY(history.appendLoaded(item));
        ClipboardApplication application({{"history", &history}}, &history, nullptr);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        host.showPanel();
        auto *window = host.window();
        auto *cards = visualItem(window->contentItem(), "clipList");
        QVERIFY(cards);
        QTRY_COMPARE(cards->property("count").toInt(), 1);
        cards->forceActiveFocus();
        QTRY_VERIFY(cards->hasActiveFocus());
        QTest::keyClick(window, Qt::Key_Space);
        auto *popup = window->findChild<QObject *>("expandedPreviewDialog");
        QVERIFY(popup);
        QTRY_VERIFY(popup->property("opened").toBool());
        auto *body = popup->findChild<QQuickItem *>("expandedPreviewBody");
        auto *scroll = popup->findChild<QQuickItem *>("expandedPreviewScrollView");
        QVERIFY(body && scroll && body->window() && body->window() != window);
        QCOMPARE(body->property("text").toString(), item.getNormalizedText());
        QVERIFY(body->property("readOnly").toBool());
        QTRY_VERIFY(host.availableWorkArea().contains(body->window()->geometry()));
        QTRY_COMPARE(body->window()->height(), qMin(560, host.availableWorkArea().height() - 24));
        auto *viewport = scroll->property("contentItem").value<QQuickItem *>();
        QVERIFY(viewport);
        QTRY_VERIFY(viewport->height() > 0 && viewport->property("contentHeight").toReal() > viewport->height());
        QVERIFY(viewport->setProperty("contentY", viewport->property("contentHeight").toReal() - viewport->height()));
        QTRY_VERIFY(viewport->property("atYEnd").toBool() && viewport->property("contentY").toReal() > 0);
        QTest::keyClick(body->window(), Qt::Key_Escape);
        QTRY_VERIFY(!popup->property("visible").toBool());
        QTRY_VERIFY(cards->hasActiveFocus());
        QVERIFY(host.expandedPreview().isEmpty());
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickOriginalImagePreviewLoadsPixelsAndReleasesClosedRequests() {
        for (const bool persisted : {false, true}) {
            ClipboardBoardSession history("P10b-image-" + QUuid::createUuid().toString(QUuid::Id128));
            QImage pixels(1200, 900, QImage::Format_RGB32);
            pixels.fill(QColor("#2468ac"));
            QByteArray png;
            QBuffer encoded(&png);
            QVERIFY(encoded.open(QIODevice::WriteOnly));
            QVERIFY(pixels.save(&encoded, "PNG"));
            encoded.close();
            QMimeData mime;
            mime.setData("image/png", png);
            auto image = ClipboardItem::createLightweight(QPixmap(), &mime);
            image.setName("original-image");
            image.setThumbnail(QPixmap::fromImage(pixels.scaled(96, 72)));
            QCOMPARE(image.getContentType(), Image);
            if (persisted) {
                const auto path = history.service()->filePathForName(image.getName());
                QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
                LocalSaver saver;
                QVERIFY(saver.saveToFile(image, path));
                image = saver.loadFromFileLight(path, true);
            } else {
                QVERIFY(!QFile::exists(history.service()->filePathForName(image.getName())));
                QVERIFY(!image.isMimeDataLoaded());
            }
            QVERIFY(history.appendLoaded(image));
            ClipboardApplication application({{"history", &history}}, &history, nullptr);
            QuickPanelHost host(&application);
            QString error;
            QVERIFY2(host.initialize(&error), qPrintable(error));
            auto *engine = QQmlEngine::contextForObject(host.window())->engine();
            auto *provider = dynamic_cast<ClipboardImageProvider *>(engine->imageProvider("expanded"));
            QVERIFY(provider);
            QVERIFY(host.openExpandedPreview(image.getName()));
            QTRY_VERIFY_WITH_TIMEOUT(!host.expandedPreview().value("imageLoading").toBool(), 5000);
            const auto details = host.expandedPreview();
            QVERIFY2(details.value("imageError").toString().isEmpty(),
                     qPrintable(details.value("imageError").toString()));
            QCOMPARE(details.value("imageWidth").toInt(), pixels.width());
            QCOMPARE(details.value("imageHeight").toInt(), pixels.height());
            const QUrl url(details.value("originalImageUrl").toString());
            QCOMPARE(url.scheme(), QStringLiteral("image"));
            QCOMPARE(url.host(), QStringLiteral("expanded"));
            const auto token = url.path().mid(1);
            QCOMPARE(provider->requestImage(token, nullptr, {}).size(), pixels.size());
            QCOMPARE(provider->requestImage(token, nullptr, {}).pixelColor(0, 0), pixels.pixelColor(0, 0));
            QVERIFY(provider->cachedBytes() > 0);
            host.clearExpandedPreview();
            QCOMPARE(provider->cachedBytes(), qint64(0));
            QVERIFY(provider->requestImage(token, nullptr, {}).isNull());

            // Close synchronously before the worker's queued result can be delivered.
            QVERIFY(host.openExpandedPreview(image.getName()));
            const auto workers = host.findChildren<QThread *>("quickExpandedImageLoader");
            QVERIFY(!workers.isEmpty());
            host.clearExpandedPreview();
            for (auto *worker : workers) QVERIFY(worker->wait(5000));
            QCoreApplication::processEvents();
            QVERIFY(host.expandedPreview().isEmpty());
            QCOMPARE(provider->cachedBytes(), qint64(0));
        }
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickOriginalImagePreviewZoomsAndPans() {
        ClipboardBoardSession history("P10b-zoom-" + QUuid::createUuid().toString(QUuid::Id128));
        QImage pixels(1400, 800, QImage::Format_RGB32);
        pixels.fill(QColor("#36926b"));
        QByteArray png;
        QBuffer encoded(&png);
        QVERIFY(encoded.open(QIODevice::WriteOnly));
        QVERIFY(pixels.save(&encoded, "PNG"));
        QMimeData mime;
        mime.setData("image/png", png);
        ClipboardItem item(QPixmap(), &mime);
        item.setName("zoom-image");
        item.setThumbnail(QPixmap::fromImage(pixels.scaled(140, 80)));
        QVERIFY(history.appendLoaded(item));
        ClipboardApplication application({{"history", &history}}, &history, nullptr);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        host.showPanel();
        auto *window = host.window();
        auto *cards = visualItem(window->contentItem(), "clipList");
        QVERIFY(cards);
        QTRY_COMPARE(cards->property("count").toInt(), 1);
        cards->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_Space);
        auto *popup = window->findChild<QObject *>("expandedPreviewDialog");
        QVERIFY(popup);
        QTRY_VERIFY(popup->property("visible").toBool());
        auto *viewer = popup->findChild<QQuickItem *>("expandedPreviewImageViewer");
        auto *image = popup->findChild<QQuickItem *>("expandedPreviewImage");
        auto *pointer = popup->findChild<QQuickItem *>("expandedPreviewImagePointer");
        auto *original = popup->findChild<QQuickItem *>("expandedPreviewOriginalSizeButton");
        auto *fit = popup->findChild<QQuickItem *>("expandedPreviewFitButton");
        QVERIFY(viewer && image && pointer && original && fit);
        QTRY_VERIFY(!host.expandedPreview().value("originalImageUrl").toString().isEmpty());
        QTRY_COMPARE(image->property("status").toInt(), 1); // Image.Ready
        QVERIFY(viewer->property("imageScale").toReal() < 1);
        clickQuickItem(window, original);
        QTRY_COMPARE(viewer->property("imageScale").toReal(), qreal(1));
        QCOMPARE(image->width(), qreal(pixels.width()));
        QCOMPARE(image->height(), qreal(pixels.height()));
        const QPoint start = visibleSceneRect(pointer).center().toPoint();
        QTest::mousePress(pointer->window(), Qt::LeftButton, Qt::NoModifier, start);
        QTest::mouseMove(pointer->window(), start + QPoint(25, 15), 20);
        QTest::mouseRelease(pointer->window(), Qt::LeftButton, Qt::NoModifier, start + QPoint(25, 15));
        QTRY_VERIFY(viewer->property("panX").toReal() > 0);
        QTRY_VERIFY(viewer->property("panY").toReal() > 0);
        wheelQuickItem(window, pointer, QPoint(0, 120));
        QTRY_VERIFY(viewer->property("imageScale").toReal() > 1);
        clickQuickItem(window, fit);
        QTRY_VERIFY(viewer->property("fitToWindow").toBool());
        QCOMPARE(viewer->property("panX").toReal(), qreal(0));
        QCOMPARE(viewer->property("panY").toReal(), qreal(0));
        window->resize(300, 200);
        QTRY_VERIFY(visibleSceneRect(pointer).height() > 10);
        QTRY_VERIFY(visibleSceneRect(original).height() > 10);
        QTest::keyClick(pointer->window(), Qt::Key_Escape);
        QTRY_VERIFY(!popup->property("visible").toBool());
        QVERIFY(host.expandedPreview().isEmpty());
        QCOMPARE(image->property("source").toUrl(), QUrl());
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickImagePreviewBlocksGesturesWhileOriginalLoads() {
        auto cache = std::make_shared<ClipboardImageCache>();
        QImage pixels(1400, 800, QImage::Format_RGB32);
        pixels.fill(QColor("#36926b"));
        const QString thumbnail = "image://clipboard/" + cache->publish("p14i-thumbnail", pixels.scaled(140, 80));
        const QString original = "image://clipboard/" + cache->publish("p14i-original", pixels);
        QQmlEngine engine;
        engine.addImageProvider("clipboard", new ClipboardImageProvider(cache));
        QQmlComponent tokensComponent(&engine, QUrl("qrc:/p02/qml/PanelTokens.qml"));
        QScopedPointer<QObject> tokens(tokensComponent.create());
        QVERIFY2(tokens, qPrintable(tokensComponent.errorString()));
        QQmlComponent component(&engine, QUrl("qrc:/p02/qml/PanelImagePreview.qml"));
        const QDir artifacts(QDir(RuntimeProfile::rootDir()).filePath("artifacts"));
        QVERIFY(QDir().mkpath(artifacts.path()));
        for (const bool originalSucceeds : {true, false}) {
            QScopedPointer<QObject> object(component.createWithInitialProperties({
                {"tokens", QVariant::fromValue(tokens.data())}, {"previewActive", true},
                {"itemKey", QStringLiteral("p14i-image")}, {"thumbnailUrl", thumbnail},
                {"imageLoading", true}, {"imageWidth", pixels.width()}, {"imageHeight", pixels.height()}}));
            QVERIFY2(object, qPrintable(component.errorString()));
            auto *viewer = qobject_cast<QQuickItem *>(object.data());
            QVERIFY(viewer);
            QQuickWindow window;
            window.resize(340, 240);
            viewer->setParentItem(window.contentItem());
            viewer->setSize(QSizeF(window.size()));
            const auto detach = qScopeGuard([&] { window.hide(); viewer->setParentItem(nullptr); });
            window.show();
            auto *pointer = visualItem(viewer, "expandedPreviewImagePointer");
            auto *fit = visualItem(viewer, "expandedPreviewFitButton");
            auto *originalSize = visualItem(viewer, "expandedPreviewOriginalSizeButton");
            auto *status = visualItem(viewer, "expandedPreviewImageStatus");
            QVERIFY(pointer && fit && originalSize && status);
            QTRY_VERIFY(viewer->property("imageReady").toBool());
            QTRY_VERIFY(visibleSceneRect(pointer).height() > 100);
            QVERIFY(viewer->property("loading").toBool());
            QCOMPARE(viewer->property("imageSource").toString(), thumbnail);
            // MouseArea.enabled is distinct from QQuickItem::isEnabled().
            QVERIFY(!viewer->property("interactionEnabled").toBool());
            QVERIFY(!pointer->property("enabled").toBool() && !fit->isEnabled() && !originalSize->isEnabled());
            QVERIFY(status->isVisible());
            QCOMPARE(status->property("text").toString(), QStringLiteral("正在载入原图"));
            QVERIFY(viewer->setProperty("fitToWindow", false));
            QVERIFY(viewer->setProperty("zoomFactor", 1.25));
            QVERIFY(viewer->setProperty("panX", 25.0));
            QVERIFY(viewer->setProperty("panY", 15.0));
            const auto viewState = [viewer] {
                return QVariantList{viewer->property("fitToWindow"), viewer->property("zoomFactor"),
                                    viewer->property("panX"), viewer->property("panY")};
            };
            const auto waitingState = viewState();
            QVERIFY(QMetaObject::invokeMethod(viewer, "showOriginalSize"));
            QCOMPARE(viewState(), waitingState);
            QVERIFY(QMetaObject::invokeMethod(viewer, "zoomAt", Q_ARG(QVariant, 1.2),
                Q_ARG(QVariant, 170.0), Q_ARG(QVariant, 100.0)));
            QCOMPARE(viewState(), waitingState);
            clickQuickItem(&window, fit);
            QCOMPARE(viewState(), waitingState);
            clickQuickItem(&window, originalSize);
            QCOMPARE(viewState(), waitingState);
            wheelQuickItem(&window, pointer, QPoint(0, 120));
            QCOMPARE(viewState(), waitingState);
            const QPoint start = visibleSceneRect(pointer).center().toPoint();
            QTest::mousePress(&window, Qt::LeftButton, Qt::NoModifier, start);
            QTest::mouseMove(&window, start + QPoint(25, 15), 20);
            QTest::mouseRelease(&window, Qt::LeftButton, Qt::NoModifier, start + QPoint(25, 15));
            QCOMPARE(viewState(), waitingState);
            const QString outcome = originalSucceeds ? "success" : "fallback";
            QTRY_VERIFY(!window.grabWindow().isNull());
            QVERIFY(window.grabWindow().save(artifacts.filePath("p14i-loading-" + outcome + ".png")));

            // Lifecycle resets remain valid while the original request is pending.
            QVERIFY(QMetaObject::invokeMethod(viewer, "resetView"));
            QCOMPARE(viewState(), (QVariantList{true, 1.0, 0.0, 0.0}));
            if (originalSucceeds) {
                QVERIFY(viewer->setProperty("originalImageUrl", original));
            } else {
                QVERIFY(viewer->setProperty("imageError", QStringLiteral("合成原图读取失败")));
            }
            QVERIFY(viewer->setProperty("imageLoading", false));
            QTRY_VERIFY(viewer->property("imageReady").toBool() && !viewer->property("loading").toBool());
            QTRY_VERIFY(pointer->property("enabled").toBool() && fit->isEnabled() && originalSize->isEnabled());
            QCOMPARE(viewer->property("imageSource").toString(), originalSucceeds ? original : thumbnail);
            QCOMPARE(status->isVisible(), !originalSucceeds);
            clickQuickItem(&window, originalSize);
            QTRY_COMPARE(viewer->property("imageScale").toReal(), qreal(1));
            QTest::mousePress(&window, Qt::LeftButton, Qt::NoModifier, start);
            QTest::mouseMove(&window, start + QPoint(25, 15), 20);
            QTest::mouseRelease(&window, Qt::LeftButton, Qt::NoModifier, start + QPoint(25, 15));
            QTRY_VERIFY(viewer->property("panX").toReal() > 0 && viewer->property("panY").toReal() > 0);
            wheelQuickItem(&window, pointer, QPoint(0, 120));
            QTRY_VERIFY(viewer->property("imageScale").toReal() > 1);
            clickQuickItem(&window, fit);
            QTRY_COMPARE(viewState(), (QVariantList{true, 1.0, 0.0, 0.0}));
            QVERIFY(window.grabWindow().save(artifacts.filePath("p14i-restored-" + outcome + ".png")));

            clickQuickItem(&window, originalSize);
            QTest::mousePress(&window, Qt::LeftButton, Qt::NoModifier, start);
            const auto beforeCancellation = viewState();
            QVERIFY(viewer->setProperty("imageLoading", true));
            QVERIFY(!pointer->property("enabled").toBool());
            QTest::mouseMove(&window, start + QPoint(30, 20), 20);
            QTest::mouseRelease(&window, Qt::LeftButton, Qt::NoModifier, start + QPoint(30, 20));
            QCOMPARE(viewState(), beforeCancellation);
            QVERIFY(viewer->setProperty("previewActive", false));
            QTRY_COMPARE(viewer->property("imageSource").toString(), QString());
            QCOMPARE(viewState(), (QVariantList{true, 1.0, 0.0, 0.0}));
        }
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickOcrGeometryMapsUtf16AndValidatesSidecars() {
        const QString raw = QStringLiteral("\r\n 中 文 😀 echo echo\n中 文 \t");
        const QString normalized = QStringLiteral("中文😀echo echo\n中文");
        const QStringList texts{QStringLiteral("中"), QStringLiteral("文"), QStringLiteral("😀"),
                                QStringLiteral("echo"), QStringLiteral("echo"),
                                QStringLiteral("中"), QStringLiteral("文")};
        QJsonArray words;
        for (int index = 0; index < texts.size(); ++index) {
            words.append(QJsonObject{{"text", texts.at(index)}, {"line", index < 5 ? 0 : 1},
                                     {"x", 10}, {"y", 20}, {"width", 20}, {"height", 10}});
        }
        const QJsonObject response{{"text", raw}, {"width", 100}, {"height", 80},
                                   {"angle", 90}, {"words", words}};
        auto result = OcrService::parseWindowsResult(QJsonDocument(response).toJson(), QSize(301, 201));
        QCOMPARE(result.status, OcrService::Ready);
        QCOMPARE(result.text, normalized);
        QCOMPARE(result.imageSize, QSize(301, 201));
        QCOMPARE(result.words.size(), texts.size());
        const QList<int> starts{0, 1, 2, 4, 9, 14, 15};
        for (int index = 0; index < texts.size(); ++index) {
            const auto &word = result.words.at(index);
            QCOMPARE(word.start, starts.at(index));
            QCOMPARE(word.length, texts.at(index).size());
            QCOMPARE(result.text.mid(word.start, word.length), texts.at(index));
            QCOMPARE(word.line, index < 5 ? 0 : 1);
        }
        const QPolygonF expected{QPointF(210.7, 0), QPointF(210.7, 50.25),
                                  QPointF(180.6, 50.25), QPointF(180.6, 0)};
        for (int point = 0; point < expected.size(); ++point) {
            QVERIFY(QLineF(result.words.first().polygon.at(point), expected.at(point)).length() < 0.00001);
        }

        QImage pixels(2, 1, QImage::Format_RGBA8888);
        pixels.setPixelColor(0, 0, QColor(255, 0, 0, 255));
        pixels.setPixelColor(1, 0, QColor(0, 128, 255, 64));
        QCOMPARE(OcrService::imageDigest(pixels).toHex(),
                 QByteArrayLiteral("2f1a2170e9f6d702d812080beb61f003fb2da316f6c6bb81597bbfe112d951ce"));
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString path = temporary.filePath(QStringLiteral("geometry.mpaste"));
        result.imageSha256 = OcrService::imageDigest(pixels);
        result.contentFingerprint = QByteArrayLiteral("synthetic-content");
        QVERIFY(OcrService::writeSidecar(path, result));
        const auto roundTrip = OcrService::readSidecar(path);
        QCOMPARE(roundTrip.text, normalized);
        QCOMPARE(roundTrip.contentFingerprint, result.contentFingerprint);
        QCOMPARE(roundTrip.imageSize, result.imageSize);
        QCOMPARE(roundTrip.imageSha256, result.imageSha256);
        QCOMPARE(roundTrip.words.size(), result.words.size());
        QCOMPARE(roundTrip.words.first().polygon, result.words.first().polygon);

        QFile sidecar(OcrService::sidecarPath(path));
        QVERIFY(sidecar.open(QIODevice::ReadOnly));
        auto stored = QJsonDocument::fromJson(sidecar.readAll()).object();
        sidecar.close();
        QCOMPARE(stored.value("version").toInt(), 3);
        const auto rewrite = [&sidecar](const QJsonObject &object) {
            if (!sidecar.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
            const QByteArray bytes = QJsonDocument(object).toJson();
            const bool written = sidecar.write(bytes) == bytes.size();
            sidecar.close();
            return written;
        };
        auto geometry = stored.value("geometry").toObject();
        auto storedWords = geometry.value("words").toArray();
        auto invalidWord = storedWords.first().toObject();
        invalidWord.insert("start", -1);
        storedWords.replace(0, invalidWord);
        geometry.insert("words", storedWords);
        stored.insert("geometry", geometry);
        QVERIFY(rewrite(stored));
        const auto oneInvalid = OcrService::readSidecar(path);
        QCOMPARE(oneInvalid.text, normalized);
        QCOMPARE(oneInvalid.words.size(), result.words.size() - 1);
        geometry.insert("space", "unknown-coordinates");
        stored.insert("geometry", geometry);
        QVERIFY(rewrite(stored));
        const auto unknownSpace = OcrService::readSidecar(path);
        QCOMPARE(unknownSpace.text, normalized);
        QVERIFY(unknownSpace.words.isEmpty());
        QVERIFY(unknownSpace.imageSha256.isEmpty());
        stored.insert("version", 2);
        stored.remove("geometry");
        stored.remove("contentFingerprint");
        QVERIFY(rewrite(stored));
        const auto legacy = OcrService::readSidecar(path);
        QCOMPARE(legacy.status, OcrService::Ready);
        QCOMPARE(legacy.text, normalized);
        QVERIFY(legacy.contentFingerprint.isEmpty());
        QVERIFY(legacy.words.isEmpty());
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickOcrCachedResultKeepsBoardIdentityAndCopyFailureVisible() {
        ClipboardBoardSession history("P11b-cache-history"), favorites("P11b-cache-favorites");
        const QString id = QStringLiteral("shared-image-id");
        const QString text = QStringLiteral("中文样本 <b>plain</b> 中文样本");
        LocalSaver saver;
        for (auto *board : {&history, &favorites}) {
            QImage pixels(800, 600, QImage::Format_RGB32);
            pixels.fill(board == &history ? Qt::blue : Qt::green);
            QMimeData mime;
            mime.setImageData(pixels);
            ClipboardItem item(QPixmap(), &mime);
            item.setName(id);
            const QString path = board->service()->filePathForName(id);
            QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
            QVERIFY(saver.saveToFile(item, path));
            QVERIFY(board->appendLoaded(item));
            OcrService::Result result;
            result.status = OcrService::Ready;
            result.text = board == &history ? text : QStringLiteral("other-board-only");
            result.contentFingerprint = item.fingerprint();
            result.imageSize = pixels.size();
            result.imageSha256 = OcrService::imageDigest(pixels);
            if (board == &history) {
                const QPolygonF first{QPointF(10, 10), QPointF(50, 10), QPointF(50, 25), QPointF(10, 25)};
                const QPolygonF second{QPointF(20, 40), QPointF(60, 40), QPointF(60, 55), QPointF(20, 55)};
                result.words = {{0, 4, 0, first},
                                {static_cast<int>(text.lastIndexOf(QStringLiteral("中文样本"))), 4, 1, second}};
            }
            QVERIFY(OcrService::writeSidecar(path, result));
        }
        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}}, &history, &favorites);
        QSignalSpy completed(&application, &ClipboardApplication::ocrItemCompleted);
        ClipboardApplication::OcrPresentation latestPresentation;
        connect(&application, &ClipboardApplication::ocrPresentationChanged, this,
                [&latestPresentation](const ClipboardApplication::OcrPresentation &state) { latestPresentation = state; });
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        QVERIFY(host.requestItemOcr("favorites", id));
        QCOMPARE(host.ocrResult().value("text").toString(), QStringLiteral("other-board-only"));
        QCOMPARE(completed.constLast().at(0).toString(), QStringLiteral("favorites"));
        QVERIFY(!application.findChild<OcrService *>()); // Cached results never launch an engine.
        host.clearOcrResult();
        host.showPanel();
        auto *window = host.window();
        auto *engine = QQmlEngine::contextForObject(window)->engine();
        auto *provider = dynamic_cast<ClipboardImageProvider *>(engine->imageProvider("ocr"));
        QVERIFY(provider);
        auto *dialog = window->findChild<QObject *>("ocrResultDialog");
        QVERIFY(dialog);
        QVERIFY(QMetaObject::invokeMethod(dialog, "openForItem", Qt::DirectConnection,
            Q_ARG(QVariant, QVariant("history")), Q_ARG(QVariant, QVariant(id)),
            Q_ARG(QVariant, QVariant::fromValue(window->contentItem()))));
        QTRY_VERIFY(dialog->property("visible").toBool());
        auto *body = visualItem(window->contentItem(), "ocrResultBody");
        auto *query = visualItem(window->contentItem(), "ocrResultSearchField");
        auto *copy = visualItem(window->contentItem(), "copyOcrResultButton");
        auto *feedback = visualItem(window->contentItem(), "ocrResultFeedback");
        QVERIFY(body && query && copy && feedback);
        QTRY_VERIFY(!host.ocrResult().value("imageUrl").toString().isEmpty());
        QCOMPARE(host.ocrResult().value("imageWidth").toInt(), 800);
        QCOMPARE(host.ocrResult().value("imageHeight").toInt(), 600);
        QCOMPARE(host.ocrResult().value("words").toList().size(), 2);
        QVERIFY(!application.findChild<OcrService *>());
        QCOMPARE(body->property("text").toString(), text);
        QCOMPARE(body->property("textFormat").toInt(), int(Qt::PlainText));
        QVERIFY(body->property("readOnly").toBool());
        QVERIFY(query->setProperty("text", QStringLiteral("中文样本")));
        QVERIFY(QMetaObject::invokeMethod(dialog, "findNext"));
        QCOMPARE(body->property("selectedText").toString(), QStringLiteral("中文样本"));
        QVERIFY(QMetaObject::invokeMethod(dialog, "findNext"));
        QVERIFY(body->property("selectionStart").toInt() > 0);
        QCOMPARE(dialog->property("searchMatches").value<QJSValue>().property("length").toInt(), 2);
        QCOMPARE(dialog->property("activeMatch").toInt(), 1);
        auto *viewer = visualItem(window->contentItem(), "ocrResultImagePreview");
        QVERIFY(viewer);
        QCOMPARE(viewer->property("words").toList().size(), 2);
        QCOMPARE(viewer->property("activeMatch").toInt(), 1);
        const auto readyPresentation = latestPresentation;
        const QString readyImageUrl = host.ocrResult().value("imageUrl").toString();
        const QString readyImageToken = QUrl(readyImageUrl).path().mid(1);
        QCOMPARE(provider->requestImage(readyImageToken, nullptr, {}).pixelColor(0, 0), QColor(Qt::blue));
        QTRY_VERIFY(viewer->property("imageReady").toBool());
        QVERIFY(QMetaObject::invokeMethod(viewer, "showOriginalSize"));
        QVERIFY(viewer->setProperty("zoomFactor", qreal(1.5)));
        QVERIFY(viewer->setProperty("panX", qreal(24)));
        QVERIFY(viewer->setProperty("panY", qreal(18)));
        QVERIFY(QMetaObject::invokeMethod(viewer, "clampPan"));
        QVERIFY(!viewer->property("fitToWindow").toBool());
        QCOMPARE(viewer->property("imageScale").toReal(), qreal(1.5));
        QCOMPARE(viewer->property("panX").toReal(), qreal(24));
        QCOMPARE(viewer->property("panY").toReal(), qreal(18));
        auto *pendingIndicator = visualItem(window->contentItem(), "ocrPendingIndicator");
        auto *busyIndicator = visualItem(window->contentItem(), "ocrPendingBusyIndicator");
        auto *staticIndicator = visualItem(window->contentItem(), "ocrPendingStaticIcon");
        QVERIFY(pendingIndicator && busyIndicator && staticIndicator);
        const bool originalMotionEnabled = window->property("motionEnabled").toBool();
        auto pendingPresentation = readyPresentation;
        pendingPresentation.result.status = OcrService::Pending;
        pendingPresentation.result.text.clear();
        pendingPresentation.result.words.clear();
        emit application.ocrPresentationChanged(pendingPresentation);
        QCOMPARE(host.ocrResult().value("imageUrl").toString(), readyImageUrl);
        QCOMPARE(viewer->property("imageSource").toString(), readyImageUrl);
        QVERIFY(host.ocrResult().value("pending").toBool());
        QVERIFY(dialog->property("pending").toBool());
        QCOMPARE(dialog->property("statusText").toString(), QStringLiteral("正在识别图片中的文字…"));
        QCOMPARE(body->property("placeholderText").toString(), dialog->property("statusText").toString());
        auto *bodyAccessible = QAccessible::queryAccessibleInterface(body);
        QVERIFY(bodyAccessible);
        QCOMPARE(bodyAccessible->text(QAccessible::Description), dialog->property("statusText").toString());
        QVERIFY(body->property("text").toString().isEmpty());
        QVERIFY(QQmlProperty(window, "motionEnabled").write(false));
        QTRY_VERIFY(!busyIndicator->property("running").toBool());
        QVERIFY(!busyIndicator->isVisible());
        QVERIFY(staticIndicator->isVisible());
        auto *staticAccessible = QAccessible::queryAccessibleInterface(staticIndicator);
        QVERIFY(staticAccessible);
        QCOMPARE(staticAccessible->text(QAccessible::Name), QStringLiteral("正在识别"));
        QCOMPARE(staticIndicator->property("name").toString(), QStringLiteral("image"));
        QTRY_COMPARE(pendingIndicator->width(), qreal(22));
        QCOMPARE(pendingIndicator->height(), qreal(22));
        QVERIFY(dialog->property("pending").toBool());
        QCOMPARE(body->property("placeholderText").toString(), QStringLiteral("正在识别图片中的文字…"));
        QVERIFY(QQmlProperty(window, "motionEnabled").write(true));
        QTRY_VERIFY(busyIndicator->property("running").toBool());
        QVERIFY(busyIndicator->isVisible());
        QVERIFY(!staticIndicator->isVisible());
        auto *busyAccessible = QAccessible::queryAccessibleInterface(busyIndicator);
        QVERIFY(busyAccessible);
        QCOMPARE(busyAccessible->text(QAccessible::Name), QStringLiteral("正在识别"));
        QCOMPARE(pendingIndicator->width(), qreal(22));
        QCOMPARE(pendingIndicator->height(), qreal(22));
        QVERIFY(dialog->property("pending").toBool());
        QCOMPARE(body->property("placeholderText").toString(), QStringLiteral("正在识别图片中的文字…"));
        QVERIFY(!viewer->property("fitToWindow").toBool());
        QCOMPARE(viewer->property("imageScale").toReal(), qreal(1.5));
        QCOMPARE(viewer->property("panX").toReal(), qreal(24));
        QCOMPARE(viewer->property("panY").toReal(), qreal(18));
        emit application.ocrPresentationChanged(readyPresentation);
        QCOMPARE(host.ocrResult().value("imageUrl").toString(), readyImageUrl);
        QCOMPARE(viewer->property("imageSource").toString(), readyImageUrl);
        QVERIFY(!viewer->property("fitToWindow").toBool());
        QCOMPARE(viewer->property("imageScale").toReal(), qreal(1.5));
        QCOMPARE(viewer->property("panX").toReal(), qreal(24));
        QCOMPARE(viewer->property("panY").toReal(), qreal(18));
        QVERIFY(!dialog->property("pending").toBool());
        QVERIFY(!busyIndicator->property("running").toBool());
        QVERIFY(!busyIndicator->isVisible());
        QVERIFY(!staticIndicator->isVisible());
        QCOMPARE(body->property("text").toString(), text);
        QVERIFY(QQmlProperty(window, "motionEnabled").write(originalMotionEnabled));
        auto changedPresentation = readyPresentation;
        changedPresentation.image = readyPresentation.image.copy();
        changedPresentation.image.setPixelColor(0, 0, Qt::red);
        changedPresentation.result.imageSha256 = OcrService::imageDigest(changedPresentation.image);
        auto stalePresentation = changedPresentation;
        stalePresentation.viewGeneration -= 1;
        stalePresentation.result.text = QStringLiteral("stale OCR must be ignored");
        emit application.ocrPresentationChanged(stalePresentation);
        QCOMPARE(host.ocrResult().value("text").toString(), text);
        QCOMPARE(host.ocrResult().value("imageUrl").toString(), readyImageUrl);
        QCOMPARE(provider->requestImage(readyImageToken, nullptr, {}).pixelColor(0, 0), QColor(Qt::blue));
        QCOMPARE(viewer->property("imageScale").toReal(), qreal(1.5));
        QCOMPARE(viewer->property("panX").toReal(), qreal(24));
        QCOMPARE(viewer->property("panY").toReal(), qreal(18));

        emit application.ocrPresentationChanged(changedPresentation);
        const QString changedImageUrl = host.ocrResult().value("imageUrl").toString();
        const QString changedImageToken = QUrl(changedImageUrl).path().mid(1);
        QVERIFY(!changedImageUrl.isEmpty() && changedImageUrl != readyImageUrl);
        QCOMPARE(host.ocrResult().value("imageWidth").toInt(), 800);
        QCOMPARE(host.ocrResult().value("imageHeight").toInt(), 600);
        QVERIFY(provider->requestImage(readyImageToken, nullptr, {}).isNull());
        QCOMPARE(provider->requestImage(changedImageToken, nullptr, {}).pixelColor(0, 0), QColor(Qt::red));
        QTRY_VERIFY(viewer->property("fitToWindow").toBool());
        QCOMPARE(viewer->property("panX").toReal(), qreal(0));
        QCOMPARE(viewer->property("panY").toReal(), qreal(0));
        auto noImagePresentation = changedPresentation;
        noImagePresentation.image = QImage();
        emit application.ocrPresentationChanged(noImagePresentation);
        QVERIFY(host.ocrResult().value("imageUrl").toString().isEmpty());
        QCOMPARE(host.ocrResult().value("imageWidth").toInt(), 0);
        QCOMPARE(host.ocrResult().value("imageHeight").toInt(), 0);
        QVERIFY(host.ocrResult().value("words").toList().isEmpty());
        QCOMPARE(provider->cachedBytes(), qint64(0));
        QVERIFY(provider->requestImage(changedImageToken, nullptr, {}).isNull());
        QCOMPARE(body->property("text").toString(), text);
        emit application.ocrPresentationChanged(readyPresentation);
        const QString restoredImageToken = QUrl(host.ocrResult().value("imageUrl").toString()).path().mid(1);
        QVERIFY(!restoredImageToken.isEmpty() && restoredImageToken != readyImageToken);
        QCOMPARE(provider->requestImage(restoredImageToken, nullptr, {}).pixelColor(0, 0), QColor(Qt::blue));
        provider->remove(QStringLiteral("ocr-result"));
        emit application.ocrPresentationChanged(readyPresentation);
        const QString closeImageToken = QUrl(host.ocrResult().value("imageUrl").toString()).path().mid(1);
        QVERIFY(!closeImageToken.isEmpty() && closeImageToken != restoredImageToken);
        QVERIFY(provider->requestImage(restoredImageToken, nullptr, {}).isNull());
        QCOMPARE(provider->requestImage(closeImageToken, nullptr, {}).pixelColor(0, 0), QColor(Qt::blue));
        QVERIFY(query->setProperty("text", QStringLiteral("missing-copy-feedback")));
        QVERIFY(QMetaObject::invokeMethod(dialog, "findNext"));
        QVERIFY(!dialog->property("searchFeedback").toString().isEmpty());
        QCOMPARE(feedback->property("text").toString(), dialog->property("searchFeedback").toString());
        clickQuickItem(window, copy);
        QTRY_VERIFY(!host.ocrResult().value("copyPending").toBool());
        QVERIFY(!host.ocrResult().value("copied").toBool());
        QVERIFY(!host.ocrResult().value("copyError").toString().isEmpty());
        QTRY_VERIFY(dialog->property("searchFeedback").toString().isEmpty());
        QCOMPARE(feedback->property("text").toString(), host.ocrResult().value("copyError").toString());
        QCOMPARE(body->property("text").toString(), text);
        QTest::qWait(30);
        QVERIFY(window->grabWindow().save(QDir(RuntimeProfile::rootDir()).filePath("artifacts/p04d-copy-failure.png")));
#ifdef Q_OS_WIN
        QVERIFY(QMetaObject::invokeMethod(dialog, "findNext"));
        QVERIFY(!dialog->property("searchFeedback").toString().isEmpty());
        QCOMPARE(feedback->property("text").toString(), dialog->property("searchFeedback").toString());
        QVERIFY(host.copyOcrResult());
        QVERIFY(host.ocrResult().value("copyPending").toBool());
        QVERIFY(dialog->property("searchFeedback").toString().isEmpty());
        QCOMPARE(feedback->property("text").toString(), dialog->property("copyFeedback").toString());
        QVERIFY(!feedback->property("text").toString().isEmpty());
        application.cancelPublication();
        QTRY_VERIFY(!host.ocrResult().value("copyPending").toBool());
        QVERIFY(!host.ocrResult().value("copied").toBool());
        QVERIFY(!host.ocrResult().value("copyError").toString().isEmpty());
        QVERIFY(dialog->property("searchFeedback").toString().isEmpty());
        QCOMPARE(feedback->property("text").toString(), host.ocrResult().value("copyError").toString());
#endif
        window->resize(300, 200);
        QTRY_VERIFY(visibleSceneRect(copy).height() > 10);
        QTRY_VERIFY(visibleSceneRect(body).height() > 10);
        QTRY_VERIFY(visibleSceneRect(feedback).height() > 10);
        QVERIFY(visibleSceneRect(feedback).width() > 10);
        QTest::qWait(30);
        QVERIFY(window->grabWindow().save(QDir(RuntimeProfile::rootDir()).filePath("artifacts/p04d-copy-narrow.png")));
        QVERIFY(QMetaObject::invokeMethod(dialog, "findNext"));
        QVERIFY(!dialog->property("searchFeedback").toString().isEmpty());
        QCOMPARE(feedback->property("text").toString(), dialog->property("searchFeedback").toString());
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!dialog->property("visible").toBool());
        QVERIFY(host.ocrResult().isEmpty());
        QCOMPARE(provider->cachedBytes(), qint64(0));
        QVERIFY(provider->requestImage(closeImageToken, nullptr, {}).isNull());
        QVERIFY(!dialog->property("pending").toBool());
        QVERIFY(!busyIndicator->property("running").toBool());
        QVERIFY(!staticIndicator->isVisible());
        emit application.ocrPresentationChanged(readyPresentation);
        QVERIFY(host.ocrResult().isEmpty());
        const QString historyPath = history.service()->filePathForName(id);
        auto mismatched = OcrService::readSidecar(historyPath);
        mismatched.imageSha256 = QByteArray(32, 'x');
        QVERIFY(OcrService::writeSidecar(historyPath, mismatched));
        QVERIFY(host.requestItemOcr("history", id));
        QCOMPARE(host.ocrResult().value("text").toString(), text);
        emit application.ocrPresentationChanged(readyPresentation);
        QVERIFY(host.ocrResult().value("imageUrl").toString().isEmpty());
        QTRY_VERIFY(!host.ocrResult().value("imageLoading").toBool());
        QVERIFY(!host.ocrResult().value("imageUrl").toString().isEmpty());
        QVERIFY(host.ocrResult().value("words").toList().isEmpty());
        QVERIFY(!host.ocrResult().value("imageError").toString().isEmpty());
        QVERIFY(!application.findChild<OcrService *>());
        const QString clearImageToken = QUrl(host.ocrResult().value("imageUrl").toString()).path().mid(1);
        host.clearOcrResult();
        QCOMPARE(provider->cachedBytes(), qint64(0));
        QVERIFY(provider->requestImage(clearImageToken, nullptr, {}).isNull());
        QVERIFY(!host.requestItemOcr("history", "missing"));
        QVERIFY(!host.ocrResult().value("error").toString().isEmpty());
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickOcrSidecarRefreshesActiveSearchAndRejectsStaleFingerprint() {
        ClipboardBoardSession history("P11b-search-" + QUuid::createUuid().toString(QUuid::Id128));
        QImage pixels(100, 80, QImage::Format_RGB32);
        pixels.fill(Qt::cyan);
        QMimeData mime;
        mime.setImageData(pixels);
        ClipboardItem item(QPixmap(), &mime);
        item.setName("ocr-search-image");
        const QString path = history.service()->filePathForName(item.getName());
        QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
        LocalSaver saver;
        QVERIFY(saver.saveToFile(item, path));
        QVERIFY(history.appendLoaded(saver.loadFromFileLight(path)));
        history.service()->refreshIndexedItemForPath(path);
        ClipboardApplication application({{"history", &history}}, &history, nullptr);
        QuickPanelHost host(&application);
        host.setSearch(QStringLiteral("ocr-needle-中文"));
        QCOMPARE(host.displayModel()->rowCount(), 0);
        OcrService::Result result;
        result.status = OcrService::Ready;
        result.text = QStringLiteral("ocr-needle-中文");
        result.contentFingerprint = item.fingerprint();
        QVERIFY(OcrService::writeSidecar(path, result));
        history.service()->refreshIndexedItemForPath(path);
        QTRY_COMPARE(host.displayModel()->rowCount(), 1);
        QCOMPARE(host.resultItemId(0), item.getName());
        result.contentFingerprint = QByteArrayLiteral("old-content");
        QVERIFY(OcrService::writeSidecar(path, result));
        history.service()->refreshIndexedItemForPath(path);
        QTRY_COMPARE(host.displayModel()->rowCount(), 0);
        // Existing sidecars without content fingerprints remain searchable.
        result.contentFingerprint.clear();
        QVERIFY(OcrService::writeSidecar(path, result));
        history.service()->refreshIndexedItemForPath(path);
        QTRY_COMPARE(host.displayModel()->rowCount(), 1);
    }

#endif
