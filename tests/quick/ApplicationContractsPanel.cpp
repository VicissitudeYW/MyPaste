// input: Shared application fixtures and Quick panel, boards, navigation and toolbar contracts.
// output: ApplicationContracts slots for Quick panel, boards, navigation and toolbar contracts.
// pos: Isolated synthetic contracts; QTest registration stays in ApplicationContracts.h.
// update: Keep tests/quick/README.md and the relevant verification notes in sync.
#include "ApplicationContractsSupport.h"
#include <QSystemTrayIcon>

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPanelActivationAndInactiveHideContracts() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QVERIFY(!RuntimeProfile::desktopIntegrationEnabled());

        ClipboardBoardSession history(QStringLiteral("quick-activation-history"));
        history.appendLoaded(sample(QStringLiteral("activation-item"), QStringLiteral("activation test")));
        ClipboardApplication application({{QStringLiteral("Clipboard"), &history}}, &history, nullptr);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        auto *window = host.window();
        QVERIFY(window);
        QVERIFY(QQmlProperty(window, QStringLiteral("motionEnabled")).write(false));

        host.showPanel();
        QTRY_VERIFY(window->isVisible());
        QTRY_VERIFY(host.presentationVisible());

        QVERIFY(QMetaObject::invokeMethod(&host, "testPanelActivationChanged",
            Q_ARG(bool, false)));
        QVERIFY(QMetaObject::invokeMethod(&host, "testApplicationInactive",
            Q_ARG(bool, false)));
        QTest::qWait(160);
        QVERIFY2(window->isVisible(), "An unactivated show must remain visible after an inactive check");

        QVERIFY(QMetaObject::invokeMethod(&host, "testPanelActivationChanged",
            Q_ARG(bool, true)));
        QVERIFY(QMetaObject::invokeMethod(&host, "testApplicationInactive",
            Q_ARG(bool, false)));
        QTRY_VERIFY_WITH_TIMEOUT(!window->isVisible(), 1000);

        host.showPanel();
        QTRY_VERIFY(window->isVisible());
        QVERIFY(QMetaObject::invokeMethod(&host, "testApplicationInactive",
            Q_ARG(bool, false)));
        host.hidePanel();
        QTRY_VERIFY(!window->isVisible());
        host.showPanel();
        QTRY_VERIFY(window->isVisible());
        QTest::qWait(160);
        QVERIFY2(window->isVisible(), "A delayed hide from an older show cycle must not hide the new show");
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPanelRechecksCurrentActivityBeforeDelayedHide() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QVERIFY(!RuntimeProfile::desktopIntegrationEnabled());

        ClipboardBoardSession history(QStringLiteral("quick-current-activity-history"));
        QVERIFY(history.appendLoaded(sample(QStringLiteral("current-activity-item"),
            QStringLiteral("current activity test"))));
        ClipboardApplication application({{QStringLiteral("Clipboard"), &history}}, &history, nullptr);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        QVERIFY(QQmlProperty(host.window(), QStringLiteral("motionEnabled")).write(false));

        host.showPanel();
        QTRY_VERIFY(host.window()->isVisible());
        QVERIFY(QMetaObject::invokeMethod(&host, "testPanelActivationChanged", Q_ARG(bool, true)));
        QVERIFY(QMetaObject::invokeMethod(&host, "testApplicationInactive", Q_ARG(bool, false)));
        QTest::qWait(40);
        QVERIFY(QMetaObject::invokeMethod(&host, "testApplicationInactive", Q_ARG(bool, true)));
        QTest::qWait(140);
        QVERIFY2(host.window()->isVisible(),
            "A delayed inactive check must use the current application activity state");
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPanelStaysVisibleWhileTrayContextMenuIsOpen() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QVERIFY(!RuntimeProfile::desktopIntegrationEnabled());
        const QByteArray previousTraySetting = qgetenv("MPASTE_TEST_ENABLE_QUICK_TRAY");
        qputenv("MPASTE_TEST_ENABLE_QUICK_TRAY", QByteArrayLiteral("1"));
        const auto restoreTraySetting = qScopeGuard([previousTraySetting] {
            if (previousTraySetting.isNull()) qunsetenv("MPASTE_TEST_ENABLE_QUICK_TRAY");
            else qputenv("MPASTE_TEST_ENABLE_QUICK_TRAY", previousTraySetting);
        });
        ClipboardBoardSession history(QStringLiteral("tray-menu-history"));
        history.appendLoaded(sample(QStringLiteral("tray-menu-item"), QStringLiteral("tray menu test")));
        ClipboardApplication application({{QStringLiteral("Clipboard"), &history}}, &history, nullptr);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        QVERIFY(QQmlProperty(host.window(), QStringLiteral("motionEnabled")).write(true));
        auto *tray = host.findChild<QSystemTrayIcon *>();
        QVERIFY(tray);
        host.showPanel();
        QTRY_VERIFY(host.window()->isVisible());
        QVERIFY(QMetaObject::invokeMethod(&host, "testPanelActivationChanged", Q_ARG(bool, true)));
        QVERIFY(QMetaObject::invokeMethod(&host, "testApplicationInactive", Q_ARG(bool, false)));

#ifdef Q_OS_WIN
        QVERIFY(!tray->contextMenu());
        QVERIFY(!QApplication::activePopupWidget());
        tray->activated(QSystemTrayIcon::Context);
        QTRY_VERIFY_WITH_TIMEOUT(QApplication::activePopupWidget(), 1000);
        auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
        QVERIFY(menu);
        QCOMPARE(menu->objectName(), QStringLiteral("quickTrayMenu"));
#else
        auto *menu = qobject_cast<QMenu *>(tray->contextMenu());
        QVERIFY(menu);
        menu->popup(QPoint(30, 30));
#endif
        auto *animationMenu = menu->findChild<QMenu *>(QStringLiteral("trayAnimationMenu"));
        QVERIFY(animationMenu);
        auto *animationAction = animationMenu->findChild<QAction *>(QStringLiteral("panelAnimationStyle_2"));
        QVERIFY(animationAction);
        QTRY_VERIFY(menu->isVisible());
        QTest::qWait(host.motionDuration() + 160);
        QVERIFY2(host.window()->isVisible(), "Opening the tray menu must not dismiss the panel behind it");
        QVERIFY(host.presentationVisible());
        animationMenu->popup(QPoint(60, 60));
        QTRY_VERIFY(animationMenu->isVisible());
        QVERIFY2(host.window()->isVisible(), "Opening the tray submenu must keep the panel behind it");
        QVERIFY(host.presentationVisible());
        animationAction->trigger();
        QCOMPARE(host.panelAnimationStyle(), 2);
#ifdef Q_OS_WIN
        animationMenu->hide();
        menu->hide();
        QTRY_VERIFY(!host.presentationVisible());
        QTRY_VERIFY_WITH_TIMEOUT(!host.window()->isVisible(), 1000);
        tray->activated(QSystemTrayIcon::Context);
        QTRY_VERIFY(menu->isVisible());
        tray->activated(QSystemTrayIcon::Trigger);
        QTRY_VERIFY2(!menu->isVisible(), "Left-clicking the tray icon must dismiss an open tray popup menu");
        QTRY_VERIFY(host.window()->isVisible());
        host.hidePanel();
        QTRY_VERIFY_WITH_TIMEOUT(!host.window()->isVisible(), 1000);
#else
        menu->hide();
        animationMenu->popup(QPoint(60, 60));
        QTRY_VERIFY(animationMenu->isVisible());
        QVERIFY(QMetaObject::invokeMethod(&host, "testApplicationInactive", Q_ARG(bool, false)));
        QTest::qWait(host.motionDuration() + 160);
        QVERIFY2(host.window()->isVisible(),
            "A visible tray submenu must keep the panel alive while its parent hide is dispatched");
        QVERIFY(host.presentationVisible());
        animationMenu->hide();
        QTRY_VERIFY(!host.presentationVisible());
        QTRY_VERIFY_WITH_TIMEOUT(!host.window()->isVisible(), 1000);
#endif
        QVERIFY(host.window());
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPanelTrayCloseDoesNotHideNewShowCycle() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QVERIFY(!RuntimeProfile::desktopIntegrationEnabled());
        const QByteArray previousTraySetting = qgetenv("MPASTE_TEST_ENABLE_QUICK_TRAY");
        qputenv("MPASTE_TEST_ENABLE_QUICK_TRAY", QByteArrayLiteral("1"));
        const auto restoreTraySetting = qScopeGuard([previousTraySetting] {
            if (previousTraySetting.isNull()) qunsetenv("MPASTE_TEST_ENABLE_QUICK_TRAY");
            else qputenv("MPASTE_TEST_ENABLE_QUICK_TRAY", previousTraySetting);
        });
        ClipboardBoardSession history(QStringLiteral("tray-cycle-history"));
        QVERIFY(history.appendLoaded(sample(QStringLiteral("tray-cycle-item"),
            QStringLiteral("tray cycle test"))));
        ClipboardApplication application({{QStringLiteral("Clipboard"), &history}}, &history, nullptr);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        QVERIFY(QQmlProperty(host.window(), QStringLiteral("motionEnabled")).write(false));
        auto *tray = host.findChild<QSystemTrayIcon *>();
        QVERIFY(tray);

        host.showPanel();
        QTRY_VERIFY(host.window()->isVisible());
        QVERIFY(QMetaObject::invokeMethod(&host, "testPanelActivationChanged", Q_ARG(bool, true)));
        QVERIFY(QMetaObject::invokeMethod(&host, "testApplicationInactive", Q_ARG(bool, false)));

#ifdef Q_OS_WIN
        QVERIFY(!tray->contextMenu());
        QVERIFY(!QApplication::activePopupWidget());
        tray->activated(QSystemTrayIcon::Context);
        QTRY_VERIFY_WITH_TIMEOUT(QApplication::activePopupWidget(), 1000);
        auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
        QVERIFY(menu);
        QCOMPARE(menu->objectName(), QStringLiteral("quickTrayMenu"));
#else
        auto *menu = qobject_cast<QMenu *>(tray->contextMenu());
        QVERIFY(menu);
        menu->popup(QPoint(30, 30));
#endif
        QTRY_VERIFY(menu->isVisible());
        QTest::qWait(160);
        QVERIFY(host.presentationVisible());

        menu->hide();
        host.showPanel();
        QVERIFY(QMetaObject::invokeMethod(&host, "testPanelActivationChanged", Q_ARG(bool, true)));
        QTest::qWait(160);
        QVERIFY2(host.presentationVisible(),
            "Closing an old tray menu must not schedule an inactive hide for a newer show cycle");
        QVERIFY(host.window()->isVisible());
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPanelTrayHoverKeepsMenuAndPanelAlive() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QVERIFY(!RuntimeProfile::desktopIntegrationEnabled());
        const QByteArray previousTraySetting = qgetenv("MPASTE_TEST_ENABLE_QUICK_TRAY");
        qputenv("MPASTE_TEST_ENABLE_QUICK_TRAY", QByteArrayLiteral("1"));
        const auto restoreTraySetting = qScopeGuard([previousTraySetting] {
            if (previousTraySetting.isNull()) qunsetenv("MPASTE_TEST_ENABLE_QUICK_TRAY");
            else qputenv("MPASTE_TEST_ENABLE_QUICK_TRAY", previousTraySetting);
        });
        ClipboardBoardSession history(QStringLiteral("tray-hover-history"));
        QVERIFY(history.appendLoaded(sample(QStringLiteral("tray-hover-item"),
            QStringLiteral("tray hover test"))));
        ClipboardApplication application({{QStringLiteral("Clipboard"), &history}}, &history, nullptr);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        QVERIFY(QQmlProperty(host.window(), QStringLiteral("motionEnabled")).write(true));
        auto *tray = host.findChild<QSystemTrayIcon *>();
        QVERIFY(tray);

        host.showPanel();
        QTRY_VERIFY(host.window()->isVisible());
        QVERIFY2(host.presentationVisible(),
            "Showing the panel must publish presentation visibility before tray hover");
        QVERIFY(QMetaObject::invokeMethod(&host, "testPanelActivationChanged", Q_ARG(bool, true)));
        QVERIFY(QMetaObject::invokeMethod(&host, "testApplicationInactive", Q_ARG(bool, false)));

#ifdef Q_OS_WIN
        QVERIFY(!tray->contextMenu());
        QVERIFY(!QApplication::activePopupWidget());
        tray->activated(QSystemTrayIcon::Context);
        QTRY_VERIFY_WITH_TIMEOUT(QApplication::activePopupWidget(), 1000);
        auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
        QVERIFY(menu);
        QCOMPARE(menu->objectName(), QStringLiteral("quickTrayMenu"));
#else
        auto *menu = qobject_cast<QMenu *>(tray->contextMenu());
        QVERIFY(menu);
        menu->popup(QPoint(30, 30));
#endif
        auto *animationMenu = menu->findChild<QMenu *>(QStringLiteral("trayAnimationMenu"));
        QVERIFY(animationMenu);
        auto *animationAction = animationMenu->findChild<QAction *>(QStringLiteral("panelAnimationStyle_2"));
        QVERIFY(animationAction);
        QTRY_VERIFY(menu->isVisible());
        auto *menuWindow = menu->windowHandle();
        QVERIFY(menuWindow);
        const QPoint animationPoint = menu->actionGeometry(animationMenu->menuAction()).center();
        const QPoint animationGlobal = menu->mapToGlobal(animationPoint);
        QTest::mouseMove(menuWindow, menuWindow->mapFromGlobal(animationGlobal), 50);
        QTRY_VERIFY_WITH_TIMEOUT(animationMenu->isVisible(), 1000);
        QVERIFY2(host.window()->isVisible(),
            "Hovering the tray animation action must not dismiss the panel");
        QVERIFY2(host.presentationVisible(),
            "Tray hover must keep the panel presentation visible");

        auto *animationWindow = animationMenu->windowHandle();
        QVERIFY(animationWindow);
        const QPoint stylePoint = animationMenu->actionGeometry(animationAction).center();
        const QPoint styleGlobal = animationMenu->mapToGlobal(stylePoint);
        QTest::mouseMove(animationWindow, animationWindow->mapFromGlobal(styleGlobal), 50);
        QTRY_COMPARE_WITH_TIMEOUT(animationMenu->activeAction(), animationAction, 1000);
        QVERIFY(QMetaObject::invokeMethod(&host, "testApplicationInactive", Q_ARG(bool, false)));
        QTest::qWait(160);
        QVERIFY2(host.window()->isVisible(),
            "Hovering a visible tray submenu must keep the panel alive");
        QVERIFY2(host.presentationVisible(),
            "The delayed inactive check must keep presentation visible during tray hover");
        auto *showAction = menu->actions().first();
        const QPoint showGlobal = menu->mapToGlobal(menu->actionGeometry(showAction).center());
        QTest::mouseMove(menuWindow, menuWindow->mapFromGlobal(showGlobal), 50);
        QTRY_COMPARE_WITH_TIMEOUT(menu->activeAction(), showAction, 1000);
        QTRY_VERIFY_WITH_TIMEOUT(!animationMenu->isVisible(), 1000);
        QVERIFY2(host.window()->isVisible(),
            "Leaving a tray submenu must keep the panel alive while its parent remains visible");
        QVERIFY2(host.presentationVisible(),
            "Leaving a tray submenu must not clear presentation visibility while the parent remains open");
        QTest::mouseMove(menuWindow, menuWindow->mapFromGlobal(animationGlobal), 50);
        QTRY_VERIFY_WITH_TIMEOUT(animationMenu->isVisible(), 1000);
        animationWindow = animationMenu->windowHandle();
        QVERIFY(animationWindow);
        QTest::mouseMove(animationWindow, animationWindow->mapFromGlobal(styleGlobal), 50);
        QTRY_COMPARE_WITH_TIMEOUT(animationMenu->activeAction(), animationAction, 1000);
        QTest::mouseClick(animationWindow, Qt::LeftButton, Qt::NoModifier,
            animationWindow->mapFromGlobal(styleGlobal));
        QCOMPARE(host.panelAnimationStyle(), 2);
        QTRY_VERIFY(!menu->isVisible());
        QTRY_VERIFY(!animationMenu->isVisible());
        QTRY_VERIFY(!host.presentationVisible());
        QTRY_VERIFY_WITH_TIMEOUT(!host.window()->isVisible(), 1000);
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPanelKeyboardFocusAndHorizontalSelectionContracts() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QVERIFY(!RuntimeProfile::desktopIntegrationEnabled());

        ClipboardBoardSession history(QStringLiteral("Clipboard"));
        for (int index = 0; index < 4; ++index)
            QVERIFY(history.appendLoaded(sample(QStringLiteral("focus-item-%1").arg(index),
                QStringLiteral("focus item %1").arg(index))));
        ClipboardApplication application({{QStringLiteral("Clipboard"), &history}}, &history, nullptr);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        auto *window = host.window();
        QVERIFY(window);
        QVERIFY(QQmlProperty(window, QStringLiteral("motionEnabled")).write(false));
        host.showPanel();
        QTRY_VERIFY(window->isVisible());
        auto *toolbar = visualItem(window->contentItem(), QStringLiteral("panelToolbar"));
        auto *search = visualItem(toolbar, QStringLiteral("searchField"));
        auto *cards = visualItem(window->contentItem(), QStringLiteral("clipList"));
        QVERIFY(toolbar && search && cards);
        QTRY_COMPARE(cards->property("count").toInt(), 4);
        if (QGuiApplication::platformName() == QStringLiteral("offscreen")
            && QGuiApplication::focusWindow() != window)
            window->requestActivate();
        QTRY_VERIFY(search->hasActiveFocus());

        QTest::keyClick(window, Qt::Key_Down);
        QTRY_VERIFY(cards->hasActiveFocus());
        QTRY_COMPARE(cards->property("currentIndex").toInt(), 0);
        QTest::keyClick(window, Qt::Key_Right);
        QTRY_COMPARE(cards->property("currentIndex").toInt(), 1);
        QTest::keyClick(window, Qt::Key_Left);
        QTRY_COMPARE(cards->property("currentIndex").toInt(), 0);

        // Collapsed empty search field routes Left/Right straight to card navigation.
        QVERIFY(toolbar->setProperty("searchRequested", false));
        search->forceActiveFocus();
        QTRY_VERIFY(search->hasActiveFocus());
        QTRY_VERIFY(!toolbar->property("searchExpanded").toBool());
        QTest::keyClick(window, Qt::Key_Right);
        QTRY_VERIFY2(cards->hasActiveFocus(), "Right arrow from collapsed search must focus cards");
        QTRY_COMPARE(cards->property("currentIndex").toInt(), 1);

        // Expanded search field keeps Left/Right for text caret editing.
        QVERIFY(toolbar->setProperty("searchRequested", true));
        QVERIFY(search->setProperty("text", QStringLiteral("focus")));
        QVERIFY(search->setProperty("cursorPosition", 5));
        search->forceActiveFocus();
        QTRY_VERIFY(search->hasActiveFocus());
        QTRY_VERIFY(toolbar->property("searchExpanded").toBool());
        QTest::keyClick(window, Qt::Key_Left);
        QTRY_COMPARE(search->property("cursorPosition").toInt(), 4);
        QVERIFY2(search->hasActiveFocus(), "Expanded search must keep focus on Left/Right");
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::frontEndVisualMatrixUsesOnlySyntheticContent() {
        auto *settings=MPasteSettings::getInst(); const auto theme=settings->getThemeMode();
        const auto restore=qScopeGuard([&] { settings->setThemeMode(theme); });
        const auto directory=QDir(RuntimeProfile::rootDir()).filePath("artifacts");
        for(const auto mode:{MPasteSettings::ThemeLight,MPasteSettings::ThemeDark}) {
            settings->setThemeMode(mode);
            ClipboardBoardSession history("P02d-visual"),favorites("P02d-visual-favorites");
            auto text=sample("note",QStringLiteral("把灵感留在身边。\n文字、图片和链接，\n随时接着上一次的思路。")); text.setAlias(QStringLiteral("项目笔记"));
            QMimeData rich; rich.setText(QStringLiteral("今天的灵感\n让有用的内容随手可得。")); rich.setHtml("<h2>Today</h2><p>Keep useful ideas.</p>");
            ClipboardItem formatted(QPixmap(),&rich); formatted.setName("formatted"); formatted.setAlias(QStringLiteral("今天的灵感"));
            auto link=sample("read","https://example.com/journal"); link.setTitle(QStringLiteral("留给下一次旅行")); link.setUrl("https://example.com/journal");
            QImage pixels(480,300,QImage::Format_ARGB32); pixels.fill(QColor("#9dd5dc"));
            { QPainter p(&pixels); p.fillRect(0,160,480,140,QColor("#4f998c")); p.fillRect(0,240,480,60,QColor("#31695e")); }
            QMimeData image; image.setImageData(pixels); ClipboardItem photo(QPixmap(),&image); photo.setName("photo"); photo.setAlias(QStringLiteral("合成图片预览")); photo.setThumbnail(QPixmap::fromImage(pixels));
            QMimeData urls; urls.setUrls({QUrl::fromLocalFile("C:/synthetic/设计规范.pdf"),QUrl::fromLocalFile("C:/synthetic/notes.md")});
            ClipboardItem file(QPixmap(),&urls); file.setName("file");
            QMimeData color; color.setColorData(QColor("#b8d9bc")); ClipboardItem swatch(QPixmap(),&color); swatch.setName("green");
            int i=0;
            for(auto item:{text,formatted,link,photo,file,swatch}) {
                item.setTime(QDateTime::currentDateTime().addSecs(-3600*(++i)));
                item.setSourceApp(i==1 ? "Notes" : i==4 ? "Photos" : "MyPaste");
                QPixmap icon(24,24); icon.fill(QColor(i==1 ? "#efb844" : i==4 ? "#6bafaa" : "#5b9bd5")); item.setIcon(icon);
                QVERIFY(history.appendLoaded(item));
            }
            ClipboardApplication app({{"Clipboard",&history},{"Stared",&favorites}},&history,&favorites); QuickPanelHost host(&app);
            QString error; QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel(); QCoreApplication::processEvents();
            const QString name=mode==MPasteSettings::ThemeDark ? "dark" : "light";
            auto *surface=host.window()->findChild<QQuickItem*>("panelSurface"); QVERIFY(surface);
            for(const auto size:{QSize(1600,360),QSize(800,360),QSize(300,200),QSize(268,168),QSize(1440,520)}) {
                host.window()->resize(size);
                QTRY_COMPARE(surface->width(),size.width()-2*expectedQuickPanelSurfaceInset());
                QTRY_COMPARE(surface->height(),size.height()-2*expectedQuickPanelSurfaceInset());
                QTest::qWait(70); // Canvas/image preparation, never a correctness or foreground wait.
                QVERIFY(host.window()->grabWindow().save(directory+QString("/p02d-%1-%2x%3.png").arg(name).arg(size.width()).arg(size.height())));
                auto *list=visualItem(host.window()->contentItem(),"clipList"); QVERIFY(list);
                if(size.height()<=200) {
                    QVERIFY(list->height()>=72);
                    auto *card=qobject_cast<QQuickItem*>(list->property("currentItem").value<QObject*>()); QVERIFY(card);
                    QCOMPARE(card->property("shortCard").toBool(),card->height()<176);
                    QVERIFY(card->property("compact").toBool());
                    auto *metadata=visualItem(card,"cardMetadata"); QVERIFY(metadata); QVERIFY(!metadata->isVisible());
                }
                auto *card=qobject_cast<QQuickItem*>(list->property("currentItem").value<QObject*>()); QVERIFY(card);
                QVERIFY(card->width()<=list->width()+0.5);
            }
            host.window()->resize(800,360); host.setSearch("no matching synthetic content"); QTest::qWait(70);
            QVERIFY(host.window()->grabWindow().save(directory+"/p02d-"+name+"-search-empty.png"));
            host.setSearch({}); host.selectBoard("Stared"); QTest::qWait(70);
            QVERIFY(host.window()->grabWindow().save(directory+"/p02d-"+name+"-favorites-empty.png"));
            host.hidePanel();
        }
    }

