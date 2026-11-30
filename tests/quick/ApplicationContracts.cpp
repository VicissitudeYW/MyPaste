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
#ifdef MPASTE_ENABLE_QUICK_UI
QQuickItem *visualItem(QQuickItem *parent,const QString &name) {
    if(parent->objectName()==name) return parent;
    for(auto *child:parent->childItems()) if(auto *found=visualItem(child,name)) return found;
    return nullptr;
}
QRectF visibleSceneRect(QQuickItem *item) {
    // TextInput::boundingRect describes painted text (one pixel when empty),
    // not the control's hit area. Use actual item geometry for input/clipping.
    auto rect=item->mapRectToScene(QRectF(0,0,item->width(),item->height()));
    for(auto *parent=item->parentItem();parent;parent=parent->parentItem())
        if(parent->clip()) rect=rect.intersected(parent->mapRectToScene(QRectF(0,0,parent->width(),parent->height())));
    if(auto *window=item->window()) rect=rect.intersected(QRectF(QPointF(),window->size()));
    return item->isVisible() ? rect : QRectF();
}
void clickQuickItem(QQuickWindow *window,QQuickItem *item) {
    QCoreApplication::processEvents();
    QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,visibleSceneRect(item).center().toPoint());
}
void wheelQuickItem(QQuickWindow *window,QQuickItem *item,const QPoint &angleDelta) {
    const auto position=visibleSceneRect(item).center();
    QWheelEvent event(position,window->mapToGlobal(position),QPoint(),angleDelta,
        Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
    // QTest mouse clicks advance a synthetic clock, while QTest::wheelEvent
    // uses elapsed wall time. Keep mixed gestures monotonic for Flickable.
    event.setTimestamp(QTest::lastMouseTimestamp+=20);
    QCoreApplication::sendEvent(window,&event);
    QCoreApplication::processEvents();
}
QQuickItem *visualText(QQuickItem *parent,const QString &text) {
    if(parent->property("text").toString()==text && parent->property("textFormat").isValid()) return parent;
    for(auto *child:parent->childItems()) if(auto *found=visualText(child,text)) return found;
    return nullptr;
}
QObject *boardToolTip(QQuickItem *button) {
    for(auto *child:button->children())
        if(child->property("delay").isValid() && child->property("text").isValid()) return child;
    return nullptr;
}
class ToolbarTitleImageProbe final : public QQuickImageProvider {
public:
    ToolbarTitleImageProbe():QQuickImageProvider(QQuickImageProvider::Image) {}
    int requests=0;
    QImage requestImage(const QString &,QSize *size,const QSize &) override {
        ++requests;
        if(size) *size=QSize(4,4);
        QImage image(4,4,QImage::Format_ARGB32); image.fill(Qt::red); return image;
    }
};
#endif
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
    void cardDisplayMetadataDoesNotExposeUrlsOrLoadMime() {
        ClipboardBoardSession board("P02c-safe-card");
        QMimeData files; files.setUrls({QUrl::fromLocalFile("C:/private/client/<brief>.pdf"),QUrl::fromLocalFile("C:/private/notes.txt")});
        ClipboardItem file(QPixmap(),&files); file.setName("files");
        auto link=sample("link","https://person:secret@example.com/private?q=token");
        link.setUrl("https://person:secret@example.com/private?q=token");
        QVERIFY(board.appendLoaded(file)); QVERIFY(board.appendLoaded(link));
        ClipboardQuickModel model(&board);
        const auto names=model.roleNames();
        const int detail=names.key("displayDetail",-1),count=names.key("fileCount",-1);
        QVERIFY2(detail>=0 && count>=0,"Cards require display-only detail and file count roles");
        QCOMPARE(model.data(model.index(0),detail).toString(),QString("<brief>.pdf"));
        QCOMPARE(model.data(model.index(0),count).toInt(),2);
        QCOMPARE(model.data(model.index(1),detail).toString(),QString("example.com"));
        board.service()->saveItemQuiet(link);
        const auto path=board.service()->filePathForName("link");
        ClipboardBoardSession lazy("P02c-lazy");
        auto light=board.service()->loadItemLight(path); QVERIFY(!light.isMimeDataLoaded());
        QVERIFY(lazy.appendLoaded(light)); ClipboardQuickModel lazyModel(&lazy);
        QCOMPARE(lazyModel.data(lazyModel.index(0),detail).toString(),QString("example.com"));
        QVERIFY(!lazy.model()->itemPtrAt(0)->isMimeDataLoaded());
    }
    void cardsUseTypeSpecificLayoutsAndLiteralTitles() {
        auto *settings=MPasteSettings::getInst(); const auto theme=settings->getThemeMode();
        const auto restoreTheme=qScopeGuard([&] { settings->setThemeMode(theme); });
        settings->setThemeMode(MPasteSettings::ThemeLight);
        ClipboardBoardSession board("P02c-card-layout");
        auto text=sample("text",QStringLiteral("正文以清晰的层级呈现\n保留完整原始格式"));
        text.setAlias(QStringLiteral("<b>旅行计划</b>")); text.setSourceApp("Notes");
        auto link=sample("link","https://example.com/reading"); link.setTitle(QStringLiteral("阅读清单")); link.setUrl("https://example.com/reading");
        QImage pixels(280,160,QImage::Format_ARGB32); pixels.fill(QColor("#60a49c"));
        QMimeData photo; photo.setImageData(pixels); ClipboardItem image(QPixmap(),&photo); image.setName("image"); image.setThumbnail(QPixmap::fromImage(pixels));
        QMimeData urls; urls.setUrls({QUrl::fromLocalFile("C:/synthetic/设计规范.pdf"),QUrl::fromLocalFile("C:/synthetic/a.txt")});
        ClipboardItem file(QPixmap(),&urls); file.setName("file");
        QMimeData swatch; swatch.setColorData(QColor("#d7edbf")); ClipboardItem color(QPixmap(),&swatch); color.setName("color");
        for(auto item:{text,link,image,file,color}) { item.setTime(QDateTime::currentDateTime().addSecs(-3600)); QVERIFY(board.appendLoaded(item)); }
        ClipboardApplication app({{"Clipboard",&board}},&board,nullptr); QuickPanelHost host(&app);
        QString error; QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel();
        QCoreApplication::processEvents(); host.window()->resize(1440,360);
        auto *list=host.window()->findChild<QQuickItem*>("clipList"); QVERIFY(list);
        const QStringList types={QStringLiteral("文本"),QStringLiteral("链接"),QStringLiteral("图片"),QStringLiteral("文件"),QStringLiteral("颜色")};
        for(int i=0;i<types.size();++i) {
            list->setProperty("currentIndex",i);
            QQuickItem *card=nullptr;
            QTRY_VERIFY((card=qobject_cast<QQuickItem*>(list->property("currentItem").value<QObject*>())));
            QTRY_COMPARE(card->property("stableId").toString(),QStringList({"text","link","image","file","color"}).at(i));
            auto *type=visualItem(card,"cardType"); QVERIFY2(type,"A compact type/time header must be visible");
            QCOMPARE(type->property("text").toString(),types.at(i));
            QVERIFY(visibleSceneRect(type).height()>0);
            if(i==0) {
                auto *title=visualText(card,QStringLiteral("<b>旅行计划</b>")); QVERIFY(title);
                QCOMPARE(title->property("textFormat").toInt(),int(Qt::PlainText));
                auto *preview=visualItem(card,"cardText"); QVERIFY(preview);
                QCOMPARE(preview->property("text").toString(),text.getNormalizedText());
                QVERIFY(preview->property("visible").toBool());
            }
            if(i==1) QVERIFY(visualText(card,"example.com"));
            if(i==2) { auto *preview=visualItem(card,"cardImage"); QVERIFY(preview); QTRY_COMPARE(preview->property("status").toInt(),1); }
            if(i==3) { QVERIFY(visualText(card,QStringLiteral("设计规范.pdf"))); QVERIFY(visualText(card,QStringLiteral("2 个文件"))); }
            if(i==4) { QVERIFY(visualText(card,"#D7EDBF")); QCOMPARE(card->property("color").value<QColor>(),QColor("#d7edbf")); }
            if(i==1 || i==3) {
                std::function<QQuickItem*(QQuickItem*)> findIcon=[&](QQuickItem *parent)->QQuickItem* {
                    if(parent->property("name").toString()==(i==1 ? "link" : "file")) return parent;
                    for(auto *child:parent->childItems()) if(auto *found=findIcon(child)) return found;
                    return nullptr;
                };
                auto *icon=findIcon(card); QVERIFY(icon);
                QVERIFY2(icon->width()>=30 && icon->height()>=30,qPrintable(QString("Icon geometry %1x%2").arg(icon->width()).arg(icon->height())));
                const auto strokesVisible=[&] {
                    const auto frame=host.window()->grabWindow();
                    const auto rect=visibleSceneRect(icon).toAlignedRect().intersected(frame.rect());
                    const auto ink=icon->property("color").value<QColor>();
                    int pixels=0;
                    for(int y=rect.top();y<=rect.bottom();++y) for(int x=rect.left();x<=rect.right();++x) {
                        const auto pixel=frame.pixelColor(x,y);
                        if(qAbs(pixel.red()-ink.red())<20 && qAbs(pixel.green()-ink.green())<20 && qAbs(pixel.blue()-ink.blue())<20) ++pixels;
                    }
                    return pixels>8;
                };
                QTRY_VERIFY(strokesVisible());
            }
        }
        QCOMPARE(board.resolve("text").getMimeData()->data("application/x-p02"),QByteArray("original-mime"));
        QTRY_VERIFY(!host.window()->grabWindow().isNull());
        QVERIFY(host.window()->grabWindow().save(QDir(RuntimeProfile::rootDir()).filePath("artifacts/p02c-types-light.png")));
        host.hidePanel();
    }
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
    void toolbarNavigationPreservesOpaqueBoardIds() {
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
    void toolbarSearchEntryExpandsClearsAndRetainsFocus() {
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
        QTest::keyClick(host.window(),Qt::Key_Escape);
        QTRY_VERIFY(!host.window()->isVisible());
    }
    void toolbarControlsRemainReachableAtNarrowSizes() {
        ClipboardBoardSession history("P02b-narrow"),favorites("P02b-narrow-favorites"),custom("P02b-narrow-custom");
        const QString opaque=QStringLiteral("这里是很长很长且仍应可以选择的自定义分组");
        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites},{opaque,&custom}},&history,&favorites);
        QuickPanelHost host(&application); QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel(); QCoreApplication::processEvents();
        auto *toolbar=visualItem(host.window()->contentItem(),"panelToolbar"); QVERIFY(toolbar);
        auto *nav=visualItem(toolbar,"boardNavigation"); QVERIFY(nav);
        auto *search=visualItem(toolbar,"searchField"); QVERIFY(search);
        auto *hide=visualItem(toolbar,"hidePanelButton"); QVERIFY(hide);
        const auto fullyVisible=[](QQuickItem *item) { return visibleSceneRect(item).contains(item->mapRectToScene(QRectF(0,0,item->width(),item->height())).adjusted(1,1,-1,-1)); };
        for(const auto size:{QSize(1440,360),QSize(800,360),QSize(300,200),QSize(268,168)}) {
            host.window()->resize(size);
            auto *surface=visualItem(host.window()->contentItem(),"panelSurface"); QVERIFY(surface);
            QTRY_COMPARE(surface->width(),size.width()-16.0);
            QTRY_VERIFY(fullyVisible(search)); QTRY_VERIFY(fullyVisible(hide));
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
                wheelQuickItem(host.window(),nav,QPoint(-600,0));
                QTRY_VERIFY(!nav->property("moving").toBool());
                QTRY_VERIFY2((selected=visualItem(toolbar,"boardButton:"+opaque)) && fullyVisible(selected),
                    qPrintable(QString("window=%1, navigation width=%2 content=%3 x=%4")
                        .arg(size.width()).arg(nav->width()).arg(nav->property("contentWidth").toReal()).arg(nav->property("contentX").toReal())));
                clickQuickItem(host.window(),selected);
                QTRY_COMPARE(host.selectedBoard(),opaque);
                clickQuickItem(host.window(),search);
                QTRY_VERIFY(toolbar->property("searchExpanded").toBool());
                QTRY_VERIFY(fullyVisible(search)); QTRY_VERIFY(fullyVisible(hide));
                QTRY_VERIFY(fullyVisible(selected));
            }
        }
        host.hidePanel();
    }
    void toolbarKeyboardFocusRevealsClippedBoardsWithoutSelecting() {
        ClipboardBoardSession history("P02b-tab"),favorites("P02b-tab-favorites"),custom("P02b-tab-custom");
        const QString opaque=QStringLiteral("键盘应可完整选择的很长自定义分组");
        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites},{opaque,&custom}},&history,&favorites);
        QSignalSpy publication(&application,&ClipboardApplication::publicationFailed);
        QuickPanelHost host(&application); QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel();
        QCoreApplication::processEvents();
        host.window()->resize(QSize(268,168));
        auto *surface=visualItem(host.window()->contentItem(),"panelSurface"); QVERIFY(surface);
        QTRY_COMPARE(surface->width(),252.0);
        auto *toolbar=visualItem(host.window()->contentItem(),"panelToolbar"); QVERIFY(toolbar);
        auto *search=visualItem(toolbar,"searchField"); QVERIFY(search);
        QTRY_VERIFY2(visibleSceneRect(search).width()>20,qPrintable(QString("search visible=%1 rect=%2,%3 %4x%5 window=%6x%7 toolbar=%8x%9 at %10,%11")
            .arg(search->isVisible()).arg(search->mapToScene(QPointF()).x()).arg(search->mapToScene(QPointF()).y())
            .arg(search->width()).arg(search->height()).arg(host.window()->width()).arg(host.window()->height())
            .arg(toolbar->width()).arg(toolbar->height()).arg(toolbar->x()).arg(toolbar->y())));
        clickQuickItem(host.window(),search);
        QTRY_VERIFY(toolbar->property("searchExpanded").toBool());
        const auto fullyVisible=[](QQuickItem *item) { return visibleSceneRect(item).contains(item->mapRectToScene(QRectF(0,0,item->width(),item->height())).adjusted(1,1,-1,-1)); };
        for(const auto &id:QStringList{"Clipboard","Stared",opaque}) {
            QTest::keyClick(host.window(),Qt::Key_Tab);
            QQuickItem *button=nullptr;
            QTRY_VERIFY((button=visualItem(toolbar,"boardButton:"+id)) && button->hasActiveFocus());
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
    void toolbarBacktabShowsCompactSearchFocus() {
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
        QVERIFY(border->property("width").toReal()>0);
        host.hidePanel();
    }
    void toolbarTitlesAndTooltipsDisplayLiteralMarkup() {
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
    void toolbarTitleMarkupNeverLoadsImages() {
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
    void toolbarCapturesLightDarkAndInteractionStates() {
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
                QTRY_COMPARE(surface->width(),size.width()-16.0);
                QTRY_COMPARE(surface->height(),size.height()-16.0);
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
            }
            host.hidePanel();
        }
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
                property var navigationBoards: []
                property string selectedBoard: "history"
                property string status: ""
                property var itemModel
                signal pasteCommand(string itemId, bool plainText)
                function pasteItem(id, plain) { pasteCommand(id, plain); return true }
                function preparePreview(id) {}
                function setSearch(text) {}
                function selectBoard(id) { selectedBoard = id }
                function hidePanel() {}
            })",QUrl());
        probe.reset(probeComponent.create());
        QVERIFY2(probe,qPrintable(probeComponent.errorString()));
        probe->setProperty("itemModel",QVariant::fromValue<QObject*>(&model));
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
        search->forceActiveFocus();
        QTRY_VERIFY(search->hasActiveFocus());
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
        auto *favorite=visualItem(window->contentItem(),"boardButton:favorites"); QVERIFY(favorite);
        clickQuickItem(window,favorite);
        QTRY_COMPARE(probe->property("selectedBoard").toString(),QString("favorites"));
        QTRY_VERIFY(search->hasActiveFocus());
        QTest::keyClick(window,Qt::Key_Return);
        QTRY_COMPARE(commands.count(),4);
        QCOMPARE(commands.at(3).at(0).toString(),QString("command-item"));
        QCOMPARE(commands.at(3).at(1).toBool(),false);
        QInputMethodEvent composing(QStringLiteral("中"),{});
        QCoreApplication::sendEvent(search,&composing);
        QVERIFY(search->property("inputMethodComposing").toBool());
        QTest::keyClick(window,Qt::Key_Return,Qt::ShiftModifier);
        QCOMPARE(commands.count(),4);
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
