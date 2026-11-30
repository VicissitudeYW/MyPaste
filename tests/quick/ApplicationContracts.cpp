// input: Shared application/session and QML adapter using an isolated profile.
// output: Behavioral contracts; no system clipboard or native input injection.
// pos: Optional application regression, invoked before any main window is created.
// update: Keep tests/windows/README.md and docs/verification/p02-qml-adapter.md in sync.
#include "ApplicationContracts.h"
#include <QtTest>
#include <QApplication>
#include <QMimeData>
#include <QPointer>
#include <QDir>
#include <QProcess>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFontMetrics>
#include <QFontDatabase>
#include <QFontInfo>
#include <QScopeGuard>
#include "utils/RuntimeProfile.h"
#include "app/ClipboardBoardSession.h"
#include "app/ClipboardApplication.h"
#include "app/UiHostSelection.h"
#include "utils/ClipboardMonitor.h"
#include "widget/ScrollItemsWidget.h"
#ifdef MPASTE_ENABLE_QUICK_UI
#include "quick/ClipboardQuickModel.h"
#include "quick/ClipboardImageProvider.h"
#include "quick/QuickPanelHost.h"
#include "quick/QuickPanelPresentation.h"
#include <QQuickWindow>
#include <QQuickItem>
#include <QScreen>
#include <QCursor>
#include <QInputMethodEvent>
#include <QtTest/qtestwheel.h>
#include <QAbstractItemModelTester>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#endif
namespace {
ClipboardItem sample(const QString &name,const QString &text) {
    QMimeData mime; mime.setText(text); mime.setData("application/x-p02", "original-mime");
    ClipboardItem item(QPixmap(),&mime); item.setName(name); return item;
}
class InitialCaptureMonitor : public ClipboardMonitor {
public:
    int primes=0;
    std::function<void()> onPrime;
    void primeCurrentClipboard() override {
        ++primes;
        if(onPrime) onPrime();
        emit clipboardUpdated(sample("initial-capture","content present before startup"),0);
    }
};
}
class ApplicationContracts : public QObject {
    Q_OBJECT
private slots:
    void syntheticRenderHasReadableLatinAndChineseGlyphs() {
#ifdef Q_OS_WIN
        const QFontMetrics metrics(QApplication::font());
        QVERIFY(metrics.inFontUcs4('A'));
        QVERIFY(metrics.inFontUcs4(0x4e2d));
#else
        QSKIP("Windows synthetic typography contract");
#endif
    }
    void hostSelectionRejectsUnavailableInvalidAndDuplicate() {
        QString error;
        QCOMPARE(selectUiHost({"app"},false,&error),QString("widgets"));
        QCOMPARE(selectUiHost({"app","--ui=quick"},true,&error),QString("quick"));
        QVERIFY(selectUiHost({"app","--ui=quick"},false,&error).isEmpty());
        QVERIFY(!error.isEmpty());
        QVERIFY(selectUiHost({"app","--ui=other"},true,&error).isEmpty());
        QVERIFY(selectUiHost({"app","--ui=widgets","--ui=quick"},true,&error).isEmpty());
        QVERIFY(selectUiHost({"app","--ui"},true,&error).isEmpty());
    }
    void sharedSessionIdentityLifetimeAndPendingMetadata() {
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
    void widgetsBindsSharedSessionAndAppliesServiceCompletionOnce() {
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
    void applicationUsesStableIdsAndRetainsMimeWithoutAWindow() {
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
    void startupCapturesCurrentContentOnceAfterHistoryIndexReady() {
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
    void captureUpgradePreservesIdentityAndMetadataInBothHosts() {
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
    void duplicateAtFrontKeepsItsExistingTimestampInBothHosts() {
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
    void favoriteStateSurvivesEvictionAndRecaptureInBothHosts() {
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
    void captureAppliesRetentionAndPreservesPinnedAndFavoritesInBothHosts() {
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
    void pagedInsertionRemainsVisibleBeforePersistenceCompletes() {
        auto *settings=MPasteSettings::getInst();
        const auto mode=settings->getHistoryViewMode();
        const auto restore=qScopeGuard([&] { settings->setHistoryViewMode(mode); });
        settings->setHistoryViewMode(MPasteSettings::ViewModePaged);
        ScrollItemsWidget view("P02-pending-page","#456789");
        QVERIFY(view.addOneItem(sample("pending-page","not persisted yet")));
        QCOMPARE(view.boardModel()->rowCount(),1);
        QCOMPARE(view.boardModel()->itemAt(0).getName(),QString("pending-page"));
    }
    void secondPageCaptureIsNotClearedBeforePersistence() {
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
#ifdef MPASTE_ENABLE_QUICK_UI
    void bottomPanelGeometryUsesDipsAndBoundsTinyWorkAreas() {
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
    void quickFontChoicePrefersInstalledPingFangAliases() {
        using QuickPanelPresentation::chooseQuickUiFontFamily;
        QCOMPARE(chooseQuickUiFontFamily({"Segoe UI",QStringLiteral("苹方-简")},"Segoe UI"),QStringLiteral("苹方-简"));
        QCOMPARE(chooseQuickUiFontFamily({"segoe ui","PingFang SC"},"Segoe UI"),QString("PingFang SC"));
        QCOMPARE(chooseQuickUiFontFamily({"Segoe UI","Noto Sans"},"Segoe UI"),QString("Segoe UI"));
        QCOMPARE(chooseQuickUiFontFamily({"Noto Sans"},"missing font"),QString("Noto Sans"));
        QVERIFY(chooseQuickUiFontFamily({},"missing font").isEmpty());
    }
    void quickHostUsesTransparentFramelessSurface() {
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
    void quickHostBindsItsOwnFontWithoutChangingWidgets() {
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
        auto *search=host.window()->findChild<QQuickItem*>("searchField"); QVERIFY(search);
        QCOMPARE(search->property("font").value<QFont>().family(),family);
        QCOMPARE(QApplication::font(),widgetsFont);
    }
    void quickHostRestoresBottomGeometryAfterShowing() {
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
        host.hidePanel();
    }
    void quickPanelCapturesFixedLightDarkAndNarrowLayouts() {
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
            host.showPanel();
            QTRY_VERIFY(host.window()->isVisible());
            QCoreApplication::processEvents();
            for(const auto size:{QSize(1440,360),QSize(300,200)}) {
                host.window()->resize(size);
                QTRY_COMPARE(host.window()->size(),size);
                auto *surface=host.window()->findChild<QQuickItem*>("panelSurface"); QVERIFY(surface);
                // QWindow size changes before the Quick content item is polished.
                const qreal inset=qMin(8.0,qMin(size.width()/8.0,size.height()/8.0));
                QTRY_COMPARE(surface->width(),size.width()-2*inset);
                QTRY_COMPARE(surface->height(),size.height()-2*inset);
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
                QVERIFY(surface->x()>=0 && surface->y()>=0);
                QVERIFY(surface->x()+surface->width()<=size.width());
                QVERIFY(surface->y()+surface->height()<=size.height());
            }
            host.hidePanel();
        }
    }
    void shortCardsScrollBodyAndTimestampIntoView() {
        ClipboardBoardSession history("P02a-short-card");
        const QString body=QStringLiteral("第一行正文\n第二行正文\n第三行正文\n第四行正文\n第五行正文\n第六行正文");
        auto item=sample("short-card",body);
        item.setAlias(QStringLiteral("小工作区笔记"));
        item.setTime(QDateTime::fromString("2026-11-30T08:00:00Z",Qt::ISODate));
        QVERIFY(history.appendLoaded(item));
        ClipboardApplication application({{"history",&history}},&history,nullptr);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error));
        host.showPanel();
        QTRY_VERIFY(host.window()->isVisible());
        QCoreApplication::processEvents();
        host.window()->resize(268,168);
        auto *surface=host.window()->findChild<QQuickItem*>("panelSurface"); QVERIFY(surface);
        QTRY_COMPARE(surface->height(),152.0);
        auto *list=host.window()->findChild<QQuickItem*>("clipList"); QVERIFY(list);
        QQuickItem *card=nullptr;
        QTRY_VERIFY((card=qobject_cast<QQuickItem*>(list->property("currentItem").value<QObject*>())));
        // Delegates can be outside the window's QObject tree. Traverse the
        // actual visual item tree and identify displayed text, not test hooks.
        std::function<QQuickItem*(QQuickItem*,const std::function<bool(QQuickItem*)>&)> findItem;
        findItem=[&](QQuickItem *parent,const auto &matches)->QQuickItem* {
            if(matches(parent)) return parent;
            for(auto *child:parent->childItems()) if(auto *found=findItem(child,matches)) return found;
            return nullptr;
        };
        auto *preview=findItem(card,[&](QQuickItem *candidate) { return candidate->property("text").toString()==body; });
        auto *stamp=findItem(card,[](QQuickItem *candidate) {
            return QRegularExpression("^11-30 [0-9]{2}:[0-9]{2}$").match(candidate->property("text").toString()).hasMatch();
        });
        QVERIFY(preview); QVERIFY(stamp);
        const auto visiblePart=[&](QQuickItem *item) {
            auto rect=item->mapRectToItem(card,item->boundingRect());
            for(auto *ancestor=item->parentItem();ancestor;ancestor=ancestor->parentItem()) {
                if(ancestor->clip()) rect=rect.intersected(ancestor->mapRectToItem(card,ancestor->boundingRect()));
                if(ancestor==list) break;
            }
            return rect;
        };
        const auto stampVisible=[&] {
            const auto rect=stamp->mapRectToItem(card,stamp->boundingRect());
            return visiblePart(stamp).contains(rect);
        };
        QVERIFY(!stampVisible());
        const auto wheel=[&](int delta) {
            const auto point=card->mapToScene(QPointF(card->width()/2,card->height()/2));
            QTest::wheelEvent(host.window(),point,QPoint(0,delta));
            QTest::qWait(20);
        };
        // The old clipped ColumnLayout never moves the timestamp into view.
        bool sawBody=false;
        for(int step=0;step<60;++step) {
            wheel(-30);
            if(!sawBody && visiblePart(preview).height()>=12) {
                sawBody=true;
                QVERIFY(host.window()->grabWindow().save(QDir(RuntimeProfile::rootDir()).filePath("artifacts/p02a-short-card-body.png")));
            }
        }
        QTRY_VERIFY(stampVisible());
        QVERIFY(sawBody);
        wheel(1200);
        QTRY_VERIFY(!stampVisible());
        const QString path=QDir(RuntimeProfile::rootDir()).filePath("artifacts/p02a-short-card-top.png");
        QVERIFY(host.window()->grabWindow().save(path));
        wheel(-1200);
        QTRY_VERIFY(stampVisible());
        QVERIFY(host.window()->grabWindow().save(QDir(RuntimeProfile::rootDir()).filePath("artifacts/p02a-short-card-bottom.png")));
        host.hidePanel();
    }
    void focusedSearchRoutesShiftEnterToPlainTextCommand() {
        ClipboardBoardSession board("P02-key-command");
        QVERIFY(board.appendLoaded(sample("command-item","keyboard command")));
        ClipboardQuickModel model(&board);
        QScopedPointer<QObject> probe;
        QQmlApplicationEngine engine;
        QQmlComponent probeComponent(&engine);
        probeComponent.setData(R"(
            import QtQml
            QtObject {
                property bool dark: false
                property string uiFontFamily: ""
                property var boardIds: ["history"]
                property string selectedBoard: "history"
                property string status: ""
                property var itemModel
                signal pasteCommand(string itemId, bool plainText)
                function pasteItem(id, plain) { pasteCommand(id, plain); return true }
                function preparePreview(id) {}
                function setSearch(text) {}
                function selectBoard(id) {}
                function hidePanel() {}
            })",QUrl());
        probe.reset(probeComponent.create());
        QVERIFY2(probe,qPrintable(probeComponent.errorString()));
        probe->setProperty("itemModel",QVariant::fromValue<QObject*>(&model));
        probe->setProperty("uiFontFamily",QApplication::font().family());
        QSignalSpy commands(probe.data(),SIGNAL(pasteCommand(QString,bool)));
        QVERIFY(commands.isValid());
        engine.rootContext()->setContextProperty("panel",probe.data());
        engine.load(QUrl("qrc:/p02/qml/Main.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window=qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        QVERIFY(window); window->show();
        auto *search=window->findChild<QQuickItem*>("searchField"); QVERIFY(search);
        search->forceActiveFocus();
        QTRY_VERIFY(search->hasActiveFocus());
        QTest::keyClick(window,Qt::Key_Return,Qt::ShiftModifier);
        QTRY_COMPARE(commands.count(),1);
        QCOMPARE(commands.at(0).at(0).toString(),QString("command-item"));
        QCOMPARE(commands.at(0).at(1).toBool(),true);
        QTest::keyClick(window,Qt::Key_Return);
        QTRY_COMPARE(commands.count(),2);
        QCOMPARE(commands.at(1).at(1).toBool(),false);
    }
    void independentQuickHostRendersAndDefersImeSearchAndFailedPaste() {
        ClipboardBoardSession history("P02-host-history"),favorites("P02-host-favorites");
        QVERIFY(history.appendLoaded(sample("zh",QStringLiteral("中文条目"))));
        QVERIFY(history.appendLoaded(sample("en","English item")));
        ClipboardApplication application({{"history",&history},{"favorites",&favorites}},&history,&favorites);
        const auto widgetCount=QApplication::topLevelWidgets().size();
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error));
        QCOMPARE(QApplication::topLevelWidgets().size(),widgetCount);
        host.selectBoard("history"); host.showPanel();
        QTRY_VERIFY(host.window() && host.window()->isVisible());
        auto *search=host.window()->findChild<QQuickItem*>("searchField"); QVERIFY(search);
        search->forceActiveFocus();
        QInputMethodEvent composing(QStringLiteral("中"),{});
        QCoreApplication::sendEvent(search,&composing);
        QVERIFY(search->property("inputMethodComposing").toBool());
        QCOMPARE(host.filterText(),QString());
        QSignalSpy failed(&application,&ClipboardApplication::publicationFailed);
        QTest::keyClick(host.window(),Qt::Key_Return);
        QCOMPARE(failed.count(),0);
        QInputMethodEvent commit; commit.setCommitString(QStringLiteral("中文"));
        QCoreApplication::sendEvent(search,&commit);
        QTRY_COMPARE(host.filterText(),QStringLiteral("中文"));
        QCOMPARE(host.displayModel()->rowCount(),1);
        const bool autoPaste=MPasteSettings::getInst()->isAutoPaste();
        MPasteSettings::getInst()->setAutoPaste(false);
        QVERIFY(host.pasteItem("zh",false));
        QTRY_COMPARE(failed.count(),1);
        QVERIFY(host.window()->isVisible());
        QCOMPARE(history.model()->itemAt(0).getName(),QString("zh"));
        MPasteSettings::getInst()->setAutoPaste(autoPaste);
        QTRY_VERIFY(!host.window()->grabWindow().isNull());
        QVERIFY(host.window()->grabWindow().save(QDir(RuntimeProfile::rootDir()).filePath("artifacts/quick-panel.png")));
        host.hidePanel();
    }
    void quickRolesTrackRealRowsAndDoNotExposeMime() {
        ClipboardBoardSession board("P02-contract");
        ClipboardQuickModel quick(&board);
        QAbstractItemModelTester tester(&quick,QAbstractItemModelTester::FailureReportingMode::QtTest);
        QVERIFY(board.appendLoaded(sample("a","first")));
        QVERIFY(board.appendLoaded(sample("b",QString(1200,'b'))));
        QCOMPARE(quick.rowCount(),2);
        const auto names=quick.roleNames();
        QVERIFY(names.values().contains("itemId"));
        QVERIFY(!names.values().contains("item"));
        QVERIFY(!quick.data(quick.index(0,0),ClipboardBoardModel::ItemRole).isValid());
        QVERIFY(!quick.property("sourceModel").isValid());
        const auto id=quick.data(quick.index(0,0),ClipboardQuickModel::ItemIdRole).toString();
        QVERIFY(!id.isEmpty());
        board.model()->moveItemToFront(1);
        QCOMPARE(quick.data(quick.index(1,0),ClipboardQuickModel::ItemIdRole).toString(),id);
        QVERIFY(quick.data(quick.index(0,0),ClipboardQuickModel::PreviewTextRole).toString().size()<=512);
        QSignalSpy changed(&quick,&QAbstractItemModel::dataChanged);
        auto edited=board.resolve("a"); edited.setAlias(QStringLiteral("中文别名"));
        board.model()->updateItem(1,edited);
        QVERIFY(!changed.isEmpty());
        const auto aliasRole=names.key("alias");
        QCOMPARE(quick.data(quick.index(1,0),aliasRole).toString(),QStringLiteral("中文别名"));
        board.model()->removeItemAt(1); QCOMPARE(quick.rowCount(),1);
    }
    void lightImageLoadsThumbnailFromDiskOnceOnDemand() {
        ClipboardBoardSession board("P02-lazy-image-"+QUuid::createUuid().toString(QUuid::Id128));
        QImage pixels(16,12,QImage::Format_ARGB32); pixels.fill(Qt::blue);
        QMimeData mime; mime.setImageData(pixels);
        ClipboardItem saved(QPixmap(),&mime); saved.setName("disk-image");
        saved.setThumbnail(QPixmap::fromImage(pixels)); board.service()->saveItemQuiet(saved);
        const auto light=board.service()->loadItemLight(board.service()->filePathForName("disk-image"),false);
        QVERIFY(light.thumbnail().isNull()); QVERIFY(light.hasThumbnailHint());
        QVERIFY(board.appendLoaded(light));
        auto cache=std::make_shared<ClipboardImageCache>();
        ClipboardQuickModel model(&board,nullptr,cache);
        QSignalSpy ready(board.service(),&ClipboardBoardService::thumbnailReady);
        model.ensurePreview("disk-image"); model.ensurePreview("disk-image");
        QTRY_COMPARE_WITH_TIMEOUT(ready.count(),1,2000);
        const auto url=model.data(model.index(0,0),ClipboardQuickModel::ImageUrlRole).toString();
        QVERIFY(url.startsWith("image://clipboard/"));
        ClipboardImageProvider provider(cache);
        QCOMPARE(provider.requestImage(url.mid(18),nullptr,QSize()).pixelColor(0,0),QColor(Qt::blue));
    }
    void imageCacheRejectsStaleVersionsAndEvicts() {
        ClipboardImageProvider images(1024);
        QImage image(8,8,QImage::Format_ARGB32); image.fill(Qt::red);
        const auto first=images.publish("board/a",image);
        QSize size;
        QVERIFY(!images.requestImage(first,&size,QSize()).isNull()); QCOMPARE(size,QSize(8,8));
        image.fill(Qt::blue); const auto second=images.publish("board/a",image);
        QVERIFY(first!=second); QVERIFY(images.requestImage(first,&size,QSize()).isNull());
        QCOMPARE(images.requestImage(second,&size,QSize()).pixelColor(0,0),QColor(Qt::blue));
        QCOMPARE(images.requestImage(second,&size,QSize(4,4)).size(),QSize(4,4));
        QCOMPARE(size,QSize(8,8));
        QVERIFY(images.requestImage(second,&size,QSize(99999,99999)).isNull());
        for(int i=0;i<10;++i) images.publish(QString::number(i),image);
        QVERIFY(images.cachedBytes()<=1024);
        QVERIFY(images.requestImage(second,&size,QSize()).isNull());
        images.remove("board/a");
        const auto removed=images.publish("remove",image);
        images.remove("remove");
        QVERIFY(images.requestImage(removed,&size,QSize()).isNull());
        QVERIFY(images.publish("null",QImage()).isEmpty());
    }
    void imageCacheAlsoBoundsTinyEntryOverhead() {
        ClipboardImageProvider images(1024*1024);
        QImage tiny(1,1,QImage::Format_ARGB32); tiny.fill(Qt::green);
        const auto first=images.publish("first",tiny);
        for(int i=0;i<520;++i) images.publish(QString::number(i),tiny);
        QVERIFY(images.requestImage(first,nullptr,QSize()).isNull());
    }
    void quickStartupUsesRealIndependentHostAndExitsCleanly() {
        const QString profile=QDir(RuntimeProfile::rootDir()).filePath("startup-child-"+QUuid::createUuid().toString(QUuid::Id128));
        QProcess child;
        child.start(QCoreApplication::applicationFilePath(),{"--test-profile",profile,"--ui=quick","--quick-host-smoke"});
        QVERIFY(child.waitForStarted(5000));
        const bool finished=child.waitForFinished(12000);
        if(!finished) { child.kill(); child.waitForFinished(3000); }
        QVERIFY2(finished,"Quick CLI host did not produce a bounded smoke result");
        QCOMPARE(child.exitCode(),0);
        QFile report(QDir(profile).filePath("artifacts/quick-startup.json")); QVERIFY(report.open(QIODevice::ReadOnly));
        const auto object=QJsonDocument::fromJson(report.readAll()).object();
        QVERIFY(object.value("passed").toBool());
        QCOMPARE(object.value("widgets").toInt(),0);
        QCOMPARE(object.value("ui").toString(),QString("quick"));
        QCOMPARE(object.value("rows").toInt(),3);
    }
#endif
};
void prepareApplicationContractFonts() {
#ifdef Q_OS_WIN
    // The offscreen platform has no Windows system-font database. Native daily
    // startup retains the platform font path; only isolated rendering registers it.
    if(RuntimeProfile::isTest() && QGuiApplication::platformName()=="offscreen") {
        const auto font=QDir(qEnvironmentVariable("WINDIR")).filePath("Fonts/msyh.ttc");
        if(QFontDatabase::addApplicationFont(font)<0) qWarning()<<"Synthetic render needs the Windows Microsoft YaHei font";
    }
#endif
}
int runApplicationContracts() {
    ApplicationContracts tests;
    const QString directory=QDir(RuntimeProfile::rootDir()).filePath("artifacts"); QDir().mkpath(directory);
    const QByteArray output=(directory+"/application-contracts.txt,txt").toLocal8Bit();
    char name[]="application-contracts",flag[]="-o"; char *args[]={name,flag,const_cast<char *>(output.constData())};
    return QTest::qExec(&tests,3,args);
}
#ifdef MPASTE_ENABLE_QUICK_UI
void startQuickHostSmoke(QApplication &app,ClipboardApplication &application,QuickPanelHost &host) {
    auto *history=application.board(MPasteSettings::CLIPBOARD_CATEGORY_NAME);
    if(!history) { app.exit(2); return; }
    auto text=sample("p02-text",QStringLiteral("P02 中文文本\n完整原始 MIME 保留在 C++"));
    text.setAlias(QStringLiteral("中文文本"));
    QMimeData rich; rich.setText("P02 rich text"); rich.setHtml("<b>P02 rich text</b>");
    ClipboardItem html(QPixmap(),&rich); html.setName("p02-rich"); html.setAlias(QStringLiteral("原格式富文本"));
    QImage pixels(160,100,QImage::Format_ARGB32); pixels.fill(QColor("#3b8f87"));
    QMimeData mime; mime.setImageData(pixels);
    ClipboardItem image(QPixmap(),&mime); image.setName("p02-image"); image.setAlias(QStringLiteral("合成图片")); image.setThumbnail(QPixmap::fromImage(pixels));
    for(const auto &item:{text,html,image}) history->service()->saveItemQuiet(item);
    application.loadFromSaveDir(); host.showPanel();
    auto *timer=new QTimer(&host);
    QElapsedTimer elapsed; elapsed.start();
    QObject::connect(timer,&QTimer::timeout,&host,[&app,&application,&host,history,timer,elapsed] {
        QImage rendered;
        if(host.window()) rendered=host.window()->grabWindow();
        const int rows=history->model()->rowCount();
        if((rows!=3 || rendered.isNull()) && elapsed.elapsed()<5000) return;
        timer->stop();
        const auto directory=QDir(RuntimeProfile::rootDir()).filePath("artifacts"); QDir().mkpath(directory);
        const bool saved=!rendered.isNull() && rendered.save(directory+"/quick-startup.png");
        auto original=application.resolveItem(history->getCategory(),"p02-text"); original.ensureMimeDataLoaded();
        const bool mime=original.getMimeData() && original.getMimeData()->data("application/x-p02")==QByteArray("original-mime");
        const int widgets=QApplication::topLevelWidgets().size();
        const bool passed=rows==3 && saved && mime && widgets==0 && !RuntimeProfile::systemClipboardEnabled();
        QJsonObject report{{"passed",passed},{"ui","quick"},{"rows",rows},{"widgets",widgets},
            {"originalMime",mime},{"platform",QGuiApplication::platformName()},
            {"clipboardEnabled",RuntimeProfile::systemClipboardEnabled()},{"nativeForegroundAcceptance","not_run"}};
        QFile file(directory+"/quick-startup.json");
        if(!file.open(QIODevice::WriteOnly)) { app.exit(1); return; }
        file.write(QJsonDocument(report).toJson()); file.close(); app.exit(passed ? 0 : 1);
    });
    timer->start(50);
}
#endif
#include "ApplicationContracts.moc"