#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::bottomPanelGeometryUsesDipsAndBoundsTinyWorkAreas() {
        using QuickPanelPresentation::bottomPanelGeometry;
        QCOMPARE(bottomPanelGeometry(QRect(-1920,0,1920,1040)),QRect(-1904,664,1888,360));
        QCOMPARE(bottomPanelGeometry(QRect(1920,-400,2560,1400)),QRect(1936,624,2528,360));
        for(const auto &area:{QRect(0,0,300,200),QRect(-10,-8,16,9),QRect(9,8,1,1)}) {
            const auto result=bottomPanelGeometry(area);
            QVERIFY(area.contains(result));
            QVERIFY(result.width()>0 && result.height()>0);
            QVERIFY(area.contains(bottomPanelGeometry(area,-20)));
        }
        QVERIFY(bottomPanelGeometry(QRect()).isEmpty());
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickFontChoicePrefersInstalledPingFangAliases() {
        using QuickPanelPresentation::chooseQuickUiFontFamily;
        QCOMPARE(chooseQuickUiFontFamily({"Segoe UI",QStringLiteral("苹方-简")},"Segoe UI"),QStringLiteral("苹方-简"));
        QCOMPARE(chooseQuickUiFontFamily({"segoe ui","PingFang SC"},"Segoe UI"),QString("PingFang SC"));
        QCOMPARE(chooseQuickUiFontFamily({"Segoe UI","Noto Sans"},"Segoe UI"),QString("Segoe UI"));
        QCOMPARE(chooseQuickUiFontFamily({"Noto Sans"},"missing font"),QString("Noto Sans"));
        QVERIFY(chooseQuickUiFontFamily({},"missing font").isEmpty());
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickHostUsesTransparentFramelessSurface() {
        ClipboardBoardSession history("P02a-frame-history");
        ClipboardApplication application({{"history",&history}},&history,nullptr);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error));
        QVERIFY(host.window()->flags().testFlag(Qt::FramelessWindowHint));
        QCOMPARE(host.window()->color(),QColor(Qt::transparent));
        QVERIFY(host.window()->minimumWidth()<=1);
        QVERIFY(host.window()->minimumHeight()<=1);
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickHostClearsOnlyEligibleHistoryWithCheckedResults() {
        const QString dataRoot = RuntimeProfile::dataDir();
        QVERIFY(!dataRoot.isEmpty());
        const QString historyDir = QDir(dataRoot).filePath(MPasteSettings::CLIPBOARD_CATEGORY_NAME);
        const QString favoritesDir = QDir(dataRoot).filePath(MPasteSettings::STAR_CATEGORY_NAME);
        const auto clearTestCategories = [historyDir, favoritesDir] {
            QDir(historyDir).removeRecursively();
            QDir(favoritesDir).removeRecursively();
        };
        clearTestCategories();
        const auto restoreTestCategories = qScopeGuard(clearTestCategories);

        ClipboardBoardSession history("Clipboard"), favorites("Stared"), custom("synthetic-custom");
        auto removable = sample("clear-removable", "remove this history item");
        auto failed = sample("clear-failed", "keep failed deletion intact");
        auto pinned = sample("clear-pinned", "preserve pinned history");
        pinned.setPinned(true);
        auto starred = sample("clear-starred", "preserve favorite history");
        for (const auto &item : {removable, failed, pinned, starred}) history.service()->saveItemQuiet(item);
        QVERIFY(custom.appendLoaded(sample("custom-item", "custom Pinboard content")));

        history.loadFromSaveDirDeferred();
        QTRY_VERIFY_WITH_TIMEOUT(history.service()->isIndexReady(), 5000);
        QTRY_COMPARE_WITH_TIMEOUT(history.model()->rowCount(), 4, 5000);
        QTRY_VERIFY_WITH_TIMEOUT(!history.service()->deferredLoadActive(), 5000);
        favorites.service()->saveItemQuiet(starred);
        const QString failedPath = history.service()->filePathForName(failed.getName());
        QVERIFY(QFile::remove(failedPath));
        QVERIFY(QDir().mkpath(failedPath));
        const QString sidecar = OcrService::sidecarPath(history.service()->filePathForName(removable.getName()));
        QFile sidecarFile(sidecar);
        QVERIFY(sidecarFile.open(QIODevice::WriteOnly));
        QCOMPARE(sidecarFile.write("synthetic OCR sidecar"), qint64(21));
        sidecarFile.close();

        ClipboardApplication application({{"Clipboard", &history}, {"Stared", &favorites},
            {"synthetic-custom", &custom}}, &history, &favorites);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        QVERIFY(!favorites.service()->isIndexReady());
        const auto refused = host.clearClipboardHistory();
        QVERIFY(!refused.value("ok").toBool());
        QCOMPARE(refused.value("removed").toInt(), 0);
        QVERIFY(refused.value("error").toString().contains(QStringLiteral("收藏")));
        QCOMPARE(history.model()->rowCount(), 4);
        QVERIFY(QFileInfo::exists(history.service()->filePathForName(starred.getName())));
        favorites.loadFromSaveDirDeferred();
        QTRY_VERIFY_WITH_TIMEOUT(favorites.service()->isIndexReady(), 5000);
        QTRY_COMPARE_WITH_TIMEOUT(favorites.model()->rowCount(), 1, 5000);
        QTRY_VERIFY_WITH_TIMEOUT(!favorites.service()->deferredLoadActive(), 5000);
        QVERIFY(!history.model()->isFavorite(history.model()->rowForName(starred.getName())));
        host.showPanel();
        auto *settingsPopup = host.window()->findChild<QObject *>("clipboardSettings");
        QVERIFY(settingsPopup);
        QVERIFY(QMetaObject::invokeMethod(settingsPopup, "open"));
        const auto explanation = [settingsPopup](const char *name) {
            const auto *label = settingsPopup->findChild<QObject *>(QString::fromLatin1(name));
            return label ? label->property("text").toString() : QString();
        };
        const QString automaticOcr = explanation("automaticOcrExplanation");
        QVERIFY(automaticOcr.contains(QStringLiteral("默认关闭")));
        QVERIFY(automaticOcr.contains(QStringLiteral("本机")));
        QVERIFY(automaticOcr.contains(QStringLiteral("主搜索")));
        const QString historyOcr = explanation("historyOcrExplanation");
        QVERIFY(historyOcr.contains(QStringLiteral("剪贴板历史")));
        QVERIFY(historyOcr.contains(QStringLiteral("Office")));
        QVERIFY(historyOcr.contains(QStringLiteral("跳过已有结果")));
        QVERIFY(historyOcr.contains(QStringLiteral("可用文字搜索")));
        QVERIFY(historyOcr.contains(QStringLiteral("定位")));
        QVERIFY(historyOcr.contains(QStringLiteral("当前条目")));
        QVERIFY(explanation("manualOcrExplanation").contains(QStringLiteral("后端设置")));
        auto *confirmation = host.window()->findChild<QObject *>("clearHistoryConfirmation");
        QVERIFY(confirmation);
        QTRY_VERIFY(settingsPopup->property("opened").toBool());
        auto *tokens = host.window()->property("presentationTokens").value<QObject *>();
        QVERIFY(tokens);
        const auto settingsFont = settingsPopup->property("font").value<QFont>();
        QCOMPARE(settingsFont.family(), host.uiFontFamily());
        QCOMPARE(settingsFont.pixelSize(), tokens->property("bodySize").toInt());
        auto *clearButton = host.window()->findChild<QQuickItem *>("clearClipboardHistoryButton");
        QVERIFY(clearButton);
        clearButton->forceActiveFocus(Qt::TabFocusReason);
        clickQuickItem(host.window(), clearButton);
        QTRY_VERIFY(confirmation->property("opened").toBool());
        const auto confirmationFont = confirmation->property("font").value<QFont>();
        QCOMPARE(confirmationFont.family(), host.uiFontFamily());
        QCOMPARE(confirmationFont.pixelSize(), tokens->property("bodySize").toInt());
        auto *cancelButton = host.window()->findChild<QQuickItem *>("cancelClearHistoryButton");
        QVERIFY(cancelButton);
        auto *confirmButton = host.window()->findChild<QQuickItem *>("confirmClearHistoryButton");
        QVERIFY(confirmButton);
        for (auto *button : {cancelButton, confirmButton}) {
            auto *surface = button->property("background").value<QQuickItem *>();
            auto *caption = button->property("contentItem").value<QQuickItem *>();
            QVERIFY(surface && caption);
            QVERIFY(surface->property("radius").toReal() > 0);
            QCOMPARE(caption->property("color").value<QColor>(),
                     tokens->property(button == confirmButton ? "error" : "ink").value<QColor>());
        }
        QTRY_VERIFY(cancelButton->hasActiveFocus());
        clickQuickItem(host.window(), cancelButton);
        QTRY_VERIFY(!confirmation->property("visible").toBool());
        QVERIFY(QFileInfo::exists(history.service()->filePathForName(removable.getName())));

        clickQuickItem(host.window(), clearButton);
        QTRY_VERIFY(confirmation->property("opened").toBool());
        clickQuickItem(host.window(), confirmButton);
        QVERIFY(!QFileInfo::exists(history.service()->filePathForName(removable.getName())));
        QVERIFY(!settingsPopup->property("notice").toString().isEmpty());
        const QString notice = settingsPopup->property("notice").toString();
        QVERIFY(notice.contains(QStringLiteral("已清除 1 条历史记录；失败 1 条")));
        QVERIFY(notice.contains(QLatin1Char('\n')));
        QVERIFY(!QFileInfo::exists(sidecar));
        QVERIFY(QFileInfo(failedPath).isDir());
        QVERIFY(QFileInfo::exists(history.service()->filePathForName(pinned.getName())));
        QVERIFY(QFileInfo::exists(history.service()->filePathForName(starred.getName())));
        QVERIFY(QFileInfo::exists(favorites.service()->filePathForName(starred.getName())));
        QCOMPARE(history.model()->rowForName(removable.getName()), -1);
        QVERIFY(history.model()->rowForName(failed.getName()) >= 0);
        QVERIFY(history.model()->rowForName(pinned.getName()) >= 0);
        QVERIFY(history.model()->rowForName(starred.getName()) >= 0);
        QCOMPARE(custom.model()->rowCount(), 1);
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickHostBindsItsOwnFontWithoutChangingWidgets() {
        const QFont widgetsFont=QApplication::font();
        ClipboardBoardSession history("P02a-font-history");
        ClipboardApplication application({{"history",&history}},&history,nullptr);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error));
        const auto family=host.property("uiFontFamily").toString();
        QVERIFY(!family.isEmpty());
        QVERIFY(QFontDatabase::families().contains(family));
        QCOMPARE(host.window()->property("font").value<QFont>().family(),family);
        QCOMPARE(host.window()->property("font").value<QFont>().weight(),QFont::Medium);
        auto *search=host.window()->findChild<QQuickItem*>("searchField"); QVERIFY(search);
        QCOMPARE(search->property("font").value<QFont>().family(),family);
        QCOMPARE(search->property("font").value<QFont>().weight(),QFont::Medium);
        QCOMPARE(QApplication::font(),widgetsFont);
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickHostRestoresBottomGeometryAfterShowing() {
        ClipboardBoardSession history("P02a-geometry-history");
        ClipboardApplication application({{"history",&history}},&history,nullptr);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error));
        host.window()->resize(640,480);
        host.showPanel();
        auto *screen=QGuiApplication::screenAt(QCursor::pos());
        if(!screen) screen=QGuiApplication::primaryScreen();
        QVERIFY(screen);
        const auto area=screen->availableGeometry();
        const int margin=qMin(16,qMin((area.width()-1)/2,(area.height()-1)/2));
        const int height=qMin(360,area.height()-2*margin);
        const QRect expected(area.x()+margin,area.y()+area.height()-margin-height,
                             area.width()-2*margin,height);
        QTRY_COMPARE(host.window()->geometry(),expected);
        auto *resizeHandle = host.window()->findChild<QQuickItem *>("quickPanelResizeHandle");
        QVERIFY(resizeHandle);
        host.resizePanelHeight(210);
        const QRect compact = QuickPanelPresentation::bottomPanelGeometry(area, 210);
        QTRY_COMPARE(host.window()->geometry(), compact);
        QTRY_VERIFY(host.window()->property("shortPanel").toBool());
        QCOMPARE(compact.bottom(), expected.bottom());
        host.hidePanel();
        host.showPanel();
        QTRY_COMPARE(host.window()->geometry(), compact);
        host.resizePanelHeight(1);
        QTRY_COMPARE(host.window()->geometry(), QuickPanelPresentation::bottomPanelGeometry(area, 168));
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickAcrylicBackdropCopiesRoundedNativeRegion() {
#ifdef Q_OS_WIN
        if (QGuiApplication::platformName() != QStringLiteral("windows"))
            QSKIP("This native HWND contract requires the Windows platform plugin.");
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QVERIFY(!RuntimeProfile::desktopIntegrationEnabled());
        const bool diagnosticBackdrop = qEnvironmentVariableIntValue("MPASTE_TEST_ENABLE_QUICK_ACRYLIC") == 1
            && qEnvironmentVariableIntValue("MPASTE_TEST_DISABLE_QUICK_ACRYLIC") != 1;
        const QString suffix = QUuid::createUuid().toString(QUuid::Id128);
        const QString method = QString::fromLatin1(QTest::currentTestFunction());
        const QString requestedDesktop = qEnvironmentVariable("MPASTE_ACRYLIC_TEST_DESKTOP");
        if (requestedDesktop.isEmpty()) {
            const QString name = QStringLiteral("MyPaste-Acrylic-") + suffix;
            auto nativeName = name.toStdWString();
            const HDESK isolated = CreateDesktopW(nativeName.c_str(), nullptr, nullptr, 0,
                DESKTOP_CREATEWINDOW | DESKTOP_CREATEMENU | DESKTOP_ENUMERATE
                | DESKTOP_READOBJECTS | DESKTOP_WRITEOBJECTS, nullptr);
            QVERIFY2(isolated, "Could not create the private test desktop");
            const auto closeDesktop = qScopeGuard([&] { CloseDesktop(isolated); });
            QTemporaryDir childProfile(QDir(RuntimeProfile::rootDir()).filePath("acrylic-child-XXXXXX"));
            QVERIFY(childProfile.isValid());
            QProcess child;
            auto environment = QProcessEnvironment::systemEnvironment();
            environment.insert("MPASTE_ACRYLIC_TEST_DESKTOP", name);
            environment.insert("MPASTE_APPLICATION_CONTRACTS_FILTER", method);
            child.setProcessEnvironment(environment);
            child.setCreateProcessArgumentsModifier([&](QProcess::CreateProcessArguments *args) {
                args->startupInfo->lpDesktop = nativeName.data();
                args->startupInfo->dwFlags &= ~STARTF_USESHOWWINDOW;
            });
            child.start(QCoreApplication::applicationFilePath(), {"--ui=quick", "--test-profile",
                childProfile.path(), "--application-contracts"});
            QVERIFY2(child.waitForStarted(), qPrintable(child.errorString()));
            QVERIFY2(child.waitForFinished(45000), qPrintable(child.errorString()));
            QFile report(childProfile.filePath("artifacts/application-contracts.txt"));
            const QByteArray diagnostic = (report.open(QIODevice::ReadOnly) ? report.readAll() : QByteArray())
                + child.readAllStandardError();
            const QByteArray pass = "PASS   : ApplicationContracts::" + method.toLatin1() + "()";
            QVERIFY2(child.exitStatus() == QProcess::NormalExit && child.exitCode() == 0
                && diagnostic.contains(pass), diagnostic.constData());
            return;
        }
        wchar_t actualDesktop[128]{};
        DWORD required = 0;
        QVERIFY(requestedDesktop.startsWith(QStringLiteral("MyPaste-Acrylic-")));
        QVERIFY(GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME,
            actualDesktop, sizeof(actualDesktop), &required));
        QCOMPARE(QString::fromWCharArray(actualDesktop), requestedDesktop);
        ClipboardBoardSession history(QStringLiteral("P04ak-history-") + suffix);
        ClipboardApplication application({{"Clipboard", &history}}, &history, nullptr);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        QWindow *panel = host.window();
        QVERIFY(panel);
#ifdef MPASTE_BUILD_TESTS
        if (!diagnosticBackdrop)
            QCOMPARE(host.acrylicBackdropWindowForTesting(), quintptr(0));
#endif
        panel->resize(720, 320);
        HWND panelHwnd = reinterpret_cast<HWND>(panel->winId());
        QVERIFY(panelHwnd && IsWindow(panelHwnd));

        const auto backdrop = [&] { return reinterpret_cast<HWND>(host.acrylicBackdropWindowForTesting()); };
        const auto bounds = [](HWND hwnd) {
            RECT r{};
            return hwnd && GetWindowRect(hwnd, &r) ? QRect(r.left, r.top, r.right-r.left, r.bottom-r.top) : QRect();
        };
        const HRGN contentRegion = CreateRectRgn(0, 0, 0, 0);
        const HRGN glassRegion = CreateRectRgn(0, 0, 0, 0);
        const auto releaseRegions = qScopeGuard([&] {
            if (contentRegion) DeleteObject(contentRegion);
            if (glassRegion) DeleteObject(glassRegion);
        });
        QVERIFY(contentRegion && glassRegion);
        const auto matched = [&] {
            const HWND glass = backdrop();
            const QRect r = bounds(panelHwnd);
            RECT extent{};
            BOOL nonClientRendering = TRUE;
            if (r.isEmpty() || GetWindowRgn(panelHwnd, contentRegion) != COMPLEXREGION
                || GetRgnBox(contentRegion, &extent) == ERROR
                || qAbs(extent.right-r.width()) > 1 || qAbs(extent.bottom-r.height()) > 1
                || PtInRegion(contentRegion, 0, 0) || !PtInRegion(contentRegion, r.width()/2, r.height()/2)
                || DwmGetWindowAttribute(panelHwnd, DWMWA_NCRENDERING_ENABLED,
                    &nonClientRendering, sizeof(nonClientRendering)) != S_OK || nonClientRendering)
                return false;
            if (!diagnosticBackdrop) return glass == nullptr;
            return IsWindow(glass) && r == bounds(glass)
                && GetWindow(panelHwnd, GW_HWNDNEXT) == glass
                && GetWindowRgn(glass, glassRegion) == COMPLEXREGION && EqualRgn(contentRegion, glassRegion);
        };
        const auto shown = [&] {
            return IsWindowVisible(panelHwnd) && !IsIconic(panelHwnd) && matched()
                && (!diagnosticBackdrop || IsWindowVisible(backdrop()));
        };
        QTRY_VERIFY(matched());
        if (diagnosticBackdrop) {
            const LONG_PTR extendedStyle = GetWindowLongPtrW(backdrop(), GWL_EXSTYLE);
            QVERIFY(extendedStyle & WS_EX_TOOLWINDOW);
            QVERIFY(extendedStyle & WS_EX_NOACTIVATE);
            QVERIFY(!(extendedStyle & WS_EX_LAYERED));
            QVERIFY(GetWindow(backdrop(), GW_OWNER) == nullptr);
        }
        QVERIFY(!IsWindowVisible(panelHwnd) && !IsWindowVisible(backdrop()));

        host.showPanel();
        QTRY_VERIFY(shown());
        auto *settings = MPasteSettings::getInst();
        const bool previousExclusion = settings->isExcludeFromCapture();
        const auto restoreExclusion = qScopeGuard([&] { settings->setExcludeFromCapture(previousExclusion); });
        settings->setExcludeFromCapture(true);
        QVERIFY(IsWindowVisible(panelHwnd));
        // Windows does not guarantee affinity readback for a non-layered HWND.
        DWORD affinity = WDA_NONE;
        if (IsWindowVisible(backdrop()) && GetWindowDisplayAffinity(backdrop(), &affinity))
            QVERIFY(affinity != WDA_NONE);
        settings->setExcludeFromCapture(false);
        QTRY_VERIFY(shown());
        QCoreApplication::sendPostedEvents(nullptr, QEvent::MetaCall); // first-show geometry correction
        const QRect first = bounds(panelHwnd);
        panel->setPosition(panel->position() + QPoint(19, -13));
        QTRY_VERIFY(bounds(panelHwnd).topLeft() != first.topLeft() && shown());
        const QSize previousSize = bounds(panelHwnd).size();
        panel->resize(panel->width()-32, panel->height()-17);
        QTRY_VERIFY(bounds(panelHwnd).size() != previousSize && shown());

        host.hidePanel();
        QTRY_VERIFY(!IsWindowVisible(panelHwnd) && !IsWindowVisible(backdrop()));
        host.showPanel();
        QTRY_VERIFY(shown());
        panel->showMinimized();
        QTRY_VERIFY(IsIconic(panelHwnd) && !IsWindowVisible(backdrop()));
        panel->showNormal();
        QTRY_VERIFY(shown());

        const HWND oldBackdrop = backdrop();
        panel->hide();
        panel->destroy();
        QVERIFY(!panel->handle()); // winId() here would implicitly create another HWND
        host.hidePanel();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::MetaCall);
        QCoreApplication::processEvents();
        QVERIFY(!panel->handle() && !IsWindow(panelHwnd));
        QVERIFY(!IsWindowVisible(oldBackdrop) && !IsWindowVisible(backdrop()));
        panel->create();
        QVERIFY(panel->handle());
        panelHwnd = reinterpret_cast<HWND>(panel->winId());
        host.showPanel();
        QTRY_VERIFY(shown());
        host.hidePanel();
        QTRY_VERIFY(!IsWindowVisible(panelHwnd) && !IsWindowVisible(backdrop()));
#else
        QSKIP("Rounded Acrylic HWND is Windows-specific.");
#endif
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPanelCapturesFixedLightDarkAndNarrowLayouts() {
        auto *settings=MPasteSettings::getInst();
        const auto originalTheme=settings->getThemeMode();
        const auto restore=qScopeGuard([&] { settings->setThemeMode(originalTheme); });
        const QString directory=QDir(RuntimeProfile::rootDir()).filePath("artifacts");
        for(const auto theme:{MPasteSettings::ThemeLight,MPasteSettings::ThemeDark}) {
            settings->setThemeMode(theme);
            ClipboardBoardSession history("剪贴板"),favorites("收藏");
            auto text=sample("layout-text",QStringLiteral("把想法留在手边。\n整理灵感、文字与图片，\n随时接着上一次的思路。"));
            text.setAlias(QStringLiteral("项目笔记"));
            auto english=sample("layout-en","Good ideas are worth keeping.\nA quiet place for everything you copy.");
            english.setAlias("Keep the good ideas");
            QImage pixels(240,180,QImage::Format_ARGB32); pixels.fill(QColor("#60a49c"));
            QMimeData mime; mime.setImageData(pixels);
            ClipboardItem image(QPixmap(),&mime); image.setName("layout-image");
            image.setAlias(QStringLiteral("合成色板")); image.setThumbnail(QPixmap::fromImage(pixels));
            for(auto item:{text,english,image}) {
                item.setTime(QDateTime::fromString("2026-11-30T08:00:00Z",Qt::ISODate));
                QVERIFY(history.appendLoaded(item));
            }
            ClipboardApplication application({{"剪贴板",&history},{"收藏",&favorites}},&history,&favorites);
            QuickPanelHost host(&application);
            QString error;
            QVERIFY2(host.initialize(&error),qPrintable(error));
#ifdef Q_OS_WIN
            // Moving QML outside the stationary native region clips the rounded surface.
            QCOMPARE(host.window()->property("dismissedOffset").toReal(),qreal(0));
#endif
            host.showPanel();
            QTRY_VERIFY(host.window()->isVisible());
            QCoreApplication::processEvents();
            auto *handle=visualItem(host.window()->contentItem(),"quickPanelResizeHandle"); QVERIFY(handle);
            auto *grip=visualItem(host.window()->contentItem(),"quickPanelResizeGrip"); QVERIFY(grip);
            auto *toolbar=visualItem(host.window()->contentItem(),"panelToolbar"); QVERIFY(toolbar);
            auto *cards=visualItem(host.window()->contentItem(),"clipList"); QVERIFY(cards);
            auto *horizontalBar=visualItem(host.window()->contentItem(),"clipListHorizontalScrollBar"); QVERIFY(horizontalBar);
            for(const auto size:{QSize(1440,360),QSize(300,200)}) {
                host.window()->resize(size);
                QTRY_COMPARE(host.window()->size(),size);
                auto *surface=host.window()->findChild<QQuickItem*>("panelSurface"); QVERIFY(surface);
                // Windows aligns the rounded surface with the native host; other platforms retain shadow space.
                const qreal inset=expectedQuickPanelSurfaceInset();
                QTRY_COMPARE(surface->width(),size.width()-2*inset);
                QTRY_COMPARE(surface->height(),size.height()-2*inset);
#ifdef Q_OS_WIN
                const QRect body(qRound(surface->x()),qRound(surface->y()),
                    qRound(surface->width()),qRound(surface->height()));
                QTRY_COMPARE(host.window()->mask().boundingRect(),body);
                const qreal cornerRadius=surface->property("radius").toReal();
                const QPoint roundedCornerOutside(body.left()+qRound(cornerRadius*0.25),
                    body.top()+qRound(cornerRadius*0.25));
                const QPoint roundedCornerInside(body.left()+qRound(cornerRadius*0.9),
                    body.top()+qRound(cornerRadius*0.9));
                QVERIFY(host.window()->mask().contains(QPoint(size.width()/2,0)));
                QVERIFY(!host.window()->mask().contains(body.topLeft()));
                QVERIFY(!host.window()->mask().contains(roundedCornerOutside));
                QVERIFY(host.window()->mask().contains(roundedCornerInside));
                QVERIFY(host.window()->mask().contains(body.center()));
                QVERIFY(host.window()->mask().contains(QPoint(body.center().x(),body.top())));
                if (QGuiApplication::platformName() == QStringLiteral("windows")) {
                    HRGN nativeRegion = CreateRectRgn(0, 0, 0, 0);
                    QVERIFY(nativeRegion);
                    const auto releaseRegion = qScopeGuard([&] { DeleteObject(nativeRegion); });
                    const HWND hwnd = reinterpret_cast<HWND>(host.window()->winId());
                    BOOL nonClientRendering = TRUE;
                    QCOMPARE(DwmGetWindowAttribute(hwnd, DWMWA_NCRENDERING_ENABLED,
                        &nonClientRendering, sizeof(nonClientRendering)), HRESULT(S_OK));
                    QVERIFY2(!nonClientRendering,"self-painted Quick panel must not retain a native rectangular shadow");
                    QVERIFY(GetWindowRgn(hwnd, nativeRegion) != ERROR);
                    RECT nativeBounds{};
                    QVERIFY(GetRgnBox(nativeRegion, &nativeBounds) != ERROR);
                    const qreal dpr = host.window()->devicePixelRatio();
                    QVERIFY(qAbs(nativeBounds.left - qRound(body.left() * dpr)) <= 1);
                    QVERIFY(qAbs(nativeBounds.top - qRound(body.top() * dpr)) <= 1);
                    QVERIFY(qAbs((nativeBounds.right - nativeBounds.left) - qRound(body.width() * dpr)) <= 1);
                    QVERIFY(qAbs((nativeBounds.bottom - nativeBounds.top) - qRound(body.height() * dpr)) <= 1);
                    QVERIFY(PtInRegion(nativeRegion, qRound(size.width() / 2.0 * dpr), 0));
                    QVERIFY(!PtInRegion(nativeRegion, qRound(body.left() * dpr), qRound(body.top() * dpr)));
                    QVERIFY(!PtInRegion(nativeRegion,
                        qRound((body.left()+cornerRadius*0.25)*dpr),
                        qRound((body.top()+cornerRadius*0.25)*dpr)));
                    QVERIFY(PtInRegion(nativeRegion,
                        qRound((body.left()+cornerRadius*0.9)*dpr),
                        qRound((body.top()+cornerRadius*0.9)*dpr)));
                    QVERIFY(PtInRegion(nativeRegion, qRound(body.center().x() * dpr),
                        qRound(body.center().y() * dpr)));
                }
#endif
                if(size.width()<400) {
                    QTRY_VERIFY(horizontalBar->property("size").toReal()<1.0);
                    auto *card=qobject_cast<QQuickItem*>(cards->property("currentItem").value<QObject*>());
                    QTRY_VERIFY(card);
                    const QRectF cardRect=card->mapRectToItem(host.window()->contentItem(),
                        QRectF(0,0,card->width(),card->height()));
                    const QRectF barRect=horizontalBar->mapRectToItem(host.window()->contentItem(),
                        QRectF(0,0,horizontalBar->width(),horizontalBar->height()));
                    QVERIFY2(!cardRect.intersects(barRect),"horizontal scroll bar must not cover the card surface");
                    QVERIFY2(barRect.top()>=cardRect.bottom(),"horizontal scroll bar must sit below the card surface");
                }
                const auto gripInsideHeader=[&] {
                    const QRectF header(0,0,surface->width(),toolbar->mapToItem(surface,QPointF()).y());
                    return grip->height()>0 && header.contains(grip->mapRectToItem(surface,
                        QRectF(0,0,grip->width(),grip->height())));
                };
                QTRY_VERIFY(gripInsideHeader());
                QTRY_COMPARE(handle->height(),toolbar->mapToItem(handle->parentItem(),QPointF()).y());
                QCOMPARE(handle->y(),0.0);
                // Keep card hover overlays out of the thumbnail pixel check.
                const QPoint restingPoint(1,size.height()/2);
                QTest::mouseMove(host.window(),restingPoint);
                QTRY_COMPARE(grip->opacity(),0.0);
                QTRY_VERIFY(!host.window()->grabWindow().isNull());
                QImage frame;
                const auto rendered=[&] {
                    frame=host.window()->grabWindow();
                    if(size.width()<1000) return !frame.isNull();
                    // Delegate objects are not necessarily QObject descendants of
                    // the window. Check the actual synthetic thumbnail pixels,
                    // including the layout pass after asynchronous Image.Ready.
                    for(int y=0;y<frame.height();y+=4)
                        for(int x=0;x<frame.width();x+=4)
                            if(frame.pixelColor(x,y)==QColor("#60a49c")) return true;
                    return false;
                };
                QTRY_VERIFY(rendered());
                const auto name=QString("p02a-%1-%2.png").arg(theme==MPasteSettings::ThemeDark ? "dark" : "light").arg(size.width());
                QVERIFY(frame.save(directory+"/"+name));
                const QPoint hoverPoint=handle->mapToScene(QPointF(handle->width()/2,handle->height()/2)).toPoint();
                QTest::mouseMove(host.window(),hoverPoint);
                QTRY_VERIFY(grip->isVisible());
                QTRY_COMPARE(grip->opacity(),1.0);
                const auto gripRendered=[&] {
                    frame=host.window()->grabWindow();
                    if(frame.isNull()) return false;
                    const QPointF center=grip->mapToScene(QPointF(grip->width()/2,grip->height()/2));
                    const QPoint pixel(qRound(center.x()*frame.width()/size.width()),
                        qRound(center.y()*frame.height()/size.height()));
                    return frame.rect().contains(pixel)
                        && frame.pixelColor(pixel)==grip->property("color").value<QColor>();
                };
                QTRY_VERIFY(gripRendered());
                QVERIFY(frame.save(directory+"/"+name.chopped(4)+"-resize-hover.png"));
                const QColor hoverColor=grip->property("color").value<QColor>();
                QTest::mousePress(host.window(),Qt::LeftButton,Qt::NoModifier,hoverPoint);
                QTRY_VERIFY(handle->property("pressed").toBool());
                QVERIFY(grip->isVisible());
                QTRY_VERIFY(grip->property("color").value<QColor>()!=hoverColor);
                QTest::mouseRelease(host.window(),Qt::LeftButton,Qt::NoModifier,hoverPoint);
                QTest::mouseMove(host.window(),restingPoint);
                QTRY_COMPARE(grip->opacity(),0.0);
                QVERIFY(surface->x()>=0 && surface->y()>=0);
                QVERIFY(surface->x()+surface->width()<=size.width());
                QVERIFY(surface->y()+surface->height()<=size.height());
            }
            host.hidePanel();
        }
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::shortCardsKeepHeaderTimeAndBodyVisible() {
        auto *settings=MPasteSettings::getInst();
        const auto theme=settings->getThemeMode();
        const auto restoreTheme=qScopeGuard([&] { settings->setThemeMode(theme); });
        settings->setThemeMode(MPasteSettings::ThemeLight);
        ClipboardBoardSession history("P02a-short-card");
        const QString body=QStringLiteral("第一行正文\n第二行正文\n第三行正文\n第四行正文\n第五行正文\n第六行正文");
        auto item=sample("short-card",body);
        item.setAlias(QStringLiteral("小工作区笔记"));
        item.setPinned(true);
        item.setTime(QDateTime::fromString("2026-11-30T08:00:00Z",Qt::ISODate));
        QVERIFY(history.appendLoaded(item));
        ClipboardApplication application({{"history",&history}},&history,nullptr);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error));
        auto *window=host.window(); QVERIFY(window);
        auto *clock=window->findChild<QObject*>("cardTimeClock"); QVERIFY(clock);
        QCOMPARE(window->findChildren<QObject*>("cardTimeClock").size(),1);
        QCOMPARE(clock->property("interval").toInt(),60000);
        QVERIFY(clock->property("repeat").toBool()); QVERIFY(!clock->property("running").toBool());
        const qreal staleDisplayTime=item.getTime().toMSecsSinceEpoch();
        QVERIFY(window->setProperty("displayTimeMs",staleDisplayTime));
        const auto firstShownAt=QDateTime::currentMSecsSinceEpoch();
        host.showPanel();
        QVERIFY(clock->property("running").toBool());
        QTRY_VERIFY_WITH_TIMEOUT(window->property("displayTimeMs").toReal()>=firstShownAt,1000);
        QVERIFY(window->property("displayTimeMs").toReal()<=QDateTime::currentMSecsSinceEpoch());
        QTRY_VERIFY(host.window()->isVisible());
        QCoreApplication::processEvents();
        host.window()->resize(268,168);
        auto *surface=host.window()->findChild<QQuickItem*>("panelSurface"); QVERIFY(surface);
        QTRY_COMPARE(surface->height(),168.0-2*expectedQuickPanelSurfaceInset());
        auto *list=host.window()->findChild<QQuickItem*>("clipList"); QVERIFY(list);
        QQuickItem *card=nullptr;
        QTRY_VERIFY((card=qobject_cast<QQuickItem*>(list->property("currentItem").value<QObject*>())));
        const QPointer<QQuickItem> retainedCard(card);
        // Delegates can be outside the window's QObject tree. Traverse the
        // actual visual item tree and identify displayed text, not test hooks.
        std::function<QQuickItem*(QQuickItem*,const std::function<bool(QQuickItem*)>&)> findItem;
        findItem=[&](QQuickItem *parent,const auto &matches)->QQuickItem* {
            if(matches(parent)) return parent;
            for(auto *child:parent->childItems()) if(auto *found=findItem(child,matches)) return found;
            return nullptr;
        };
        auto *preview=findItem(card,[](QQuickItem *candidate) { return candidate->objectName()==QStringLiteral("cardText"); });
        auto *time=findItem(card,[](QQuickItem *candidate) { return candidate->objectName()==QStringLiteral("cardTime"); });
        auto *type=visualItem(card,"cardType"); QVERIFY(type);
        auto *header=visualItem(card,"cardDragHandle"); QVERIFY(header);
        auto *pin=findItem(header,[](QQuickItem *candidate) { return candidate->property("name").toString()==QStringLiteral("pin"); });
        QVERIFY(pin);
        auto *sourceIcon=visualItem(card,"cardSourceAppIcon"); QVERIFY(sourceIcon);
        auto *fallbackIcon=visualItem(card,"cardSourceFallbackIcon"); QVERIFY(fallbackIcon);
        auto *viewport=findItem(card,[](QQuickItem *candidate) {
            return candidate->objectName()==QStringLiteral("cardContentViewport");
        });
        QVERIFY(preview); QVERIFY(time); QVERIFY(viewport);
        QCOMPARE(preview->property("text").toString(),body);
        QVERIFY(window->setProperty("displayTimeMs",qreal(item.getTime().addSecs(30).toMSecsSinceEpoch())));
        QTRY_COMPARE(time->property("text").toString(),QStringLiteral("刚刚"));
        QVERIFY(!time->property("truncated").toBool());
        bool bodyInsideViewport=false;
        for(auto *ancestor=preview;ancestor;ancestor=ancestor->parentItem()) {
            if(ancestor==viewport) { bodyInsideViewport=true; break; }
        }
        QVERIFY(bodyInsideViewport);
        const auto visiblePart=[&](QQuickItem *item) {
            auto rect=item->mapRectToItem(card,item->boundingRect());
            for(auto *ancestor=item->parentItem();ancestor;ancestor=ancestor->parentItem()) {
                if(ancestor->clip()) rect=rect.intersected(ancestor->mapRectToItem(card,ancestor->boundingRect()));
                if(ancestor==list) break;
            }
            return rect;
        };
        const auto fullyVisible=[&](QQuickItem *item) {
            const auto rect=item->mapRectToItem(card,item->boundingRect());
            return visiblePart(item).contains(rect);
        };
        const auto headerFits=[&] {
            auto *activeIcon=sourceIcon->isVisible() ? sourceIcon : fallbackIcon;
            const auto typeRect=visibleSceneRect(type);
            const auto timeRect=visibleSceneRect(time);
            const auto pinRect=visibleSceneRect(pin);
            const auto iconRect=visibleSceneRect(activeIcon);
            const qreal typeBaseline=type->mapToScene(QPointF(0,type->baselineOffset())).y();
            const qreal timeBaseline=time->mapToScene(QPointF(0,time->baselineOffset())).y();
            const qreal bodyGap=visibleSceneRect(viewport).top()-visibleSceneRect(header).bottom();
            return type->width()>0 && time->width()>0
                && type->isVisible() && time->isVisible() && pin->isVisible() && activeIcon->isVisible()
                && fullyVisible(type) && fullyVisible(time) && fullyVisible(pin) && fullyVisible(activeIcon)
                && typeRect.right()<=timeRect.left()+0.5
                && timeRect.right()<=pinRect.left()+0.5
                && pinRect.right()<=iconRect.left()+0.5
                && type->baselineOffset()>0 && time->baselineOffset()>0
                && qAbs(typeBaseline-timeBaseline)<=0.5
                && header->height()<32.0 && bodyGap>=-0.5 && bodyGap<=8.5;
        };
        QTRY_COMPARE(card->width(),184.0);
        QVERIFY(card->property("compact").toBool());
        QVERIFY(card->property("shortCard").toBool());
        QCOMPARE(type->property("text").toString(),QStringLiteral("文本"));
        QTRY_VERIFY(headerFits());
        QVERIFY(fullyVisible(time));
        QVERIFY(viewport->height()>=12);
        const auto bodyVisibleInViewport=[&] {
            return preview->isVisible() && visiblePart(preview).height()>=12;
        };
        const bool bodyVisibleAtStart=bodyVisibleInViewport();
        const auto wheel=[&](int delta) {
            wheelQuickItem(host.window(),viewport,QPoint(0,delta));
            QTest::qWait(20);
        };
        bool bodyVisible=bodyVisibleAtStart;
        for(int step=0;step<60 && !bodyVisible;++step) {
            wheel(-30);
            bodyVisible=bodyVisibleInViewport();
            QVERIFY(fullyVisible(time));
        }
        QVERIFY(bodyVisible);
        if(!bodyVisibleAtStart) QVERIFY(viewport->property("contentY").toReal()>0.0);
        QVERIFY(window->setProperty("displayTimeMs",qreal(item.getTime().addSecs(120).toMSecsSinceEpoch())));
        QTRY_COMPARE(time->property("text").toString(),QStringLiteral("2 分钟"));
        QVERIFY(fullyVisible(time)); QVERIFY(!time->property("truncated").toBool());
        QVERIFY(host.window()->grabWindow().save(QDir(RuntimeProfile::rootDir()).filePath("artifacts/p02a-short-card-body.png")));
        settings->setThemeMode(MPasteSettings::ThemeDark);
        QTRY_VERIFY(host.dark());
        QTRY_VERIFY(headerFits());
        QVERIFY(!time->property("truncated").toBool());
        QVERIFY(host.window()->grabWindow().save(QDir(RuntimeProfile::rootDir()).filePath("artifacts/p04l-short-card-dark.png")));
        host.hidePanel();
        QTRY_VERIFY(!window->isVisible());
        QVERIFY(!host.presentationVisible()); QVERIFY(!clock->property("running").toBool());
        QVERIFY(window->setProperty("displayTimeMs",staleDisplayTime));
        QCoreApplication::processEvents();
        QCOMPARE(window->property("displayTimeMs").toReal(),staleDisplayTime);
        const auto reopenedAt=QDateTime::currentMSecsSinceEpoch();
        host.showPanel();
        QVERIFY(clock->property("running").toBool());
        QTRY_VERIFY_WITH_TIMEOUT(window->property("displayTimeMs").toReal()>=reopenedAt,1000);
        QVERIFY(window->property("displayTimeMs").toReal()<=QDateTime::currentMSecsSinceEpoch());
        QVERIFY(retainedCard);
        QTRY_COMPARE(qobject_cast<QQuickItem*>(list->property("currentItem").value<QObject*>()),retainedCard.data());
        window->resize(268,168);
        QTRY_COMPARE(surface->height(),168.0-2*expectedQuickPanelSurfaceInset());
        QCOMPARE(card->property("displayTimeMs").toReal(),window->property("displayTimeMs").toReal());
        QCOMPARE(card->property("stableId").toString(),QStringLiteral("short-card"));
        QCOMPARE(history.resolve("short-card").getTime(),item.getTime());
        QVERIFY(!time->property("text").toString().isEmpty());
        QTRY_VERIFY(headerFits());
        QVERIFY(fullyVisible(time)); QVERIFY(!time->property("truncated").toBool());
        host.hidePanel();
        QVERIFY(!clock->property("running").toBool());
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPanelPlusOpensAndCancelsCreateBoardDialogWithoutPaste() {
        QTemporaryDir temporary; QVERIFY(temporary.isValid());
        ClipboardBoardSession history("P07a-dialog-history"),favorites("P07a-dialog-favorites");
        QVERIFY(history.appendLoaded(sample("dialog-paste-sentinel","must not paste")));
        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites}},&history,&favorites);
        QuickPanelHost host(&application,nullptr,QDir(temporary.path()).filePath("pinboards.json"));
        const auto hideOnExit=qScopeGuard([&] { host.hidePanel(); });
        QSignalSpy paste(&application,&ClipboardApplication::pasteRequested);
        QSignalSpy failed(&application,&ClipboardApplication::publicationFailed);
        QString error; QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel();
        QCoreApplication::processEvents();
        host.window()->resize(QSize(268,168));
        QTRY_COMPARE(host.window()->size(),QSize(268,168));
        auto *surface=visualItem(host.window()->contentItem(),"panelSurface"); QVERIFY(surface);
        QTRY_COMPARE(surface->width(),268.0-2*expectedQuickPanelSurfaceInset());
        QQuickItem *plus=nullptr;
        QTRY_VERIFY2((plus=visualItem(host.window()->contentItem(),"createBoardButton")),"rightmost plus button missing");
        auto *accessible=QAccessible::queryAccessibleInterface(plus); QVERIFY(accessible);
        QCOMPARE(accessible->text(QAccessible::Name),QStringLiteral("新建看板"));
        QTRY_VERIFY(visibleSceneRect(plus).contains(plus->mapRectToScene(QRectF(1,1,plus->width()-2,plus->height()-2))));
        auto *search=visualItem(host.window()->contentItem(),"searchField"); QVERIFY(search);
        search->forceActiveFocus();
        for(int i=0;i<6 && !plus->hasActiveFocus();++i) QTest::keyClick(host.window(),Qt::Key_Tab);
        QVERIFY(plus->hasActiveFocus());
        QTest::keyClick(host.window(),Qt::Key_Space);
        auto *dialog=host.window()->findChild<QObject*>("createBoardDialog"); QVERIFY(dialog);
        QTRY_VERIFY(dialog->property("opened").toBool());
        auto *title=visualItem(host.window()->contentItem(),"boardTitleField"); QVERIFY(title);
        QTRY_VERIFY(title->hasActiveFocus());
        QCOMPARE(title->property("maximumLength").toInt(),40);
        QInputMethodEvent longTitle; longTitle.setCommitString(QString(41,QChar(0x4e2d)));
        QCoreApplication::sendEvent(title,&longTitle);
        QCOMPARE(title->property("text").toString().size(),40);
        QTest::keyClick(host.window(),Qt::Key_A,Qt::ControlModifier);
        QTest::keyClick(host.window(),Qt::Key_Backspace);
        QCOMPARE(title->property("text").toString(),QString());
        auto *firstSwatch=visualItem(host.window()->contentItem(),"boardColor:0"); QVERIFY(firstSwatch);
        auto *focusRing=visualItem(firstSwatch,"boardColorKeyboardFocusRing:0"); QVERIFY(focusRing);
        QCOMPARE(QSizeF(firstSwatch->width(),firstSwatch->height()),QSizeF(24,24));
        QCOMPARE(QRectF(focusRing->x(),focusRing->y(),focusRing->width(),focusRing->height()),QRectF(4,4,16,16));
        QCOMPARE(QQmlProperty(focusRing,"border.width").read().toReal(),1.0);
        QCOMPARE(QQmlProperty(focusRing,"border.color").read().value<QColor>(),QColor("#15151b"));
        const QString firstColor=host.boardPalette().constFirst();
        QCOMPARE(dialog->property("selectedColor").toString(),firstColor);
        QVERIFY(firstSwatch->property("checked").toBool()); QVERIFY(!focusRing->isVisible());
        const QString artifacts=QDir(RuntimeProfile::rootDir()).filePath("artifacts");
        QVERIFY(QDir().mkpath(artifacts));
        const qreal dpr=host.window()->devicePixelRatio();
        const auto captureSwatch=[&](QQuickItem *swatch) {
            const QImage windowFrame=host.window()->grabWindow();
            const QPointF origin=swatch->mapToScene(QPointF());
            const QRect pixels(qRound(origin.x()*dpr),qRound(origin.y()*dpr),
                qRound(swatch->width()*dpr),qRound(swatch->height()*dpr));
            return windowFrame.rect().contains(pixels) ? windowFrame.copy(pixels) : QImage();
        };
        // The inner left edge excludes the selected dot, outer border and rounded corners.
        const QRect innerEdge(qRound(4*dpr),qRound(10*dpr),qMax(1,qRound(2*dpr)),qMax(1,qRound(4*dpr)));
        const QPoint selectedPoint(qRound(12*dpr),qRound(12*dpr));
        QImage idleFrame,focusFrame;
        QTRY_VERIFY(([&] {
            idleFrame=captureSwatch(firstSwatch);
            return !idleFrame.isNull() && idleFrame.pixelColor(selectedPoint)==QColor("#15151b")
                && idleFrame.pixelColor(innerEdge.center())==QColor(firstColor);
        })());
        QVERIFY(idleFrame.save(artifacts+"/p04y-selected-color-idle.png"));
        const auto focusPixelsMatch=[&](QQuickItem *swatch,const QImage &idle,bool focused) {
            focusFrame=captureSwatch(swatch);
            return QSizeF(swatch->width(),swatch->height())==QSizeF(24,24)
                && !focusFrame.isNull() && focusFrame.pixelColor(selectedPoint)==QColor("#15151b")
                && (focusFrame.copy(innerEdge)!=idle.copy(innerEdge))==focused;
        };
        QTest::keyClick(host.window(),Qt::Key_Tab);
        QTRY_VERIFY(firstSwatch->hasActiveFocus() && focusRing->isVisible());
        QCOMPARE(dialog->property("selectedColor").toString(),firstColor);
        QVERIFY(firstSwatch->property("checked").toBool());
        QTRY_VERIFY(focusPixelsMatch(firstSwatch,idleFrame,true));
        QVERIFY(focusFrame.save(artifacts+"/p04y-selected-color-tab.png"));
        QTest::keyClick(host.window(),Qt::Key_Tab);
        QTRY_VERIFY(!firstSwatch->hasActiveFocus() && !focusRing->isVisible());
        QCOMPARE(dialog->property("selectedColor").toString(),firstColor);
        QVERIFY(firstSwatch->property("checked").toBool());
        QTRY_VERIFY(focusPixelsMatch(firstSwatch,idleFrame,false));
        QVERIFY(focusFrame.save(artifacts+"/p04y-selected-color-out.png"));
        QTest::keyClick(host.window(),Qt::Key_Backtab,Qt::ShiftModifier);
        QTRY_VERIFY(firstSwatch->hasActiveFocus() && focusRing->isVisible());
        QCOMPARE(dialog->property("selectedColor").toString(),firstColor);
        QVERIFY(firstSwatch->property("checked").toBool());
        QTRY_VERIFY(focusPixelsMatch(firstSwatch,idleFrame,true));
        QVERIFY(focusFrame.save(artifacts+"/p04y-selected-color-backtab.png"));
        const auto checkedColorCount=[&] {
            int count=0;
            for(auto *swatch:firstSwatch->parentItem()->childItems())
                count+=swatch->property("checked").toBool();
            return count;
        };
        QSignalSpy colorClicked(firstSwatch,SIGNAL(clicked())); QVERIFY(colorClicked.isValid());
        QTest::keyClick(host.window(),Qt::Key_Space);
        QTRY_COMPARE(colorClicked.count(),1);
        QCOMPARE(dialog->property("selectedColor").toString(),firstColor);
        QVERIFY(firstSwatch->property("checked").toBool()); QCOMPARE(checkedColorCount(),1);
        QTRY_VERIFY(focusRing->isVisible() && focusPixelsMatch(firstSwatch,idleFrame,true));
        auto *secondSwatch=visualItem(host.window()->contentItem(),"boardColor:1"); QVERIFY(secondSwatch);
        auto *secondFocusRing=visualItem(secondSwatch,"boardColorKeyboardFocusRing:1"); QVERIFY(secondFocusRing);
        const QString secondColor=host.boardPalette().at(1);
        QSignalSpy secondClicked(secondSwatch,SIGNAL(clicked())); QVERIFY(secondClicked.isValid());
        QTest::keyClick(host.window(),Qt::Key_Tab);
        QTRY_VERIFY(secondSwatch->hasActiveFocus());
        QImage secondIdleFrame;
        QTRY_VERIFY(([&] {
            secondIdleFrame=captureSwatch(secondSwatch);
            return !secondIdleFrame.isNull() && secondIdleFrame.pixelColor(selectedPoint)==QColor(secondColor)
                && secondIdleFrame.pixelColor(innerEdge.center())==QColor(secondColor);
        })());
        for(int activation=1;activation<=2;++activation) {
            QTest::keyClick(host.window(),Qt::Key_Space);
            QTRY_COMPARE(secondClicked.count(),activation);
            QCOMPARE(dialog->property("selectedColor").toString(),secondColor);
            QVERIFY(secondSwatch->property("checked").toBool()); QCOMPARE(checkedColorCount(),1);
            QTRY_VERIFY(secondFocusRing->isVisible() && focusPixelsMatch(secondSwatch,secondIdleFrame,true));
        }
        clickQuickItem(host.window(),secondSwatch);
        QTRY_COMPARE(secondClicked.count(),3);
        QCOMPARE(dialog->property("selectedColor").toString(),secondColor);
        QVERIFY(secondSwatch->property("checked").toBool()); QCOMPARE(checkedColorCount(),1);
        QTRY_VERIFY(focusPixelsMatch(secondSwatch,secondIdleFrame,secondFocusRing->isVisible()));
        QCOMPARE(paste.count(),0);
        title->forceActiveFocus(); QTRY_VERIFY(title->hasActiveFocus());
        for(int i=0;i<8;++i) {
            QTest::keyClick(host.window(),Qt::Key_Tab);
            auto *swatch=visualItem(host.window()->contentItem(),"boardColor:"+QString::number(i)); QVERIFY(swatch);
            QTRY_VERIFY(swatch->hasActiveFocus());
            QVERIFY(visibleSceneRect(swatch).contains(swatch->mapRectToScene(QRectF(1,1,swatch->width()-2,swatch->height()-2))));
        }
        title->forceActiveFocus();
        QTest::keyClick(host.window(),Qt::Key_Return);
        QTest::keyClick(host.window(),Qt::Key_Enter,Qt::ShiftModifier);
        QVERIFY(dialog->property("opened").toBool());
        QCOMPARE(host.navigationBoards().size(),2);
        auto *cancel=visualItem(host.window()->contentItem(),"cancelCreateBoardButton"); QVERIFY(cancel);
        QTRY_VERIFY(visibleSceneRect(cancel).height()>=20);
        QVERIFY(dialog->property("x").toReal()>=8);
        QVERIFY(dialog->property("y").toReal()>=8);
        QVERIFY(dialog->property("x").toReal()+dialog->property("width").toReal()<=host.window()->width()-7);
        QVERIFY(dialog->property("y").toReal()+dialog->property("height").toReal()<=host.window()->height()-7);
        QVERIFY(host.window()->grabWindow().save(artifacts+"/p07a-dialog-narrow.png"));
        clickQuickItem(host.window(),cancel);
        QTRY_VERIFY(!dialog->property("visible").toBool());
        QVERIFY(host.window()->isVisible());
        clickQuickItem(host.window(),plus);
        QTRY_VERIFY(dialog->property("opened").toBool());
        QCOMPARE(dialog->property("selectedColor").toString(),firstColor);
        QVERIFY(firstSwatch->property("checked").toBool()); QCOMPARE(checkedColorCount(),1);
        QTest::keyClick(host.window(),Qt::Key_Escape);
        QTRY_VERIFY(!dialog->property("visible").toBool());
        QVERIFY(host.window()->isVisible());
        QCOMPARE(host.navigationBoards().size(),2);
        QCOMPARE(host.selectedBoard(),QString("Clipboard"));
        QCOMPARE(paste.count(),0); QCOMPARE(failed.count(),0);
        QTest::keyClick(host.window(),Qt::Key_Escape);
        QTRY_VERIFY(!host.window()->isVisible());
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPanelCreatesBoardFromChineseTitleAndPaletteWithoutPaste() {
        QTest::failOnWarning(QRegularExpression(".*Binding loop detected.*"));
        QTemporaryDir temporary; QVERIFY(temporary.isValid());
        const QString path=QDir(temporary.path()).filePath("pinboards.json");
        ClipboardBoardSession history("P07a-create-history"),favorites("P07a-create-favorites");
        QVERIFY(history.appendLoaded(sample("create-paste-sentinel","must not paste")));
        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites}},&history,&favorites);
        QuickPanelHost host(&application,nullptr,path);
        QSignalSpy paste(&application,&ClipboardApplication::pasteRequested);
        QSignalSpy failed(&application,&ClipboardApplication::publicationFailed);
        QString error; QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel();
        QQuickItem *plus=nullptr;
        QTRY_VERIFY2((plus=visualItem(host.window()->contentItem(),"createBoardButton")),"rightmost plus button missing");
        clickQuickItem(host.window(),plus);
        auto *dialog=host.window()->findChild<QObject*>("createBoardDialog"); QVERIFY(dialog);
        QTRY_VERIFY(dialog->property("opened").toBool());
        auto *title=visualItem(host.window()->contentItem(),"boardTitleField"); QVERIFY(title);
        QTRY_VERIFY(title->hasActiveFocus());
        QInputMethodEvent composing(QStringLiteral("研究"),{}); QCoreApplication::sendEvent(title,&composing);
        QTest::keyClick(host.window(),Qt::Key_Return);
        QCOMPARE(host.navigationBoards().size(),2);
        QInputMethodEvent commit; commit.setCommitString(QStringLiteral("研究资料"));
        QCoreApplication::sendEvent(title,&commit);
        QCOMPARE(title->property("text").toString(),QStringLiteral("研究资料"));
        for(int i=0;i<8;++i) {
            auto *swatch=visualItem(host.window()->contentItem(),"boardColor:"+QString::number(i)); QVERIFY(swatch);
            QVERIFY(visibleSceneRect(swatch).width()>=20);
        }
        auto *swatch=visualItem(host.window()->contentItem(),"boardColor:6"); QVERIFY(swatch);
        clickQuickItem(host.window(),swatch);
        QCOMPARE(dialog->property("selectedColor").toString(),QString("#8071BD"));
        // A real atomic-save failure must retain all form state and selection.
        host.window()->resize(QSize(268,168));
        auto *surface=visualItem(host.window()->contentItem(),"panelSurface"); QVERIFY(surface);
        QTRY_COMPARE(surface->width(),268.0-2*expectedQuickPanelSurfaceInset());
        QVERIFY(QDir().mkdir(path));
        auto *create=visualItem(host.window()->contentItem(),"confirmCreateBoardButton"); QVERIFY(create);
        clickQuickItem(host.window(),create);
        QTRY_VERIFY(!host.status().isEmpty());
        QVERIFY(dialog->property("opened").toBool());
        QCOMPARE(title->property("text").toString(),QStringLiteral("研究资料"));
        QCOMPARE(dialog->property("selectedColor").toString(),QString("#8071BD"));
        QCOMPARE(host.navigationBoards().size(),2);
        QCOMPARE(host.selectedBoard(),QString("Clipboard"));
        auto *status=visualItem(host.window()->contentItem(),"createBoardStatus"); QVERIFY(status);
        QCOMPARE(status->property("text").toString(),host.status());
        QVERIFY(status->isVisible());
        QTRY_VERIFY(visibleSceneRect(create).contains(create->mapRectToScene(QRectF(1,1,create->width()-2,create->height()-2))));
        QVERIFY(host.window()->grabWindow().save(QDir(RuntimeProfile::rootDir()).filePath("artifacts/p07a-dialog-failure-narrow.png")));
        QVERIFY(QDir().rmdir(path));
        title->forceActiveFocus(); QTest::keyClick(host.window(),Qt::Key_Return);
        QTRY_COMPARE(host.navigationBoards().size(),3);
        QTRY_VERIFY(!dialog->property("visible").toBool());
        const auto board=host.navigationBoards().constLast().toMap();
        QCOMPARE(board.value("title").toString(),QStringLiteral("研究资料"));
        QCOMPARE(board.value("color").toString(),QString("#8071BD"));
        QCOMPARE(host.selectedBoard(),board.value("boardId").toString());
        QQuickItem *button=nullptr;
        QTRY_VERIFY((button=visualItem(host.window()->contentItem(),"boardButton:"+host.selectedBoard())));
        QVERIFY(button->property("checked").toBool());
        QCOMPARE(host.displayModel()->rowCount(),0);
        host.window()->resize(QSize(800,360));
        QTRY_COMPARE(surface->width(),800.0-2*expectedQuickPanelSurfaceInset());
        QTRY_VERIFY(visualText(host.window()->contentItem(),QStringLiteral("看板已创建")));
        auto *subtitle=visualText(host.window()->contentItem(),QStringLiteral("在其他看板中右键条目，选择“加入到看板”")); QVERIFY(subtitle);
        QTRY_VERIFY(subtitle->isVisible());
        QCOMPARE(subtitle->property("textFormat").toInt(),int(Qt::PlainText));
        QTRY_VERIFY(!subtitle->property("truncated").toBool());
        QTRY_VERIFY(subtitle->width()>0 && subtitle->height()>0);
        QTRY_VERIFY(visibleSceneRect(subtitle).contains(subtitle->mapRectToScene(
            QRectF(1,1,subtitle->width()-2,subtitle->height()-2))));
        QVERIFY(host.window()->grabWindow().save(QDir(RuntimeProfile::rootDir()).filePath("artifacts/p07a-created-empty.png")));
        QList<QuickBoardMetadata> saved; QuickBoardMetadataStore store(path);
        QVERIFY2(store.load(&saved,&error),qPrintable(error)); QCOMPARE(saved.size(),1);
        QCOMPARE(saved.first().title,QStringLiteral("研究资料")); QCOMPARE(saved.first().color,QString("#8071BD"));
        QCOMPARE(paste.count(),0); QCOMPARE(failed.count(),0);
        QVERIFY(host.window()->isVisible()); host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPanelEditsCustomBoardTitleAndColorFromContextMenu() {
        QTemporaryDir temporary; QVERIFY(temporary.isValid());
        const QString path=QDir(temporary.path()).filePath("pinboards.json");
        ClipboardBoardSession history("P07b-history"),favorites("P07b-favorites");
        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites}},&history,&favorites);
        QuickPanelHost host(&application,nullptr,path);
        QString error; QVERIFY2(host.initialize(&error),qPrintable(error));
        QVERIFY(host.createBoard(QStringLiteral("待整理"),QStringLiteral("#518FC8")));
        QVERIFY(host.createBoard(QStringLiteral("临时"),QStringLiteral("#69A77A")));
        const auto customBoards=host.navigationBoards();
        QCOMPARE(customBoards.size(),4);
        const QString boardId=customBoards.at(2).toMap().value("boardId").toString();
        const QString selectedBoardId=customBoards.at(3).toMap().value("boardId").toString();
        auto *session=application.board(boardId); QVERIFY(session);
        host.selectBoard(selectedBoardId);
        QFile metadata(path); QVERIFY(metadata.open(QIODevice::ReadOnly));
        const QByteArray bytesBeforeInvalidId=metadata.readAll(); metadata.close();
        QVERIFY(!host.updateBoardMetadata("{"+boardId.toUpper()+"}",QStringLiteral("不应保存"),QStringLiteral("#8071BD")));
        QCOMPARE(host.navigationBoards(),customBoards);
        QCOMPARE(host.selectedBoard(),selectedBoardId);
        QVERIFY(metadata.open(QIODevice::ReadOnly));
        QCOMPARE(metadata.readAll(),bytesBeforeInvalidId); metadata.close();
        QSignalSpy navigationChanged(&host,&QuickPanelHost::navigationBoardsChanged);
        QVERIFY(QQmlProperty(host.window(),"motionEnabled").write(true));
        host.showPanel();

        QQuickItem *boardButton=nullptr;
        QTRY_VERIFY((boardButton=visualItem(host.window()->contentItem(),"boardButton:"+boardId)));
        auto *toolbar=visualItem(host.window()->contentItem(),"panelToolbar"); QVERIFY(toolbar);
        QSignalSpy editRequested(toolbar,SIGNAL(editBoardRequested(QString,QPointF)));
        QVERIFY(editRequested.isValid());
        auto *contextMenu=host.window()->findChild<QObject*>("boardContextMenu"); QVERIFY(contextMenu);
        QVERIFY(!visualItem(toolbar,"pasteStackButton"));
        QVERIFY(!visualItem(toolbar,"createTextItemButton"));
        auto *builtInButton=visualItem(toolbar,"boardButton:Clipboard"); QVERIFY(builtInButton);
        QTRY_VERIFY(builtInButton->width()>2 && builtInButton->height()>2);
        builtInButton->forceActiveFocus();
        QVERIFY(QMetaObject::invokeMethod(toolbar,"revealCurrentBoard"));
        QTRY_VERIFY(visibleSceneRect(builtInButton).contains(builtInButton->mapRectToScene(
            QRectF(1,1,builtInButton->width()-2,builtInButton->height()-2))));
        clickQuickItem(host.window(),builtInButton,Qt::RightButton);
        QTRY_COMPARE(editRequested.count(),1);
        QCOMPARE(editRequested.constFirst().at(0).toString(),QStringLiteral("Clipboard"));
        QTRY_VERIFY(contextMenu->property("opened").toBool());
        auto *newText = host.window()->findChild<QQuickItem*>("createTextItemInBoardMenuItem");
        QVERIFY(newText && newText->isVisible());
        auto *openStack = host.window()->findChild<QQuickItem*>("openPasteStackMenuItem");
        QVERIFY(openStack && openStack->isVisible());
        auto *editBoard = host.window()->findChild<QQuickItem*>("editBoardMenuItem");
        QVERIFY(editBoard && !editBoard->isVisible());
        auto *archiveBoard = host.window()->findChild<QQuickItem*>("archiveBoardMenuItem");
        QVERIFY(archiveBoard && !archiveBoard->isVisible());
        clickQuickItem(host.window(),openStack);
        auto *stackDialog=host.window()->findChild<QObject*>("pasteStackDialog"); QVERIFY(stackDialog);
        QTRY_VERIFY(stackDialog->property("visible").toBool());
        auto *stackTokens=host.window()->property("presentationTokens").value<QObject*>();
        auto *stackSurface=host.window()->findChild<QQuickItem*>("pasteStackDialogSurface");
        QVERIFY(stackTokens && stackSurface);
        QCOMPARE(stackSurface->property("radius").toDouble(),stackTokens->property("stackRadius").toDouble());
        QCOMPARE(stackSurface->property("color").value<QColor>(),stackTokens->property("stackSurface").value<QColor>());
        QVERIFY(QMetaObject::invokeMethod(stackDialog,"close"));
        QTRY_VERIFY(!stackDialog->property("visible").toBool());
        QTRY_VERIFY(!contextMenu->property("visible").toBool());
        QCOMPARE(host.selectedBoard(),selectedBoardId);

        clickQuickItem(host.window(),builtInButton,Qt::RightButton);
        QTRY_VERIFY(contextMenu->property("opened").toBool());
        auto *motionItem=host.window()->findChild<QQuickItem*>("openMotionSettingsMenuItem");
        QVERIFY(motionItem && motionItem->isVisible());
        clickQuickItem(host.window(),motionItem);
        auto *motionSettings=host.window()->findChild<QObject*>("motionSettings"); QVERIFY(motionSettings);
        QTRY_VERIFY(motionSettings->property("opened").toBool());
        QVERIFY(!contextMenu->property("visible").toBool());
        auto *motionTokens=host.window()->property("presentationTokens").value<QObject*>();
        auto *motionSurface=motionSettings->findChild<QQuickItem*>("motionSettingsSurface");
        QVERIFY(motionTokens && motionSurface);
        const auto motionFont=motionSettings->property("font").value<QFont>();
        QCOMPARE(motionFont.family(),host.uiFontFamily());
        QCOMPARE(motionFont.pixelSize(),motionTokens->property("bodySize").toInt());
        QCOMPARE(motionSurface->property("radius").toDouble(),motionTokens->property("formRadius").toDouble());
        QCOMPARE(motionSurface->property("color").value<QColor>(),motionTokens->property("formSurface").value<QColor>());
        QVERIFY(QMetaObject::invokeMethod(motionSettings,"close"));
        QVERIFY(!motionSettings->property("visible").toBool());

        editRequested.clear();
        boardButton->forceActiveFocus();
        QVERIFY(QMetaObject::invokeMethod(toolbar,"revealCurrentBoard"));
        QTRY_VERIFY(visibleSceneRect(boardButton).contains(boardButton->mapRectToScene(
            QRectF(1,1,boardButton->width()-2,boardButton->height()-2))));
        clickQuickItem(host.window(),boardButton,Qt::RightButton);
        QTRY_COMPARE(editRequested.count(),1);
        QCOMPARE(editRequested.constFirst().at(0).toString(),boardId);
        QTRY_VERIFY(contextMenu->property("opened").toBool());
        QQuickItem *editItem=nullptr;
        QTRY_VERIFY((editItem=host.window()->findChild<QQuickItem*>("editBoardMenuItem")) && editItem->isVisible());
        const auto editReady=[&] {
            if(!contextMenu->property("opened").toBool() || !editItem->isEnabled() || !editItem->window()
                || !editItem->window()->isExposed() || editItem->window()==host.window()) return false;
            const auto before=visibleSceneRect(editItem);
            const auto frame=editItem->window()->grabWindow();
            const auto row=editItem->mapRectToScene(QRectF(0,0,editItem->width(),editItem->height()));
            return !frame.isNull() && before==visibleSceneRect(editItem) && row.width()>2 && row.height()>2
                && before.contains(row.adjusted(1,1,-1,-1));
        };
        QTRY_VERIFY(editReady());
        QSignalSpy editTriggered(editItem,SIGNAL(triggered()));
        QVERIFY(editTriggered.isValid());
        clickQuickItem(host.window(),editItem);
        QTRY_COMPARE(editTriggered.count(),1);

        auto *dialog=host.window()->findChild<QObject*>("createBoardDialog"); QVERIFY(dialog);
        QTRY_VERIFY(dialog->property("opened").toBool());
        QCOMPARE(dialog->property("editingBoardId").toString(),boardId);
        QTRY_COMPARE(dialog->property("opacity").toReal(),qreal(1));
        auto *title=visualItem(host.window()->contentItem(),"boardTitleField"); QVERIFY(title);
        QCOMPARE(title->property("text").toString(),QStringLiteral("待整理"));
        QCOMPARE(dialog->property("selectedColor").toString(),QStringLiteral("#518FC8"));
        title->setProperty("text",QStringLiteral("研究资料"));
        auto *swatch=visualItem(host.window()->contentItem(),"boardColor:6"); QVERIFY(swatch);
        clickQuickItem(host.window(),swatch);
        QCOMPARE(dialog->property("selectedColor").toString(),QStringLiteral("#8071BD"));
        auto *save=visualItem(host.window()->contentItem(),"confirmCreateBoardButton"); QVERIFY(save);
        clickQuickItem(host.window(),save);

        QTRY_VERIFY(!dialog->property("visible").toBool());
        const auto updated=host.navigationBoards().at(2).toMap();
        QCOMPARE(updated.value("boardId").toString(),boardId);
        QCOMPARE(updated.value("title").toString(),QStringLiteral("研究资料"));
        QCOMPARE(updated.value("color").toString(),QStringLiteral("#8071BD"));
        QCOMPARE(host.selectedBoard(),selectedBoardId);
        QCOMPARE(application.board(boardId),session);
        QCOMPARE(navigationChanged.count(),1);
        QCOMPARE(host.status(),QString());

        QList<QuickBoardMetadata> saved;
        QuickBoardMetadataStore store(path);
        QVERIFY2(store.load(&saved,&error),qPrintable(error));
        QCOMPARE(saved.at(0).id,boardId);
        QCOMPARE(saved.at(0).title,QStringLiteral("研究资料"));
        QCOMPARE(saved.at(0).color,QStringLiteral("#8071BD"));

        const QVariantList navigationBeforeDuplicate=host.navigationBoards();
        QVERIFY(metadata.open(QIODevice::ReadOnly));
        const QByteArray bytesBeforeDuplicate=metadata.readAll(); metadata.close();
        QTRY_VERIFY((boardButton=visualItem(host.window()->contentItem(),"boardButton:"+boardId)));
        editRequested.clear();
        boardButton->forceActiveFocus();
        QVERIFY(QMetaObject::invokeMethod(toolbar,"revealCurrentBoard"));
        QTRY_VERIFY(visibleSceneRect(boardButton).contains(boardButton->mapRectToScene(
            QRectF(1,1,boardButton->width()-2,boardButton->height()-2))));
        clickQuickItem(host.window(),boardButton,Qt::RightButton);
        QTRY_COMPARE(editRequested.count(),1);
        QCOMPARE(editRequested.constFirst().at(0).toString(),boardId);
        QTRY_VERIFY(contextMenu->property("opened").toBool());
        QTRY_VERIFY((editItem=host.window()->findChild<QQuickItem*>("editBoardMenuItem")) && editItem->isVisible());
        QTRY_VERIFY(editReady());
        QSignalSpy secondEditTriggered(editItem,SIGNAL(triggered()));
        QVERIFY(secondEditTriggered.isValid());
        clickQuickItem(host.window(),editItem);
        QTRY_COMPARE(secondEditTriggered.count(),1);
        QTRY_VERIFY(dialog->property("opened").toBool());
        QCOMPARE(dialog->property("editingBoardId").toString(),boardId);
        QCOMPARE(title->property("text").toString(),QStringLiteral("研究资料"));
        title->setProperty("text",QStringLiteral("临时"));
        clickQuickItem(host.window(),save);
        QTRY_VERIFY(!host.status().isEmpty());
        QVERIFY(dialog->property("opened").toBool());
        QCOMPARE(title->property("text").toString(),QStringLiteral("临时"));
        QCOMPARE(dialog->property("selectedColor").toString(),QStringLiteral("#8071BD"));
        QCOMPARE(host.navigationBoards(),navigationBeforeDuplicate);
        QCOMPARE(host.selectedBoard(),selectedBoardId);
        QCOMPARE(navigationChanged.count(),1);
        QVERIFY(metadata.open(QIODevice::ReadOnly));
        QCOMPARE(metadata.readAll(),bytesBeforeDuplicate);
        metadata.close();

        title->setProperty("text",QStringLiteral("重试后保存"));
        auto *retryColor=visualItem(host.window()->contentItem(),"boardColor:2"); QVERIFY(retryColor);
        clickQuickItem(host.window(),retryColor);
        QCOMPARE(dialog->property("selectedColor").toString(),QStringLiteral("#DBBF45"));
        const QString preservedMetadataPath=path+QStringLiteral(".preserved");
        QVERIFY(QFile::rename(path,preservedMetadataPath));
        QVERIFY(QDir().mkdir(path));
        clickQuickItem(host.window(),save);
        QTRY_VERIFY(host.status().startsWith(QStringLiteral("无法保存 Pinboard 修改：")));
        QVERIFY(dialog->property("opened").toBool());
        QCOMPARE(title->property("text").toString(),QStringLiteral("重试后保存"));
        QCOMPARE(dialog->property("selectedColor").toString(),QStringLiteral("#DBBF45"));
        QCOMPARE(host.navigationBoards(),navigationBeforeDuplicate);
        QCOMPARE(host.selectedBoard(),selectedBoardId);
        QCOMPARE(navigationChanged.count(),1);
        QFile preservedMetadata(preservedMetadataPath); QVERIFY(preservedMetadata.open(QIODevice::ReadOnly));
        QCOMPARE(preservedMetadata.readAll(),bytesBeforeDuplicate); preservedMetadata.close();
        QVERIFY(QDir().rmdir(path));
        QVERIFY(QFile::rename(preservedMetadataPath,path));

        QSignalSpy retryClicked(save,SIGNAL(clicked()));
        QVERIFY(retryClicked.isValid());
        const auto retryDetails=[&]() {
            QString details;
            QDebug(&details).noquote()
                << "status" << host.status()
                << "active" << host.window()->isActive()
                << "saveEnabled" << save->isEnabled()
                << "visibleRect" << visibleSceneRect(save)
                << "sceneRect" << save->mapRectToScene(QRectF(0,0,save->width(),save->height()))
                << "clickCount" << retryClicked.count()
                << "dialogY" << dialog->property("y")
                << "dialogHeight" << dialog->property("height")
                << "dialogImplicitHeight" << dialog->property("implicitHeight");
            return details;
        };
        const auto retryButtonReady=[&]() {
            if(!save->isVisible() || !save->isEnabled() || !save->window()) return false;
            const auto before=visibleSceneRect(save);
            const QImage frame=host.window()->grabWindow();
            const auto after=visibleSceneRect(save);
            const auto sceneRect=save->mapRectToScene(QRectF(0,0,save->width(),save->height()));
            return !frame.isNull() && before==after
                && sceneRect.width()>2 && sceneRect.height()>2
                && after.contains(sceneRect.adjusted(1,1,-1,-1));
        };
        QTRY_VERIFY2(retryButtonReady(),qPrintable(retryDetails()));
        clickQuickItem(host.window(),save);
        QVERIFY2(retryClicked.count()==1,qPrintable(retryDetails()));
        QTRY_VERIFY2(!dialog->property("visible").toBool(),qPrintable(retryDetails()));
        QCOMPARE(host.status(),QString());
        QCOMPARE(navigationChanged.count(),2);

        QuickPanelHost restored(&application,nullptr,path);
        const auto restoredBoard=restored.navigationBoards().at(2).toMap();
        QCOMPARE(restoredBoard.value("boardId").toString(),boardId);
        QCOMPARE(restoredBoard.value("title").toString(),QStringLiteral("重试后保存"));
        QCOMPARE(restoredBoard.value("color").toString(),QString("#DBBF45"));
        QCOMPARE(application.board(boardId),session);
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPanelArchivesAndRestoresCustomBoardWithoutMovingItems() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString path=QDir(temporary.path()).filePath("pinboards.json");
        const QString boardId=QStringLiteral("11111111-2222-4333-8444-555555555555");
        const QString boardTitle=QStringLiteral("<b>工作</b> &amp;");
        const QJsonObject board{{QStringLiteral("id"),boardId},
            {QStringLiteral("title"),boardTitle},
            {QStringLiteral("color"),QStringLiteral("#518FC8")}};
        const QJsonObject versionOne{{QStringLiteral("version"),1},
            {QStringLiteral("boards"),QJsonArray{board}}};
        QFile metadata(path);
        QVERIFY(metadata.open(QIODevice::WriteOnly));
        const QByteArray versionOneBytes=QJsonDocument(versionOne).toJson(QJsonDocument::Compact);
        QCOMPARE(metadata.write(versionOneBytes),versionOneBytes.size());
        metadata.close();

        ClipboardBoardSession history("Clipboard"),favorites("Stared");
        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites}},&history,&favorites);
        QuickPanelHost host(&application,nullptr,path);
        QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error));
        auto *session=application.board(boardId);
        QVERIFY(session);
        QVERIFY(session->appendLoaded(sample("archive-contract-item","item remains in its original board")));
        QCOMPARE(session->model()->rowCount(),1);
        host.selectBoard(boardId);
        host.showPanel();

        QQuickItem *boardButton=nullptr;
        QTRY_VERIFY((boardButton=visualItem(host.window()->contentItem(),"boardButton:"+boardId)));
        auto *toolbar=visualItem(host.window()->contentItem(),"panelToolbar"); QVERIFY(toolbar);
        QSignalSpy editRequested(toolbar,SIGNAL(editBoardRequested(QString,QPointF)));
        QVERIFY(editRequested.isValid());
        const auto boardPosition=boardButton->mapToItem(toolbar,QPointF(boardButton->width()/2,boardButton->height()/2));
        QVERIFY(QMetaObject::invokeMethod(toolbar,"editBoardRequested",Qt::DirectConnection,
            Q_ARG(QString,boardId),Q_ARG(QPointF,boardPosition)));
        QCOMPARE(editRequested.count(),1);
        auto *contextMenu=host.window()->findChild<QObject*>("boardContextMenu"); QVERIFY(contextMenu);
        QTRY_VERIFY(contextMenu->property("opened").toBool());
        auto *archiveAction=host.window()->findChild<QQuickItem*>("archiveBoardMenuItem");
        QTRY_VERIFY(archiveAction && archiveAction->isVisible());
        clickQuickItem(host.window(),archiveAction);

        const auto navigationContainsBoard=[&host,&boardId] {
            const auto navigation=host.navigationBoards();
            return std::any_of(navigation.cbegin(),navigation.cend(),[&boardId](const QVariant &entry) {
                return entry.toMap().value("boardId").toString()==boardId;
            });
        };
        QTRY_VERIFY(!navigationContainsBoard());
        QCOMPARE(host.selectedBoard(),QStringLiteral("Clipboard"));
        QCOMPARE(application.board(boardId),session);
        QCOMPARE(session->model()->rowCount(),1);
        QVERIFY(metadata.open(QIODevice::ReadOnly));
        auto serialized=QJsonDocument::fromJson(metadata.readAll()).object();
        metadata.close();
        QCOMPARE(serialized.value(QStringLiteral("version")).toInt(),3);
        auto serializedBoard=serialized.value(QStringLiteral("boards")).toArray().first().toObject();
        QCOMPARE(serializedBoard.value(QStringLiteral("title")).toString(),boardTitle);
        QCOMPARE(serializedBoard.value(QStringLiteral("archived")).toBool(),true);

        auto *plusButton=host.window()->findChild<QQuickItem*>("createBoardButton");
        QTRY_VERIFY(plusButton && plusButton->isVisible());
        clickQuickItem(host.window(),plusButton);
        auto *createDialog=host.window()->findChild<QObject*>("createBoardDialog"); QVERIFY(createDialog);
        QTRY_VERIFY(createDialog->property("opened").toBool());
        auto *openArchived=host.window()->findChild<QQuickItem*>("openArchivedBoardsButton");
        QTRY_VERIFY(openArchived && openArchived->isVisible());
        clickQuickItem(host.window(),openArchived);
        auto *archivedDialog=host.window()->findChild<QObject*>("archivedBoardsDialog"); QVERIFY(archivedDialog);
        QTRY_VERIFY(archivedDialog->property("opened").toBool());
        auto *archivedList=visualItem(host.window()->contentItem(),"archivedBoardsList"); QVERIFY(archivedList);
        QTRY_COMPARE(archivedList->property("count").toInt(),1);
        QQuickItem *archivedTitle=nullptr;
        QTRY_VERIFY((archivedTitle=visualItem(host.window()->contentItem(),"archivedBoardTitle:"+boardId))
            && archivedTitle->isVisible() && archivedTitle->width()>0);
        QCOMPARE(archivedTitle->property("text").toString(),boardTitle);
        QQmlComponent literalComponent(qmlEngine(host.window()));
        literalComponent.setData("import QtQuick\nText { textFormat: Text.PlainText }",QUrl());
        QScopedPointer<QObject> literal(literalComponent.create()); QVERIFY(literal);
        literal->setProperty("text",boardTitle);
        QCOMPARE(archivedTitle->property("textFormat").toInt(),literal->property("textFormat").toInt());
        const auto literalWidth=[&] {
            literal->setProperty("font",archivedTitle->property("font"));
            literal->setProperty("width",archivedTitle->width());
            literal->setProperty("elide",archivedTitle->property("elide"));
            literal->setProperty("wrapMode",archivedTitle->property("wrapMode"));
            return literal->property("contentWidth").toReal();
        };
        QTRY_VERIFY2_WITH_TIMEOUT(qAbs(archivedTitle->property("contentWidth").toReal()-literalWidth())<2,
            qPrintable(QString("actual=%1 literal=%2 itemWidth=%3 font=%4")
                .arg(archivedTitle->property("contentWidth").toReal()).arg(literalWidth()).arg(archivedTitle->width())
                .arg(archivedTitle->property("font").value<QFont>().toString())),1000);
        QQuickItem *restoreAction=nullptr;
        QTRY_VERIFY((restoreAction=visualItem(host.window()->contentItem(),"restoreBoard:"+boardId))
            && restoreAction->isVisible());
        clickQuickItem(host.window(),restoreAction);

        QTRY_VERIFY(navigationContainsBoard());
        QCOMPARE(host.selectedBoard(),QStringLiteral("Clipboard"));
        QCOMPARE(application.board(boardId),session);
        QCOMPARE(session->model()->rowCount(),1);
        QVERIFY(metadata.open(QIODevice::ReadOnly));
        serialized=QJsonDocument::fromJson(metadata.readAll()).object();
        metadata.close();
        QCOMPARE(serialized.value(QStringLiteral("version")).toInt(),3);
        serializedBoard=serialized.value(QStringLiteral("boards")).toArray().first().toObject();
        QCOMPARE(serializedBoard.value(QStringLiteral("id")).toString(),boardId);
        QCOMPARE(serializedBoard.value(QStringLiteral("title")).toString(),boardTitle);
        QCOMPARE(serializedBoard.value(QStringLiteral("archived")).toBool(),false);

        const QVariantList navigationBeforeFailure=host.navigationBoards();
        const QString selectedBeforeFailure=host.selectedBoard();
        QVERIFY(metadata.open(QIODevice::ReadOnly));
        const QByteArray bytesBeforeFailure=metadata.readAll();
        metadata.close();
        const QString preservedPath=QDir(temporary.path()).filePath("pinboards.preserved.json");
        QVERIFY(QFile::rename(path,preservedPath));
        QVERIFY(QDir().mkdir(path));
        QVERIFY(!host.archiveBoard(boardId));
        QVERIFY(!host.status().isEmpty());
        QCOMPARE(host.navigationBoards(),navigationBeforeFailure);
        QCOMPARE(host.selectedBoard(),selectedBeforeFailure);
        QCOMPARE(application.board(boardId),session);
        QCOMPARE(session->model()->rowCount(),1);
        QFile preserved(preservedPath); QVERIFY(preserved.open(QIODevice::ReadOnly));
        QCOMPARE(preserved.readAll(),bytesBeforeFailure);
        preserved.close();
        QVERIFY(QDir().rmdir(path));
        QVERIFY(QFile::rename(preservedPath,path));

        QVERIFY2(host.archiveBoard(boardId),qPrintable(host.status()));
        QCOMPARE(host.selectedBoard(),QStringLiteral("Clipboard"));
        QCOMPARE(application.board(boardId),session);
        QCOMPARE(session->model()->rowCount(),1);
        QVERIFY(host.restoreBoard(boardId));
        QCOMPARE(host.selectedBoard(),QStringLiteral("Clipboard"));
        QCOMPARE(application.board(boardId),session);
        QCOMPARE(session->model()->rowCount(),1);
        QVERIFY(metadata.open(QIODevice::ReadOnly));
        serialized=QJsonDocument::fromJson(metadata.readAll()).object();
        metadata.close();
        serializedBoard=serialized.value(QStringLiteral("boards")).toArray().first().toObject();
        QCOMPARE(serialized.value(QStringLiteral("version")).toInt(),3);
        QCOMPARE(serializedBoard.value(QStringLiteral("title")).toString(),boardTitle);
        QCOMPARE(serializedBoard.value(QStringLiteral("archived")).toBool(),false);
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPanelReordersCustomBoardsAndPreservesArchivedEntries() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString path=QDir(temporary.path()).filePath("pinboards.json");
        const QString firstId=QStringLiteral("aaaaaaaa-2222-4333-8444-555555555551");
        const QString archivedId=QStringLiteral("bbbbbbbb-2222-4333-8444-555555555552");
        const QString secondId=QStringLiteral("cccccccc-2222-4333-8444-555555555553");
        const QString thirdId=QStringLiteral("dddddddd-2222-4333-8444-555555555554");
        const auto board=[](const QString &id,const QString &title,bool archived=false) {
            QJsonObject result{{QStringLiteral("id"),id},
                {QStringLiteral("title"),title},{QStringLiteral("color"),QStringLiteral("#518FC8")},
                {QStringLiteral("archived"),archived}};
            return result;
        };
        const QJsonObject initial{{QStringLiteral("version"),2},
            {QStringLiteral("boards"),QJsonArray{board(firstId,QStringLiteral("第一")),
                board(archivedId,QStringLiteral("归档"),true),
                board(secondId,QStringLiteral("第二")),board(thirdId,QStringLiteral("第三"))}}};
        QFile metadata(path);
        QVERIFY(metadata.open(QIODevice::WriteOnly));
        const QByteArray initialBytes=QJsonDocument(initial).toJson(QJsonDocument::Compact);
        QCOMPARE(metadata.write(initialBytes),initialBytes.size());
        metadata.close();

        ClipboardBoardSession history("Clipboard"),favorites("Stared");
        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites}},&history,&favorites);
        QuickPanelHost host(&application,nullptr,path);
        QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error));
        auto *firstSession=application.board(firstId); QVERIFY(firstSession);
        auto *secondSession=application.board(secondId); QVERIFY(secondSession);
        auto *thirdSession=application.board(thirdId); QVERIFY(thirdSession);
        auto *archivedSession=application.board(archivedId); QVERIFY(archivedSession);
        QVERIFY(firstSession->appendLoaded(sample("first-item","first board item")));
        QVERIFY(secondSession->appendLoaded(sample("second-item","second board item")));
        QVERIFY(thirdSession->appendLoaded(sample("third-item","third board item")));
        QVERIFY(archivedSession->appendLoaded(sample("archived-item","archived board item")));
        QVERIFY(history.appendLoaded(sample("history-item","history row")));
        QVERIFY(favorites.appendLoaded(sample("favorite-item","favorite row")));
        host.selectBoard(secondId);
        const QString selectedId=host.selectedBoard();
        const QVariantList originalNavigation=host.navigationBoards();
        QCOMPARE(originalNavigation.size(),5);
        QSignalSpy navigationChanged(&host,&QuickPanelHost::navigationBoardsChanged);
        host.showPanel();

        auto *toolbar=visualItem(host.window()->contentItem(),"panelToolbar"); QVERIFY(toolbar);
        auto *contextMenu=host.window()->findChild<QObject*>("boardContextMenu"); QVERIFY(contextMenu);
        const auto openContextMenu=[&](const QString &boardId) {
            auto *button=visualItem(host.window()->contentItem(),"boardButton:"+boardId);
            if(!button) return false;
            const auto position=button->mapToItem(toolbar,QPointF(button->width()/2,button->height()/2));
            return QMetaObject::invokeMethod(toolbar,"editBoardRequested",Qt::DirectConnection,
                Q_ARG(QString,boardId),Q_ARG(QPointF,position));
        };
        QVERIFY(openContextMenu(firstId));
        QTRY_VERIFY(contextMenu->property("opened").toBool());
        auto *moveDown=host.window()->findChild<QQuickItem*>("moveBoardDownMenuItem");
        QTRY_VERIFY(moveDown && moveDown->isVisible());
        auto *moveUp=host.window()->findChild<QQuickItem*>("moveBoardUpMenuItem");
        QTRY_VERIFY(moveUp && moveUp->isVisible());
        QVERIFY(moveUp->property("enabled").isValid());
        QVERIFY(!moveUp->property("enabled").toBool());
        QVERIFY(moveDown->property("enabled").toBool());
        clickQuickItem(host.window(),moveDown);

        QCOMPARE(host.navigationBoards().at(2).toMap().value("boardId").toString(),secondId);
        QCOMPARE(host.navigationBoards().at(3).toMap().value("boardId").toString(),firstId);
        QCOMPARE(host.navigationBoards().at(4).toMap().value("boardId").toString(),thirdId);
        QCOMPARE(host.selectedBoard(),selectedId);
        QCOMPARE(navigationChanged.count(),1);
        QVERIFY(!contextMenu->property("opened").toBool());

        QTRY_VERIFY(visualItem(host.window()->contentItem(), "boardButton:" + thirdId));
        QVERIFY(openContextMenu(thirdId));
        QTRY_VERIFY(contextMenu->property("opened").toBool());
        QTRY_VERIFY((moveUp=host.window()->findChild<QQuickItem*>("moveBoardUpMenuItem")) && moveUp->isVisible());
        QTRY_VERIFY((moveDown=host.window()->findChild<QQuickItem*>("moveBoardDownMenuItem")) && moveDown->isVisible());
        QVERIFY(moveUp->property("enabled").toBool());
        QVERIFY(!moveDown->property("enabled").toBool());
        clickQuickItem(host.window(),moveUp);

        const QStringList expectedOrder{secondId,thirdId,firstId};
        QStringList actualOrder;
        for(int index=2;index<host.navigationBoards().size();++index)
            actualOrder.append(host.navigationBoards().at(index).toMap().value("boardId").toString());
        QCOMPARE(actualOrder,expectedOrder);
        QCOMPARE(host.selectedBoard(),selectedId);
        QCOMPARE(navigationChanged.count(),2);
        QCOMPARE(application.board(firstId),firstSession);
        QCOMPARE(application.board(secondId),secondSession);
        QCOMPARE(application.board(thirdId),thirdSession);
        QCOMPARE(application.board(archivedId),archivedSession);
        QCOMPARE(firstSession->model()->rowCount(),1);
        QCOMPARE(secondSession->model()->rowCount(),1);
        QCOMPARE(thirdSession->model()->rowCount(),1);
        QCOMPARE(archivedSession->model()->rowCount(),1);
        QCOMPARE(history.model()->rowCount(),1);
        QCOMPARE(favorites.model()->rowCount(),1);

        QVERIFY(metadata.open(QIODevice::ReadOnly));
        auto serialized=QJsonDocument::fromJson(metadata.readAll()).object();
        metadata.close();
        const auto serializedBoards=serialized.value(QStringLiteral("boards")).toArray();
        QCOMPARE(serializedBoards.size(),4);
        QCOMPARE(serializedBoards.at(0).toObject().value(QStringLiteral("id")).toString(),secondId);
        QCOMPARE(serializedBoards.at(1).toObject().value(QStringLiteral("id")).toString(),archivedId);
        QVERIFY(serializedBoards.at(1).toObject().value(QStringLiteral("archived")).toBool());
        QCOMPARE(serializedBoards.at(2).toObject().value(QStringLiteral("id")).toString(),thirdId);
        QCOMPARE(serializedBoards.at(3).toObject().value(QStringLiteral("id")).toString(),firstId);

        const QStringList invalidIds{QStringLiteral("{")+firstId+QStringLiteral("}"),
            firstId.toUpper(),QStringLiteral("not-a-uuid"),QStringLiteral("Clipboard"),
            QStringLiteral("Stared"),archivedId};
        const QVariantList navigationBeforeInvalid=host.navigationBoards();
        const QString selectedBeforeInvalid=host.selectedBoard();
        const QString statusBeforeInvalid=host.status();
        QVERIFY(metadata.open(QIODevice::ReadOnly));
        const QByteArray bytesBeforeInvalid=metadata.readAll(); metadata.close();
        for(const auto &invalidId:invalidIds) {
            QVERIFY(!host.canMoveBoard(invalidId,-1));
            QVERIFY(!host.moveBoard(invalidId,1));
        }
        QVERIFY(!host.canMoveBoard(firstId,0));
        QVERIFY(!host.moveBoard(firstId,2));
        QVERIFY(!host.canMoveBoard(secondId,-1));
        QVERIFY(!host.moveBoard(secondId,-1));
        QVERIFY(!host.canMoveBoard(firstId,1));
        QVERIFY(!host.moveBoard(firstId,1));
        QCOMPARE(host.navigationBoards(),navigationBeforeInvalid);
        QCOMPARE(host.selectedBoard(),selectedBeforeInvalid);
        QCOMPARE(host.status(),statusBeforeInvalid);
        QCOMPARE(navigationChanged.count(),2);
        QVERIFY(metadata.open(QIODevice::ReadOnly));
        QCOMPARE(metadata.readAll(),bytesBeforeInvalid); metadata.close();

        const QString preservedPath=path+QStringLiteral(".preserved");
        QVERIFY(QFile::rename(path,preservedPath));
        QVERIFY(QDir().mkdir(path));
        QVERIFY(!host.moveBoard(secondId,1));
        QCOMPARE(host.navigationBoards(),navigationBeforeInvalid);
        QCOMPARE(host.selectedBoard(),selectedBeforeInvalid);
        QCOMPARE(navigationChanged.count(),2);
        QCOMPARE(application.board(firstId),firstSession);
        QCOMPARE(application.board(secondId),secondSession);
        QCOMPARE(application.board(thirdId),thirdSession);
        QCOMPARE(application.board(archivedId),archivedSession);
        QCOMPARE(firstSession->model()->rowCount(),1);
        QCOMPARE(secondSession->model()->rowCount(),1);
        QCOMPARE(thirdSession->model()->rowCount(),1);
        QCOMPARE(archivedSession->model()->rowCount(),1);
        QFile preserved(preservedPath); QVERIFY(preserved.open(QIODevice::ReadOnly));
        QCOMPARE(preserved.readAll(),bytesBeforeInvalid); preserved.close();
        QVERIFY(QDir().rmdir(path));
        QVERIFY(QFile::rename(preservedPath,path));
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPanelAddsCardToActiveCustomBoard() {
        auto *settings=MPasteSettings::getInst();
        const auto retentionValue=settings->getHistoryRetentionValue();
        const auto retentionUnit=settings->getHistoryRetentionUnit();
        const auto restoreSettings=qScopeGuard([&] {
            settings->setHistoryRetentionValue(retentionValue);
            settings->setHistoryRetentionUnit(retentionUnit);
        });
        settings->setHistoryRetentionValue(1);
        settings->setHistoryRetentionUnit(MPasteSettings::RetentionDays);

        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString metadataPath=QDir(temporary.path()).filePath("pinboards.json");
        const QString suffix=QUuid::createUuid().toString(QUuid::Id128);
        ClipboardBoardSession history("P07h-menu-history-"+suffix),favorites("P07h-menu-favorites-"+suffix);
        auto pinned=sample("p07h-pinned-"+suffix,"clipboard source body");
        pinned.setAlias(QStringLiteral("保留的剪贴内容"));
        pinned.setPinned(true);
        pinned.setTime(QDateTime::currentDateTime().addDays(-3));
        history.service()->saveItemQuiet(pinned);
        const QString pinnedSourcePath=history.service()->filePathForName(pinned.getName());
        QFile sourceFile(pinnedSourcePath); QVERIFY(sourceFile.open(QIODevice::ReadOnly));
        const QByteArray sourceBytes=sourceFile.readAll(); sourceFile.close();
        QVERIFY(!sourceBytes.isEmpty());
        const auto sourceMime=exactMimePayloads(pinned);
        auto expired=sample("p07h-expired-"+suffix,"older clipboard source body");
        expired.setTime(QDateTime::currentDateTime().addDays(-3));
        history.service()->saveItemQuiet(expired);
        const QString expiredSourcePath=history.service()->filePathForName(expired.getName());
        auto lightExpired=history.service()->loadItemLight(expiredSourcePath,false);
        QVERIFY(!lightExpired.isMimeDataLoaded());
        QSignalSpy historyLoaded(history.service(),&ClipboardBoardService::deferredLoadCompleted);
        history.loadFromSaveDirDeferred();
        QTRY_VERIFY(history.service()->isIndexReady());
        QTRY_COMPARE(historyLoaded.count(),1);
        QTRY_COMPARE(history.model()->rowCount(),2);
        QVERIFY(!history.resolve(expired.getName()).isMimeDataLoaded());

        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites}},&history,&favorites);
        QuickPanelHost host(&application,nullptr,metadataPath);
        QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error));
        QVERIFY(host.createBoard(QStringLiteral("项目资料"),QStringLiteral("#518FC8")));
        const QString targetBoardId=host.navigationBoards().constLast().toMap().value("boardId").toString();
        QVERIFY(host.createBoard(QStringLiteral("稍后整理"),QStringLiteral("#69A77A")));
        const QString archivedBoardId=host.navigationBoards().constLast().toMap().value("boardId").toString();
        QVERIFY(host.archiveBoard(archivedBoardId));
        auto *targetSession=application.board(targetBoardId); QVERIFY(targetSession);
        QTRY_VERIFY(targetSession->service()->isIndexReady());

        host.selectBoard(QStringLiteral("Clipboard"));
        host.showPanel();
        auto *cards=visualItem(host.window()->contentItem(),QStringLiteral("clipList")); QVERIFY(cards);
        QQuickItem *card=nullptr;
        QTRY_VERIFY((card=cards->property("currentItem").value<QQuickItem*>()));
        QTest::mouseClick(host.window(),Qt::RightButton,Qt::NoModifier,
            visibleSceneRect(card).center().toPoint());

        auto *contextMenu=host.window()->findChild<QObject*>("itemContextMenu"); QVERIFY(contextMenu);
        QTRY_VERIFY(contextMenu->property("opened").toBool());
        auto *targetSubmenu=host.window()->findChild<QObject*>("addItemToBoardMenu"); QVERIFY(targetSubmenu);
        QVERIFY(QMetaObject::invokeMethod(targetSubmenu,"open",Qt::DirectConnection));
        QTRY_VERIFY(targetSubmenu->property("opened").toBool());
        auto *targetAction=host.window()->findChild<QQuickItem*>("addItemToBoardMenuItem:"+targetBoardId);
        QTRY_VERIFY(targetAction && targetAction->isVisible());
        QVERIFY(targetAction->property("enabled").toBool());
        QVERIFY(!host.window()->findChild<QQuickItem*>("addItemToBoardMenuItem:"+archivedBoardId));
        clickQuickItem(host.window(),targetAction);

        QTRY_COMPARE(targetSession->model()->rowCount(),1);
        QTRY_VERIFY(!contextMenu->property("opened").toBool());
        QTRY_VERIFY(!targetSubmenu->property("opened").toBool());
        auto *message=visualItem(host.window()->contentItem(),"panelStatus"); QVERIFY(message);
        auto *tokens=host.window()->property("presentationTokens").value<QObject*>(); QVERIFY(tokens);
        QTRY_COMPARE(host.statusTone(),QuickPanelHost::StatusTone::Success);
        QVERIFY(!host.statusIsError());
        QTRY_VERIFY(host.window()->isVisible() && message->isVisible() && !visibleSceneRect(message).isEmpty());
        QTRY_COMPARE(message->property("text").toString(),host.status());
        QTRY_COMPARE(message->property("color").value<QColor>(),tokens->property("muted").value<QColor>());
        QVERIFY(host.window()->grabWindow().save(QDir(RuntimeProfile::rootDir()).filePath("artifacts/p04g-board-menu-success.png")));
        QCOMPARE(history.model()->rowCount(),2);
        auto sourceCopy=history.resolve(pinned.getName());
        sourceCopy.ensureMimeDataLoaded();
        QCOMPARE(sourceCopy.getText(),pinned.getText());
        QCOMPARE(sourceCopy.getAlias(),pinned.getAlias());
        QVERIFY(sourceCopy.isPinned());
        QVERIFY(sourceCopy.getMimeData());
        QCOMPARE(exactMimePayloads(sourceCopy),sourceMime);
        auto assigned=targetSession->resolve(pinned.getName());
        QCOMPARE(assigned.getAlias(),pinned.getAlias());
        QVERIFY(assigned.isPinned());
        QVERIFY(assigned.getMimeData());
        QCOMPARE(exactMimePayloads(assigned),sourceMime);
        const QString pinnedPath=targetSession->service()->filePathForName(pinned.getName());
        QTRY_VERIFY(QFileInfo::exists(pinnedPath));
        auto persisted=targetSession->service()->loadItemLight(pinnedPath,true);
        persisted.ensureMimeDataLoaded();
        QCOMPARE(persisted.getAlias(),pinned.getAlias());
        QVERIFY(persisted.isPinned());
        QCOMPARE(exactMimePayloads(persisted),sourceMime);

        const auto invokeAdd=[&](const QString &sourceBoardId,const QString &itemId,const QString &destinationBoardId,
                                 bool *result) {
            bool accepted=false;
            const bool invoked=QMetaObject::invokeMethod(&host,"addItemToBoard",Qt::DirectConnection,
                Q_RETURN_ARG(bool,accepted),Q_ARG(QString,sourceBoardId),Q_ARG(QString,itemId),
                Q_ARG(QString,destinationBoardId));
            *result=accepted;
            return invoked;
        };
        bool addResult=false;
        QVERIFY(invokeAdd(QStringLiteral("Clipboard"),pinned.getName(),targetBoardId,&addResult));
        QVERIFY(addResult);
        QCOMPARE(targetSession->model()->rowCount(),1);
        QCOMPARE(host.statusTone(),QuickPanelHost::StatusTone::Info);
        QVERIFY(!host.statusIsError());
        QTRY_VERIFY(message->isVisible() && !visibleSceneRect(message).isEmpty());
        QTRY_COMPARE(message->property("text").toString(),host.status());
        QTRY_COMPARE(message->property("color").value<QColor>(),tokens->property("muted").value<QColor>());
        QVERIFY(invokeAdd(QStringLiteral("Clipboard"),expired.getName(),targetBoardId,&addResult));
        QVERIFY(addResult);
        QTRY_COMPARE(targetSession->model()->rowCount(),2);
        QTRY_COMPARE(host.statusTone(),QuickPanelHost::StatusTone::Success);
        const QString expiredPath=targetSession->service()->filePathForName(expired.getName());
        QTRY_VERIFY(QFileInfo::exists(expiredPath));
        auto recovered=targetSession->service()->loadItemLight(expiredPath,true);
        recovered.ensureMimeDataLoaded();
        QCOMPARE(recovered.getMimeData()->data("application/x-p02"),QByteArray("original-mime"));
        QVERIFY(!targetSession->trimExpiredItems().contains(expiredPath));

        for(const auto &invalidTarget:{QStringLiteral("Clipboard"),QStringLiteral("unknown-board"),
                archivedBoardId,targetBoardId.toUpper()}) {
            QVERIFY(invokeAdd(QStringLiteral("Clipboard"),expired.getName(),invalidTarget,&addResult));
            QVERIFY(!addResult);
            QCOMPARE(host.statusTone(),QuickPanelHost::StatusTone::Error);
            QVERIFY(host.statusIsError());
            QTRY_VERIFY(message->isVisible() && !visibleSceneRect(message).isEmpty());
            QTRY_COMPARE(message->property("text").toString(),host.status());
            QTRY_COMPARE(message->property("color").value<QColor>(),tokens->property("error").value<QColor>());
        }
        QVERIFY(invokeAdd(targetBoardId,pinned.getName(),targetBoardId,&addResult));
        QVERIFY(!addResult);
        QVERIFY(invokeAdd(QStringLiteral("missing-board"),expired.getName(),targetBoardId,&addResult));
        QVERIFY(!addResult);
        QVERIFY(invokeAdd(QStringLiteral("Clipboard"),QStringLiteral("missing-item"),targetBoardId,&addResult));
        QVERIFY(!addResult);

        QVERIFY(host.createBoard(QStringLiteral("保存失败后重试"),QStringLiteral("#8071BD")));
        const QString retryBoardId=host.navigationBoards().constLast().toMap().value("boardId").toString();
        auto *retrySession=application.board(retryBoardId); QVERIFY(retrySession);
        QTRY_VERIFY(retrySession->service()->isIndexReady());
        host.selectBoard(QStringLiteral("Clipboard"));
        const QString retryDirectory=retrySession->service()->saveDir();
        QVERIFY(QDir(retryDirectory).entryList(QDir::AllEntries|QDir::Hidden|QDir::System|QDir::NoDotAndDotDot).isEmpty());
        QVERIFY(QDir().rmdir(retryDirectory));
        const auto restoreRetryDirectory=qScopeGuard([&] {
            if(QFileInfo(retryDirectory).isFile()) QFile::remove(retryDirectory);
            QDir().mkpath(retryDirectory);
        });
        QFile blocker(retryDirectory);
        QVERIFY(blocker.open(QIODevice::WriteOnly|QIODevice::NewOnly));
        QVERIFY(blocker.write("blocked parent")>0); blocker.close();
        QVERIFY(invokeAdd(QStringLiteral("Clipboard"),pinned.getName(),retryBoardId,&addResult));
        QVERIFY(addResult);
        QCOMPARE(retrySession->model()->rowCount(),0);
        QCOMPARE(host.statusTone(),QuickPanelHost::StatusTone::Info);
        QTRY_COMPARE(host.statusTone(),QuickPanelHost::StatusTone::Error);
        QVERIFY(!host.status().isEmpty());
        QCOMPARE(retrySession->model()->rowCount(),0);
        QVERIFY(!QFileInfo::exists(retrySession->service()->filePathForName(pinned.getName())));
        QCOMPARE(exactMimePayloads(history.resolve(pinned.getName())),sourceMime);
        QVERIFY(QFile::remove(retryDirectory));
        QVERIFY(QDir().mkpath(retryDirectory));
        QVERIFY(invokeAdd(QStringLiteral("Clipboard"),pinned.getName(),retryBoardId,&addResult));
        QVERIFY(addResult);
        QCOMPARE(retrySession->model()->rowCount(),0);
        QCOMPARE(host.statusTone(),QuickPanelHost::StatusTone::Info);
        QTRY_COMPARE(retrySession->model()->rowCount(),1);
        QTRY_COMPARE(host.statusTone(),QuickPanelHost::StatusTone::Success);
        auto retried=retrySession->service()->loadItemLight(
            retrySession->service()->filePathForName(pinned.getName()),true);
        QCOMPARE(exactMimePayloads(retried),sourceMime);
        QCOMPARE(retried.getName(),pinned.getName());
        QCOMPARE(retried.getAlias(),pinned.getAlias());
        QCOMPARE(retried.getTime(),pinned.getTime());
        QVERIFY(retried.isPinned());
        sourceCopy=history.resolve(pinned.getName());
        QCOMPARE(sourceCopy.getName(),pinned.getName());
        QCOMPARE(sourceCopy.getAlias(),pinned.getAlias());
        QCOMPARE(sourceCopy.getTime(),pinned.getTime());
        QVERIFY(sourceCopy.isPinned());
        QCOMPARE(exactMimePayloads(sourceCopy),sourceMime);
        QVERIFY(sourceFile.open(QIODevice::ReadOnly));
        QCOMPARE(sourceFile.readAll(),sourceBytes); sourceFile.close();
        QCOMPARE(targetSession->model()->rowCount(),2);
        QCOMPARE(history.model()->rowCount(),2);
        QCOMPARE(host.selectedBoard(),QStringLiteral("Clipboard"));
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::checkedBoardCopiesPreserveIdentityPayloadAndOwnerBoundaries() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        const QString suffix=QUuid::createUuid().toString(QUuid::Id128);
        const QDateTime copiedAt=QDateTime::currentDateTimeUtc().addSecs(-60);
        const auto itemFor=[copiedAt](const QString &name,const QString &body) {
            QMimeData mime;
            mime.setText(body);
            mime.setHtml(QStringLiteral("<p>")+body+QStringLiteral("</p>"));
            mime.setData("application/x-p07h",QByteArray::fromHex("00017fff00")+body.toUtf8());
            ClipboardItem item(QPixmap(),&mime);
            item.setName(name); item.setAlias(body); item.setSourceApp(QStringLiteral("P07h synthetic"));
            item.setTime(copiedAt);
            return item;
        };
        const QString sharedId=QStringLiteral("p07h-shared-")+suffix;
        auto first=itemFor(sharedId,QStringLiteral("first source payload")); first.setPinned(true);
        const auto second=itemFor(sharedId,QStringLiteral("second source payload"));
        ClipboardBoardSession firstSource("P07h-source-a-"+suffix),secondSource("P07h-source-b-"+suffix);
        QVERIFY(firstSource.appendLoaded(first)); QVERIFY(secondSource.appendLoaded(second));
        ClipboardBoardSession target("P07h-copy-target-"+suffix);
        using CopyResult=ClipboardBoardSession::ItemCopyResult;
        int unexpectedCompletions=0,completed=0;
        bool allSuccessful=true,onOwnerThread=true;
        QStringList completionErrors;
        const auto unexpected=[&](bool,const QString &) { ++unexpectedCompletions; };
        const auto completion=[&](bool success,const QString &message) {
            ++completed;
            allSuccessful=allSuccessful && success;
            onOwnerThread=onOwnerThread && QThread::currentThread()==target.thread();
            if(!message.isEmpty()) completionErrors.append(message);
        };
        QString error;
        QCOMPARE(target.copyItemAsync(first,unexpected,&error),CopyResult::Rejected);
        QVERIFY(!error.isEmpty());
        target.loadFromSaveDirDeferred();
        QTRY_VERIFY(target.service()->isIndexReady());
        QSignalSpy checkedLegacySignals(target.service(),&ClipboardBoardService::pendingItemReady);
        QCOMPARE(target.copyItemAsync(firstSource.resolve(sharedId),completion,&error),CopyResult::Started);
        QCOMPARE(target.copyItemAsync(secondSource.resolve(sharedId),completion,&error),CopyResult::Started);
        auto sameContent=first; sameContent.setName(QStringLiteral("duplicate-request-")+suffix);
        QCOMPARE(target.copyItemAsync(sameContent,unexpected,&error),CopyResult::Pending);
        QCOMPARE(completed,0);
        QCOMPARE(target.model()->rowCount(),0);
        QTRY_COMPARE(completed,2);
        QVERIFY(allSuccessful); QVERIFY(onOwnerThread); QVERIFY(completionErrors.isEmpty());
        QCOMPARE(unexpectedCompletions,0);
        QCOMPARE(target.model()->rowCount(),2);
        QCOMPARE(QDir(target.service()->saveDir()).entryList({"*.mpaste"},QDir::Files).size(),2);
        const int firstRow=target.model()->rowForFingerprint(first.fingerprint()); QVERIFY(firstRow>=0);
        const int secondRow=target.model()->rowForFingerprint(second.fingerprint()); QVERIFY(secondRow>=0);
        QCOMPARE(target.model()->itemAt(firstRow).getName(),sharedId);
        auto assignedSecond=second;
        assignedSecond.setName(target.model()->itemAt(secondRow).getName());
        QVERIFY(!QUuid(assignedSecond.getName()).isNull());
        QVERIFY(assignedSecond.getName()!=sharedId);
        QCOMPARE(target.copyItemAsync(sameContent,unexpected,&error),CopyResult::AlreadyPresent);
        QCOMPARE(target.model()->rowCount(),2);
        QList<ClipboardItem> expected{first,assignedSecond};

        // A saved/indexed occupant has never been appended to the visible model.
        const auto occupied=itemFor(QStringLiteral("p07h-indexed-")+suffix,QStringLiteral("indexed occupant"));
        target.service()->saveItemQuiet(occupied);
        QVERIFY(QFileInfo::exists(target.service()->filePathForName(occupied.getName())));
        QVERIFY(target.service()->indexedItemForFingerprint(occupied.fingerprint()));
        QCOMPARE(target.model()->rowForName(occupied.getName()),-1);
        auto indexedConflict=itemFor(occupied.getName(),QStringLiteral("independent indexed conflict"));
        QCOMPARE(target.copyItemAsync(indexedConflict,completion,&error),CopyResult::Started);
        QCOMPARE(target.model()->rowCount(),2);
        QTRY_COMPARE(completed,3);
        const int conflictRow=target.model()->rowForFingerprint(indexedConflict.fingerprint()); QVERIFY(conflictRow>=0);
        indexedConflict.setName(target.model()->itemAt(conflictRow).getName());
        QVERIFY(!QUuid(indexedConflict.getName()).isNull());
        QVERIFY(indexedConflict.getName()!=occupied.getName());
        expected.append(occupied); expected.append(indexedConflict);
#ifdef Q_OS_WIN
        auto mixedCase=itemFor(QStringLiteral("P07h-CaSe-")+suffix,QStringLiteral("mixed case reservation"));
        auto lowerCase=itemFor(mixedCase.getName().toCaseFolded(),QStringLiteral("case folded collision"));
        QCOMPARE(target.copyItemAsync(mixedCase,completion,&error),CopyResult::Started);
        QCOMPARE(target.copyItemAsync(lowerCase,completion,&error),CopyResult::Started);
        QCOMPARE(completed,3);
        QCOMPARE(target.model()->rowCount(),3);
        QTRY_COMPARE(completed,5);
        const int mixedRow=target.model()->rowForFingerprint(mixedCase.fingerprint()); QVERIFY(mixedRow>=0);
        const int lowerRow=target.model()->rowForFingerprint(lowerCase.fingerprint()); QVERIFY(lowerRow>=0);
        QCOMPARE(target.model()->itemAt(mixedRow).getName(),mixedCase.getName());
        lowerCase.setName(target.model()->itemAt(lowerRow).getName());
        QVERIFY(!QUuid(lowerCase.getName()).isNull());
        QVERIFY(lowerCase.getName().compare(mixedCase.getName(),Qt::CaseInsensitive)!=0);
        expected.append(mixedCase); expected.append(lowerCase);
#endif
        QVERIFY(allSuccessful); QVERIFY(onOwnerThread); QVERIFY(completionErrors.isEmpty());
        QCOMPARE(unexpectedCompletions,0);
        QCOMPARE(checkedLegacySignals.count(),0);
        QStringList expectedFiles;
        for(const auto &item:expected) {
            expectedFiles.append(item.getName()+QStringLiteral(".mpaste"));
            auto saved=target.service()->loadItemLight(target.service()->filePathForName(item.getName()),true);
            QCOMPARE(saved.getName(),item.getName());
            QCOMPARE(saved.fingerprint(),item.fingerprint());
            QCOMPARE(saved.getAlias(),item.getAlias());
            QCOMPARE(saved.isPinned(),item.isPinned());
            QCOMPARE(saved.getTime(),item.getTime());
            QCOMPARE(saved.getSourceApp(),item.getSourceApp());
            QCOMPARE(exactMimePayloads(saved),exactMimePayloads(item));
        }
        expectedFiles.sort();
        QCOMPARE(QDir(target.service()->saveDir()).entryList({"*.mpaste"},QDir::Files,QDir::Name),expectedFiles);
        target.loadFromSaveDirDeferred();
        QTRY_VERIFY(target.service()->isIndexReady());
        QTRY_COMPARE(target.model()->rowCount(),expected.size());
        ClipboardBoardSession restarted(target.getCategory());
        restarted.loadFromSaveDirDeferred();
        QTRY_VERIFY(restarted.service()->isIndexReady());
        QTRY_COMPARE(restarted.model()->rowCount(),expected.size());
        for(const auto &item:expected) {
            QCOMPARE(exactMimePayloads(target.resolve(item.getName())),exactMimePayloads(item));
            const auto restored=restarted.resolve(item.getName());
            QCOMPARE(restored.getName(),item.getName());
            QCOMPARE(restored.fingerprint(),item.fingerprint());
            QCOMPARE(restored.getAlias(),item.getAlias());
            QCOMPARE(restored.isPinned(),item.isPinned());
            QCOMPARE(restored.getTime(),item.getTime());
            QCOMPARE(restored.getSourceApp(),item.getSourceApp());
            QCOMPARE(exactMimePayloads(restored),exactMimePayloads(item));
        }
        QCOMPARE(exactMimePayloads(firstSource.resolve(sharedId)),exactMimePayloads(first));
        QCOMPARE(exactMimePayloads(secondSource.resolve(sharedId)),exactMimePayloads(second));
        QCOMPARE(firstSource.model()->rowCount(),1); QCOMPARE(secondSource.model()->rowCount(),1);

        ClipboardBoardSession capture("P07h-ordinary-capture-"+suffix);
        QSignalSpy ordinaryReady(capture.service(),&ClipboardBoardService::pendingItemReady);
        const auto ordinary=itemFor(QStringLiteral("capture-")+suffix,QStringLiteral("ordinary capture payload"));
        QVERIFY(capture.addAndSaveItem(ordinary));
        QCOMPARE(capture.model()->rowCount(),1);
        QCOMPARE(ordinaryReady.count(),0);
        QTRY_COMPARE(ordinaryReady.count(),1);
        QCOMPARE(ordinaryReady.first().first().toString(),ordinary.getName());
        QCOMPARE(exactMimePayloads(capture.resolve(ordinary.getName())),exactMimePayloads(ordinary));

        QTemporaryDir temporary; QVERIFY(temporary.isValid());
        ClipboardApplication application({{"Clipboard",&firstSource},{"Stared",&secondSource}},&firstSource,&secondSource);
        auto host=std::make_unique<QuickPanelHost>(&application,nullptr,temporary.filePath("pinboards.json"));
        QVERIFY(host->createBoard(QStringLiteral("晚到完成保护"),QStringLiteral("#518FC8")));
        const QString hostBoardId=host->navigationBoards().constLast().toMap().value("boardId").toString();
        auto *hostTarget=application.board(hostBoardId); QVERIFY(hostTarget);
        QTRY_VERIFY(hostTarget->service()->isIndexReady());
        QVERIFY(host->addItemToBoard(QStringLiteral("Clipboard"),sharedId,hostBoardId));
        QCOMPARE(hostTarget->model()->rowCount(),0);
        QCOMPARE(host->statusTone(),QuickPanelHost::StatusTone::Info);
        QVERIFY(!host->addItemToBoard(QStringLiteral("Clipboard"),sharedId,QStringLiteral("missing-board")));
        const QString newerStatus=host->status();
        QCOMPARE(host->statusTone(),QuickPanelHost::StatusTone::Error);
        QTRY_COMPARE(hostTarget->model()->rowCount(),1);
        QCOMPARE(host->status(),newerStatus);
        QCOMPARE(host->statusTone(),QuickPanelHost::StatusTone::Error);
        QVERIFY(host->addItemToBoard(QStringLiteral("Stared"),sharedId,hostBoardId));
        QCOMPARE(hostTarget->model()->rowCount(),1);
        QPointer<QuickPanelHost> hostGuard(host.get());
        host.reset();
        QVERIFY(hostGuard.isNull());
        QTRY_COMPARE(hostTarget->model()->rowCount(),2);

        int destroyedOwnerCompletions=0;
        auto dying=std::make_unique<ClipboardBoardSession>("P07h-destroyed-owner-"+suffix);
        dying->loadFromSaveDirDeferred();
        QTRY_VERIFY(dying->service()->isIndexReady());
        QCOMPARE(dying->copyItemAsync(first,[&](bool,const QString &) { ++destroyedOwnerCompletions; },&error),
            CopyResult::Started);
        QCOMPARE(destroyedOwnerCompletions,0);
        QPointer<ClipboardBoardSession> sessionGuard(dying.get());
        QPointer<ClipboardBoardService> serviceGuard(dying->service());
        dying.reset();
        QVERIFY(sessionGuard.isNull()); QVERIFY(serviceGuard.isNull());
        QCoreApplication::sendPostedEvents(nullptr,QEvent::MetaCall);
        QCoreApplication::processEvents();
        QCOMPARE(destroyedOwnerCompletions,0);
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPanelAddsSelectedSnapshotToCustomBoard() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString suffix = QUuid::createUuid().toString(QUuid::Id128);
        ClipboardBoardSession history("P07i-menu-history-" + suffix), favorites("P07i-menu-favorites-" + suffix);
        auto first = sample("shared", "match history batch body");
        first.setAlias(QStringLiteral("来源一")); first.setPinned(true);
        first.setSourceApp("P07i menu history");
        QMimeData richMime;
        richMime.setText("match favorite batch body");
        richMime.setHtml("<p><b>match favorite batch body</b></p>");
        richMime.setData("application/x-p07i", QByteArray::fromHex("00017fff00"));
        ClipboardItem second(QPixmap(), &richMime);
        second.setName("shared"); second.setAlias(QStringLiteral("来源二"));
        second.setSourceApp("P07i menu favorites");
        QCOMPARE(first.getContentType(), Text);
        QCOMPARE(second.getContentType(), RichText);
        history.service()->saveItemQuiet(first);
        favorites.service()->saveItemQuiet(second);
        QMap<QString, QByteArray> sourceBytes;
        for (auto *source : {&history, &favorites}) {
            QFile file(source->service()->filePathForName("shared"));
            QVERIFY(file.open(QIODevice::ReadOnly));
            sourceBytes.insert(file.fileName(), file.readAll());
        }
        QSignalSpy historyLoaded(history.service(), &ClipboardBoardService::deferredLoadCompleted);
        QSignalSpy favoritesLoaded(favorites.service(), &ClipboardBoardService::deferredLoadCompleted);
        history.loadFromSaveDirDeferred(); favorites.loadFromSaveDirDeferred();
        QTRY_VERIFY(history.service()->isIndexReady() && favorites.service()->isIndexReady());
        QTRY_COMPARE(historyLoaded.count(), 1);
        QTRY_COMPARE(favoritesLoaded.count(), 1);
        QTRY_COMPARE(history.model()->rowCount(), 1);
        QTRY_COMPARE(favorites.model()->rowCount(), 1);

        ClipboardApplication application({{"Clipboard", &history}, {"Stared", &favorites}}, &history, &favorites);
        QuickPanelHost host(&application, nullptr, temporary.filePath("pinboards.json"));
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        const QString targetTitle = QStringLiteral("批量资料");
        QVERIFY(host.createBoard(targetTitle, "#518FC8"));
        const QString targetId = host.navigationBoards().constLast().toMap().value("boardId").toString();
        auto *target = application.board(targetId); QVERIFY(target);
        QTRY_VERIFY(target->service()->isIndexReady());
        const auto own = sample("already-target", "match target own body");
        target->service()->saveItemQuiet(own);
        QSignalSpy targetLoaded(target->service(), &ClipboardBoardService::deferredLoadCompleted);
        target->loadFromSaveDirDeferred();
        QTRY_VERIFY(target->service()->isIndexReady());
        QTRY_COMPARE(targetLoaded.count(), 1);
        QTRY_COMPARE(target->model()->rowCount(), 1);
        QVERIFY(host.createBoard(QStringLiteral("已归档目标"), "#69A77A"));
        const QString archivedId = host.navigationBoards().constLast().toMap().value("boardId").toString();
        QVERIFY(host.archiveBoard(archivedId));
        host.selectBoard("Clipboard"); host.showPanel();
        auto *window = host.window(); window->resize(1200, 360);
        auto *cards = visualItem(window->contentItem(), "clipList");
        auto *search = visualItem(window->contentItem(), "searchField");
        auto *menu = window->findChild<QObject *>("itemContextMenu");
        auto *submenu = window->findChild<QObject *>("addItemToBoardMenu");
        QVERIFY(cards && search && menu && submenu);
        QVERIFY(search->setProperty("text", "match"));
        host.setGlobalSearchEnabled(true);
        QTRY_COMPARE(host.selectionEntries().size(), 3);
        QTRY_COMPARE(cards->property("count").toInt(), 3);
        QVariantList snapshot;
        int favoriteRow = -1;
        for (const auto &value : host.selectionEntries()) {
            const auto entry = value.toMap();
            snapshot.append(QVariantMap{{"boardId", entry.value("boardId")}, {"itemId", entry.value("itemId")}});
            if (entry.value("boardId").toString() == "Stared") favoriteRow = snapshot.size() - 1;
        }
        QVERIFY(favoriteRow >= 0);
        cards->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        const auto selected = [window] {
            return window->property("selectedItemIds").value<QJSValue>().toVariant().toList();
        };
        QTRY_COMPARE(selected(), snapshot);
        QVERIFY(cards->setProperty("currentIndex", favoriteRow));
        QQuickItem *card = nullptr;
        QTRY_VERIFY((card = cards->property("currentItem").value<QQuickItem *>()));
        QTRY_COMPARE(card->property("sourceBoardId").toString(), QString("Stared"));
        clickQuickItem(window, card, Qt::RightButton);
        QTRY_VERIFY(menu->property("opened").toBool());
        QCOMPARE(menu->property("itemIds").value<QJSValue>().toVariant().toList(), snapshot);
        QCOMPARE(submenu->property("title").toString(), QStringLiteral("加入到看板（3 项）"));
        QVERIFY(QMetaObject::invokeMethod(submenu, "open", Qt::DirectConnection));
        QTRY_VERIFY(submenu->property("opened").toBool());
        QQuickItem *targetAction = nullptr;
        QTRY_VERIFY((targetAction = window->findChild<QQuickItem *>("addItemToBoardMenuItem:" + targetId))
            && targetAction->isVisible() && targetAction->isEnabled());
        QVERIFY(!window->findChild<QQuickItem *>("addItemToBoardMenuItem:" + archivedId));
        QVERIFY(QMetaObject::invokeMethod(window, "clearSelectedItems"));
        QVERIFY(selected().isEmpty());
        QCOMPARE(menu->property("itemIds").value<QJSValue>().toVariant().toList(), snapshot);
        clickQuickItem(window, targetAction);
        QTRY_COMPARE(target->model()->rowCount(), 3);
        QTRY_COMPARE(host.status(), QStringLiteral("已加入 2 项到「%1」，跳过 1 项，失败 0 项").arg(targetTitle));
        QCOMPARE(host.statusTone(), QuickPanelHost::StatusTone::Success);
        QTRY_VERIFY(!menu->property("visible").toBool() && !submenu->property("visible").toBool());
        auto *status = visualItem(window->contentItem(), "panelStatus"); QVERIFY(status);
        QTRY_COMPARE(status->property("text").toString(), host.status());
        QTRY_VERIFY(status->isVisible() && !visibleSceneRect(status).isEmpty());

        QList<ClipboardItem> expected{first, second, own};
        for (const auto &item : expected) {
            const int row = target->model()->rowForFingerprint(item.fingerprint());
            QVERIFY(row >= 0);
            const auto copied = target->model()->itemAt(row);
            const QString path = target->service()->filePathForName(copied.getName());
            auto saved = target->service()->loadItemLight(path, true);
            QCOMPARE(saved.getName(), copied.getName());
            QCOMPARE(saved.getAlias(), item.getAlias());
            QCOMPARE(saved.isPinned(), item.isPinned());
            QCOMPARE(saved.getTime(), item.getTime());
            QCOMPARE(saved.getSourceApp(), item.getSourceApp());
            QCOMPARE(exactMimePayloads(saved), exactMimePayloads(item));
            QVERIFY(!sourceBytes.contains(path));
        }
        QCOMPARE(QDir(target->service()->saveDir()).entryList({"*.mpaste"}, QDir::Files).size(), 3);
        QCOMPARE(exactMimePayloads(history.resolve("shared")), exactMimePayloads(first));
        QCOMPARE(exactMimePayloads(favorites.resolve("shared")), exactMimePayloads(second));
        QCOMPARE(history.model()->rowCount(), 1); QCOMPARE(favorites.model()->rowCount(), 1);
        for (auto it = sourceBytes.cbegin(); it != sourceBytes.cend(); ++it) {
            QFile file(it.key()); QVERIFY(file.open(QIODevice::ReadOnly));
            QCOMPARE(file.readAll(), it.value());
        }

        host.selectBoard(targetId);
        QVERIFY(search->setProperty("text", QString()));
        auto *toolbar = visualItem(window->contentItem(), "panelToolbar");
        QVERIFY(toolbar);
        QTRY_COMPARE(host.selectedBoard(), targetId);
        QTRY_VERIFY(host.filterText().isEmpty() && toolbar->property("searchText").toString().isEmpty());
        QTRY_VERIFY(!window->property("showingGlobalResults").toBool());
        QTRY_COMPARE(cards->property("count").toInt(), 3);
        QVariantList targetSnapshot;
        for (int row = 0; row < target->model()->rowCount(); ++row) {
            targetSnapshot.append(QVariantMap{
                {"boardId", targetId}, {"itemId", target->model()->itemAt(row).getName()}});
        }
        QCOMPARE(targetSnapshot.size(), 3);
        const auto displayedIdentities = [&host] {
            QVariantList identities;
            for (const auto &value : host.selectionEntries()) {
                const auto entry = value.toMap();
                identities.append(QVariantMap{
                    {"boardId", entry.value("boardId")}, {"itemId", entry.value("itemId")}});
            }
            return identities;
        };
        QTRY_COMPARE(displayedIdentities(), targetSnapshot);
        QTRY_VERIFY(!window->property("popupOpen").toBool()
            && !toolbar->property("selectionInputPending").toBool());
        QTRY_VERIFY(!window->property("selectionPruneScheduled").toBool());
        QVERIFY(window->isVisible() && host.presentationVisible());
        if (QGuiApplication::platformName() == QStringLiteral("offscreen")
            && QGuiApplication::focusWindow() != window) {
            window->requestActivate();
        }
        QTRY_COMPARE(QGuiApplication::focusWindow(), window);
        cards->forceActiveFocus();
        QTRY_VERIFY(cards->hasActiveFocus());
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QTRY_COMPARE(selected(), targetSnapshot);
        QTRY_VERIFY((card = cards->property("currentItem").value<QQuickItem *>()));
        clickQuickItem(window, card, Qt::RightButton);
        QTRY_VERIFY(menu->property("opened").toBool());
        QCOMPARE(menu->property("itemIds").value<QJSValue>().toVariant().toList(), targetSnapshot);
        QVERIFY(!submenu->property("enabled").toBool());
        QVERIFY(!window->findChild<QQuickItem *>("addItemToBoardMenuItem:" + targetId));
        QVERIFY(QMetaObject::invokeMethod(menu, "close"));
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickBatchBoardCopiesAggregateResultsAndIgnoreLateStatus() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QTemporaryDir temporary; QVERIFY(temporary.isValid());
        const QString suffix = QUuid::createUuid().toString(QUuid::Id128);
        ClipboardBoardSession history("P07i-host-history-" + suffix), favorites("P07i-host-favorites-" + suffix);
        const auto first = sample("shared", "history ordered payload");
        auto sameContent = first; sameContent.setName("same-content-other-id");
        QMimeData richMime, linkMime, fileMime, imageMime;
        richMime.setText("favorite ordered payload"); richMime.setHtml("<p><b>favorite ordered payload</b></p>");
        ClipboardItem second(QPixmap(), &richMime); second.setName("shared");
        linkMime.setText("https://example.com/p07i");
        ClipboardItem link(QPixmap(), &linkMime); link.setName("link");
        QFile localFile(temporary.filePath("source.txt"));
        QVERIFY(localFile.open(QIODevice::WriteOnly));
        QCOMPARE(localFile.write("synthetic file content"), qint64(22)); localFile.close();
        fileMime.setUrls({QUrl::fromLocalFile(localFile.fileName())});
        ClipboardItem file(QPixmap(), &fileMime); file.setName("file");
        QImage pixels(2, 2, QImage::Format_RGB32); pixels.fill(Qt::blue); imageMime.setImageData(pixels);
        ClipboardItem image(QPixmap(), &imageMime); image.setName("unsupported-image");
        const auto stale = sample("removed-source", "removed source payload");
        const auto late = sample("late", "late independent payload");
        QCOMPARE(first.getContentType(), Text); QCOMPARE(second.getContentType(), RichText);
        QCOMPARE(link.getContentType(), Link); QCOMPARE(file.getContentType(), File);
        QCOMPARE(image.getContentType(), Image);
        for (const auto &item : {first, sameContent, link, file, image, stale, late})
            history.service()->saveItemQuiet(item);
        favorites.service()->saveItemQuiet(second);
        QSignalSpy historyLoaded(history.service(), &ClipboardBoardService::deferredLoadCompleted);
        QSignalSpy favoritesLoaded(favorites.service(), &ClipboardBoardService::deferredLoadCompleted);
        history.loadFromSaveDirDeferred(); favorites.loadFromSaveDirDeferred();
        QTRY_VERIFY(history.service()->isIndexReady() && favorites.service()->isIndexReady());
        QTRY_COMPARE(historyLoaded.count(), 1); QTRY_COMPARE(favoritesLoaded.count(), 1);
        QTRY_COMPARE(history.model()->rowCount(), 7); QTRY_COMPARE(favorites.model()->rowCount(), 1);
        const auto identity = [](const QString &board, const QString &item) {
            return QVariantMap{{"boardId", board}, {"itemId", item}};
        };
        const QVariantList snapshot{identity("Stared", "shared"), identity("Clipboard", "shared"),
            identity("Stared", "shared"), identity("Clipboard", sameContent.getName()),
            identity("Clipboard", stale.getName()), identity("Clipboard", link.getName()),
            identity("Clipboard", file.getName()), identity("Clipboard", image.getName())};
        QVERIFY(history.model()->removeItemAt(history.model()->rowForName(stale.getName())));
        ClipboardApplication application({{"Clipboard", &history}, {"Stared", &favorites}}, &history, &favorites);
        QuickPanelHost host(&application, nullptr, temporary.filePath("pinboards.json"));
        const QString title = QStringLiteral("聚合结果");
        QVERIFY(host.createBoard(title, "#518FC8"));
        const QString targetId = host.navigationBoards().constLast().toMap().value("boardId").toString();
        auto *target = application.board(targetId); QVERIFY(target);
        QVERIFY(!target->service()->isIndexReady());
        QCOMPARE(host.addItemsToBoard(snapshot, targetId), 0);
        QCOMPARE(host.statusTone(), QuickPanelHost::StatusTone::Error);
        QCOMPARE(target->model()->rowCount(), 0);
        QTRY_VERIFY(target->service()->isIndexReady());
        host.selectBoard("Clipboard"); host.setSearch("no batch item is displayed");
        QTRY_VERIFY(host.selectionEntries().isEmpty());

        QCOMPARE(host.addItemsToBoard(snapshot, targetId), 4);
        QCOMPARE(target->model()->rowCount(), 0);
        QCOMPARE(host.status(), QStringLiteral("正在将所选条目加入「%1」").arg(title));
        QCOMPARE(host.statusTone(), QuickPanelHost::StatusTone::Info);
        QTRY_COMPARE(target->model()->rowCount(), 4);
        QTRY_COMPARE(host.status(), QStringLiteral("已加入 4 项到「%1」，跳过 1 项，失败 2 项").arg(title));
        QCOMPARE(host.statusTone(), QuickPanelHost::StatusTone::Error);
        QCOMPARE(target->resolve("shared").fingerprint(), second.fingerprint());
        const int firstRow = target->model()->rowForFingerprint(first.fingerprint()); QVERIFY(firstRow >= 0);
        const QString assignedFirst = target->model()->itemAt(firstRow).getName();
        QVERIFY(!QUuid(assignedFirst).isNull()); QVERIFY(assignedFirst != "shared");
        for (const auto &item : {first, second, link, file}) {
            const int row = target->model()->rowForFingerprint(item.fingerprint()); QVERIFY(row >= 0);
            auto saved = target->service()->loadItemLight(
                target->service()->filePathForName(target->model()->itemAt(row).getName()), true);
            QCOMPARE(saved.fingerprint(), item.fingerprint());
            QCOMPARE(exactMimePayloads(saved), exactMimePayloads(item));
        }
        QCOMPARE(QDir(target->service()->saveDir()).entryList({"*.mpaste"}, QDir::Files).size(), 4);
        QCOMPARE(target->model()->rowForFingerprint(stale.fingerprint()), -1);
        QCOMPARE(target->model()->rowForFingerprint(image.fingerprint()), -1);

        const QVariantList skipped{identity("Clipboard", "shared"), identity("Stared", "shared"),
            identity("Clipboard", sameContent.getName()), identity(targetId, "shared")};
        QCOMPARE(host.addItemsToBoard(skipped, targetId), 0);
        QCOMPARE(host.status(), QStringLiteral("已加入 0 项到「%1」，跳过 4 项，失败 0 项").arg(title));
        QCOMPARE(host.statusTone(), QuickPanelHost::StatusTone::Info);
        const QVariantList lateSnapshot{identity("Clipboard", late.getName())};
        QCOMPARE(host.addItemsToBoard(lateSnapshot, targetId), 1);
        QCOMPARE(target->model()->rowCount(), 4);
        QCOMPARE(host.status(), QStringLiteral("正在将所选条目加入「%1」").arg(title));
        QCOMPARE(host.addItemsToBoard(lateSnapshot, targetId), 0);
        const QString pendingStatus = QStringLiteral("已加入 0 项到「%1」，跳过 1 项，失败 0 项").arg(title);
        QCOMPARE(host.status(), pendingStatus);
        QCOMPARE(host.statusTone(), QuickPanelHost::StatusTone::Info);
        QTRY_COMPARE(target->model()->rowCount(), 5);
        QCOMPARE(host.status(), pendingStatus);
        QCOMPARE(host.statusTone(), QuickPanelHost::StatusTone::Info);
        QCOMPARE(exactMimePayloads(target->resolve(late.getName())), exactMimePayloads(late));

        for (const auto &invalid : {QString("Clipboard"), QString("missing-board"), targetId.toUpper(),
                QString("{") + targetId + "}"}) {
            QCOMPARE(host.addItemsToBoard(lateSnapshot, invalid), 0);
            QCOMPARE(host.statusTone(), QuickPanelHost::StatusTone::Error);
            QCOMPARE(target->model()->rowCount(), 5);
        }
        QVERIFY(host.archiveBoard(targetId));
        QCOMPARE(host.addItemsToBoard(lateSnapshot, targetId), 0);
        QCOMPARE(host.statusTone(), QuickPanelHost::StatusTone::Error);
        QCOMPARE(target->model()->rowCount(), 5);
        QCOMPARE(history.model()->rowCount(), 6); QCOMPARE(favorites.model()->rowCount(), 1);
        QCOMPARE(exactMimePayloads(history.resolve("shared")), exactMimePayloads(first));
        QCOMPARE(exactMimePayloads(favorites.resolve("shared")), exactMimePayloads(second));

        const auto missingSource = sample(QUuid::createUuid().toString(QUuid::WithoutBraces),
            "missing original batch payload");
        const auto availableSource = sample(QUuid::createUuid().toString(QUuid::WithoutBraces),
            "available independent batch payload");
        for (const auto &item : {missingSource, availableSource}) {
            history.service()->saveItemQuiet(item);
            const auto light = history.service()->loadItemLight(history.service()->filePathForName(item.getName()));
            QCOMPARE(light.getName(), item.getName());
            QVERIFY(!light.isMimeDataLoaded());
            QVERIFY(history.appendLoaded(light));
        }
        const QString missingPath = history.service()->filePathForName(missingSource.getName());
        const int sourceRow = history.model()->rowForName(missingSource.getName());
        QVERIFY(sourceRow >= 0);
        QCOMPARE(history.model()->itemAt(sourceRow).sourceFilePath(), missingPath);
        QVERIFY(!history.model()->itemAt(sourceRow).isMimeDataLoaded());
        QVERIFY(QFile::remove(missingPath));
        QVERIFY(!QFileInfo::exists(missingPath));
        QCOMPARE(history.model()->rowForName(missingSource.getName()), sourceRow);

        // Legacy rehydrate searches these built-in paths even though the source session uses a GUID category.
        QCOMPARE(QDir::cleanPath(MPasteSettings::getInst()->getSaveDir()), QDir::cleanPath(RuntimeProfile::dataDir()));
        const auto starredDecoy = sample(missingSource.getName(), "unrelated starred decoy payload");
        const auto clipboardDecoy = sample(missingSource.getName(), "unrelated clipboard decoy payload");
        const QString starredPath = QDir(RuntimeProfile::dataDir()).filePath("Stared/" + missingSource.getName() + ".mpaste");
        const QString clipboardPath = QDir(RuntimeProfile::dataDir()).filePath("Clipboard/" + missingSource.getName() + ".mpaste");
        QVERIFY(!QFileInfo::exists(starredPath) && !QFileInfo::exists(clipboardPath));
        const auto removeDecoys = qScopeGuard([&] { QFile::remove(starredPath); QFile::remove(clipboardPath); });
        QVERIFY(QDir().mkpath(QFileInfo(starredPath).absolutePath()));
        QVERIFY(QDir().mkpath(QFileInfo(clipboardPath).absolutePath()));
        LocalSaver saver;
        QVERIFY(saver.saveToFile(starredDecoy, starredPath));
        QVERIFY(saver.saveToFile(clipboardDecoy, clipboardPath));
        QCOMPARE(exactMimePayloads(saver.loadFromFile(starredPath)), exactMimePayloads(starredDecoy));
        QCOMPARE(exactMimePayloads(saver.loadFromFile(clipboardPath)), exactMimePayloads(clipboardDecoy));
        const auto legacyFallback = ClipboardItem::rehydrate(history.model()->itemAt(sourceRow));
        QCOMPARE(legacyFallback.getName(), missingSource.getName());
        QCOMPARE(exactMimePayloads(legacyFallback), exactMimePayloads(starredDecoy));
        QVERIFY(legacyFallback.fingerprint() != missingSource.fingerprint());

        const QString missingTitle = QStringLiteral("缺失来源隔离");
        QVERIFY(host.createBoard(missingTitle, "#518FC8"));
        const QString missingTargetId = host.navigationBoards().constLast().toMap().value("boardId").toString();
        auto *missingTarget = application.board(missingTargetId); QVERIFY(missingTarget);
        QTRY_VERIFY(missingTarget->service()->isIndexReady());
        QVERIFY(!host.addItemToBoard("Clipboard", missingSource.getName(), missingTargetId));
        QCOMPARE(host.status(), QStringLiteral("无法将条目加入此看板"));
        QCOMPARE(host.statusTone(), QuickPanelHost::StatusTone::Error);
        QCOMPARE(missingTarget->model()->rowCount(), 0);
        QCOMPARE(QDir(missingTarget->service()->saveDir()).entryList({"*.mpaste"}, QDir::Files), QStringList{});
        QCOMPARE(history.model()->rowForName(missingSource.getName()), sourceRow);
        QCOMPARE(history.model()->itemAt(sourceRow).fingerprint(), missingSource.fingerprint());
        QCOMPARE(history.model()->itemAt(sourceRow).sourceFilePath(), missingPath);
        QVERIFY(!history.model()->itemAt(sourceRow).isMimeDataLoaded());
        QVERIFY(!QFileInfo::exists(missingPath));
        const QVariantList missingSnapshot{identity("Clipboard", missingSource.getName()),
            identity("Clipboard", availableSource.getName())};
        QCOMPARE(host.addItemsToBoard(missingSnapshot, missingTargetId), 1);
        QTRY_COMPARE(missingTarget->model()->rowCount(), 1);
        QTRY_COMPARE(host.status(), QStringLiteral("已加入 1 项到「%1」，跳过 0 项，失败 1 项").arg(missingTitle));
        QCOMPARE(host.statusTone(), QuickPanelHost::StatusTone::Error);
        QCOMPARE(history.model()->rowForName(missingSource.getName()), sourceRow);
        QCOMPARE(history.model()->itemAt(sourceRow).fingerprint(), missingSource.fingerprint());
        QVERIFY(!QFileInfo::exists(missingPath));
        QCOMPARE(missingTarget->model()->rowForName(missingSource.getName()), -1);
        QCOMPARE(missingTarget->model()->rowForFingerprint(starredDecoy.fingerprint()), -1);
        QCOMPARE(missingTarget->model()->rowForFingerprint(clipboardDecoy.fingerprint()), -1);
        QCOMPARE(QDir(missingTarget->service()->saveDir()).entryList({"*.mpaste"}, QDir::Files),
            QStringList{availableSource.getName() + ".mpaste"});
        QCOMPARE(exactMimePayloads(saver.loadFromFile(missingTarget->service()->filePathForName(availableSource.getName()))),
            exactMimePayloads(availableSource));
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickCardCanBeDraggedToActiveCustomBoard() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString metadataPath=QDir(temporary.path()).filePath("pinboards.json");
        ClipboardBoardSession history("Clipboard"),favorites("Stared");
        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites}},&history,&favorites);
        QuickPanelHost host(&application,nullptr,metadataPath);
        QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error));
        QVERIFY(host.createBoard(QStringLiteral("项目资料"),QStringLiteral("#518FC8")));
        const QString targetBoardId=host.navigationBoards().constLast().toMap().value("boardId").toString();
        auto source=sample("p07f-drag-source",QStringLiteral("保留在来源板块的拖放条目"));
        QVERIFY(history.appendLoaded(source));
        auto *targetSession=application.board(targetBoardId); QVERIFY(targetSession);
        host.selectBoard(QStringLiteral("Clipboard"));
        host.showPanel();

        auto *cards=visualItem(host.window()->contentItem(),QStringLiteral("clipList")); QVERIFY(cards);
        QQuickItem *card=nullptr;
        QTRY_VERIFY((card=cards->property("currentItem").value<QQuickItem*>()));
        auto *boardButton=visualItem(host.window()->contentItem(),"boardButton:"+targetBoardId);
        QVERIFY(boardButton);
        const QRectF cardRect=visibleSceneRect(card);
        const QPoint from=(cardRect.topLeft()+QPointF(30,24)).toPoint();
        auto *dragHandler=card->findChild<QObject*>("cardDragHandler"); QVERIFY(dragHandler);
        auto *dropArea=visualItem(host.window()->contentItem(),"boardDropArea:"+targetBoardId);
        QVERIFY(dropArea);
        QTest::mousePress(host.window(),Qt::LeftButton,Qt::NoModifier,from);
        QTest::mouseMove(host.window(),from+QPoint(20,0),100);
        QVERIFY2(dragHandler->property("active").toBool(),"card DragHandler did not activate for the header drag");
        const QPoint dropPosition=visibleSceneRect(boardButton).center().toPoint();
        QVERIFY(visibleSceneRect(dropArea).contains(dropPosition));
        QTest::mouseMove(host.window(),dropPosition,100);
        QVERIFY2(dropArea->property("containsDrag").toBool(),"target DropArea did not receive the active card drag");
        QTest::mouseRelease(host.window(),Qt::LeftButton,Qt::NoModifier,dropPosition);

        QTRY_COMPARE(targetSession->model()->rowCount(),1);
        QCOMPARE(dropArea->property("keys").toStringList(),QStringList{QStringLiteral("mpaste-card")});
        QCOMPARE(history.model()->rowCount(),1);
        auto sourceAfter=history.resolve(source.getName());
        QCOMPARE(sourceAfter.getText(),source.getText());
        sourceAfter.ensureMimeDataLoaded();
        QVERIFY(sourceAfter.getMimeData());
        QCOMPARE(sourceAfter.getMimeData()->data("application/x-p02"),QByteArray("original-mime"));
        const auto assigned=targetSession->resolve(source.getName());
        QCOMPARE(assigned.getText(),source.getText());
        QVERIFY(assigned.getMimeData());
        QCOMPARE(assigned.getMimeData()->data("application/x-p02"),QByteArray("original-mime"));
        const QString persistedPath=targetSession->service()->filePathForName(source.getName());
        QTRY_VERIFY(QFileInfo::exists(persistedPath));
        auto persisted=targetSession->service()->loadItemLight(persistedPath,true);
        persisted.ensureMimeDataLoaded();
        QCOMPARE(persisted.getText(),source.getText());
        QCOMPARE(persisted.getMimeData()->data("application/x-p02"),QByteArray("original-mime"));
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPanelReordersCardsAndPersistsCustomBoardOrder() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString metadataPath=QDir(temporary.path()).filePath("pinboards.json");
        const QString boardId=QUuid::createUuid().toString(QUuid::WithoutBraces).toLower();
        const QString firstId=QStringLiteral("p07g-first-")+QUuid::createUuid().toString(QUuid::Id128);
        const QString secondId=QStringLiteral("p07g-second-")+QUuid::createUuid().toString(QUuid::Id128);
        const QuickBoardMetadata board{boardId,QStringLiteral("拖排测试"),QStringLiteral("#518FC8"),false,
            {QStringLiteral("stale-item-id"),secondId}};
        QuickBoardMetadataStore metadataStore(metadataPath);
        QString error;
        QVERIFY2(metadataStore.save({board},&error),qPrintable(error));

        ClipboardBoardSession history("Clipboard"),favorites("Stared");
        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites}},&history,&favorites);
        auto *session=application.createBoardSession(boardId); QVERIFY(session);
        const auto first=sample(firstId,QStringLiteral("第一个条目保留原始内容"));
        const auto second=sample(secondId,QStringLiteral("第二个条目保留原始内容"));
        session->service()->saveItemQuiet(first);
        session->service()->saveItemQuiet(second);
        const QString firstPath=session->service()->filePathForName(firstId);
        const QString secondPath=session->service()->filePathForName(secondId);
        QTRY_VERIFY(QFileInfo::exists(firstPath));
        QTRY_VERIFY(QFileInfo::exists(secondPath));
        QVERIFY(session->appendLoaded(first));
        QVERIFY(session->appendLoaded(second));
        QCOMPARE(session->itemNamesInOrder(),QStringList({firstId,secondId}));

        QuickPanelHost host(&application,nullptr,metadataPath);
        QCOMPARE(session->itemNamesInOrder(),QStringList({secondId,firstId}));
        QVERIFY2(host.initialize(&error),qPrintable(error));
        host.selectBoard(boardId);
        host.showPanel();
        host.window()->resize(1200,420);

        const auto dragCardToCard=[&](const QString &sourceId,const QString &targetId,bool before,QString *failure) {
            auto *sourceArea=visualItem(host.window()->contentItem(),"cardReorderDropArea:"+sourceId);
            auto *targetArea=visualItem(host.window()->contentItem(),"cardReorderDropArea:"+targetId);
            if(!sourceArea || !targetArea) {
                *failure=QStringLiteral("card reorder DropArea was not created");
                return false;
            }
            auto *sourceCard=sourceArea->parentItem();
            auto *targetCard=targetArea->parentItem();
            auto *dragHandler=sourceCard ? sourceCard->findChild<QObject*>("cardDragHandler") : nullptr;
            if(!sourceCard || !targetCard || !dragHandler) {
                *failure=QStringLiteral("source card drag handler was not available");
                return false;
            }
            const QRectF sourceRect=visibleSceneRect(sourceCard);
            const QPoint start=(sourceRect.topLeft()+QPointF(30,24)).toPoint();
            QTest::mousePress(host.window(),Qt::LeftButton,Qt::NoModifier,start);
            QTest::mouseMove(host.window(),start+QPoint(20,0),100);
            if(!dragHandler->property("active").toBool()) {
                QTest::mouseRelease(host.window(),Qt::LeftButton,Qt::NoModifier,start+QPoint(20,0));
                *failure=QStringLiteral("card DragHandler did not activate");
                return false;
            }
            const QRectF targetRect=visibleSceneRect(targetCard);
            const qreal targetX=targetRect.left()+targetRect.width()*(before ? 0.25 : 0.75);
            const QPoint dropPosition=QPointF(targetX,targetRect.center().y()).toPoint();
            QTest::mouseMove(host.window(),dropPosition,100);
            if(!targetArea->property("containsDrag").toBool()) {
                QTest::mouseRelease(host.window(),Qt::LeftButton,Qt::NoModifier,dropPosition);
                *failure=QStringLiteral("target card did not receive the active drag");
                return false;
            }
            QTest::mouseRelease(host.window(),Qt::LeftButton,Qt::NoModifier,dropPosition);
            return true;
        };

        const auto readFileBytes=[](const QString &path) {
            QFile file(path);
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
        };
        const QByteArray firstPayloadBefore=readFileBytes(firstPath);
        const QByteArray secondPayloadBefore=readFileBytes(secondPath);
        QVERIFY(!firstPayloadBefore.isEmpty());
        QVERIFY(!secondPayloadBefore.isEmpty());

        QString dragFailure;
        QVERIFY2(dragCardToCard(firstId,secondId,true,&dragFailure),qPrintable(dragFailure));
        const QStringList firstReorder{firstId,secondId};
        QTRY_COMPARE(session->itemNamesInOrder(),firstReorder);
        QVERIFY2(dragCardToCard(firstId,secondId,false,&dragFailure),qPrintable(dragFailure));
        const QStringList storedOrder{secondId,firstId};
        QTRY_COMPARE(session->itemNamesInOrder(),storedOrder);

        QList<QuickBoardMetadata> savedBoards;
        QVERIFY2(metadataStore.load(&savedBoards,&error),qPrintable(error));
        QCOMPARE(savedBoards.size(),1);
        QCOMPARE(savedBoards.first().itemOrder,storedOrder);
        QCOMPARE(readFileBytes(firstPath),firstPayloadBefore);
        QCOMPARE(readFileBytes(secondPath),secondPayloadBefore);
        QCOMPARE(session->resolve(firstId).getText(),first.getText());
        QCOMPARE(session->resolve(secondId).getText(),second.getText());

        QVERIFY(!host.moveItemWithinBoard(boardId,firstId,QStringLiteral("unknown-item"),true));
        QVERIFY(!host.moveItemWithinBoard(boardId,firstId,firstId,true));
        QCOMPARE(session->itemNamesInOrder(),storedOrder);

        const QString preservedPath=QDir(temporary.path()).filePath("pinboards.preserved.json");
        const QByteArray metadataBeforeFailure=readFileBytes(metadataPath);
        QVERIFY(QFile::rename(metadataPath,preservedPath));
        QVERIFY(QDir().mkdir(metadataPath));
        QVERIFY(!host.moveItemWithinBoard(boardId,firstId,secondId,true));
        QCOMPARE(session->itemNamesInOrder(),storedOrder);
        QCOMPARE(readFileBytes(preservedPath),metadataBeforeFailure);
        QVERIFY(QDir().rmdir(metadataPath));
        QVERIFY(QFile::rename(preservedPath,metadataPath));

        QSignalSpy loadCompleted(session->service(),&ClipboardBoardService::deferredLoadCompleted);
        session->loadFromSaveDirDeferred();
        QTRY_COMPARE(loadCompleted.count(),1);
        QCOMPARE(session->model()->rowCount(),2);
        QCOMPARE(session->itemNamesInOrder(),storedOrder);
        QVERIFY2(metadataStore.load(&savedBoards,&error),qPrintable(error));
        QCOMPARE(savedBoards.first().itemOrder,storedOrder);
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::toolbarNavigationPreservesOpaqueBoardIds() {
        ClipboardBoardSession history("P02b-history"),favorites("P02b-favorites"),custom("P02b-custom");
        const QString opaque=QStringLiteral("项目/甲：一个需要省略但不能截断命令的长名称");
        QVERIFY(history.appendLoaded(sample("history-item","history body")));
        QVERIFY(favorites.appendLoaded(sample("favorite-item","favorite body")));
        QVERIFY(custom.appendLoaded(sample("custom-item","custom body")));
        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites},{opaque,&custom}},&history,&favorites);
        QuickPanelHost host(&application);
        const auto entries=host.property("navigationBoards").toList();
        QCOMPARE(entries.size(),3);
        QCOMPARE(entries.at(0).toMap().value("boardId").toString(),QString("Clipboard"));
        QCOMPARE(entries.at(0).toMap().value("title").toString(),QStringLiteral("剪贴板"));
        QCOMPARE(entries.at(0).toMap().value("kind").toString(),QString("history"));
        QCOMPARE(entries.at(1).toMap().value("boardId").toString(),QString("Stared"));
        QCOMPARE(entries.at(1).toMap().value("title").toString(),QStringLiteral("收藏"));
        QCOMPARE(entries.at(1).toMap().value("kind").toString(),QString("favorites"));
        QCOMPARE(entries.at(2).toMap().value("title").toString(),opaque);
        QCOMPARE(entries.at(2).toMap().value("kind").toString(),QString("board"));
        QString error; QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel();
        QQuickItem *button=nullptr;
        QTRY_VERIFY((button=visualItem(host.window()->contentItem(),"boardButton:Stared")));
        clickQuickItem(host.window(),button);
        QTRY_COMPARE(host.selectedBoard(),QString("Stared"));
        QVERIFY(button->property("checked").toBool());
        QCOMPARE(host.displayModel()->index(0,0).data(ClipboardQuickModel::PreviewTextRole).toString(),QString("favorite body"));
        host.selectBoard(opaque);
        QTRY_VERIFY((button=visualItem(host.window()->contentItem(),"boardButton:"+opaque)));
        QTRY_VERIFY(visibleSceneRect(button).width()>20);
        QVERIFY(button->property("checked").toBool());
        host.selectBoard("Clipboard");
        QTRY_VERIFY(!button->property("checked").toBool());
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::toolbarSearchEntryExpandsClearsAndRetainsFocus() {
        ClipboardBoardSession history("P02b-search"),favorites("P02b-search-favorites");
        QVERIFY(history.appendLoaded(sample("needle","needle body")));
        QVERIFY(history.appendLoaded(sample("other",QStringLiteral("中文条目"))));
        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites}},&history,&favorites);
        QuickPanelHost host(&application); QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel();
        auto *toolbar=visualItem(host.window()->contentItem(),"panelToolbar"); QVERIFY(toolbar);
        auto *search=visualItem(host.window()->contentItem(),"searchField"); QVERIFY(search);
        QTRY_VERIFY(search->hasActiveFocus());
        QVERIFY(!toolbar->property("searchExpanded").toBool());
        for(const auto key:{Qt::Key_N,Qt::Key_E,Qt::Key_E,Qt::Key_D,Qt::Key_L,Qt::Key_E})
            QTest::keyClick(host.window(),key);
        QTRY_COMPARE(host.filterText(),QString("needle"));
        QVERIFY(toolbar->property("searchExpanded").toBool());
        QCOMPARE(host.displayModel()->rowCount(),1);
        auto *clear=visualItem(host.window()->contentItem(),"clearSearchButton"); QVERIFY(clear);
        QTRY_VERIFY(visibleSceneRect(clear).width()>10);
        clickQuickItem(host.window(),clear);
        QTRY_COMPARE(host.filterText(),QString());
        QTRY_VERIFY(!toolbar->property("searchExpanded").toBool());
        QCOMPARE(host.displayModel()->rowCount(),2);
        QTRY_VERIFY(search->hasActiveFocus());
        QInputMethodEvent composing(QStringLiteral("中"),{}); QCoreApplication::sendEvent(search,&composing);
        QVERIFY(search->property("inputMethodComposing").toBool());
        QVERIFY(toolbar->property("searchExpanded").toBool());
        QCOMPARE(host.filterText(),QString());
        QSignalSpy failed(&application,&ClipboardApplication::publicationFailed);
        QTest::keyClick(host.window(),Qt::Key_Return); QCOMPARE(failed.count(),0);
        QInputMethodEvent commit; commit.setCommitString(QStringLiteral("中文")); QCoreApplication::sendEvent(search,&commit);
        QTRY_COMPARE(host.filterText(),QStringLiteral("中文"));
        clickQuickItem(host.window(),clear);
        QTRY_COMPARE(host.filterText(),QString());
        QTRY_VERIFY(!toolbar->property("searchExpanded").toBool());
        auto *favorite=visualItem(host.window()->contentItem(),"boardButton:Stared"); QVERIFY(favorite);
        clickQuickItem(host.window(),favorite);
        QTRY_COMPARE(host.selectedBoard(),QString("Stared"));
        QTRY_VERIFY(search->hasActiveFocus());
        favorite->forceActiveFocus();
        QTest::keyClick(host.window(),Qt::Key_F,Qt::ControlModifier);
        QTRY_VERIFY(search->hasActiveFocus());
        QVERIFY(toolbar->property("searchExpanded").toBool());
        for (const auto key : {Qt::Key_I,Qt::Key_M,Qt::Key_A,Qt::Key_G,Qt::Key_E})
            QTest::keyClick(host.window(),key);
        QTRY_COMPARE(host.filterText(),QStringLiteral("image"));
        QCOMPARE(host.searchType(),int(All));
        auto *suggestion = visualItem(host.window()->contentItem(),"searchFilterSuggestion");
        QVERIFY(suggestion);
        QTRY_VERIFY(visibleSceneRect(suggestion).width() > 10);
        clickQuickItem(host.window(),suggestion);
        QTRY_COMPARE(host.searchType(),int(Image));
        QTRY_COMPARE(host.filterText(),QString());
        QTRY_VERIFY(search->hasActiveFocus());
        QTest::keyClick(host.window(),Qt::Key_N);
        QTRY_COMPARE(host.filterText(),QStringLiteral("n"));
        QTest::keyClick(host.window(),Qt::Key_Escape);
        QTRY_COMPARE(host.filterText(),QString());
        QCOMPARE(host.searchType(),int(Image));
        QVERIFY(host.presentationVisible());
        QVERIFY(search->hasActiveFocus());
        QTest::keyClick(host.window(),Qt::Key_Escape);
        QTRY_VERIFY(!host.window()->isVisible());
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickNarrowSearchFiltersRemainReadableAndKeyboardReachable() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        auto *settings = MPasteSettings::getInst();
        const auto previousTheme = settings->getThemeMode();
        const auto restoreTheme = qScopeGuard([&] { settings->setThemeMode(previousTheme); });
        settings->setThemeMode(MPasteSettings::ThemeLight);
        ClipboardBoardSession history("P03e-narrow-filters");
        const auto now = QDateTime::currentDateTime();
        int index = 0;
        for (const QString &text : {QStringLiteral("Synthetic ScopeA note"),
                QStringLiteral("Synthetic ScopeB note"), QStringLiteral("https://example.com/probe")}) {
            auto item = sample(QStringLiteral("narrow-filter-%1").arg(index), text);
            item.setSourceApp(index == 1 ? QStringLiteral("ScopeB") : QStringLiteral("ScopeA"));
            item.setTime(now);
            if (index == 0) item.setAlias(QStringLiteral("aliasunique"));
            QVERIFY(history.appendLoaded(item));
            ++index;
        }
        ClipboardApplication application({{"Clipboard", &history}}, &history, nullptr);
        QuickPanelHost host(&application);
        const auto hideOnExit = qScopeGuard([&] { host.hidePanel(); });
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        auto *window = host.window();
        QVERIFY(window);
        host.showPanel();
        QTRY_VERIFY(window->isVisible());
        QVERIFY(QQmlProperty(window, "motionEnabled").write(false));
        QCoreApplication::processEvents();
        window->resize(QSize(268, 168));
        auto *surface = visualItem(window->contentItem(), "panelSurface");
        auto *search = visualItem(window->contentItem(), "searchField");
        auto *toggle = visualItem(window->contentItem(), "searchFiltersToggle");
        auto *filters = visualItem(window->contentItem(), "searchFilters");
        auto *tokenViewport = visualItem(filters, "searchFilterTokens");
        auto *clearSearch = visualItem(window->contentItem(), "clearSearchButton");
        auto *cards = visualItem(window->contentItem(), "clipList");
        QVERIFY(surface && search && toggle && filters && tokenViewport && clearSearch && cards);
        auto *popup = filters->property("popup").value<QObject *>();
        QVERIFY(popup);
        QCOMPARE(popup->objectName(), QStringLiteral("searchFilterPopup"));
        auto *options = qobject_cast<QQuickItem *>(popup->property("contentItem").value<QObject *>());
        auto *popupBackground = qobject_cast<QQuickItem *>(popup->property("background").value<QObject *>());
        QVERIFY(options && popupBackground);
        QCOMPARE(options->objectName(), QStringLiteral("searchFilterOptions"));
        QTRY_COMPARE(surface->width(), 268.0-2*expectedQuickPanelSurfaceInset());
        QTRY_VERIFY(search->isVisible() && !visibleSceneRect(search).isEmpty());
        clickQuickItem(window, search);
        QTRY_VERIFY(toggle->isVisible() && !visibleSceneRect(toggle).isEmpty());
        QTRY_VERIFY(cards->height() >= 24.0);
        QQuickItem *card = nullptr;
        QTRY_VERIFY((card = cards->property("currentItem").value<QQuickItem *>()));
        QTRY_VERIFY(card->height() >= 24.0);
        QCOMPARE(host.displayModel()->rowCount(), 3);

        const auto fullyVisible = [](QQuickItem *item) {
            return visibleSceneRect(item).contains(item->mapRectToScene(
                QRectF(0, 0, item->width(), item->height())).adjusted(1, 1, -1, -1));
        };
        const auto readable = [](QQuickItem *content) {
            return content->width() > 0 && content->height() > 0
                && content->property("truncated").isValid()
                && !content->property("truncated").toBool();
        };
        const auto rectJson = [](const QRectF &rect) {
            return QJsonArray{rect.x(), rect.y(), rect.width(), rect.height()};
        };
        const auto geometry = [&](QQuickItem *item) {
            return QJsonObject{{"width", item->width()}, {"height", item->height()},
                {"visible", item->isVisible()},
                {"sceneRect", rectJson(item->mapRectToScene(QRectF(0, 0, item->width(), item->height())))},
                {"visibleRect", rectJson(visibleSceneRect(item))}};
        };
        const auto queryWidth = [&] {
            return search->width() - search->property("leftPadding").toDouble()
                - search->property("rightPadding").toDouble();
        };
        const auto popupWithinPanel = [&] {
            const auto popupRect = popupBackground->mapRectToScene(QRectF(
                0, 0, popupBackground->width(), popupBackground->height()));
            return popupRect.width() > 0 && popupRect.height() > 0
                && visibleSceneRect(surface).contains(popupRect.adjusted(1, 1, -1, -1))
                && fullyVisible(popupBackground);
        };
        const auto openWithKeyboard = [&] {
            toggle->forceActiveFocus(Qt::TabFocusReason);
            QTest::keyClick(window, Qt::Key_Space);
        };
        const auto activateOption = [&](const QString &action, const QVariant &value = QVariant()) {
            const auto model = filters->property("optionModel").value<QJSValue>();
            int targetIndex = -1;
            for (int row = 0; row < model.property("length").toInt(); ++row) {
                const auto option = model.property(quint32(row));
                if (option.property("action").toString() == action
                        && (!value.isValid() || option.property("value").toVariant().toString() == value.toString())) {
                    targetIndex = row;
                    break;
                }
            }
            if (targetIndex < 0) return false;
            const int currentIndex = options->property("currentIndex").toInt();
            const auto direction = targetIndex < currentIndex ? Qt::Key_Up : Qt::Key_Down;
            for (int step = 0; step < qAbs(targetIndex - currentIndex); ++step)
                QTest::keyClick(window, direction);
            if (options->property("currentIndex").toInt() != targetIndex) return false;
            QTest::keyClick(window, Qt::Key_Return);
            return true;
        };
        QList<QQuickItem *> chips;
        for (const char *name : {"searchTypeFilter", "searchSourceFilter", "searchPeriodFilter"}) {
            auto *chip = visualItem(filters, QString::fromLatin1(name));
            QVERIFY(chip);
            QVERIFY(!chip->isVisible());
            chips.append(chip);
        }

        const qreal closedCardsHeight = cards->height();
        openWithKeyboard();
        QTRY_VERIFY(popup->property("visible").toBool() && options->hasActiveFocus());
        QTRY_VERIFY(popupWithinPanel());
        QCOMPARE(cards->height(), closedCardsHeight);
        QVERIFY(activateOption(QStringLiteral("typePage")));
        QTRY_COMPARE(filters->property("popupPage").toString(), QStringLiteral("type"));
        QTRY_COMPARE(options->property("currentIndex").toInt(), 1);
        QVERIFY(activateOption(QStringLiteral("type"), int(Text)));
        QTRY_VERIFY(!popup->property("visible").toBool());
        QTRY_COMPARE(host.searchType(), int(Text));
        QTRY_COMPARE(host.displayModel()->rowCount(), 2);

        openWithKeyboard();
        QTRY_VERIFY(popup->property("visible").toBool() && options->hasActiveFocus());
        QTRY_COMPARE(options->property("currentIndex").toInt(), 0);
        QVERIFY(activateOption(QStringLiteral("sourcePage")));
        QTRY_COMPARE(filters->property("popupPage").toString(), QStringLiteral("source"));
        QTRY_COMPARE(options->property("currentIndex").toInt(), 1);
        QVERIFY(activateOption(QStringLiteral("source"), QStringLiteral("ScopeA")));
        QTRY_VERIFY(!popup->property("visible").toBool());
        QTRY_COMPARE(host.searchSourceApp(), QStringLiteral("ScopeA"));
        QTRY_COMPARE(host.displayModel()->rowCount(), 1);

        openWithKeyboard();
        QTRY_VERIFY(popup->property("visible").toBool() && options->hasActiveFocus());
        QTRY_COMPARE(options->property("currentIndex").toInt(), 0);
        QVERIFY(activateOption(QStringLiteral("period"), int(QuickBoardSearchFilter::Today)));
        QTRY_VERIFY(!popup->property("visible").toBool());
        QTRY_COMPARE(host.searchPeriod(), int(QuickBoardSearchFilter::Today));
        QTRY_COMPARE(host.displayModel()->rowCount(), 1);
        QCOMPARE(host.resultItemId(0), QStringLiteral("narrow-filter-0"));
        QTRY_VERIFY(host.searchFiltersActive());

        const QString artifacts = QDir(RuntimeProfile::rootDir()).filePath("artifacts");
        QVERIFY(QDir().mkpath(artifacts));
        QJsonArray layouts;
        for (const auto theme : {MPasteSettings::ThemeLight, MPasteSettings::ThemeDark}) {
            settings->setThemeMode(theme);
            const bool dark = theme == MPasteSettings::ThemeDark;
            QTRY_COMPARE(host.dark(), dark);
            for (const auto &size : {QSize(1440, 360), QSize(268, 168)}) {
                window->resize(size);
                QTRY_COMPARE(window->size(), size);
                QTRY_VERIFY(queryWidth() >= 20.0);
                QTRY_VERIFY(fullyVisible(toggle));
                const auto searchRect = search->mapRectToScene(QRectF(0, 0, search->width(), search->height()));
                QVERIFY(searchRect.contains(toggle->mapRectToScene(
                    QRectF(0, 0, toggle->width(), toggle->height())).adjusted(1, 1, -1, -1)));
                QJsonArray visibleChips;
                for (auto *chip : chips) {
                    auto *content = qobject_cast<QQuickItem *>(chip->property("contentItem").value<QObject *>());
                    QVERIFY(content);
                    if (size.width() > 268) QTRY_VERIFY(chip->isVisible() && fullyVisible(chip) && readable(content));
                    QJsonObject chipState = geometry(chip);
                    chipState.insert("name", chip->objectName());
                    chipState.insert("text", chip->property("text").toString());
                    visibleChips.append(chipState);
                }
                if (size.width() <= 268) {
                    search->forceActiveFocus(Qt::TabFocusReason);
                    QTRY_VERIFY(search->hasActiveFocus());
                    for (auto *chip : chips) {
                        QTest::keyClick(window, Qt::Key_Tab);
                        QTRY_VERIFY2(chip->hasActiveFocus(), qPrintable(QString("Tab did not reach %1")
                            .arg(chip->objectName())));
                        QTRY_VERIFY2(fullyVisible(chip), qPrintable(QString("%1 remained clipped after focus: x=%2 width=%3 viewport=%4 contentX=%5 rect=(%6,%7,%8,%9) visible=(%10,%11,%12,%13)")
                            .arg(chip->objectName()).arg(chip->x()).arg(chip->width()).arg(tokenViewport->width())
                            .arg(tokenViewport->property("contentX").toReal())
                            .arg(chip->mapRectToScene(QRectF(0, 0, chip->width(), chip->height())).x())
                            .arg(chip->mapRectToScene(QRectF(0, 0, chip->width(), chip->height())).y())
                            .arg(chip->width()).arg(chip->height()).arg(visibleSceneRect(chip).x())
                            .arg(visibleSceneRect(chip).y()).arg(visibleSceneRect(chip).width())
                            .arg(visibleSceneRect(chip).height())));
                    }
                }
                const QString captureBase = artifacts + QStringLiteral("/p04au-%1-%2-search-filters")
                    .arg(dark ? QStringLiteral("dark") : QStringLiteral("light"),
                         size.width() > 268 ? QStringLiteral("wide") : QStringLiteral("narrow"));
                QTest::qWait(40);
                QVERIFY(window->grabWindow().save(captureBase + QStringLiteral(".png")));
                const qreal cardsHeight = cards->height();
                openWithKeyboard();
                QTRY_VERIFY(popup->property("visible").toBool() && options->hasActiveFocus());
                QTRY_VERIFY(popupWithinPanel());
                QCOMPARE(cards->height(), cardsHeight);
                QTest::qWait(40);
                QVERIFY(window->grabWindow().save(captureBase + QStringLiteral("-popup.png")));
                layouts.append(QJsonObject{{"dark", dark}, {"window", rectJson(QRectF(QPointF(), size))},
                    {"queryWidth", queryWidth()}, {"chips", visibleChips}, {"cardsHeight", cardsHeight},
                    {"popup", geometry(popupBackground)}, {"screenshot", captureBase + QStringLiteral(".png")}});
                QTest::keyClick(window, Qt::Key_Escape);
                QTRY_VERIFY(!popup->property("visible").toBool());
                QTRY_VERIFY(toggle->hasActiveFocus());
                QVERIFY(window->isVisible());
            }
        }
        const QJsonObject report{{"contract", "quickNarrowSearchFiltersRemainReadableAndKeyboardReachable"},
            {"layouts", layouts}};
        qInfo().noquote() << QJsonDocument(report).toJson(QJsonDocument::Compact);

        search->forceActiveFocus(Qt::TabFocusReason);
        for (const auto key : {Qt::Key_N, Qt::Key_O, Qt::Key_T, Qt::Key_E}) QTest::keyClick(window, key);
        QTRY_COMPARE(host.filterText(), QStringLiteral("note"));
        QTRY_VERIFY(queryWidth() >= 20.0);
        QTRY_VERIFY(clearSearch->isVisible() && fullyVisible(clearSearch));
        QVERIFY(!clearSearch->mapRectToScene(QRectF(0, 0, clearSearch->width(), clearSearch->height()))
            .intersects(toggle->mapRectToScene(QRectF(0, 0, toggle->width(), toggle->height()))));
        clickQuickItem(window, clearSearch);
        QTRY_COMPARE(host.filterText(), QString());
        QCOMPARE(host.searchType(), int(Text));
        QCOMPARE(host.searchSourceApp(), QStringLiteral("ScopeA"));
        QCOMPARE(host.searchPeriod(), int(QuickBoardSearchFilter::Today));
        QCOMPARE(host.displayModel()->rowCount(), 1);
        QTRY_VERIFY(search->hasActiveFocus());
        QInputMethodEvent composing(QStringLiteral("中"), {});
        QCoreApplication::sendEvent(search, &composing);
        QVERIFY(search->property("inputMethodComposing").toBool());
        QCOMPARE(host.filterText(), QString());
        QSignalSpy publicationFailed(&application, &ClipboardApplication::publicationFailed);
        QTest::keyClick(window, Qt::Key_Return);
        QCOMPARE(publicationFailed.count(), 0);
        QCOMPARE(host.filterText(), QString());
        QVERIFY(window->isVisible());
        QInputMethodEvent cancelComposition;
        QCoreApplication::sendEvent(search, &cancelComposition);
        QTRY_VERIFY(!search->property("inputMethodComposing").toBool());

        openWithKeyboard();
        QTRY_VERIFY(popup->property("visible").toBool() && options->hasActiveFocus());
        QTRY_COMPARE(options->property("currentIndex").toInt(), 1);
        QVERIFY(activateOption(QStringLiteral("clearFilters")));
        QTRY_VERIFY(!popup->property("visible").toBool());
        QTRY_COMPARE(host.searchType(), int(All));
        QTRY_COMPARE(host.searchSourceApp(), QString());
        QTRY_COMPARE(host.searchPeriod(), int(QuickBoardSearchFilter::AnyTime));
        QTRY_VERIFY(!host.searchFiltersActive());
        QTRY_COMPARE(host.displayModel()->rowCount(), 3);
        for (auto *chip : chips) QTRY_VERIFY(!chip->isVisible());
        QTRY_VERIFY(cards->height() >= 24.0);
        const QSize originalSize=window->size();
        for(const int height:{240,260,280}) {
            window->resize(QSize(800,height));
            QTRY_COMPARE(window->size(),QSize(800,height));
            QTRY_VERIFY(cards->height()>=64.0);
            cards->setProperty("currentIndex",0);
            QTRY_VERIFY((card=cards->property("currentItem").value<QQuickItem*>()));
            QTRY_COMPARE(card->property("stableId").toString(),QStringLiteral("narrow-filter-0"));
            auto *header=visualItem(card,"cardDragHandle"); QVERIFY(header);
            auto *type=visualItem(card,"cardType"); QVERIFY(type);
            auto *time=visualItem(card,"cardTime"); QVERIFY(time);
            auto *body=visualItem(card,"cardText"); QVERIFY(body);
            QTRY_VERIFY(header->isVisible() && fullyVisible(header));
            QTRY_VERIFY(type->isVisible() && fullyVisible(type));
            QTRY_VERIFY(time->isVisible() && fullyVisible(time) && !time->property("truncated").toBool());
            QTRY_VERIFY(body->isVisible() && visibleSceneRect(body).width()>0
                && visibleSceneRect(body).height()>=12.0);
        }
        window->resize(originalSize);
        QTRY_COMPARE(window->size(),originalSize);
        QTRY_VERIFY(cards->height()>=24.0);
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::toolbarControlsRemainReachableAtNarrowSizes() {
        ClipboardBoardSession history("P02b-narrow"),favorites("P02b-narrow-favorites"),custom("P02b-narrow-custom");
        const QString opaque=QStringLiteral("可滚动分组");
        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites},{opaque,&custom}},&history,&favorites);
        QuickPanelHost host(&application); QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel(); QCoreApplication::processEvents();
        auto *toolbar=visualItem(host.window()->contentItem(),"panelToolbar"); QVERIFY(toolbar);
        auto *nav=visualItem(toolbar,"boardNavigation"); QVERIFY(nav);
        auto *search=visualItem(toolbar,"searchField"); QVERIFY(search);
        auto *plus=visualItem(toolbar,"createBoardButton"); QVERIFY(plus);
        QVERIFY(!visualItem(toolbar,"pasteStackButton"));
        QVERIFY(!visualItem(toolbar,"createTextItemButton"));
        auto *contentRow=search->parentItem(); QVERIFY(contentRow);
        const auto fullyVisible=[](QQuickItem *item) { return visibleSceneRect(item).contains(item->mapRectToScene(QRectF(0,0,item->width(),item->height())).adjusted(1,1,-1,-1)); };
        const auto toolbarLayoutMatches=[&]() {
            const auto rowX=contentRow->mapToItem(toolbar,QPointF()).x();
            const auto searchX=search->mapToItem(toolbar,QPointF()).x();
            const auto navigationX=nav->mapToItem(toolbar,QPointF()).x();
            const auto hideX=plus->mapToItem(toolbar,QPointF()).x();
            const auto hideRight=plus->mapToItem(toolbar,QPointF(plus->width(),0)).x();
            return qAbs(rowX+contentRow->width()/2-toolbar->width()/2)<1.0
                && qAbs(searchX-rowX)<1.0
                && navigationX>=searchX+search->width()-1.0
                && hideX>=navigationX+nav->width()-1.0
                && qAbs(hideRight-(rowX+contentRow->width()))<1.0
                && nav->width()<=toolbar->property("availableNavigationWidth").toReal()+1.0;
        };
        for(const auto size:{QSize(1440,360),QSize(800,360),QSize(300,200),QSize(268,168)}) {
            host.window()->resize(size);
            auto *surface=visualItem(host.window()->contentItem(),"panelSurface"); QVERIFY(surface);
            QTRY_COMPARE(surface->width(),size.width()-2*expectedQuickPanelSurfaceInset());
            QTRY_VERIFY2_WITH_TIMEOUT(toolbarLayoutMatches(),
                qPrintable(QString("window=%1 toolbar=%2 row=%3@%4 searchX=%5 nav=%6/%7 hideRight=%8")
                    .arg(size.width()).arg(toolbar->width()).arg(contentRow->width()).arg(contentRow->mapToItem(toolbar,QPointF()).x())
                    .arg(search->mapToItem(toolbar,QPointF()).x())
                    .arg(nav->width()).arg(toolbar->property("availableNavigationWidth").toReal())
                    .arg(plus->mapToItem(toolbar,QPointF(plus->width(),0)).x())),1000);
            QTRY_VERIFY(fullyVisible(search)); QTRY_VERIFY(fullyVisible(plus));
            host.selectBoard(opaque);
            QQuickItem *selected=nullptr;
            QTRY_VERIFY((selected=visualItem(toolbar,"boardButton:"+opaque)));
            QTRY_VERIFY(fullyVisible(selected));
            QVERIFY(selected->property("checked").toBool());
            if(size.width()<=300) {
                host.selectBoard("Clipboard");
                // Let the queued selected-board reveal finish before delivering
                // the next user gesture, even if Clipboard was already visible.
                QCoreApplication::processEvents();
                QTRY_VERIFY(!nav->property("moving").toBool());
                QTRY_VERIFY(fullyVisible(visualItem(toolbar,"boardButton:Clipboard")));
                for(int attempt=0;attempt<8;++attempt) {
                    selected=visualItem(toolbar,"boardButton:"+opaque);
                    if(selected && fullyVisible(selected)) break;
                    wheelQuickItem(host.window(),nav,QPoint(-600,0));
                    QTRY_VERIFY2(!nav->property("moving").toBool(),
                        qPrintable(QString("window=%1 x=%2 content=%3 width=%4 flicking=%5 velocity=%6")
                            .arg(size.width()).arg(nav->property("contentX").toReal())
                            .arg(nav->property("contentWidth").toReal()).arg(nav->width())
                            .arg(nav->property("flicking").toBool()).arg(nav->property("horizontalVelocity").toReal())));
                }
                QTRY_VERIFY2((selected=visualItem(toolbar,"boardButton:"+opaque)) && fullyVisible(selected),
                    qPrintable(QString("window=%1, navigation width=%2 content=%3 x=%4")
                        .arg(size.width()).arg(nav->width()).arg(nav->property("contentWidth").toReal()).arg(nav->property("contentX").toReal())));
                clickQuickItem(host.window(),selected);
                QTRY_COMPARE(host.selectedBoard(),opaque);
                clickQuickItem(host.window(),search);
                QTRY_VERIFY(toolbar->property("searchExpanded").toBool());
                QTRY_VERIFY(toolbarLayoutMatches());
                QTRY_VERIFY(fullyVisible(search)); QTRY_VERIFY(fullyVisible(plus));
                QTRY_VERIFY(fullyVisible(selected));
            }
        }
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::toolbarContentStaysCenteredAndShowsFullBoardTitlesWhenSpaceAllows() {
        ClipboardBoardSession history("P02f2-centered-history"),custom("P02f2-centered-custom");
        const QString fullTitle=QStringLiteral("这是一个超过固定按钮宽度仍应完整显示的导航分组名称");
        ClipboardApplication application({{"Clipboard",&history},{fullTitle,&custom}},&history,nullptr);
        QuickPanelHost host(&application); QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel();
        host.window()->resize(QSize(1440,360)); host.selectBoard(fullTitle);
        auto *toolbar=visualItem(host.window()->contentItem(),"panelToolbar"); QVERIFY(toolbar);
        auto *search=visualItem(toolbar,"searchField"); QVERIFY(search);
        auto *plus=visualItem(toolbar,"createBoardButton"); QVERIFY(plus);
        QVERIFY(!visualItem(toolbar,"pasteStackButton"));
        QVERIFY(!visualItem(toolbar,"createTextItemButton"));
        auto *contentRow=search->parentItem(); QVERIFY(contentRow);
        QQuickItem *button=nullptr;
        QTRY_VERIFY((button=visualItem(toolbar,"boardButton:"+fullTitle)));
        auto *title=visualText(button,fullTitle); QVERIFY(title);
        QTRY_VERIFY_WITH_TIMEOUT(contentRow->width()<toolbar->width()-1,1000);
        const auto centered=[&]() {
            const auto left=search->mapToItem(toolbar,QPointF()).x();
            const auto right=plus->mapToItem(toolbar,QPointF(plus->width(),0)).x();
            return left>1 && right<toolbar->width()-1
                && qAbs((left+right)/2-toolbar->width()/2)<1;
        };
        QTRY_VERIFY2_WITH_TIMEOUT(centered(),qPrintable(QString("row=%1 toolbar=%2 search=%3 hideRight=%4")
            .arg(contentRow->width()).arg(toolbar->width()).arg(search->mapToItem(toolbar,QPointF()).x())
            .arg(plus->mapToItem(toolbar,QPointF(plus->width(),0)).x())),1000);
        QTRY_VERIFY2_WITH_TIMEOUT(title->property("contentWidth").toReal()<=title->width()+1,
            qPrintable(QString("title width=%1 content=%2 button=%3")
                .arg(title->width()).arg(title->property("contentWidth").toReal()).arg(button->width())),1000);
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::toolbarSelectedBoardTitlesStayReadableInCompactSearchLayout() {
        ClipboardBoardSession history("P02f3-compact-history"),favorites("P02f3-compact-favorites");
        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites}},&history,&favorites);
        QuickPanelHost host(&application); QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel();
        QCoreApplication::processEvents();
        host.window()->resize(QSize(426,200));
        auto *toolbar=visualItem(host.window()->contentItem(),"panelToolbar"); QVERIFY(toolbar);
        QTRY_COMPARE(host.window()->width(),426);
        const qreal compactMargins=2*(expectedQuickPanelSurfaceInset()+10.0);
        QTRY_COMPARE(toolbar->width(),426.0-compactMargins);
        auto *search=visualItem(toolbar,"searchField"); QVERIFY(search);
        auto *plus=visualItem(toolbar,"createBoardButton"); QVERIFY(plus);
        QVERIFY(!visualItem(toolbar,"pasteStackButton"));
        QVERIFY(!visualItem(toolbar,"createTextItemButton"));
        auto *navigation=visualItem(toolbar,"boardNavigation"); QVERIFY(navigation);
        auto *row=search->parentItem(); QVERIFY(row);
        const QString artifacts=QDir(RuntimeProfile::rootDir()).filePath("artifacts");
        QVERIFY(QDir().mkpath(artifacts));
        const auto fullyVisible=[](QQuickItem *item) {
            const auto rect=item->mapRectToScene(QRectF(0,0,item->width(),item->height())).adjusted(1,1,-1,-1);
            return visibleSceneRect(item).contains(rect);
        };
        const auto centered=[&]() {
            const auto left=search->mapToItem(toolbar,QPointF()).x();
            const auto right=plus->mapToItem(toolbar,QPointF(plus->width(),0)).x();
            return qAbs((left+right)/2-toolbar->width()/2)<1;
        };
        for(const auto &entry:{qMakePair(QStringLiteral("Clipboard"),QStringLiteral("剪贴板")),
                                qMakePair(QStringLiteral("Stared"),QStringLiteral("收藏"))}) {
            host.selectBoard(entry.first);
            QQuickItem *button=nullptr;
            QTRY_VERIFY((button=visualItem(toolbar,"boardButton:"+entry.first)));
            auto *title=visualText(button,entry.second); QVERIFY(title);
            QVERIFY(title->property("truncated").isValid());
            QTRY_VERIFY_WITH_TIMEOUT(button->property("checked").toBool(),1000);
            QTRY_VERIFY2_WITH_TIMEOUT(!title->property("truncated").toBool(),
                qPrintable(QString("wide board=%1 titleWidth=%2 contentWidth=%3 availableNavigation=%4")
                    .arg(entry.first).arg(title->width()).arg(title->property("contentWidth").toReal())
                    .arg(toolbar->property("availableNavigationWidth").toReal())),1000);
            QTRY_VERIFY2_WITH_TIMEOUT(fullyVisible(button),
                qPrintable(QString("board=%1 button=%2 navigation=%3 contentX=%4")
                    .arg(entry.first).arg(button->width()).arg(navigation->width())
                    .arg(navigation->property("contentX").toReal())),1000);
        }
        QVERIFY(host.window()->grabWindow().save(artifacts+"/p02f3-toolbar-wide-labels.png"));

        // Match the user's roughly 391 px desktop capture: the full window is
        // narrower than the earlier 426 px fixture, but search is still closed.
        host.window()->resize(QSize(395,200));
        QTRY_COMPARE(host.window()->width(),395);
        QTRY_COMPARE(toolbar->width(),395.0-compactMargins);
        QVERIFY(!toolbar->property("searchExpanded").toBool());
        for(const auto &entry:{qMakePair(QStringLiteral("Clipboard"),QStringLiteral("剪贴板")),
                                qMakePair(QStringLiteral("Stared"),QStringLiteral("收藏"))}) {
            host.selectBoard(entry.first);
            QQuickItem *button=nullptr;
            QTRY_VERIFY((button=visualItem(toolbar,"boardButton:"+entry.first)));
            auto *title=visualText(button,entry.second); QVERIFY(title);
            QTRY_VERIFY(button->property("checked").toBool());
            const auto details=QString("391px-like board=%1 toolbar=%2 button=%3 text=%4 implicit=%5 truncated=%6")
                .arg(entry.first).arg(toolbar->width()).arg(button->width()).arg(title->width())
                .arg(title->property("implicitWidth").toReal()).arg(title->property("truncated").toBool());
            QTRY_VERIFY2_WITH_TIMEOUT(!title->property("truncated").toBool(),qPrintable(details),1000);
            QTRY_VERIFY2_WITH_TIMEOUT(fullyVisible(button),qPrintable(details),1000);
        }
        QVERIFY(host.window()->grabWindow().save(artifacts+"/p02f3-toolbar-user-width.png"));

        host.window()->resize(QSize(240,200));
        QTRY_COMPARE(host.window()->width(),240);
        QTRY_COMPARE(toolbar->width(),240.0-compactMargins);
        toolbar->setProperty("searchRequested",true);
        QTRY_VERIFY(toolbar->property("searchExpanded").toBool());
        QTRY_VERIFY2_WITH_TIMEOUT(centered(),qPrintable(QString("compact row=%1 toolbar=%2 search=%3/%4 nav=%5/%6 plus=%7 stack=%8 hideRight=%9 expanded=%10")
            .arg(row->width()).arg(toolbar->width()).arg(search->mapToItem(toolbar,QPointF()).x())
            .arg(search->width()).arg(navigation->mapToItem(toolbar,QPointF()).x())
            .arg(navigation->width()).arg(plus->mapToItem(toolbar,QPointF()).x())
            .arg(plus->width()).arg(plus->mapToItem(toolbar,QPointF(plus->width(),0)).x())
            .arg(toolbar->property("searchExpanded").toBool())),1000);
        for(const auto &entry:{qMakePair(QStringLiteral("Clipboard"),QStringLiteral("剪贴板")),
                                qMakePair(QStringLiteral("Stared"),QStringLiteral("收藏"))}) {
            host.selectBoard(entry.first);
            QQuickItem *button=nullptr;
            QTRY_VERIFY((button=visualItem(toolbar,"boardButton:"+entry.first)));
            auto *title=visualText(button,entry.second); QVERIFY(title);
            QVERIFY(title->property("truncated").isValid());
            QTRY_VERIFY_WITH_TIMEOUT(button->property("checked").toBool(),1000);
            QTRY_VERIFY2_WITH_TIMEOUT(!title->property("truncated").toBool(),
                qPrintable(QString("compact board=%1 titleWidth=%2 contentWidth=%3 availableNavigation=%4")
                    .arg(entry.first).arg(title->width()).arg(title->property("contentWidth").toReal())
                    .arg(toolbar->property("availableNavigationWidth").toReal())
                    + QString(" implicit=%1 button=%2 search=%3 nav=%4")
                        .arg(title->property("implicitWidth").toReal()).arg(button->width())
                        .arg(search->width()).arg(navigation->width())
                    + QString(" selectedWidth=%1 selectedTitle=%2 contentWidth=%3")
                        .arg(toolbar->property("selectedBoardButtonWidth").toReal())
                        .arg(toolbar->property("selectedBoardTitle").toString())
                        .arg(navigation->property("contentWidth").toReal())),1000);
            QTRY_VERIFY2_WITH_TIMEOUT(fullyVisible(button),
                qPrintable(QString("compact board=%1 button=%2 navigation=%3 contentX=%4")
                    .arg(entry.first).arg(button->width()).arg(navigation->width())
                    .arg(navigation->property("contentX").toReal())),1000);
            QTRY_VERIFY(title->isVisible() && title->width()>=title->implicitWidth() && fullyVisible(title));
            QVERIFY(host.window()->grabWindow().save(artifacts+"/compact-search-"+entry.first+".png"));
        }
        QVERIFY(host.window()->grabWindow().save(artifacts+"/p02f3-toolbar-compact-search.png"));
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::toolbarOmitsShortcutFooterWhenNoStatusMessageExists() {
        ClipboardBoardSession history("P02f2-no-footer");
        QVERIFY(history.appendLoaded(sample("footer","body")));
        ClipboardApplication application({{"Clipboard",&history}},&history,nullptr);
        QuickPanelHost host(&application); QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel();
        auto *footer=visualItem(host.window()->contentItem(),"panelStatus"); QVERIFY(footer);
        QTRY_VERIFY(!footer->isVisible());
        QCOMPARE(footer->property("text").toString(),QString());
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::toolbarKeyboardFocusRevealsClippedBoardsWithoutSelecting() {
        ClipboardBoardSession history("P02b-tab"),favorites("P02b-tab-favorites"),custom("P02b-tab-custom");
        const QString opaque=QStringLiteral("键盘应可完整选择的很长自定义分组");
        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites},{opaque,&custom}},&history,&favorites);
        QSignalSpy publication(&application,&ClipboardApplication::publicationFailed);
        QuickPanelHost host(&application); QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel();
        QCoreApplication::processEvents();
        host.window()->resize(QSize(268,168));
        auto *surface=visualItem(host.window()->contentItem(),"panelSurface"); QVERIFY(surface);
        QTRY_COMPARE(surface->width(),268.0-2*expectedQuickPanelSurfaceInset());
        auto *toolbar=visualItem(host.window()->contentItem(),"panelToolbar"); QVERIFY(toolbar);
        auto *search=visualItem(toolbar,"searchField"); QVERIFY(search);
        auto focusSnapshot=[&]() {
            auto *navigation=visualItem(toolbar,"boardNavigation");
            auto *active=host.window()->activeFocusItem();
            QStringList delegates;
            for(const auto &id:QStringList{"Clipboard","Stared",opaque}) {
                auto *button=visualItem(toolbar,"boardButton:"+id);
                delegates.append(QStringLiteral("%1=%2/%3@%4")
                    .arg(id,button?QStringLiteral("present"):QStringLiteral("missing"),
                         button && button->hasActiveFocus()?QStringLiteral("focus"):QStringLiteral("blur"))
                    .arg(button?button->x():-1));
            }
            return QStringLiteral("active=%1 searchFocus=%2 nav=%3 count=%4 content=%5 measured=%6 x=%7 delegates=[%8]")
                .arg(active?active->objectName():QStringLiteral("<none>"),
                     search->hasActiveFocus()?QStringLiteral("yes"):QStringLiteral("no"))
                .arg(navigation?navigation->width():-1)
                .arg(navigation?navigation->property("count").toInt():-1)
                .arg(navigation?navigation->property("contentWidth").toReal():-1)
                .arg(navigation?navigation->property("measuredContentWidth").toReal():-1)
                .arg(navigation?navigation->property("contentX").toReal():-1)
                .arg(delegates.join(QStringLiteral(",")));
        };
        QTRY_VERIFY2(visibleSceneRect(search).width()>20,qPrintable(QString("search visible=%1 rect=%2,%3 %4x%5 window=%6x%7 toolbar=%8x%9 at %10,%11")
            .arg(search->isVisible()).arg(search->mapToScene(QPointF()).x()).arg(search->mapToScene(QPointF()).y())
            .arg(search->width()).arg(search->height()).arg(host.window()->width()).arg(host.window()->height())
            .arg(toolbar->width()).arg(toolbar->height()).arg(toolbar->x()).arg(toolbar->y())));
        clickQuickItem(host.window(),search);
        QTRY_VERIFY(toolbar->property("searchExpanded").toBool());
        QVERIFY2(search->hasActiveFocus(),qPrintable(QString("search did not receive focus after click: %1")
            .arg(focusSnapshot())));
        const auto fullyVisible=[](QQuickItem *item) { return visibleSceneRect(item).contains(item->mapRectToScene(QRectF(0,0,item->width(),item->height())).adjusted(1,1,-1,-1)); };
        auto *filters=visualItem(toolbar,"searchFiltersToggle"); QVERIFY(filters);
        QTest::keyClick(host.window(),Qt::Key_Tab);
        QTRY_VERIFY2(filters->hasActiveFocus() && fullyVisible(filters),qPrintable(focusSnapshot()));
        QCOMPARE(host.selectedBoard(),QString("Clipboard"));
        for(const auto &id:QStringList{"Clipboard","Stared",opaque}) {
            const QString beforeTab=focusSnapshot();
            QTest::keyClick(host.window(),Qt::Key_Tab);
            QQuickItem *button=visualItem(toolbar,"boardButton:"+id);
            QVERIFY2(button && button->hasActiveFocus(),
                qPrintable(QString("expected=%1 before={%2} after={%3}").arg(id,beforeTab,focusSnapshot())));
            QTRY_VERIFY2_WITH_TIMEOUT(fullyVisible(button),qPrintable(QString("focused=%1 x=%2 width=%3 navigation x=%4 width=%5")
                .arg(id).arg(button->x()).arg(button->width())
                .arg(visualItem(toolbar,"boardNavigation")->property("contentX").toReal())
                .arg(visualItem(toolbar,"boardNavigation")->width())),1000);
            QCOMPARE(host.selectedBoard(),QString("Clipboard"));
        }
        for(const auto &id:QStringList{"Stared","Clipboard"}) {
            QTest::keyClick(host.window(),Qt::Key_Tab,Qt::ShiftModifier);
            QQuickItem *button=nullptr;
            QTRY_VERIFY((button=visualItem(toolbar,"boardButton:"+id)) && button->hasActiveFocus());
            QTRY_VERIFY_WITH_TIMEOUT(fullyVisible(button),1000);
        }
        QTest::keyClick(host.window(),Qt::Key_Tab);
        QTest::keyClick(host.window(),Qt::Key_Tab);
        QTest::keyClick(host.window(),Qt::Key_Space);
        QTRY_COMPARE(host.selectedBoard(),opaque);
        QTRY_VERIFY(search->hasActiveFocus());
        QCOMPARE(publication.count(),0);
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::toolbarBacktabShowsCompactSearchFocus() {
        ClipboardBoardSession history("P02b-backtab"),favorites("P02b-backtab-favorites");
        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites}},&history,&favorites);
        QuickPanelHost host(&application); QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel();
        auto *toolbar=visualItem(host.window()->contentItem(),"panelToolbar"); QVERIFY(toolbar);
        auto *search=visualItem(toolbar,"searchField"); QVERIFY(search);
        QTRY_VERIFY(search->hasActiveFocus());
        QTest::keyClick(host.window(),Qt::Key_Tab);
        QTest::keyClick(host.window(),Qt::Key_Tab,Qt::ShiftModifier);
        QTRY_VERIFY(search->hasActiveFocus());
        QVERIFY(!toolbar->property("searchExpanded").toBool());
        QCOMPARE(search->property("focusReason").toInt(),int(Qt::BacktabFocusReason));
        auto *background=search->property("background").value<QQuickItem*>(); QVERIFY(background);
        auto *border=background->property("border").value<QObject*>(); QVERIFY(border);
        const qreal focusWidth=background->property("outlineWidth").toReal();
        QVERIFY(focusWidth>=1.0);
        QTRY_COMPARE(border->property("width").toReal(),focusWidth);
        QVERIFY(search->hasActiveFocus());
        host.hidePanel();
    }

    void ApplicationContracts::quickWheelScrollsHorizontallyWithReducedMotionSupport() {
        ClipboardBoardSession history("P02-wheel-scroll");
        for (int i = 0; i < 8; ++i) {
            QMimeData mime;
            mime.setText(QStringLiteral("wheel-card-%1").arg(i));
            ClipboardItem item(QPixmap(), &mime);
            item.setName(QStringLiteral("wheel-%1").arg(i));
            QVERIFY(history.appendLoaded(item));
        }
        ClipboardApplication application({{"Clipboard", &history}}, &history, nullptr);
        QuickPanelHost host(&application); QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        host.showPanel(); QCoreApplication::processEvents();

        auto *cards = visualItem(host.window()->contentItem(), QStringLiteral("clipList"));
        QVERIFY(cards);
        QTRY_VERIFY(cards->property("contentWidth").toReal() > cards->property("width").toReal());
        const qreal originX = cards->property("originX").toReal();
        const qreal maxX = originX + cards->property("contentWidth").toReal() - cards->property("width").toReal();

        QVariant handled;
        QVERIFY(QMetaObject::invokeMethod(cards, "scrollCardsByWheel", Qt::DirectConnection,
            Q_RETURN_ARG(QVariant, handled), Q_ARG(QVariant, QPoint(0, 0)), Q_ARG(QVariant, QPoint(0, -120))));
        QVERIFY(handled.toBool());
        QTRY_VERIFY(cards->property("contentX").toReal() > originX);

        for (int i = 0; i < 20; ++i) {
            QVERIFY(QMetaObject::invokeMethod(cards, "scrollCardsByWheel", Qt::DirectConnection,
                Q_RETURN_ARG(QVariant, handled), Q_ARG(QVariant, QPoint(0, 0)), Q_ARG(QVariant, QPoint(0, -120))));
        }
        QTRY_COMPARE(cards->property("contentX").toReal(), maxX);

        const auto restoreMotion = qScopeGuard([&] {
            host.setPanelMotion(1, 180, true);
        });
        QVERIFY(host.setPanelMotion(0, 180, false));
        QVERIFY(QMetaObject::invokeMethod(cards, "scrollCardsByWheel", Qt::DirectConnection,
            Q_RETURN_ARG(QVariant, handled), Q_ARG(QVariant, QPoint(0, 0)), Q_ARG(QVariant, QPoint(0, 12000))));
        QCOMPARE(cards->property("contentX").toReal(), originX);
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::toolbarTitlesAndTooltipsDisplayLiteralMarkup() {
        ClipboardBoardSession history("P02b-literal"),custom("P02b-literal-custom");
        const QString opaque=QStringLiteral("<b>X</b> &amp;");
        ClipboardApplication application({{"Clipboard",&history},{opaque,&custom}},&history,nullptr);
        QuickPanelHost host(&application); QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel(); QCoreApplication::processEvents(); host.selectBoard(opaque);
        auto *toolbar=visualItem(host.window()->contentItem(),"panelToolbar"); QVERIFY(toolbar);
        QQuickItem *button=nullptr;
        QTRY_VERIFY((button=visualItem(toolbar,"boardButton:"+opaque)));
        auto *title=visualText(button,opaque); QVERIFY(title);
        QQmlComponent literalComponent(qmlEngine(host.window()));
        literalComponent.setData("import QtQuick\nText { textFormat: Text.PlainText }",QUrl());
        QScopedPointer<QObject> literal(literalComponent.create()); QVERIFY(literal);
        literal->setProperty("text",opaque);
        // Match the existing layout and renderer: elision is allowed, markup
        // interpretation is not. Natural advances cannot measure elided text.
        const auto literalWidth=[&](QQuickItem *text) {
            literal->setProperty("font",text->property("font"));
            literal->setProperty("width",text->width());
            literal->setProperty("elide",text->property("elide"));
            literal->setProperty("wrapMode",text->property("wrapMode"));
            return literal->property("contentWidth").toReal();
        };
        QTRY_VERIFY2_WITH_TIMEOUT(qAbs(title->property("contentWidth").toReal()-literalWidth(title))<2,
            qPrintable(QString("actual=%1 literal=%2 itemWidth=%3 font=%4")
                .arg(title->property("contentWidth").toReal()).arg(literalWidth(title)).arg(title->width())
                .arg(title->property("font").value<QFont>().toString())),1000);
        auto *tip=boardToolTip(button); QVERIFY(tip);
        QTest::mouseMove(host.window(),visibleSceneRect(button).center().toPoint());
        QTRY_VERIFY(tip->property("visible").toBool());
        auto *tipText=tip->property("contentItem").value<QQuickItem*>(); QVERIFY(tipText);
        QTRY_VERIFY_WITH_TIMEOUT(qAbs(tipText->property("contentWidth").toReal()-literalWidth(tipText))<2,1000);
        host.selectBoard("Clipboard");
        clickQuickItem(host.window(),button);
        QTRY_COMPARE(host.selectedBoard(),opaque);
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::toolbarTitleMarkupNeverLoadsImages() {
        ClipboardBoardSession history("P02b-title-image"),custom("P02b-title-image-custom");
        const QString opaque=QStringLiteral("opaque/<b>id</b>");
        ClipboardApplication application({{"Clipboard",&history},{opaque,&custom}},&history,nullptr);
        QuickPanelHost host(&application); QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel(); QCoreApplication::processEvents();
        auto *engine=qmlEngine(host.window()); QVERIFY(engine);
        auto *probe=new ToolbarTitleImageProbe; engine->addImageProvider("p02b-title-probe",probe);
        auto *toolbar=visualItem(host.window()->contentItem(),"panelToolbar"); QVERIFY(toolbar);
        const QString caption=QStringLiteral("<img src='image://p02b-title-probe/x'>");
        toolbar->setProperty("navigationBoards",QVariantList{QVariantMap{{"boardId",opaque},{"title",caption},{"kind","board"},{"color","#888888"}}});
        QCoreApplication::processEvents();
        QQuickItem *button=nullptr;
        QTRY_VERIFY((button=visualItem(toolbar,"boardButton:"+opaque)));
        QTRY_VERIFY(visibleSceneRect(button).width()>60);
        auto *tip=boardToolTip(button); QVERIFY(tip);
        const auto hoverPosition=visibleSceneRect(button).center().toPoint();
        QTest::mouseMove(host.window(),hoverPosition);
        QTRY_VERIFY2(tip->property("visible").toBool(),qPrintable(QString("hovered=%1 enabled=%2 input=%3,%4 current=%5,%6 visible=%7x%8 window=%9x%10")
            .arg(button->property("hovered").toBool()).arg(button->isEnabled()).arg(hoverPosition.x()).arg(hoverPosition.y())
            .arg(visibleSceneRect(button).center().x()).arg(visibleSceneRect(button).center().y())
            .arg(visibleSceneRect(button).width()).arg(visibleSceneRect(button).height())
            .arg(host.window()->width()).arg(host.window()->height())));
        auto *title=visualText(button,caption); QVERIFY(title);
        QCOMPARE(probe->requests,0);
        QVERIFY(title->property("contentWidth").toReal()>60);
        clickQuickItem(host.window(),button);
        QTRY_COMPARE(host.selectedBoard(),opaque);
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::toolbarCapturesLightDarkAndInteractionStates() {
        auto *settings=MPasteSettings::getInst(); const auto original=settings->getThemeMode();
        const auto restore=qScopeGuard([&] { settings->setThemeMode(original); });
        const auto directory=QDir(RuntimeProfile::rootDir()).filePath("artifacts");
        for(const auto theme:{MPasteSettings::ThemeLight,MPasteSettings::ThemeDark}) {
            settings->setThemeMode(theme);
            ClipboardBoardSession history("P02b-capture"),favorites("P02b-capture-favorites");
            auto item=sample("capture",QStringLiteral("把灵感留在手边。\n工具栏、分组与搜索。"));
            item.setAlias(QStringLiteral("合成项目笔记")); item.setTime(QDateTime::fromString("2026-11-30T08:00:00Z",Qt::ISODate));
            QVERIFY(history.appendLoaded(item));
            ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites}},&history,&favorites);
            QuickPanelHost host(&application); QString error;
            QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel(); QCoreApplication::processEvents();
            auto *toolbar=visualItem(host.window()->contentItem(),"panelToolbar"); QVERIFY(toolbar);
            const QString mode=theme==MPasteSettings::ThemeDark ? "dark" : "light";
            for(const auto size:{QSize(1440,360),QSize(300,200)}) {
                host.window()->resize(size);
                auto *surface=visualItem(host.window()->contentItem(),"panelSurface"); QVERIFY(surface);
                QTRY_COMPARE(surface->width(),size.width()-2*expectedQuickPanelSurfaceInset());
                QTRY_COMPARE(surface->height(),size.height()-2*expectedQuickPanelSurfaceInset());
                auto *button=visualItem(toolbar,"boardButton:Stared"); QVERIFY(button);
                QTest::mouseMove(host.window(),visibleSceneRect(button).center().toPoint());
                QTRY_VERIFY(button->property("hovered").toBool());
                QVERIFY(host.window()->grabWindow().save(directory+"/p02b-"+mode+QString("-%1-hover.png").arg(size.width())));
                button->forceActiveFocus(Qt::TabFocusReason);
                QTRY_VERIFY(button->hasActiveFocus());
                QVERIFY(host.window()->grabWindow().save(directory+"/p02b-"+mode+QString("-%1-focus.png").arg(size.width())));
                QTest::mousePress(host.window(),Qt::LeftButton,Qt::NoModifier,visibleSceneRect(button).center().toPoint());
                QVERIFY(button->property("down").toBool());
                QVERIFY(host.window()->grabWindow().save(directory+"/p02b-"+mode+QString("-%1-pressed.png").arg(size.width())));
                QTest::mouseRelease(host.window(),Qt::LeftButton,Qt::NoModifier,visibleSceneRect(button).center().toPoint());
                QTRY_COMPARE(host.selectedBoard(),QString("Stared"));
                host.selectBoard("Clipboard");

                auto *search=visualItem(toolbar,"searchField"); QVERIFY(search);
                auto *clear=visualItem(toolbar,"clearSearchButton"); QVERIFY(clear);
                auto *historyButton=visualItem(toolbar,"boardButton:Clipboard"); QVERIFY(historyButton);
                QVERIFY(!visualItem(toolbar,"createTextItemButton"));
                QVERIFY(!visualItem(toolbar,"pasteStackButton"));
                auto *historyContent=historyButton->property("contentItem").value<QQuickItem*>();
                QVERIFY(historyContent);
                auto *historyTitle=visualText(historyButton,historyButton->property("text").toString());
                QVERIFY(historyTitle);
                search->forceActiveFocus();
                search->setProperty("text",QStringLiteral("合成"));
                QTRY_COMPARE(host.filterText(),QStringLiteral("合成"));
                QTest::mouseMove(host.window(),QPoint(1,size.height()/2));
                QTRY_VERIFY(visibleSceneRect(clear).width()>10);
                QTRY_VERIFY(visibleSceneRect(historyContent).width()>20);
                const QColor ink=historyTitle->property("color").value<QColor>();
                const auto inkPixels=[&](const QImage &frame) {
                    if(frame.isNull()) return 0;
                    const auto rect=visibleSceneRect(historyContent);
                    const qreal sx=qreal(frame.width())/host.window()->width();
                    const qreal sy=qreal(frame.height())/host.window()->height();
                    const auto pixels=QRectF(rect.x()*sx,rect.y()*sy,rect.width()*sx,rect.height()*sy)
                        .toAlignedRect().intersected(frame.rect());
                    int count=0;
                    for(int y=pixels.top();y<=pixels.bottom();++y)
                        for(int x=pixels.left();x<=pixels.right();++x) {
                            const auto pixel=frame.pixelColor(x,y);
                            if(qAbs(pixel.red()-ink.red())<20 && qAbs(pixel.green()-ink.green())<20
                                && qAbs(pixel.blue()-ink.blue())<20) ++count;
                        }
                    return count;
                };
                QTRY_VERIFY(inkPixels(host.window()->grabWindow())>8);
                const auto historyRect=visibleSceneRect(historyContent);
                const auto clearRect=visibleSceneRect(clear);
                QSignalSpy boardCommands(toolbar,SIGNAL(boardSelected(QString)));
                QVERIFY(boardCommands.isValid());
                QInputMethodEvent composing(QStringLiteral("中"),{});
                QCoreApplication::sendEvent(search,&composing);
                QTRY_VERIFY(toolbar->property("inputMethodComposing").toBool());
                for(auto *control:{clear,historyButton,button}) {
                    QVERIFY(!control->isEnabled());
                    auto *content=control->property("contentItem").value<QQuickItem*>(); QVERIFY(content);
                    QCOMPARE(content->opacity(),0.4);
                    if(control->isVisible() && visibleSceneRect(control).width()>10)
                        clickQuickItem(host.window(),control);
                }
                QCOMPARE(host.selectedBoard(),QString("Clipboard"));
                QCOMPARE(search->property("text").toString(),QStringLiteral("合成"));
                QCOMPARE(boardCommands.count(),0);
                QCOMPARE(visibleSceneRect(historyContent),historyRect);
                QCOMPARE(visibleSceneRect(clear),clearRect);
                QImage disabledFrame;
                QTRY_VERIFY(([&] {
                    disabledFrame=host.window()->grabWindow();
                    return !disabledFrame.isNull() && inkPixels(disabledFrame)==0;
                })());
                QVERIFY(disabledFrame.save(directory+QString("/p03d-%1-%2-disabled.png").arg(mode).arg(size.width())));
                QInputMethodEvent finish;
                QCoreApplication::sendEvent(search,&finish);
                QTRY_VERIFY(!toolbar->property("inputMethodComposing").toBool());
                for(auto *control:{clear,historyButton,button}) {
                    QVERIFY(control->isEnabled());
                    auto *content=control->property("contentItem").value<QQuickItem*>(); QVERIFY(content);
                    QCOMPARE(content->opacity(),1.0);
                }
                QTRY_VERIFY(inkPixels(host.window()->grabWindow())>8);
                clickQuickItem(host.window(),clear);
                QTRY_COMPARE(host.filterText(),QString());
            }
            host.hidePanel();
        }
    }

#endif
