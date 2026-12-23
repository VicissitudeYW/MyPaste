// input: Shared application fixtures and card layout, image presentation and theme contracts.
// output: Card, image, theme and clipboard panel scrolling contracts.
// pos: Isolated synthetic contracts; QTest registration stays in ApplicationContracts.h.
// update: Keep tests/quick/README.md and the relevant verification notes in sync.
#include "ApplicationContractsSupport.h"

#if (defined(MPASTE_ENABLE_QUICK_UI))
namespace {
    QQuickItem *visibleCardText(QQuickItem *parent,const QString &value) {
        if(!parent->isVisible()) return nullptr;
        if(parent->property("textFormat").isValid() && parent->property("text").toString()==value
            && !visibleSceneRect(parent).isEmpty()) return parent;
        for(auto *child:parent->childItems())
            if(auto *found=visibleCardText(child,value)) return found;
        return nullptr;
    }
}

    void ApplicationContracts::cardsMatchLightReferenceGeometryAndContent() {
        auto *settings=MPasteSettings::getInst();
        const auto previousTheme=settings->getThemeMode();
        const auto restoreTheme=qScopeGuard([&] { settings->setThemeMode(previousTheme); });
        settings->setThemeMode(MPasteSettings::ThemeLight);
        const bool baseline=qEnvironmentVariableIntValue("MPASTE_P03L_CAPTURE_BASELINE")==1;
        // The offscreen font database is deliberately sparse. Register only this fixture's
        // installed Windows faces, then release them after the host/engine are destroyed.
        QList<int> localFonts;
        QJsonArray localFontInputs;
        const auto releaseFonts=qScopeGuard([&] {
            for(const int id:localFonts) QFontDatabase::removeApplicationFont(id);
        });
#ifdef Q_OS_WIN
        if(QGuiApplication::platformName().startsWith("offscreen")) {
            const QDir fonts(QDir(qEnvironmentVariable("WINDIR","C:/Windows")).filePath("Fonts"));
            for(const auto &name:{"segoeui.ttf","seguisb.ttf"}) {
                QFile input(fonts.filePath(QString::fromLatin1(name)));
                QVERIFY2(input.open(QIODevice::ReadOnly),qPrintable(input.fileName()));
                const auto bytes=input.readAll();
                const int id=QFontDatabase::addApplicationFont(input.fileName());
                QVERIFY(id>=0); localFonts.append(id);
                localFontInputs.append(QJsonObject{{"path",input.fileName()},{"id",id},
                    {"sha256",QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex())},
                    {"families",QJsonArray::fromStringList(QFontDatabase::applicationFontFamilies(id))}});
            }
        }
#endif
        const QDateTime copiedAt=QDateTime::fromString("2026-12-07T08:00:00Z",Qt::ISODate);
        const QString body=QStringLiteral("Paste extends system clipboard capacity and stores everything you copy on your Mac, iPhone, and iPad so you can use it whenever you need it again.\n\nAll data is securely stored locally on your devices and in your private iCloud for a real-time sync.");
        ClipboardBoardSession board("P03l-reference-light");
        auto map=sample("p03l-map","https://maps.apple.com/address?synthetic=1");
        map.setUrl("https://maps.apple.com/address?synthetic=1"); map.setTitle("Hillstone Restaurant");
        auto link=sample("p03l-link","https://kvellhome.com/lookbook");
        link.setUrl("https://kvellhome.com/lookbook"); link.setTitle(QStringLiteral("OMA’s office furniture line"));
        auto text=sample("p03l-text",body);
        // Original vector artwork exercises real thumbnail/provider layout; no reference pixels are embedded.
        const auto media=[](int kind) {
            QImage image(320,180,QImage::Format_ARGB32); image.fill(QColor("#e6e4df"));
            QPainter painter(&image); painter.setRenderHint(QPainter::Antialiasing);
            painter.setPen(Qt::NoPen);
            if(kind==0) {
                painter.fillRect(0,0,320,180,QColor("#c8e5ec"));
                painter.setPen(QPen(QColor("#fffdf7"),25));
                painter.drawLine(15,180,155,0); painter.drawLine(0,70,320,150);
                painter.setPen(QPen(QColor("#dfd9c7"),2)); painter.drawLine(15,180,155,0);
                painter.setPen(Qt::NoPen); painter.setBrush(QColor("#f9b64a")); painter.drawEllipse(QPointF(153,96),8,8);
            } else if(kind==1) {
                painter.fillRect(0,100,320,80,QColor("#c3b1a3"));
                painter.setBrush(QColor("#b99584")); painter.drawRoundedRect(QRectF(134,36,100,90),30,30);
                painter.setBrush(QColor("#d2ae9a")); painter.drawRoundedRect(QRectF(113,95,132,38),16,16);
                painter.setPen(QPen(QColor("#75655e"),4));
                painter.drawLine(137,129,126,172); painter.drawLine(221,129,235,172);
                painter.setPen(Qt::NoPen); painter.setBrush(QColor("#eeebe4")); painter.drawRect(QRectF(0,49,76,88));
            } else if(kind==2) {
                painter.fillRect(0,0,320,180,QColor("#bad8e0"));
                painter.fillRect(0,96,320,84,QColor("#6d9d7c"));
                painter.setBrush(QColor("#3e705b"));
                painter.drawPolygon(QPolygonF{QPointF(0,135),QPointF(105,39),QPointF(212,180),QPointF(0,180)});
                painter.setBrush(QColor("#c7b28c"));
                painter.drawPolygon(QPolygonF{QPointF(162,180),QPointF(320,106),QPointF(320,180)});
            } else {
                painter.setBrush(QColor("#42a9d0")); painter.drawRect(QRectF(123,20,77,139));
                painter.setBrush(QColor("#faf8ef")); painter.drawEllipse(QRectF(144,70,37,48));
                painter.setPen(QPen(QColor("#e0f0f6"),3)); painter.drawLine(136,39,187,39);
            }
            painter.end(); return QPixmap::fromImage(image);
        };
        map.setThumbnail(media(0)); link.setThumbnail(media(1));
        QMimeData photoMime; photoMime.setImageData(media(2).toImage());
        ClipboardItem photo(QPixmap(),&photoMime); photo.setName("p03l-photo"); photo.setThumbnail(media(2));
        auto book=sample("p03l-book","https://book.apple.com/book/alice-synthetic");
        book.setUrl("https://book.apple.com/book/alice-synthetic");
        book.setTitle(QStringLiteral("Alice’s Adventure in Wonderland")); book.setThumbnail(media(3));
        const QStringList ids{"p03l-map","p03l-link","p03l-text","p03l-photo","p03l-book"};
        const QStringList sources{"Maps","Safari","Notes","Photos","Books"};
        const QStringList targetColors{"#34c759","#0088ff","#f2b600","#ff383c","#ff8d28"};
        QStringList iconColors = targetColors;
        iconColors[2] = QStringLiteral("#2563eb"); // Verify that the Notes header borrows some of its real icon color.
        QMap<QString,QMap<QString,QByteArray>> originalMime;
        int sourceIndex=0;
        for(auto item:{map,link,text,photo,book}) {
            // Stable original glyphs deliberately differ from proprietary macOS source icons.
            QPixmap icon(64,64); icon.fill(Qt::transparent);
            QPainter painter(&icon); painter.setRenderHint(QPainter::Antialiasing);
            painter.setPen(Qt::NoPen); painter.setBrush(QColor("#fffdf7"));
            painter.drawRoundedRect(QRectF(4,4,56,56),10,10);
            painter.setPen(QPen(QColor(iconColors.at(sourceIndex)),5));
            if(sourceIndex%2) painter.drawEllipse(QRectF(16,16,32,32));
            else { painter.drawLine(17,21,47,21); painter.drawLine(17,32,47,32); painter.drawLine(17,43,40,43); }
            painter.end(); item.setIcon(icon); item.setSourceApp(sources.at(sourceIndex++));
            item.setTime(copiedAt); originalMime.insert(item.getName(),exactMimePayloads(item));
            QVERIFY(board.appendLoaded(item));
        }
        ClipboardApplication application({{"Clipboard",&board}},&board,nullptr);
        QuickPanelHost host(&application); QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel();
        const auto hide=qScopeGuard([&] { host.hidePanel(); });
        auto *window=host.window(); QVERIFY(window);
        auto *list=window->findChild<QQuickItem*>("clipList"); QVERIFY(list);
        auto *surface=window->findChild<QQuickItem*>("panelSurface"); QVERIFY(surface);
        QCOMPARE(window->property("textFallbackIconUrl").toString(), QuickCardIcons::notepadIconUrl());
        const QColor fallbackAccent = QuickCardIcons::notepadIconAccentColor();
        QCOMPARE(window->property("textFallbackIconAccent").toString(),
            fallbackAccent.isValid() ? fallbackAccent.name(QColor::HexRgb) : QString());
        QCoreApplication::processEvents(); window->resize(1720,368);
        QTRY_COMPARE(window->size(),QSize(1720,368));
        QTRY_COMPARE(list->property("count").toInt(),ids.size());
        for(int i=0;i<ids.size();++i) {
            QVERIFY(list->setProperty("currentIndex",i));
            QQuickItem *card=nullptr;
            QTRY_VERIFY((card=qobject_cast<QQuickItem*>(list->property("currentItem").value<QObject*>())));
            QTRY_COMPARE(card->property("stableId").toString(),ids.at(i));
            if(i!=2) {
                auto *image=visualItem(card,"cardImage"); QVERIFY(image);
                QTRY_COMPARE(image->property("status").toInt(),1);
                QCOMPARE(image->property("fillMode").toInt(),1); // Image.PreserveAspectFit
                if(i!=3) QTRY_VERIFY(card->property("linkMediaReady").toBool());
            }
        }
        // Initial host show schedules a geometry correction; settle it before the final fixed-size capture.
        window->resize(1720,368);
        QTRY_COMPARE(window->size(),QSize(1720,368));
        QList<QQuickItem*> layoutAncestors;
        for(auto *item=list;item;item=item->parentItem()) layoutAncestors.prepend(item);
        for(auto *item:layoutAncestors) item->ensurePolished();
        QVERIFY(list->setProperty("currentIndex",0));
        QVERIFY(QMetaObject::invokeMethod(list,"forceLayout"));
        QVERIFY(QMetaObject::invokeMethod(list,"positionViewAtBeginning"));
        QTRY_VERIFY(list->property("atXBeginning").toBool());
        QTRY_VERIFY(qAbs(list->property("contentX").toReal()-list->property("originX").toReal())<=0.5);
        auto *clock=window->findChild<QObject*>("cardTimeClock"); QVERIFY(clock);
        QVERIFY(clock->setProperty("running",false));
        const qreal displayTime=copiedAt.addSecs(180).toMSecsSinceEpoch();
        QVERIFY(window->setProperty("displayTimeMs",displayTime));
        QTest::mouseMove(window,QPoint(1,window->height()/2));
        QCoreApplication::processEvents();
        const auto rectJson=[](const QRectF &rect) {
            return QJsonObject{{"x",rect.x()},{"y",rect.y()},{"width",rect.width()},{"height",rect.height()}};
        };
        const auto itemRect=[](QQuickItem *item) { return item->mapRectToScene(QRectF(0,0,item->width(),item->height())); };
        auto *toolbar=window->findChild<QQuickItem*>("panelToolbar"); QVERIFY(toolbar);
        auto *pill=visualItem(toolbar,"boardButtonBackground:"+host.selectedBoard()); QVERIFY(pill);
        QTRY_VERIFY(!visibleSceneRect(toolbar).isEmpty() && !visibleSceneRect(pill).isEmpty());
        const qreal toolbarTopInset=itemRect(toolbar).top()-itemRect(surface).top();
        const qreal toolbarCardGap=itemRect(list).top()-itemRect(toolbar).bottom();
        const qreal cardBottomInset=itemRect(surface).bottom()-itemRect(list).bottom();
        QJsonArray cards;
        QList<QQuickItem*> renderedCards;
        for(int i=0;i<ids.size();++i) {
            auto *card=visualItem(list,"clipboardCard:"+ids.at(i)); QVERIFY(card);
            QTRY_VERIFY(visibleSceneRect(card).width()>=card->width()-0.5);
            QTRY_VERIFY(visibleSceneRect(card).height()>=card->height()-0.5);
            QVERIFY(!card->property("compact").toBool()); QVERIFY(!card->property("shortCard").toBool());
            auto *header=visualItem(card,"cardDragHandle"); QVERIFY(header);
            auto *type=visualItem(card,"cardType"); QVERIFY(type);
            auto *time=visualItem(card,"cardTime"); QVERIFY(time);
            auto *viewport=visualItem(card,"cardContentViewport"); QVERIFY(viewport);
            auto *sourceIcon=visualItem(card,"cardSourceAppIcon"); QVERIFY(sourceIcon);
            QTRY_COMPARE(sourceIcon->property("status").toInt(),1);
            QVERIFY(sourceIcon->isVisible() && !visibleSceneRect(sourceIcon).isEmpty());
            const QColor iconAccent(card->property("appIconAccent").toString());
            QVERIFY(iconAccent.isValid());
            const QColor expectedHeader = iconAccent;
            const QColor actualHeader = card->property("headerColor").value<QColor>();
            QVERIFY(qAbs(actualHeader.red() - expectedHeader.red()) <= 1);
            QVERIFY(qAbs(actualHeader.green() - expectedHeader.green()) <= 1);
            QVERIFY(qAbs(actualHeader.blue() - expectedHeader.blue()) <= 1);
            if (i == 2) QVERIFY(iconAccent.blue() > iconAccent.red());
            QVERIFY(type->isVisible() && !visibleSceneRect(type).isEmpty());
            QVERIFY(time->isVisible() && !visibleSceneRect(time).isEmpty());
            QVERIFY(viewport->isVisible() && !visibleSceneRect(viewport).isEmpty());
            QCOMPARE(card->property("displayTimeMs").toReal(),displayTime);
            QCOMPARE(time->property("text").toString(),QStringLiteral("3 分钟"));
            QCOMPARE(exactMimePayloads(board.resolve(ids.at(i))),originalMime.value(ids.at(i)));
            const QFont typeFont=type->property("font").value<QFont>();
            const QFont timeFont=time->property("font").value<QFont>();
            QJsonObject entry{{"id",ids.at(i)},{"source",sources.at(i)},{"card",rectJson(itemRect(card))},
                {"header",rectJson(itemRect(header))},{"viewport",rectJson(itemRect(viewport))},
                {"sourceIcon",rectJson(itemRect(sourceIcon))},{"headerColor",card->property("headerColor").value<QColor>().name()},
                {"iconAccent",iconAccent.name()},
                {"typeFontFamily",typeFont.family()},{"typeFontResolvedFamily",QFontInfo(typeFont).family()},
                {"typeFontPixelSize",typeFont.pixelSize()},{"timeFontPixelSize",timeFont.pixelSize()},
                {"typeBaselineY",type->mapToScene(QPointF(0,type->baselineOffset())).y()},
                {"timeBaselineY",time->mapToScene(QPointF(0,time->baselineOffset())).y()}};
            if(i==2) {
                auto *bodyText=visualItem(card,"cardText"); QVERIFY(bodyText);
                QVERIFY(bodyText->isVisible() && !visibleSceneRect(bodyText).isEmpty());
                QCOMPARE(bodyText->property("text").toString(),body);
                QCOMPARE(bodyText->property("textFormat").toInt(),int(Qt::PlainText));
                const QFont font=bodyText->property("font").value<QFont>();
                QCOMPARE(font.family(),host.uiFontFamily());
                entry.insert("body",rectJson(itemRect(bodyText)));
                entry.insert("bodyVisible",rectJson(visibleSceneRect(bodyText)));
                entry.insert("bodyText",body); entry.insert("bodyFontFamily",font.family());
                entry.insert("bodyFontResolvedFamily",QFontInfo(font).family());
                entry.insert("bodyFontPixelSize",font.pixelSize()); entry.insert("bodyFontWeight",int(font.weight()));
                entry.insert("bodyFontExactMatch",QFontInfo(font).exactMatch());
                entry.insert("bodyLineHeight",bodyText->property("lineHeight").toReal());
                entry.insert("bodyLineHeightMode",bodyText->property("lineHeightMode").toInt());
                entry.insert("bodyLineCount",bodyText->property("lineCount").toInt());
                entry.insert("bodyImplicitHeight",bodyText->implicitHeight());
                entry.insert("viewportContentHeight",viewport->property("contentHeight").toReal());
            } else {
                auto *image=visualItem(card,"cardImage"); QVERIFY(image);
                QVERIFY(image->isVisible() && !visibleSceneRect(image).isEmpty());
                entry.insert("media",rectJson(itemRect(image)));
                entry.insert("mediaVisible",rectJson(visibleSceneRect(image)));
                entry.insert("mediaPaintedWidth",image->property("paintedWidth").toReal());
                entry.insert("mediaPaintedHeight",image->property("paintedHeight").toReal());
                if(i!=3) {
                    auto *title=visibleCardText(card,board.resolve(ids.at(i)).getTitle()); QVERIFY(title);
                    QVERIFY(title->isVisible() && !visibleSceneRect(title).isEmpty());
                    QVERIFY(itemRect(title).top()>=itemRect(image).bottom()-0.5);
                    const QFont font=title->property("font").value<QFont>();
                    entry.insert("linkTitle",rectJson(itemRect(title)));
                    entry.insert("linkTitleVisible",rectJson(visibleSceneRect(title)));
                    entry.insert("linkTitleFontPixelSize",font.pixelSize());
                    entry.insert("linkTitleFontWeight",int(font.weight()));
                    entry.insert("linkTitleFontFamily",font.family());
                    entry.insert("linkTitleResolvedFamily",QFontInfo(font).family());
                    entry.insert("linkTitleLineCount",title->property("lineCount").toInt());
                }
            }
            cards.append(entry); renderedCards.append(card);
        }
        auto *panelLayer=visualItem(window->contentItem(),"panelLayer"); QVERIFY(panelLayer);
        QTRY_COMPARE(panelLayer->opacity(),qreal(1));
        for(auto *card:renderedCards) {
            auto *outline=visualItem(card,"cardSelectionBorder"); QVERIFY(outline);
            QTRY_COMPARE(QQmlProperty(outline,"border.width").read().toReal(),
                         card->property("selectionBorderWidth").toReal());
            QTRY_COMPARE(QQmlProperty(outline,"border.color").read().value<QColor>(),
                         card->property("selectionBorderColor").value<QColor>());
        }
        QImage frame; QTRY_VERIFY(!(frame=window->grabWindow()).isNull());
        const QDir artifacts(QDir(RuntimeProfile::rootDir()).filePath("artifacts"));
        QVERIFY(QDir().mkpath(artifacts.path()));
        QVERIFY(frame.save(artifacts.filePath("p03l-reference-light.png"),"PNG"));
        QJsonObject fadeEvidence;
        if(!baseline) {
            auto *note=renderedCards.at(2);
            auto *viewport=visualItem(note,"cardContentViewport"); QVERIFY(viewport);
            auto *fade=visualItem(note,"cardTextOverflowFade"); QVERIFY(fade);
            QTRY_VERIFY(fade->isVisible()); QCOMPARE(fade->parentItem(),viewport);
            QVERIFY(!fade->isEnabled()); QCOMPARE(fade->opacity(),qreal(1));
            const QRect fadePixels=itemRect(fade).toAlignedRect().intersected(frame.rect());
            QVERIFY(fade->setProperty("opacity",0)); QCoreApplication::processEvents();
            QImage noFade; QTRY_VERIFY(!(noFade=window->grabWindow()).isNull());
            QVERIFY(noFade.save(artifacts.filePath("p03o-notes-no-fade.png"),"PNG"));
            QVERIFY(fade->setProperty("opacity",1)); QCoreApplication::processEvents();
            QImage withFade; QTRY_VERIFY(!(withFade=window->grabWindow()).isNull());
            QVERIFY(withFade.save(artifacts.filePath("p03o-notes-with-fade.png"),"PNG"));
            int changed=0,brightenedInk=0,outside=0;
            QRect changedBounds;
            for(int y=0;y<frame.height();++y) for(int x=0;x<frame.width();++x) {
                const QColor before=noFade.pixelColor(x,y),after=withFade.pixelColor(x,y);
                if(before==after) continue;
                ++changed; changedBounds=changedBounds.united(QRect(x,y,1,1));
                if(!fadePixels.contains(x,y)) ++outside;
                if(x<fadePixels.right()-10 && y>fadePixels.center().y()
                    && before.lightness()<150 && after.lightness()>before.lightness()+20) ++brightenedInk;
            }
            QVERIFY(changed>20); QVERIFY(brightenedInk>20); QCOMPARE(outside,0);
            // Deliver a synthetic wheel directly into the fade's lower region.
            const auto point=fade->mapToScene(QPointF(fade->width()/2,fade->height()-4));
            QWheelEvent wheel(point,window->mapToGlobal(point),QPoint(),QPoint(0,-120),
                Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
            wheel.setTimestamp(QTest::lastMouseTimestamp+=20);
            QCoreApplication::sendEvent(window,&wheel);
            QTRY_VERIFY(viewport->property("contentY").toReal()>0);
            const qreal wheelContentY=viewport->property("contentY").toReal();
            QVERIFY(viewport->setProperty("contentY",viewport->property("contentHeight").toReal()-viewport->height()));
            QTRY_VERIFY(viewport->property("atYEnd").toBool()); QTRY_VERIFY(!fade->isVisible());
            QVERIFY(viewport->setProperty("contentY",0)); QTRY_VERIFY(fade->isVisible());
            fadeEvidence={{"rect",rectJson(itemRect(fade))},{"changedPixels",changed},
                {"brightenedBottomInkPixels",brightenedInk},{"changedOutsideFade",outside},
                {"changedBounds",rectJson(changedBounds)},{"wheelContentY",wheelContentY},
                {"hiddenAtBottom",true},{"restoredAtTop",true}};
            QCOMPARE(exactMimePayloads(board.resolve(ids.at(2))),originalMime.value(ids.at(2)));
        }
        const QFont windowFont=window->property("font").value<QFont>();
        const QJsonObject evidence{{"schemaVersion",3},{"baseline",baseline},{"fixtureVersion","p03o-controlled-font-v3"},
            {"fixtureLocalFontInputs",localFontInputs},{"fontRegistrationLifetime","This method only; removed after QuickPanelHost destruction."},
            {"textOverflowFade",fadeEvidence},
            {"qtVersion",qVersion()},{"platform",QGuiApplication::platformName()},
            {"backendRequested",qEnvironmentVariable("QT_QUICK_BACKEND")},
            {"sceneGraphBackend",QQuickWindow::sceneGraphBackend()},
            {"window",rectJson(QRectF(QPointF(),window->size()))},{"surface",rectJson(itemRect(surface))},
            {"toolbar",rectJson(itemRect(toolbar))},{"selectedBoardPill",rectJson(itemRect(pill))},
            {"toolbarTopInset",toolbarTopInset},{"toolbarCardGap",toolbarCardGap},{"cardBottomInset",cardBottomInset},
            {"list",rectJson(itemRect(list))},{"listSpacing",list->property("spacing").toReal()},
            {"windowDevicePixelRatio",window->devicePixelRatio()},
            {"captureWidth",frame.width()},{"captureHeight",frame.height()},{"captureMetadataDpr",frame.devicePixelRatio()},
            {"captureScaleX",qreal(frame.width())/window->width()},{"captureScaleY",qreal(frame.height())/window->height()},
            {"uiFontFamilyRequested",host.uiFontFamily()},{"windowFontResolvedFamily",QFontInfo(windowFont).family()},
            {"copiedAtUtc",copiedAt.toString(Qt::ISODate)},{"displayTimeMs",displayTime},
            {"referenceBodyTranscription","Visible English prose only; reference image counter is not used as a payload-length oracle."},
            {"mediaAndIcons","Original QPainter synthetic artwork; no official screenshot pixels or proprietary source icons."},
            {"cards",cards}};
        QSaveFile output(artifacts.filePath("p03l-reference-light.json"));
        QVERIFY(output.open(QIODevice::WriteOnly));
        const auto bytes=QJsonDocument(evidence).toJson(QJsonDocument::Indented);
        QCOMPARE(output.write(bytes),qint64(bytes.size())); QVERIFY(output.commit());
        if(!baseline) {
            // Engineering targets use one reference-card-width normalization, not official DIP claims.
            QCOMPARE(list->property("spacing").toReal(),qreal(25));
            QVERIFY(qAbs(itemRect(list).left()-itemRect(surface).left()-25)<=0.5);
            QVERIFY(qAbs(toolbarTopInset-17)<=0.5);
            QVERIFY(qAbs(toolbar->height()-30)<=0.5);
            QVERIFY(qAbs(pill->height()-30)<=0.5);
            QVERIFY(qAbs(toolbarCardGap-24)<=0.5);
            QVERIFY(qAbs(cardBottomInset-(26+12))<=0.5);
            QCOMPARE(cards.at(2).toObject().value("bodyFontPixelSize").toInt(),15);
            for(int i=0;i<renderedCards.size();++i) {
                const auto *card=renderedCards.at(i);
                QVERIFY(qAbs(card->width()-card->height())<=0.5);
                QVERIFY(qAbs(card->width()-list->height())<=0.5);
                QVERIFY(qAbs(card->property("headerHeight").toReal()-56)<=0.5);
                if(i!=2 && i!=3) {
                    const auto entry=cards.at(i).toObject();
                    QCOMPARE(entry.value("linkTitleFontPixelSize").toInt(),15);
                    QCOMPARE(entry.value("linkTitleFontWeight").toInt(),int(QFont::DemiBold));
                    QCOMPARE(entry.value("linkTitleFontFamily").toString(),host.uiFontFamily());
                }
            }
        }
    }

#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::sourceApplicationIconsRetainHighDpiPixels() {
        QTemporaryDir temporary; QVERIFY(temporary.isValid());
        QMimeData mime; mime.setText(QStringLiteral("icon-resolution"));
        QPixmap icon(256,256); icon.fill(QColor("#4785c4"));
        ClipboardItem item(icon,&mime); item.setName(QStringLiteral("source-icon"));
        item.setSourceApp(QStringLiteral("Notepad"));
        LocalSaver saver;
        const QString path=temporary.filePath(QStringLiteral("source-icon.mpaste"));
        QVERIFY(saver.saveToFile(item,path));
        const auto loaded=saver.loadFromFileLight(path,false);
        QVERIFY(!loaded.isMimeDataLoaded());
        QCOMPARE(loaded.getSourceApp(),QStringLiteral("Notepad"));
        QCOMPARE(loaded.getIcon().size(),QSize(256,256));
#ifdef Q_OS_WIN
        wchar_t systemDir[MAX_PATH];
        const UINT length = GetSystemDirectoryW(systemDir, MAX_PATH);
        QVERIFY(length > 0 && length < MAX_PATH);
        const QString iconPath = QString::fromWCharArray(systemDir, int(length))
            + QStringLiteral("\\notepad.exe");
        HICON lowIcon = nullptr;
        QVERIFY(ExtractIconExW(reinterpret_cast<LPCWSTR>(iconPath.utf16()), 0, &lowIcon, nullptr, 1) == 1);
        QVERIFY(lowIcon);
        const QImage lowImage = QImage::fromHICON(lowIcon);
        DestroyIcon(lowIcon);
        const QImage upgraded = QuickCardIcons::visibleImage(lowImage);
        QVERIFY(upgraded.width() > lowImage.width());
        QVERIFY(upgraded.width() >= 128);
#endif
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::cardsUseTypeSpecificLayoutsAndLiteralTitles() {
        auto *settings=MPasteSettings::getInst(); const auto theme=settings->getThemeMode();
        const auto restoreTheme=qScopeGuard([&] { settings->setThemeMode(theme); });
        settings->setThemeMode(MPasteSettings::ThemeLight);
        const bool baseline=qEnvironmentVariableIntValue("MPASTE_P03M_CAPTURE_BASELINE")==1;
        QList<int> localFonts;
        QJsonArray localFontInputs;
        const auto releaseFonts=qScopeGuard([&] {
            for(const int id:localFonts) QFontDatabase::removeApplicationFont(id);
        });
#ifdef Q_OS_WIN
        if(QGuiApplication::platformName().startsWith("offscreen")) {
            const QDir fonts(QDir(qEnvironmentVariable("WINDIR","C:/Windows")).filePath("Fonts"));
            for(const auto &name:{"segoeui.ttf","seguisb.ttf"}) {
                QFile input(fonts.filePath(QString::fromLatin1(name)));
                QVERIFY2(input.open(QIODevice::ReadOnly),qPrintable(input.fileName()));
                const auto bytes=input.readAll();
                const int id=QFontDatabase::addApplicationFont(input.fileName());
                QVERIFY(id>=0); localFonts.append(id);
                localFontInputs.append(QJsonObject{{"path",input.fileName()},{"id",id},
                    {"sha256",QString::fromLatin1(QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex())},
                    {"families",QJsonArray::fromStringList(QFontDatabase::applicationFontFamilies(id))}});
            }
        }
#endif
        ClipboardBoardSession board("P02c-card-layout");
        const auto copiedAt=QDateTime::fromString("2026-12-07T08:00:00Z",Qt::ISODate);
        auto text=sample("text",QStringLiteral("正文以清晰的层级呈现\n保留完整原始格式"));
        text.setAlias(QStringLiteral("<b>旅行计划</b>")); text.setSourceApp("Notes");
        auto link=sample("link","https://example.com/reading"); link.setTitle(QStringLiteral("阅读清单")); link.setUrl("https://example.com/reading");
        const QString fixturePath = QDir(QString::fromUtf8(QT_TESTCASE_SOURCEDIR))
                                        .filePath(QStringLiteral("tests/quick/fixtures/p03q-coast.png"));
        const QImage pixels(fixturePath);
        QVERIFY2(!pixels.isNull(), "Missing the fixed P03q photo thumbnail fixture");
        QMimeData photo; photo.setImageData(pixels); ClipboardItem image(QPixmap(),&photo); image.setName("image"); image.setThumbnail(QPixmap::fromImage(pixels));
        // A history card gets the original size, never the reduced thumbnail's,
        // and reading this display hint leaves the original MIME unloaded.
        QTemporaryDir photoDir; QVERIFY(photoDir.isValid());
        const QString photoPath = photoDir.filePath("image.mpaste");
        LocalSaver photoSaver;
        QVERIFY(photoSaver.saveToFile(image, photoPath, pixels.scaledToWidth(160)));
        auto lightPhoto = photoSaver.loadFromFileLight(photoPath);
        QVERIFY(!lightPhoto.isMimeDataLoaded());
        QCOMPARE(lightPhoto.knownImagePixelSize(), pixels.size());
        lightPhoto.ensureMimeDataLoaded();
        QVERIFY(lightPhoto.isMimeDataLoaded());
        QCOMPARE(lightPhoto.knownImagePixelSize(), pixels.size());
        QMimeData urls; urls.setUrls({QUrl::fromLocalFile("C:/synthetic/设计规范.pdf"),QUrl::fromLocalFile("C:/synthetic/a.txt")});
        ClipboardItem file(QPixmap(),&urls); file.setName("file");
        QMimeData swatch; swatch.setColorData(QColor("#d7edbf")); ClipboardItem color(QPixmap(),&swatch); color.setName("color");
        QMimeData richMime;
        richMime.setText(QStringLiteral("周末出行\n车票、耳机和一本书。\n周六 · 沿着海边走走"));
        richMime.setHtml(QStringLiteral("<h3 style='margin-top:0'>周末出行</h3><p>车票、耳机和一本书。</p><p><b>周六</b> · 沿着海边走走</p>"));
        ClipboardItem formatted(QPixmap(),&richMime); formatted.setName("rich");
        QTextDocument document; document.setDefaultFont(QApplication::font());
        document.setDocumentMargin(14); document.setHtml(richMime.html()); document.setTextWidth(kCardPreviewWidth);
        QImage richPixels(kCardPreviewWidth,qCeil(document.size().height()),QImage::Format_ARGB32);
        richPixels.fill(Qt::white);
        { QPainter painter(&richPixels); document.drawContents(&painter); }
        formatted.setThumbnail(QPixmap::fromImage(richPixels));
        const QStringList sources{"Notepad","Microsoft Edge","File Explorer","File Explorer","MyPaste","Notepad"};
        int sourceIndex=0;
        for(auto item:{text,link,image,file,color,formatted}) {
            const QString sourceApp=sources.at(sourceIndex++);
            const auto sourceIcon=fixtureApplicationIcon(sourceApp);
            QVERIFY2(!sourceIcon.isNull(),qPrintable(QStringLiteral("Missing real fixture icon for %1").arg(sourceApp)));
            item.setIcon(sourceIcon); item.setSourceApp(sourceApp);
            item.setTime(copiedAt); QVERIFY(board.appendLoaded(item));
        }
        ClipboardApplication app({{"Clipboard",&board}},&board,nullptr); QuickPanelHost host(&app);
        QString error; QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel();
        const auto hide=qScopeGuard([&] { host.hidePanel(); });
        QCoreApplication::processEvents(); host.window()->resize(1720,360);
        auto *list=host.window()->findChild<QQuickItem*>("clipList"); QVERIFY(list);
        QVERIFY(host.window()->setProperty("displayTimeMs",qreal(copiedAt.addSecs(30).toMSecsSinceEpoch())));
        const int copiedAtRole=host.displayModel()->roleNames().key("copiedAt",-1); QVERIFY(copiedAtRole>=0);
        const QStringList types={QStringLiteral("文本"),QStringLiteral("链接"),QStringLiteral("图片"),QStringLiteral("文件"),QStringLiteral("颜色"),QStringLiteral("富文本")};
        for(int i=0;i<types.size();++i) {
            list->setProperty("currentIndex",i);
            QQuickItem *card=nullptr;
            QTRY_VERIFY((card=qobject_cast<QQuickItem*>(list->property("currentItem").value<QObject*>())));
            QTRY_COMPARE(card->property("stableId").toString(),QStringList({"text","link","image","file","color","rich"}).at(i));
            auto *type=visualItem(card,"cardType"); QVERIFY2(type,"The card type header must be visible");
            QCOMPARE(type->property("text").toString(),types.at(i));
            QVERIFY(visibleSceneRect(type).height()>0);
            auto *time=visualItem(card,"cardTime"); QVERIFY(time);
            QVERIFY(!time->property("text").toString().isEmpty());
            QCOMPARE(card->property("displayTimeMs").toReal(),host.window()->property("displayTimeMs").toReal());
            auto *header=visualItem(card,"cardDragHandle"); QVERIFY(header);
            auto *sourceIcon=visualItem(card,"cardSourceAppIcon"); QVERIFY(sourceIcon);
            auto *fallbackIcon=visualItem(card,"cardSourceFallbackIcon"); QVERIFY(fallbackIcon);
            QTRY_VERIFY2(sourceIcon->isVisible(), "The card must display its real source application icon");
            QTRY_VERIFY2(!fallbackIcon->isVisible(), "A resolved source application icon must suppress the generic fallback");
            const int requestedIconPixels=qCeil(sourceIcon->property("iconExtent").toReal()
                * qMax<qreal>(1.0,host.window()->devicePixelRatio()));
            QCOMPARE(sourceIcon->property("sourceSize").toSize(),QSize(requestedIconPixels,requestedIconPixels));
            auto *activeIcon=sourceIcon;
            QVERIFY(visibleSceneRect(activeIcon).center().x()>visibleSceneRect(type).center().x());
            auto *metadata=visualItem(card,"cardMetadata"); QVERIFY(metadata);
            auto *sourceApp=visualItem(card,"cardSourceApp"); QVERIFY(sourceApp);
            QTRY_VERIFY(!metadata->isVisible());
            QVERIFY(!sourceApp->isVisible());
            QCOMPARE(sourceApp->property("text").toString(),card->property("sourceDescription").toString());
            if(!card->property("shortCard").toBool()) {
                const qreal aspect=card->width()/card->height();
                QVERIFY(aspect>=0.75 && aspect<=1.25);
            }
            if(i==0) {
                QCOMPARE(sourceApp->property("text").toString(),QStringLiteral("Notepad"));
                auto *title=visualText(card,QStringLiteral("<b>旅行计划</b>")); QVERIFY(title);
                QCOMPARE(title->property("textFormat").toInt(),int(Qt::PlainText));
                auto *preview=visualItem(card,"cardText"); QVERIFY(preview);
                QCOMPARE(preview->property("text").toString(),text.getNormalizedText());
                QVERIFY(preview->property("visible").toBool());
                const QPointer<QQuickItem> retainedCard(card);
                const QList<QPair<qint64,QString>> ages={
                    {59000,QStringLiteral("刚刚")},{60000,QStringLiteral("1 分钟")},
                    {3599000,QStringLiteral("59 分钟")},{3600000,QStringLiteral("1 小时")}
                };
                for(const auto &age:ages) {
                    const qreal displayTimeMs=copiedAt.toMSecsSinceEpoch()+age.first;
                    QVERIFY(host.window()->setProperty("displayTimeMs",displayTimeMs));
                    QTRY_COMPARE(time->property("text").toString(),age.second);
                    QVERIFY(retainedCard);
                    QCOMPARE(qobject_cast<QQuickItem*>(list->property("currentItem").value<QObject*>()),retainedCard.data());
                    QCOMPARE(card->property("displayTimeMs").toReal(),displayTimeMs);
                    QCOMPARE(card->property("stableId").toString(),QStringLiteral("text"));
                    QCOMPARE(card->property("sourceBoardId").toString(),host.selectedBoard());
                    QCOMPARE(host.displayModel()->data(host.displayModel()->index(0,0),copiedAtRole).toDateTime(),copiedAt);
                    QCOMPARE(board.resolve("text").getTime(),copiedAt);
                }
            }
            if(i==1) QVERIFY(visualText(card,"example.com"));
            if(i==2) { auto *preview=visualItem(card,"cardImage"); QVERIFY(preview); QTRY_COMPARE(preview->property("status").toInt(),1); }
            if(i==3) { QVERIFY(visualText(card,QStringLiteral("设计规范.pdf"))); QVERIFY(visualText(card,QStringLiteral("2 个文件"))); }
            if(i==4) { QVERIFY(visualText(card,"#D7EDBF")); QCOMPARE(card->property("color").value<QColor>(),QColor("#d7edbf")); }
            if(i==0 || i==5) {
                auto *counter=visualItem(card,"cardCharacterCount"); QVERIFY(counter);
                const auto length=i==0 ? text.normalizedTextLength() : formatted.normalizedTextLength();
                QTRY_VERIFY(counter->isVisible());
                QCOMPARE(counter->property("text").toString(),QStringLiteral("%1 个字符").arg(length));
                QVERIFY(visibleSceneRect(counter).height()>=counter->height()-0.5);
            }
            if(i==5) {
                auto *preview=visualItem(card,"cardImage"); QVERIFY(preview);
                QTRY_COMPARE(preview->property("status").toInt(),1);
                QVERIFY(!visualItem(card,"cardText")->isVisible());
                QCOMPARE(board.resolve("rich").getMimeData()->html(),richMime.html());
            }
            if(i==1 || i==3) {
                std::function<QQuickItem*(QQuickItem*)> findIcon=[&](QQuickItem *parent)->QQuickItem* {
                    if(parent->isVisible() && parent->property("name").toString()==(i==1 ? "link" : "file")) return parent;
                    for(auto *child:parent->childItems()) if(auto *found=findIcon(child)) return found;
                    return nullptr;
                };
                auto *icon=findIcon(card); QVERIFY(icon);
                const qreal minimumIconExtent=i==1 ? 22.0 : 30.0;
                QVERIFY2(icon->width()>=minimumIconExtent && icon->height()>=minimumIconExtent,
                    qPrintable(QString("Icon geometry %1x%2").arg(icon->width()).arg(icon->height())));
                const auto strokesVisible=[&] {
                    const auto frame=host.window()->grabWindow();
                    // grabWindow can return physical pixels with QImage DPR=1.
                    // Map through the actual captured surface, not that metadata.
                    const auto logical=visibleSceneRect(icon);
                    const qreal sx=qreal(frame.width())/host.window()->width();
                    const qreal sy=qreal(frame.height())/host.window()->height();
                    const auto rect=QRectF(logical.x()*sx,logical.y()*sy,logical.width()*sx,logical.height()*sy).toAlignedRect().intersected(frame.rect());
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
        const QPointer<QQuickItem> textCard(visualItem(list,"clipboardCard:text"));
        const QPointer<QQuickItem> linkCard(visualItem(list,"clipboardCard:link"));
        QVERIFY(textCard); QVERIFY(linkCard);
        auto *clock=host.window()->findChild<QObject*>("cardTimeClock"); QVERIFY(clock);
        QCOMPARE(host.window()->findChildren<QObject*>("cardTimeClock").size(),1);
        QCOMPARE(clock->property("interval").toInt(),60000);
        QVERIFY(clock->property("repeat").toBool()); QVERIFY(clock->property("running").toBool());
        QSignalSpy ticks(clock,SIGNAL(triggered())); QVERIFY(ticks.isValid());
        const auto restoreInterval=qScopeGuard([&] { clock->setProperty("interval",60000); });
        const auto tickStartedAt=QDateTime::currentMSecsSinceEpoch();
        QVERIFY(clock->setProperty("interval",10));
        QTRY_VERIFY(ticks.count()>0 && host.window()->property("displayTimeMs").toReal()>=tickStartedAt);
        QVERIFY(clock->setProperty("interval",60000));
        QCOMPARE(clock->property("interval").toInt(),60000);
        QVERIFY(textCard); QVERIFY(linkCard);
        QCOMPARE(visualItem(list,"clipboardCard:text"),textCard.data());
        QCOMPARE(visualItem(list,"clipboardCard:link"),linkCard.data());
        for(auto *retainedCard:{textCard.data(),linkCard.data()}) {
            QCOMPARE(retainedCard->property("displayTimeMs").toReal(),host.window()->property("displayTimeMs").toReal());
            QCOMPARE(board.resolve(retainedCard->property("stableId").toString()).getTime(),copiedAt);
        }
        QVERIFY(clock->setProperty("running",false));
        const auto fixedNow=QDateTime::fromString("2026-12-07T09:00:00Z",Qt::ISODate);
        const qreal displayTime=fixedNow.toMSecsSinceEpoch();
        QVERIFY(host.window()->setProperty("displayTimeMs",displayTime));
        QCOMPARE(board.resolve("text").getMimeData()->data("application/x-p02"),QByteArray("original-mime"));
        const QStringList ids={"text","link","image","file","color","rich"};
        auto *window=host.window();
        auto *surface=window->findChild<QQuickItem*>("panelSurface"); QVERIFY(surface);
        auto *toolbar=window->findChild<QQuickItem*>("panelToolbar"); QVERIFY(toolbar);
        auto *listViewport=window->findChild<QQuickItem*>("clipListViewport"); QVERIFY(listViewport);
        auto *tokens=window->property("presentationTokens").value<QObject*>(); QVERIFY(tokens);
        const QDir artifacts(QDir(RuntimeProfile::rootDir()).filePath("artifacts"));
        QVERIFY(QDir().mkpath(artifacts.path()));
        const auto rectJson=[](const QRectF &rect) {
            return QJsonObject{{"x",rect.x()},{"y",rect.y()},{"width",rect.width()},{"height",rect.height()}};
        };
        const auto itemRect=[](QQuickItem *item) {
            return item->mapRectToScene(QRectF(0,0,item->width(),item->height()));
        };
        const auto textJson=[&](QQuickItem *item) {
            const QFont font=item->property("font").value<QFont>();
            return QJsonObject{{"objectName",item->objectName()},{"text",item->property("text").toString()},
                {"rect",rectJson(itemRect(item))},{"visibleRect",rectJson(visibleSceneRect(item))},
                {"fontFamily",font.family()},{"fontResolvedFamily",QFontInfo(font).family()},
                {"fontExactMatch",QFontInfo(font).exactMatch()},{"fontPixelSize",font.pixelSize()},
                {"fontWeight",int(font.weight())},{"lineHeight",item->property("lineHeight").toReal()},
                {"lineHeightMode",item->property("lineHeightMode").toInt()},
                {"lineCount",item->property("lineCount").toInt()},{"implicitHeight",item->implicitHeight()},
                {"baselineY",item->mapToScene(QPointF(0,item->baselineOffset())).y()}};
        };
        QList<QQuickItem*> layoutAncestors;
        for(auto *item=list;item;item=item->parentItem()) layoutAncestors.prepend(item);
        for(const auto mode:{MPasteSettings::ThemeLight,MPasteSettings::ThemeDark}) {
            settings->setThemeMode(mode);
            const bool dark=mode==MPasteSettings::ThemeDark;
            QTRY_COMPARE(host.dark(),dark);
            for(const auto size:{QSize(1720,360),QSize(1440,300)}) {
                const bool compact=size.height()<320;
                host.window()->resize(size);
                QTRY_COMPARE(host.window()->size(),size);
                if(!dark && !compact) {
                    QCOMPARE(tokens->property("surface").value<QColor>(),QColor("#c8f2f2f5"));
                    QCOMPARE(tokens->property("surfaceBorder").value<QColor>(),QColor("#70ffffff"));
                    QCOMPARE(tokens->property("card").value<QColor>(),QColor("#ffffff"));
                    QCOMPARE(tokens->property("cardBorder").value<QColor>(),QColor("#d7d7dd"));
                    QCOMPARE(tokens->property("previewWell").value<QColor>(),QColor("#ebedf0"));
                    QCOMPARE(tokens->property("mainPanelSurface").value<QColor>(),QColor("#9ef2e6d5"));
                    QCOMPARE(tokens->property("mainPanelSurfaceBorder").value<QColor>(),QColor("#a8fff8ed"));
                    QCOMPARE(tokens->property("mainPanelCard").value<QColor>(),QColor("#fffdf9"));
                    QCOMPARE(tokens->property("mainPanelCardBorder").value<QColor>(),QColor("#e8dfd3"));
                    QCOMPARE(tokens->property("mainPanelPreviewWell").value<QColor>(),QColor("#fffdf9"));
                    QCOMPARE(surface->property("color").value<QColor>(),QColor("#9ef2e6d5"));
                }
                for(auto *item:layoutAncestors) item->ensurePolished();
                QVERIFY(QMetaObject::invokeMethod(list,"forceLayout"));
                QVERIFY(QMetaObject::invokeMethod(list,"positionViewAtBeginning"));
                QTest::mouseMove(host.window(),QPoint(1,size.height()/2));
                for(int i=0;i<ids.size();++i) {
                    list->setProperty("currentIndex",i);
                    QQuickItem *card=nullptr;
                    QTRY_VERIFY((card=qobject_cast<QQuickItem*>(list->property("currentItem").value<QObject*>())));
                    QTRY_COMPARE(card->property("stableId").toString(),ids.at(i));
                    QTRY_COMPARE(card->property("compact").toBool(),compact);
                    QCOMPARE(card->property("shortCard").toBool(),card->height()<176);
                    if(!dark && !compact && i==0)
                        QCOMPARE(card->property("color").value<QColor>(),QColor("#fffdf9"));
                    auto *type=visualItem(card,"cardType"); QVERIFY(type);
                    auto *time=visualItem(card,"cardTime"); QVERIFY(time);
                    auto *header=visualItem(card,"cardDragHandle"); QVERIFY(header);
                    auto *headerFill=visualItem(card,"cardHeaderFill"); QVERIFY(headerFill);
                    auto *typeTime=visualItem(card,"cardTypeTime"); QVERIFY(typeTime);
                    auto *viewport=visualItem(card,"cardContentViewport"); QVERIFY(viewport);
                    auto *sourceIcon=visualItem(card,"cardSourceAppIcon"); QVERIFY(sourceIcon);
                    auto *fallbackIcon=visualItem(card,"cardSourceFallbackIcon"); QVERIFY(fallbackIcon);
                    auto *activeIcon=sourceIcon->isVisible() ? sourceIcon : fallbackIcon;
                    QTRY_VERIFY(type->width()>0 && time->width()>0 && viewport->height()>0);
                    const auto typeRect=visibleSceneRect(type);
                    const auto timeRect=visibleSceneRect(time);
                    const auto iconRect=visibleSceneRect(activeIcon);
                    const auto headerRect=header->mapRectToScene(header->boundingRect());
                    QVERIFY(typeRect.width()>=type->width()-0.5 && typeRect.height()>=type->height()-0.5);
                    QVERIFY(timeRect.width()>=time->width()-0.5 && timeRect.height()>=time->height()-0.5);
                    QVERIFY(activeIcon->isVisible());
                    QVERIFY(iconRect.width()>=activeIcon->width()-0.5 && iconRect.height()>=activeIcon->height()-0.5);
                    QVERIFY(headerRect.contains(typeRect) && headerRect.contains(timeRect) && headerRect.contains(iconRect));
                    QVERIFY(type->baselineOffset()>0 && time->baselineOffset()>0);
                    QTRY_COMPARE(headerFill->isVisible(),!compact);
                    QCOMPARE(typeTime->property("columns").toInt(),compact ? 2 : 1);
                    QTRY_VERIFY(qAbs(header->height()-card->property("headerHeight").toReal())<=0.5);
                    if(compact) {
                        QVERIFY(typeRect.right()<=timeRect.left()+0.5);
                        QVERIFY(timeRect.right()<=iconRect.left()+0.5);
                        const qreal typeBaseline=type->mapToScene(QPointF(0,type->baselineOffset())).y();
                        const qreal timeBaseline=time->mapToScene(QPointF(0,time->baselineOffset())).y();
                        QVERIFY(qAbs(typeBaseline-timeBaseline)<=0.5);
                        QVERIFY(header->height()<32.0);
                    } else {
                        QVERIFY(qAbs(typeRect.left()-timeRect.left())<=0.5);
                        QVERIFY(typeRect.bottom()<=timeRect.top()+0.5);
                        QVERIFY(qMax(typeRect.right(),timeRect.right())<=iconRect.left()+0.5);
                        QVERIFY(header->height()>=34.0);
                        QCOMPARE(headerFill->property("color").value<QColor>(),card->property("headerColor").value<QColor>());
                        QVERIFY(activeIcon->height()>=32.0);
                    }
                    auto *backing=visualItem(card,"photoHeaderBacking"); QVERIFY(backing);
                    auto *divider=visualItem(card,"cardMetadataDivider"); QVERIFY(divider);
                    auto *metadata=visualItem(card,"cardMetadata"); QVERIFY(metadata);
                    QTRY_COMPARE(backing->isVisible(),compact && i==2);
                    QVERIFY(!divider->isVisible());
                    QVERIFY(!metadata->isVisible());
                    if(i==2) {
                        auto *preview=visualItem(card,"cardImage"); QVERIFY(preview);
                        QTRY_COMPARE(preview->property("status").toInt(),1);
                        const qreal inset=card->property("photoInset").toReal();
                        QTRY_VERIFY(qAbs(preview->mapToItem(card,QPointF()).x()-inset)<=0.5);
                        QTRY_VERIFY(qAbs(preview->width()-(card->width()-2*inset))<=0.5);
                        QTRY_VERIFY(preview->implicitWidth()>0 && preview->implicitHeight()>0);
                        const qreal naturalHeight=preview->width()*preview->implicitHeight()/preview->implicitWidth();
                        auto *cover = visualItem(card, "photoCover"); QVERIFY(cover);
                        auto *badge = visualItem(card, "photoDimensions"); QVERIFY(badge);
                        QTRY_COMPARE(cover->isVisible(), !compact && !dark);
                        QTRY_COMPARE(badge->isVisible(), !compact && !dark);
                        if (!compact && !dark) {
                            QTRY_VERIFY(card->property("coverPainted").toBool());
                            QCOMPARE(badge->property("text").toString(),
                                     QStringLiteral("%1 × %2").arg(pixels.width()).arg(pixels.height()));
                            QTRY_VERIFY(qAbs(cover->mapToItem(card,QPointF(0,cover->height())).y()-card->height())<=0.5);
                            QTRY_VERIFY(qAbs(preview->height()-viewport->height())<=0.5);
                        } else {
                            QTRY_VERIFY(qAbs(preview->height()-qMax(viewport->height(),naturalHeight))<=0.5);
                        }
                        const auto imageRect=preview->mapRectToScene(preview->boundingRect());
                        const qreal topInset=card->property("photoTopInset").toReal();
                        if(compact) {
                            QTRY_VERIFY(qAbs(preview->mapToItem(card,QPointF()).y()-topInset)<=0.5);
                        } else {
                            QVERIFY(qAbs(imageRect.top()-headerRect.bottom()-topInset)<=0.5);
                        }
                        QCOMPARE(card->findChildren<QQuickItem*>("cardDragHandle").size(),1);
                    } else {
                        const qreal bodyGap=visibleSceneRect(viewport).top()-headerRect.bottom();
                        QVERIFY(bodyGap>=-0.5 && bodyGap<=14.5);
                    }
                    QCOMPARE(type->property("text").toString(),types.at(i));
                    QCOMPARE(time->property("text").toString(),QStringLiteral("1 小时"));
                    QVERIFY(!time->property("truncated").toBool());
                }
                // Keep both the current row and stable lead at the first card before capture.
                QVERIFY(QMetaObject::invokeMethod(window,"chooseSelectionItem",
                    Q_ARG(QVariant,host.selectedBoard()),Q_ARG(QVariant,ids.constFirst())));
                QTRY_VERIFY(!window->property("selectionPruneScheduled").toBool());
                QTRY_COMPARE(list->property("currentIndex").toInt(),0);
                const QVariantMap firstLead{{"boardId",host.selectedBoard()},{"itemId",ids.constFirst()}};
                QTRY_COMPARE(window->property("selectionLead").value<QJSValue>().toVariant().toMap(),firstLead);
                for(auto *item:layoutAncestors) item->ensurePolished();
                QVERIFY(QMetaObject::invokeMethod(list,"forceLayout"));
                QVERIFY(QMetaObject::invokeMethod(list,"positionViewAtBeginning"));
                QTRY_VERIFY(list->property("atXBeginning").toBool());
                QTRY_VERIFY(qAbs(list->property("contentX").toReal()-list->property("originX").toReal())<=0.5);
                QTRY_VERIFY(QRectF(QPointF(),window->size()).contains(itemRect(listViewport)));
                QJsonArray cards;
                for(int i=0;i<ids.size();++i) {
                    auto *card=visualItem(list,"clipboardCard:"+ids.at(i)); QVERIFY(card);
                    QTRY_VERIFY(visibleSceneRect(card).width()>=card->width()-0.5);
                    QTRY_VERIFY(visibleSceneRect(card).height()>=card->height()-0.5);
                    auto *header=visualItem(card,"cardDragHandle"); QVERIFY(header);
                    auto *viewport=visualItem(card,"cardContentViewport"); QVERIFY(viewport);
                    auto *outer=visualItem(card,"cardOuterSelectionBorder"); QVERIFY(outer);
                    auto *time=visualItem(card,"cardTime"); QVERIFY(time);
                    QCOMPARE(card->property("displayTimeMs").toReal(),displayTime);
                    QCOMPARE(time->property("text").toString(),QStringLiteral("1 小时"));
                    QCOMPARE(card->property("current").toBool(),i==0);
                    QCOMPARE(card->property("outerSelectionEnabled").toBool(),!compact && !dark && i==0);
                    QCOMPARE(outer->isVisible(),!compact && !dark && i==0);
                    if(outer->isVisible()) {
                        QTRY_VERIFY(visibleSceneRect(outer).width()>=outer->width()-0.5);
                        QTRY_VERIFY(visibleSceneRect(outer).height()>=outer->height()-0.5);
                    }
                    QJsonArray texts;
                    const auto collectTexts=[&](auto &&self,QQuickItem *parent)->void {
                        if(parent->isVisible() && parent->property("textFormat").isValid()
                            && !parent->property("text").toString().isEmpty()) texts.append(textJson(parent));
                        for(auto *child:parent->childItems()) self(self,child);
                    };
                    collectTexts(collectTexts,card);
                    QJsonObject entry{{"id",ids.at(i)},{"card",rectJson(itemRect(card))},
                        {"visibleCard",rectJson(visibleSceneRect(card))},{"header",rectJson(itemRect(header))},
                        {"viewport",rectJson(itemRect(viewport))},{"radius",card->property("radius").toReal()},
                        {"current",card->property("current").toBool()},
                        {"outerSelectionEnabled",card->property("outerSelectionEnabled").toBool()},
                        {"outerVisible",outer->isVisible()},{"outer",rectJson(itemRect(outer))},
                        {"visibleOuter",rectJson(visibleSceneRect(outer))},{"texts",texts}};
                    if(i==0) { auto *body=visualItem(card,"cardText"); QVERIFY(body); entry.insert("body",textJson(body)); }
                    if(i==1) {
                        const auto findVisibleTitle=[&](auto &&self,QQuickItem *parent)->QQuickItem* {
                            if(parent->isVisible() && parent->property("textFormat").isValid()
                                && parent->property("textFormat").toInt()==int(Qt::PlainText)
                                && parent->property("text").toString()==link.getTitle()
                                && itemRect(viewport).contains(itemRect(parent))) return parent;
                            for(auto *child:parent->childItems()) if(auto *found=self(self,child)) return found;
                            return nullptr;
                        };
                        auto *title=findVisibleTitle(findVisibleTitle,card); QVERIFY(title);
                        QVERIFY(!visibleSceneRect(title).isEmpty());
                        entry.insert("linkTitle",textJson(title));
                    }
                    cards.append(entry);
                }
                QJsonObject geometryTokens;
                for(const auto &name:{"regularLayout","compactLayout","regularPresentationLayout","compactPresentationLayout",
                    "lightReferenceLayout","highContrast","panelPadding","panelTopPadding","panelBottomPadding",
                    "panelSectionGap","cardGap","cardRadius","cardHeaderHeight","toolbarHeight","toolbarPillHeight",
                    "cardTextSize","cardTextLineHeight","cardLinkTitleSize"})
                    geometryTokens.insert(QString::fromLatin1(name),QJsonValue::fromVariant(tokens->property(name)));
                QImage frame; QTRY_VERIFY(!(frame=window->grabWindow()).isNull());
                const auto stem=QString(compact ? "p03m-types-compact-%1" : "p03m-types-%1").arg(dark ? "dark" : "light");
                QVERIFY(frame.save(artifacts.filePath(stem+".png"),"PNG"));
                QVERIFY(frame.save(artifacts.filePath(QString(stem).replace("p03m-","p03k-")+".png"),"PNG"));
                const QFont windowFont=window->property("font").value<QFont>();
                const QJsonObject evidence{{"schemaVersion",1},{"fixtureVersion","p03m-controlled-four-mode-v1"},
                    {"baseline",baseline},{"dark",dark},{"compact",compact},{"fixtureLocalFontInputs",localFontInputs},
                    {"fontRegistrationLifetime","This method only; removed after QuickPanelHost destruction."},
                    {"qtVersion",qVersion()},{"platform",QGuiApplication::platformName()},
                    {"backendRequested",qEnvironmentVariable("QT_QUICK_BACKEND")},{"sceneGraphBackend",QQuickWindow::sceneGraphBackend()},
                    {"root",rectJson(QRectF(QPointF(),window->size()))},{"surface",rectJson(itemRect(surface))},
                    {"toolbar",rectJson(itemRect(toolbar))},{"list",rectJson(itemRect(list))},
                    {"listViewport",rectJson(itemRect(listViewport))},{"listSpacing",list->property("spacing").toReal()},
                    {"currentIndex",list->property("currentIndex").toInt()},
                    {"selectionLead",QJsonObject::fromVariantMap(window->property("selectionLead").value<QJSValue>().toVariant().toMap())},
                    {"contentX",list->property("contentX").toReal()},{"originX",list->property("originX").toReal()},
                    {"atXBeginning",list->property("atXBeginning").toBool()},{"windowDevicePixelRatio",window->devicePixelRatio()},
                    {"captureWidth",frame.width()},{"captureHeight",frame.height()},{"captureMetadataDpr",frame.devicePixelRatio()},
                    {"captureScaleX",qreal(frame.width())/window->width()},{"captureScaleY",qreal(frame.height())/window->height()},
                    {"uiFontFamilyRequested",host.uiFontFamily()},{"windowFontResolvedFamily",QFontInfo(windowFont).family()},
                    {"copiedAtUtc",copiedAt.toString(Qt::ISODate)},{"fixedNowUtc",fixedNow.toString(Qt::ISODate)},
                    {"displayTimeMs",displayTime},{"clockRunning",clock->property("running").toBool()},
                    {"tokens",geometryTokens},{"cards",cards}};
                QSaveFile output(artifacts.filePath(stem+".json")); QVERIFY(output.open(QIODevice::WriteOnly));
                const auto bytes=QJsonDocument(evidence).toJson(QJsonDocument::Indented);
                QCOMPARE(output.write(bytes),qint64(bytes.size())); QVERIFY(output.commit());
                if(!baseline) {
                    QCOMPARE(tokens->property("panelPadding").toInt(),compact ? 18 : 25);
                    QCOMPARE(tokens->property("panelTopPadding").toInt(),compact ? 18 : 17);
                    QCOMPARE(tokens->property("panelBottomPadding").toInt(),compact ? 18 : 26);
                    QCOMPARE(list->property("spacing").toReal(),qreal(compact ? 16 : 25));
                    QVERIFY(qAbs(itemRect(list).left()-itemRect(surface).left()-(compact ? 18 : 25))<=0.5);
                    QVERIFY(qAbs(itemRect(toolbar).top()-itemRect(surface).top()-(compact ? 18 : 17))<=0.5);
                    QVERIFY(qAbs(toolbar->height()-(compact ? 36 : 30))<=0.5);
                    QVERIFY(qAbs(itemRect(list).top()-itemRect(toolbar).bottom()-(compact ? 16 : 24))<=0.5);
                        QVERIFY(qAbs(itemRect(surface).bottom()-itemRect(list).bottom()-((compact ? 18 : 26)+12))<=0.5);
                    for(const auto &value:cards) {
                        const auto card=value.toObject();
                        QVERIFY(qAbs(card.value("header").toObject().value("height").toDouble()-(compact ? 22 : 56))<=0.5);
                        if(compact) {
                                const auto geometry=card.value("card").toObject();
                                QVERIFY(qAbs(geometry.value("width").toDouble()-geometry.value("height").toDouble())<=0.5);
                                QVERIFY(qAbs(geometry.value("width").toDouble()-list->height())<=0.5);
                        } else QCOMPARE(card.value("radius").toDouble(),20.0);
                    }
                    const auto body=cards.at(0).toObject().value("body").toObject();
                    QCOMPARE(body.value("fontPixelSize").toInt(),compact ? 16 : 15);
                    QCOMPARE(body.value("lineHeightMode").toInt(),1); // Text.FixedHeight
                    QCOMPARE(body.value("lineHeight").toDouble(),compact ? 20.0 : 19.0);
                    const QString contentFamily=host.uiFontFamily();
                    QCOMPARE(body.value("fontFamily").toString(),contentFamily);
                    const auto title=cards.at(1).toObject().value("linkTitle").toObject();
                    QCOMPARE(title.value("fontPixelSize").toInt(),compact ? 16 : 15);
                    QCOMPARE(title.value("fontWeight").toInt(),int(QFont::DemiBold));
                    QCOMPARE(title.value("fontFamily").toString(),contentFamily);
                }
            }
        }
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::untitledLinksOnSameHostRemainVisuallyDistinguishable() {
        ClipboardBoardSession board("P02d-untitled-links");
        const QStringList urls={"https://example.com/project-a","https://example.com/project-b"};
        for(int i=0;i<urls.size();++i) {
            auto item=sample(QString("link-%1").arg(i),urls.at(i));
            item.setUrl(urls.at(i));
            QVERIFY(item.getAlias().isEmpty()); QVERIFY(item.getTitle().isEmpty());
            QVERIFY(board.appendLoaded(item));
        }
        ClipboardApplication app({{"Clipboard",&board}},&board,nullptr);
        QuickPanelHost host(&app); QString error; QVERIFY2(host.initialize(&error),qPrintable(error));
        host.showPanel();
        auto *list=host.window()->findChild<QQuickItem*>("clipList"); QVERIFY(list);
        for(int i=0;i<urls.size();++i) {
            list->setProperty("currentIndex",i);
            QQuickItem *card=nullptr;
            QTRY_VERIFY((card=qobject_cast<QQuickItem*>(list->property("currentItem").value<QObject*>())));
            QTRY_COMPARE(card->property("stableId").toString(),QString("link-%1").arg(i));
            QQuickItem *label=nullptr;
            QTRY_VERIFY2((label=visibleCardText(card,urls.at(i))),
                "Untitled links need visible, distinct content beyond their shared host");
            QCOMPARE(label->property("textFormat").toInt(),int(Qt::PlainText));
            QTRY_VERIFY(!label->property("truncated").toBool());
            QTRY_VERIFY(visibleCardText(card,"example.com"));
        }
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickSelectedCardOuterBorderKeepsViewportOwnership() {
        auto *settings=MPasteSettings::getInst();
        const auto previousTheme=settings->getThemeMode();
        const auto restoreTheme=qScopeGuard([&] { settings->setThemeMode(previousTheme); });
        settings->setThemeMode(MPasteSettings::ThemeLight);
        ClipboardBoardSession board("P03p-outer-border");
        const QStringList ids{"p03p-first","p03p-middle","p03p-multi","p03p-fourth",
            "p03p-fifth","p03p-sixth","p03p-seventh","p03p-last"};
        for (const auto &id : ids) {
            auto item=sample(id,QStringLiteral("outer border fixture ") + id);
            item.setSourceApp(QStringLiteral("Notes"));
            QVERIFY(board.appendLoaded(item));
        }
        ClipboardApplication app({{"Clipboard",&board}},&board,nullptr);
        QuickPanelHost host(&app); QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error));
        host.showPanel();
        const auto hide=qScopeGuard([&] { host.hidePanel(); });
        QTRY_VERIFY(host.window()->isVisible());
        QCoreApplication::processEvents();
        host.window()->resize(900,380);
        QTRY_COMPARE(host.window()->size(),QSize(900,380));
        auto *content=host.window()->contentItem();
        auto *list=visualItem(content,"clipList"); QVERIFY(list);
        auto *viewport=visualItem(content,"clipListViewport"); QVERIFY(viewport);
        QList<QQuickItem*> layoutAncestors;
        for(auto *item=list;item;item=item->parentItem()) layoutAncestors.prepend(item);
        for(auto *item:layoutAncestors) item->ensurePolished();
        QTRY_VERIFY(QRectF(QPointF(),host.window()->size()).contains(
            viewport->mapRectToScene(QRectF(0,0,viewport->width(),viewport->height()))));
        QVERIFY(viewport->clip());
        QVERIFY(!list->clip());
        QVERIFY(list->parentItem()==viewport);
        QVERIFY(viewport->parentItem()==visualItem(content,"cardListSlot"));
        QTRY_VERIFY(qAbs(viewport->width()-list->width()-4)<=0.5);
        const qreal selectionOutset=viewport->property("selectionOutset").toReal();
        QTRY_VERIFY(qAbs(viewport->height()-list->height()-(2*selectionOutset+12))<=0.5);
        QTRY_COMPARE(list->property("count").toInt(),ids.size());
        QTRY_VERIFY(list->property("contentWidth").toReal()>list->width());
        auto *scrollbar=visualItem(content,"clipListHorizontalScrollBar"); QVERIFY(scrollbar);
        QTRY_VERIFY(scrollbar->property("size").toReal()<1.0);
        list->setProperty("currentIndex",1);
        QQuickItem *current=nullptr;
        QTRY_VERIFY((current=qobject_cast<QQuickItem*>(list->property("currentItem").value<QObject*>())));
        QTRY_COMPARE(current->property("stableId").toString(),QStringLiteral("p03p-middle"));
        auto *currentOuter=visualItem(current,"cardOuterSelectionBorder"); QVERIFY(currentOuter);
        QVERIFY(currentOuter->isVisible());
        QCOMPARE(QQmlProperty(currentOuter,"border.width").read().toReal(),2.0);
        QCOMPARE(current->property("selectionBorderColor").value<QColor>(),QColor("#0076e8"));
        QCOMPARE(current->property("selectionBorderWidth").toReal(),3.0);
        QVERIFY(QMetaObject::invokeMethod(host.window(),"toggleSelectedItem",
            Q_ARG(QVariant,QStringLiteral("Clipboard")),Q_ARG(QVariant,QStringLiteral("p03p-multi"))));
        QTRY_COMPARE(list->property("currentIndex").toInt(),2);
        QQuickItem *currentAndMulti=visualItem(content,"clipboardCard:p03p-multi"); QVERIFY(currentAndMulti);
        QTRY_VERIFY(currentAndMulti->property("multiSelected").toBool());
        auto *currentAndMultiOuter=visualItem(currentAndMulti,"cardOuterSelectionBorder");
        QVERIFY(currentAndMultiOuter);
        QVERIFY(currentAndMulti->property("current").toBool());
        QVERIFY(currentAndMultiOuter->isVisible());
        QCOMPARE(currentAndMulti->property("selectionBorderWidth").toReal(),3.0);
        QVERIFY(list->setProperty("currentIndex",1));
        QQuickItem *multi=visualItem(content,"clipboardCard:p03p-multi"); QVERIFY(multi);
        QTRY_VERIFY(multi->property("multiSelected").toBool());
        QVERIFY(!multi->property("current").toBool());
        auto *multiOuter=visualItem(multi,"cardOuterSelectionBorder"); QVERIFY(multiOuter);
        QVERIFY(multiOuter->isVisible());
        QCOMPARE(QQmlProperty(multiOuter,"border.width").read().toReal(),2.0);

        const auto verifyOuterFitsViewport=[&](QQuickItem *outer) {
            const QRectF viewportRect=viewport->mapRectToScene(
                QRectF(0,0,viewport->width(),viewport->height()));
            const QRectF fullRect=outer->mapRectToScene(QRectF(0,0,outer->width(),outer->height()));
            const QRectF visibleRect=visibleSceneRect(outer);
            return viewportRect.contains(fullRect.topLeft())
                && viewportRect.contains(fullRect.bottomRight())
                && qAbs(fullRect.left()-visibleRect.left())<=0.5
                && qAbs(fullRect.top()-visibleRect.top())<=0.5
                && qAbs(fullRect.right()-visibleRect.right())<=0.5
                && qAbs(fullRect.bottom()-visibleRect.bottom())<=0.5;
        };
        const auto positionState=[&] {
            return QString("current=%1 contentX=%2 originX=%3 atBeginning=%4 atEnd=%5")
                .arg(list->property("currentIndex").toInt()).arg(list->property("contentX").toReal())
                .arg(list->property("originX").toReal()).arg(list->property("atXBeginning").toBool())
                .arg(list->property("atXEnd").toBool());
        };
        const QDir artifacts(QDir(RuntimeProfile::rootDir()).filePath("artifacts"));
        QVERIFY(QDir().mkpath(artifacts.path()));
        QJsonArray endpoints;
        const auto rectJson=[](const QRectF &rect) {
            return QJsonObject{{"x",rect.x()},{"y",rect.y()},{"width",rect.width()},{"height",rect.height()}};
        };
        const auto captureEndpoint=[&](const QString &label,QQuickItem *outer,const QImage &frame) {
            if(frame.isNull() || !frame.save(artifacts.filePath("p03p-"+label+".png"),"PNG")) return false;
            const auto sceneRect=[](QQuickItem *item) {
                return item->mapRectToScene(QRectF(0,0,item->width(),item->height()));
            };
            endpoints.append(QJsonObject{{"endpoint",label},{"currentIndex",list->property("currentIndex").toInt()},
                {"contentX",list->property("contentX").toReal()},{"originX",list->property("originX").toReal()},
                {"atXBeginning",list->property("atXBeginning").toBool()},{"atXEnd",list->property("atXEnd").toBool()},
                {"windowWidth",host.window()->width()},{"windowHeight",host.window()->height()},
                {"windowDpr",host.window()->devicePixelRatio()},{"captureWidth",frame.width()},{"captureHeight",frame.height()},
                {"list",rectJson(sceneRect(list))},{"viewport",rectJson(sceneRect(viewport))},
                {"outer",rectJson(sceneRect(outer))},{"visibleOuter",rectJson(visibleSceneRect(outer))}});
            qInfo()<<"P03p endpoint"<<label<<positionState();
            return true;
        };
        QVERIFY(QMetaObject::invokeMethod(host.window(),"clearSelectedItems"));
        QVERIFY(list->setProperty("currentIndex",0));
        QVERIFY(QMetaObject::invokeMethod(list,"forceLayout"));
        QVERIFY(QMetaObject::invokeMethod(list,"positionViewAtBeginning"));
        // ListView may retain a non-zero origin after delegate size changes.
        QTRY_VERIFY2(list->property("atXBeginning").toBool(),qPrintable(positionState()));
        QTRY_VERIFY2(qAbs(list->property("contentX").toReal()-list->property("originX").toReal())<=0.5,
            qPrintable(positionState()));
        current=qobject_cast<QQuickItem*>(list->property("currentItem").value<QObject*>());
        QVERIFY(current);
        currentOuter=visualItem(current,"cardOuterSelectionBorder"); QVERIFY(currentOuter);
        QTRY_VERIFY(verifyOuterFitsViewport(currentOuter));
        QImage firstFrame; QTRY_VERIFY(!(firstFrame=host.window()->grabWindow()).isNull());
        QVERIFY(captureEndpoint("first",currentOuter,firstFrame));

        QVERIFY(QMetaObject::invokeMethod(host.window(),"clearSelectedItems"));
        QVERIFY(list->setProperty("currentIndex",0));
        QVERIFY(QMetaObject::invokeMethod(list,"positionViewAtBeginning"));
        QTRY_VERIFY2(list->property("atXBeginning").toBool(),qPrintable(positionState()));
        list->forceActiveFocus();
        QTRY_VERIFY(list->hasActiveFocus());
        QTest::keyClick(host.window(),Qt::Key_Right);
        QTRY_COMPARE(list->property("currentIndex").toInt(),1);
        current=qobject_cast<QQuickItem*>(list->property("currentItem").value<QObject*>());
        QVERIFY(current);
        QTRY_VERIFY(current->property("keyboardFocused").toBool());
        currentOuter=visualItem(current,"cardOuterSelectionBorder"); QVERIFY(currentOuter);
        QVERIFY(currentOuter->isVisible());
        QTest::keyClick(host.window(),Qt::Key_Left);
        QTRY_COMPARE(list->property("currentIndex").toInt(),0);
        QTRY_VERIFY2(list->property("atXBeginning").toBool(),qPrintable(positionState()));

        // Use the production selection entry point to keep the stable lead in sync.
        QVERIFY(QMetaObject::invokeMethod(host.window(),"chooseSelectionItem",
            Q_ARG(QVariant,QStringLiteral("Clipboard")),Q_ARG(QVariant,ids.at(ids.size()-2))));
        QTRY_COMPARE(list->property("currentIndex").toInt(),ids.size()-2);
        list->forceActiveFocus();
        QTRY_VERIFY(list->hasActiveFocus());
        QTest::keyClick(host.window(),Qt::Key_Right);
        QTRY_COMPARE(list->property("currentIndex").toInt(),ids.size()-1);
        QTRY_VERIFY2(list->property("atXEnd").toBool(),qPrintable(positionState()));
        current=qobject_cast<QQuickItem*>(list->property("currentItem").value<QObject*>());
        QVERIFY(current);
        QCOMPARE(current->property("stableId").toString(),ids.constLast());
        currentOuter=visualItem(current,"cardOuterSelectionBorder"); QVERIFY(currentOuter);
        QVERIFY(currentOuter->isVisible());
        QTRY_VERIFY(verifyOuterFitsViewport(currentOuter));
        QImage lastFrame; QTRY_VERIFY(!(lastFrame=host.window()->grabWindow()).isNull());
        QVERIFY(captureEndpoint("last",currentOuter,lastFrame));
        QSaveFile output(artifacts.filePath("p03p-viewport-endpoints.json"));
        QVERIFY(output.open(QIODevice::WriteOnly));
        const auto bytes=QJsonDocument(endpoints).toJson(QJsonDocument::Indented);
        QCOMPARE(output.write(bytes),qint64(bytes.size())); QVERIFY(output.commit());

        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::emptySearchAndLoadingStatesFollowActualHost() {
        ClipboardBoardSession history("P02d-empty"),favorites("P02d-empty-favorites");
        ClipboardApplication app({{"Clipboard",&history},{"Stared",&favorites}},&history,&favorites);
        QuickPanelHost host(&app); QString error; QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel();
        auto *content=host.window()->contentItem();
        auto *window=host.window();
        auto *cards=visualItem(content,"clipList"); QVERIFY(cards);
        const auto currentId=[cards]() {
            const auto *current=cards->property("currentItem").value<QObject*>();
            return current ? current->property("stableId").toString() : QString();
        };
        QSignalSpy selectionPrunes(window,SIGNAL(selectionPruneScheduledChanged()));
        QVERIFY(selectionPrunes.isValid());
        QQuickItem *title=nullptr; QTRY_VERIFY((title=visualItem(content,"emptyTitle")));
        QCOMPARE(title->property("text").toString(),QStringLiteral("复制一些内容，从这里开始"));
        host.selectBoard("Stared");
        QTRY_COMPARE(title->property("text").toString(),QStringLiteral("还没有收藏内容"));
        host.selectBoard("Clipboard");
        // Complete the real empty-model prune before inserting the first row.
        QVERIFY(QMetaObject::invokeMethod(window,"scheduleSelectionPrune"));
        QVERIFY(window->property("selectionPruneScheduled").toBool());
        QTRY_VERIFY(!window->property("selectionPruneScheduled").toBool());
        QCOMPARE(cards->property("count").toInt(),0);
        QCOMPARE(cards->property("currentIndex").toInt(),-1);
        QVERIFY(!cards->property("currentItem").value<QObject*>());
        selectionPrunes.clear();
        QVERIFY(history.appendLoaded(sample("present","find me")));
        QTRY_VERIFY(selectionPrunes.count()>=2);
        QTRY_VERIFY(!window->property("selectionPruneScheduled").toBool());
        QCOMPARE(cards->property("count").toInt(),1);
        QCOMPARE(cards->property("currentIndex").toInt(),0);
        QTRY_COMPARE(currentId(),QString("present"));
        selectionPrunes.clear();
        host.setSearch("missing");
        QTRY_COMPARE(title->property("text").toString(),QStringLiteral("没有找到匹配内容"));
        QTRY_VERIFY(selectionPrunes.count()>=2);
        QTRY_VERIFY(!window->property("selectionPruneScheduled").toBool());
        QCOMPARE(cards->property("count").toInt(),0);
        QCOMPARE(cards->property("currentIndex").toInt(),-1);
        QVERIFY(!cards->property("currentItem").value<QObject*>());
        auto *clear=visualItem(content,"clearEmptySearch"); QVERIFY(clear); QVERIFY(clear->isVisible());
        selectionPrunes.clear();
        clickQuickItem(host.window(),clear);
        QTRY_COMPARE(host.filterText(),QString()); QCOMPARE(host.displayModel()->rowCount(),1);
        QTRY_VERIFY(selectionPrunes.count()>=2);
        QTRY_VERIFY(!window->property("selectionPruneScheduled").toBool());
        QCOMPARE(cards->property("currentIndex").toInt(),0);
        QTRY_COMPARE(currentId(),QString("present"));
        QTRY_VERIFY(!title->isVisible());
        selectionPrunes.clear();
        history.loadFromSaveDirDeferred();
        QVERIFY(host.property("loading").toBool());
        QCOMPARE(title->property("text").toString(),QStringLiteral("正在载入剪贴板"));
        QTRY_VERIFY(!host.property("loading").toBool());
        QTRY_COMPARE(title->property("text").toString(),QStringLiteral("复制一些内容，从这里开始"));
        QTRY_VERIFY(selectionPrunes.count()>=2);
        QTRY_VERIFY(!window->property("selectionPruneScheduled").toBool());
        QCOMPARE(cards->property("count").toInt(),0);
        QCOMPARE(cards->property("currentIndex").toInt(),-1);
        QVERIFY(!cards->property("currentItem").value<QObject*>());
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::liveThemeAndErrorRecoveryRefreshPresentation() {
        auto *settings=MPasteSettings::getInst(); const auto theme=settings->getThemeMode(); const bool automatic=settings->isAutoPaste();
        const auto restore=qScopeGuard([&] { settings->setThemeMode(theme); settings->setAutoPaste(automatic); });
        settings->setThemeMode(MPasteSettings::ThemeLight); settings->setAutoPaste(false);
        ClipboardBoardSession history("P02d-theme"); QVERIFY(history.appendLoaded(sample("theme","theme body")));
        ClipboardApplication app({{"Clipboard",&history}},&history,nullptr); QuickPanelHost host(&app);
        QString error; QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel();
        QCoreApplication::processEvents();
        auto *surface=host.window()->findChild<QQuickItem*>("panelSurface"); QVERIFY(surface);
        QColor lightSurface;
        auto *message=visualItem(host.window()->contentItem(),"panelStatus"); QVERIFY(message);
        auto *tokens=host.window()->property("presentationTokens").value<QObject*>(); QVERIFY(tokens);
        QCOMPARE(host.statusTone(),QuickPanelHost::StatusTone::Info);
        QVERIFY(!host.statusIsError());
        QVERIFY(host.property("statusIsError").isValid());
        QVERIFY(!host.property("statusIsError").toBool());
        const auto artifacts=QDir(RuntimeProfile::rootDir()).filePath("artifacts");
        for(const auto mode:{MPasteSettings::ThemeLight,MPasteSettings::ThemeDark}) {
            settings->setThemeMode(mode);
            const bool dark=mode==MPasteSettings::ThemeDark;
            QTRY_COMPARE(host.dark(),dark);
            QTRY_COMPARE(tokens->property("dark").toBool(),dark);
            QTRY_COMPARE(surface->property("color").value<QColor>(),tokens->property("mainPanelSurface").value<QColor>());
            if(dark) QTRY_VERIFY(surface->property("color").value<QColor>()!=lightSurface);
            else lightSurface=surface->property("color").value<QColor>();
            const auto muted=tokens->property("muted").value<QColor>();
            const auto errorColor=tokens->property("error").value<QColor>();
            QVERIFY(muted!=errorColor);
            host.setSearch({});
            QCOMPARE(host.addItemsToPasteStack({QStringLiteral("theme")}),1);
            QCOMPARE(host.statusTone(),QuickPanelHost::StatusTone::Success);
            QVERIFY(!host.statusIsError());
            QVERIFY(!host.property("statusIsError").toBool());
            QTRY_COMPARE(message->property("text").toString(),host.status());
            QTRY_VERIFY(message->isVisible() && !visibleSceneRect(message).isEmpty());
            QTRY_COMPARE(message->property("color").value<QColor>(),muted);
            QVERIFY(host.window()->grabWindow().save(artifacts+QString("/p04g-%1-stack-success.png").arg(dark ? "dark" : "light")));

            QVERIFY(host.pasteItem("theme"));
            QTRY_COMPARE(host.statusTone(),QuickPanelHost::StatusTone::Error);
            QVERIFY(!host.status().isEmpty());
            QVERIFY(host.statusIsError());
            QVERIFY(host.property("statusIsError").toBool());
            QTRY_VERIFY(message->isVisible() && !visibleSceneRect(message).isEmpty());
            QTRY_COMPARE(message->property("text").toString(),host.status());
            QTRY_COMPARE(message->property("color").value<QColor>(),errorColor);
            QVERIFY(!message->property("text").toString().contains(QStringLiteral("Shift+Enter")));
            host.setSearch(QString("new query %1").arg(dark));
            QVERIFY(host.status().isEmpty());
            QCOMPARE(host.statusTone(),QuickPanelHost::StatusTone::Info);
            QVERIFY(!host.statusIsError());
            QVERIFY(!host.property("statusIsError").toBool());
            QTRY_VERIFY(!message->isVisible());
            QTRY_COMPARE(message->property("text").toString(),QString());
            QTRY_COMPARE(message->property("color").value<QColor>(),muted);
        }
        host.hidePanel(); QVERIFY(!host.window()->isVisible());
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickHighContrastPaletteMapsAndRestores() {
        auto *settings = MPasteSettings::getInst();
        const auto originalTheme = settings->getThemeMode();
        const auto restoreTheme = qScopeGuard([&] { settings->setThemeMode(originalTheme); });
        settings->setThemeMode(MPasteSettings::ThemeLight);
        ClipboardBoardSession history("P03f-high-contrast");
        auto plain = sample("contrast-plain", QStringLiteral("普通文字清楚可读"));
        plain.setSourceApp(QStringLiteral("Notes"));
        auto wechat = sample("contrast-wechat", QStringLiteral("微信来源文字清楚可读"));
        wechat.setSourceApp(QStringLiteral("微信"));
        const QColor swatchColor("#d7edbf");
        QMimeData colorMime;
        colorMime.setColorData(swatchColor);
        colorMime.setData("application/x-p03f", QByteArray::fromHex("00017fff8042"));
        ClipboardItem swatch(QPixmap(), &colorMime);
        swatch.setName("contrast-swatch");
        swatch.setSourceApp(QStringLiteral("Synthetic"));
        QImage photoPixels(256, 180, QImage::Format_ARGB32);
        photoPixels.fill(QColor("#60a49c"));
        QMimeData photoMime;
        photoMime.setImageData(photoPixels);
        ClipboardItem photo(QPixmap(), &photoMime);
        photo.setName("contrast-photo");
        photo.setSourceApp(QStringLiteral("Synthetic Photo"));
        photo.setThumbnail(QPixmap::fromImage(photoPixels));
        QList<ClipboardItem> entries{plain, wechat, swatch, photo};
        QMap<QString, QMap<QString, QByteArray>> originalPayloads;
        const auto copiedAt = QDateTime::fromString("2026-11-30T08:00:00Z", Qt::ISODate);
        for (auto &entry : entries) {
            entry.setAlias(QStringLiteral("HC"));
            entry.setTime(copiedAt);
            originalPayloads.insert(entry.getName(), exactMimePayloads(entry));
            QVERIFY(history.appendLoaded(entry));
        }
        ClipboardApplication application({{"Clipboard", &history}}, &history, nullptr);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        auto *window = host.window(); QVERIFY(window);
        auto *tokens = window->property("presentationTokens").value<QObject *>(); QVERIFY(tokens);
        const auto cleanup = qScopeGuard([&] {
            tokens->setProperty("contrastPalette", QVariantMap{});
            host.hidePanel();
        });
        QVERIFY(QQmlProperty(window, "motionEnabled").write(false));
        QVERIFY(tokens->setProperty("contrastPalette", QVariantMap{}));
        host.showPanel();
        window->resize(1200, 360);
        QTRY_VERIFY(window->isVisible());
        QTRY_COMPARE(host.displayModel()->rowCount(), entries.size());
        auto *surface = visualItem(window->contentItem(), "panelSurface"); QVERIFY(surface);
        auto *search = visualItem(window->contentItem(), "searchField"); QVERIFY(search);
        QVERIFY(search->setProperty("text", QStringLiteral("HC")));
        QTRY_COMPARE(host.filterText(), QStringLiteral("HC"));
        auto *navigation = visualItem(window->contentItem(), "boardButton:Clipboard"); QVERIFY(navigation);
        auto *navigationBackground = visualItem(navigation, "boardButtonBackground:Clipboard");
        QVERIFY(navigationBackground);
        QVERIFY(navigation->property("checked").toBool());
        QList<QQuickItem *> cards;
        for (const auto &entry : entries) {
            QQuickItem *card = nullptr;
            QTRY_VERIFY((card = visualItem(window->contentItem(), "clipboardCard:" + entry.getName())));
            cards.append(card);
            if (entry.getName() == photo.getName()) {
                auto *preview = visualItem(card, "cardImage"); QVERIFY(preview);
                QTRY_COMPARE(preview->property("status").toInt(), 1);
            }
        }
        auto *cardList = visualItem(window->contentItem(), "clipList"); QVERIFY(cardList);
        auto *lastCard = cards.last();
        const auto logGeometry = [&](const char *phase) {
            qInfo() << "P04s high contrast geometry" << phase << "window" << window->size()
                << "list" << cardList->mapRectToScene(cardList->boundingRect())
                << "visibleList" << visibleSceneRect(cardList)
                << "contentWidth" << cardList->property("contentWidth")
                << "contentX" << cardList->property("contentX")
                << "lastCard" << lastCard->mapRectToScene(lastCard->boundingRect())
                << "visibleLastCard" << visibleSceneRect(lastCard);
        };
        logGeometry("after-photo-ready");
        // The first-show correction is queued by the host's visibleChanged handler.
        window->resize(1200, 360);
        QTRY_COMPARE(window->size(), QSize(1200, 360));
        QTRY_VERIFY(visibleSceneRect(lastCard).width() >= lastCard->width() - 0.5);
        logGeometry("final");
        QVERIFY(window->setProperty("displayTimeMs", qreal(copiedAt.addSecs(120).toMSecsSinceEpoch())));
        search->forceActiveFocus();
        QVERIFY(QMetaObject::invokeMethod(search, "selectAll"));
        QTRY_COMPARE(search->property("selectedText").toString(), QStringLiteral("HC"));

        const QList<QVariantMap> palettes{
            {{"active", true}, {"window", QColor("#f5e6a8")}, {"windowText", QColor("#192e63")},
             {"highlight", QColor("#8d1839")}, {"highlightedText", QColor("#fbf3c9")}},
            {{"active", true}, {"window", QColor("#152a3d")}, {"windowText", QColor("#f5e4a2")},
             {"highlight", QColor("#f1a96b")}, {"highlightedText", QColor("#261330")}}
        };
        const auto matchingPixels = [&](const QImage &frame, const QRectF &sceneRect, const QColor &color) {
            if (frame.isNull() || sceneRect.isEmpty()) return 0;
            const qreal sx = qreal(frame.width()) / window->width();
            const qreal sy = qreal(frame.height()) / window->height();
            const auto region = QRectF(sceneRect.x() * sx, sceneRect.y() * sy,
                sceneRect.width() * sx, sceneRect.height() * sy).toAlignedRect().intersected(frame.rect());
            int matches = 0;
            for (int y = region.top(); y <= region.bottom(); ++y) {
                for (int x = region.left(); x <= region.right(); ++x) {
                    const auto pixel = frame.pixelColor(x, y);
                    if (qAbs(pixel.red() - color.red()) <= 12
                        && qAbs(pixel.green() - color.green()) <= 12
                        && qAbs(pixel.blue() - color.blue()) <= 12) ++matches;
                }
            }
            return matches;
        };
        const QStringList restoredRoles{"surface", "surfaceBorder", "mainPanelSurface", "mainPanelSurfaceBorder",
            "mainPanelCard", "mainPanelCardBorder", "mainPanelPreviewWell", "card", "cardBorder", "note", "ink",
            "muted", "wechatCard", "wechatInk", "wechatMuted", "accent", "highlightedText"};
        const QStringList restoredPaletteRoles{"palette.window", "palette.toolTipBase",
            "palette.toolTipText", "palette.highlightedText"};
        for (const auto theme : {MPasteSettings::ThemeLight, MPasteSettings::ThemeDark}) {
            settings->setThemeMode(theme);
            const bool dark = theme == MPasteSettings::ThemeDark;
            QTRY_COMPARE(host.dark(), dark);
            QTRY_COMPARE(tokens->property("dark").toBool(), dark);
            QVERIFY(tokens->setProperty("contrastPalette", QVariantMap{}));
            QTRY_VERIFY(!tokens->property("highContrast").toBool());
            QVariantMap normalColors;
            for (const auto &role : restoredRoles) normalColors.insert(role, tokens->property(role.toUtf8().constData()));
            QVariantMap normalWindowPalette;
            for (const auto &role : restoredPaletteRoles) {
                const auto value = QQmlProperty(window, role).read();
                QVERIFY(value.isValid());
                normalWindowPalette.insert(role, value);
            }
            QList<QColor> normalCardColors, normalForegrounds, normalHeaderColors,
                normalHeaderForegrounds, normalHeaderSecondaries;
            for (auto *card : cards) {
                if (card->property("textContent").toBool()) {
                    auto *fallbackIcon = visualItem(card, "cardTextFallbackAppIcon");
                    QVERIFY(fallbackIcon);
                    QTRY_COMPARE(fallbackIcon->property("status").toInt(), 1);
                }
                normalCardColors.append(card->property("color").value<QColor>());
                normalForegrounds.append(card->property("foreground").value<QColor>());
                normalHeaderColors.append(card->property("headerColor").value<QColor>());
                normalHeaderForegrounds.append(card->property("headerForeground").value<QColor>());
                normalHeaderSecondaries.append(card->property("headerSecondary").value<QColor>());
            }
            for (int paletteIndex = 0; paletteIndex < palettes.size(); ++paletteIndex) {
                const auto &palette = palettes.at(paletteIndex);
                const auto background = palette.value("window").value<QColor>();
                const auto foreground = palette.value("windowText").value<QColor>();
                const auto highlight = palette.value("highlight").value<QColor>();
                const auto highlightedText = palette.value("highlightedText").value<QColor>();
                QVERIFY(tokens->setProperty("contrastPalette", palette));
                QTRY_VERIFY(tokens->property("highContrast").toBool());
                QTRY_COMPARE(surface->property("color").value<QColor>(), background);
                QCOMPARE(tokens->property("cardBorder").value<QColor>(), foreground);
                QCOMPARE(tokens->property("accent").value<QColor>(), highlight);
                QTRY_VERIFY(QQmlProperty(navigationBackground, "border.width").read().toReal() > 0);
                QCOMPARE(QQmlProperty(navigationBackground, "border.color").read().value<QColor>(), highlight);
                QCOMPARE(navigationBackground->property("color").value<QColor>(), background);
                QTRY_COMPARE(QQmlProperty(window, "palette.window").read().value<QColor>(), background);
                QCOMPARE(QQmlProperty(window, "palette.toolTipBase").read().value<QColor>(), background);
                QCOMPARE(QQmlProperty(window, "palette.toolTipText").read().value<QColor>(), foreground);
                QCOMPARE(QQmlProperty(window, "palette.highlightedText").read().value<QColor>(), highlightedText);
                QTRY_COMPARE(QQmlProperty(search, "palette.highlightedText").read().value<QColor>(), highlightedText);
                QCOMPARE(search->property("selectedTextColor").value<QColor>(), highlightedText);
                QCOMPARE(search->property("selectionColor").value<QColor>(), highlight);
                QImage frame;
                bool palettePassed = false;
                const auto preserveFailure = qScopeGuard([&] {
                    if (palettePassed) return;
                    logGeometry("palette-failed");
                    const auto screenshot = QDir(RuntimeProfile::rootDir()).filePath(
                        QString("artifacts/p04s-hc-failure-%1-palette%2.png")
                            .arg(dark ? "dark" : "light").arg(paletteIndex));
                    qInfo() << "P04s high contrast failed frame" << screenshot
                        << "size" << frame.size() << "saved" << frame.save(screenshot);
                });
                const auto paletteIsRendered = [&] {
                    frame = window->grabWindow();
                    const auto panelProbe = surface->mapRectToScene(QRectF(60, 4, 12, 4));
                    const qreal leftPadding = search->property("leftPadding").toReal();
                    const auto selectionRect = search->mapRectToScene(QRectF(leftPadding, 0,
                        search->width() - leftPadding - search->property("rightPadding").toReal(), search->height()));
                    if (matchingPixels(frame, panelProbe, background) < 12
                        || matchingPixels(frame, selectionRect, highlightedText) < 4
                        || matchingPixels(frame, selectionRect, highlight) < 12) return false;
                    for (int i = 0; i < cards.size(); ++i) {
                        auto *card = cards.at(i);
                        const QColor cardBackground = i == 2 ? swatchColor : background;
                        const QColor textColor = i == 2 ? QColor(Qt::black) : foreground;
                        const auto backing = card->mapRectToScene(QRectF(card->width() / 2, card->height() - 10, 8, 4));
                        if (matchingPixels(frame, backing, cardBackground) < 12) return false;
                        auto *body = i == 2 ? visualText(card, "#D7EDBF")
                            : i == 3 ? visualText(card, "HC") : visualItem(card, "cardText");
                        if (!body || !body->isVisible()
                            || matchingPixels(frame, visibleSceneRect(body), textColor) < 3) return false;
                        auto *headerFill = visualItem(card, "cardHeaderFill");
                        auto *photoBacking = visualItem(card, "photoHeaderBacking");
                        if (!headerFill || !headerFill->isVisible() || !photoBacking || photoBacking->isVisible()
                            || matchingPixels(frame, visibleSceneRect(headerFill), highlight) < 12) return false;
                        for (auto *label : {visualItem(card, "cardType"), visualItem(card, "cardTime")}) {
                            if (!label || !label->isVisible()
                                || matchingPixels(frame, visibleSceneRect(label), highlightedText) < 3) return false;
                        }
                    }
                    return true;
                };
                QTRY_VERIFY2(paletteIsRendered(), qPrintable(QString("theme=%1 palette=%2").arg(dark).arg(paletteIndex)));
                palettePassed = true;
                for (int i = 0; i < cards.size(); ++i) {
                    auto *card = cards.at(i);
                    QCOMPARE(card->property("stableId").toString(), entries.at(i).getName());
                    QCOMPARE(card->property("sourceBoardId").toString(), host.selectedBoard());
                    QCOMPARE(card->property("color").value<QColor>(), i == 2 ? swatchColor : background);
                    QCOMPARE(card->property("foreground").value<QColor>(), i == 2 ? QColor(Qt::black) : foreground);
                    auto *headerFill = visualItem(card, "cardHeaderFill"); QVERIFY(headerFill);
                    QCOMPARE(headerFill->property("color").value<QColor>(), highlight);
                    QCOMPARE(visualItem(card, "cardType")->property("color").value<QColor>(), highlightedText);
                    QCOMPARE(visualItem(card, "cardTime")->property("color").value<QColor>(), highlightedText);
                    auto *source = visualItem(card, "cardSourceApp"); QVERIFY(source);
                    QCOMPARE(source->property("text").toString(), entries.at(i).getSourceApp());
                    QVERIFY(!source->isVisible());
                    QCOMPARE(card->property("sourceDescription").toString(), entries.at(i).getSourceApp());
                    auto *time = visualItem(card, "cardTime"); QVERIFY(time);
                    QCOMPARE(time->property("text").toString(), QStringLiteral("2 分钟"));
                    QVERIFY(!time->property("truncated").toBool());
                    QCOMPARE(exactMimePayloads(history.resolve(entries.at(i).getName())), originalPayloads.value(entries.at(i).getName()));
                }
                if (paletteIndex == int(dark)) {
                    auto *navigationList = visualItem(window->contentItem(), "boardNavigation");
                    QVERIFY(navigationList);
                    qInfo() << "P03f navigation geometry" << "dark" << dark
                        << "viewport" << visibleSceneRect(navigationList)
                        << "contentWidth" << navigationList->property("contentWidth")
                        << "contentX" << navigationList->property("contentX")
                        << "button" << navigation->mapRectToScene(
                            QRectF(0, 0, navigation->width(), navigation->height()))
                        << "visibleButton" << visibleSceneRect(navigation)
                        << "title" << navigation->property("text");
                    const auto screenshot = QString("artifacts/p03f-high-contrast-%1.png").arg(dark ? "dark" : "light");
                    QVERIFY(frame.save(QDir(RuntimeProfile::rootDir()).filePath(screenshot)));
                }
            }
            QVERIFY(tokens->setProperty("contrastPalette", QVariantMap{}));
            QTRY_VERIFY(!tokens->property("highContrast").toBool());
            for (const auto &role : restoredRoles) QCOMPARE(tokens->property(role.toUtf8().constData()), normalColors.value(role));
            for (const auto &role : restoredPaletteRoles) {
                QTRY_COMPARE(QQmlProperty(window, role).read(), normalWindowPalette.value(role));
            }
            QCOMPARE(surface->property("color").value<QColor>(), normalColors.value("mainPanelSurface").value<QColor>());
            for (int i = 0; i < cards.size(); ++i) {
                auto *card = cards.at(i);
                if (card->property("textContent").toBool()) {
                    auto *fallbackIcon = visualItem(card, "cardTextFallbackAppIcon");
                    QVERIFY(fallbackIcon);
                    QTRY_COMPARE(fallbackIcon->property("status").toInt(), 1);
                }
                QCOMPARE(cards.at(i)->property("color").value<QColor>(), normalCardColors.at(i));
                QCOMPARE(cards.at(i)->property("foreground").value<QColor>(), normalForegrounds.at(i));
                QTRY_COMPARE(cards.at(i)->property("headerColor").value<QColor>(), normalHeaderColors.at(i));
                QCOMPARE(visualItem(cards.at(i), "cardType")->property("color").value<QColor>(), normalHeaderForegrounds.at(i));
                QCOMPARE(visualItem(cards.at(i), "cardTime")->property("color").value<QColor>(), normalHeaderSecondaries.at(i));
                QVERIFY(!visualItem(cards.at(i), "photoHeaderBacking")->isVisible());
            }
        }
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::photoCardsKeepThumbnailEdgesAtDifferentHeights() {
        QImage ordinary(kCardPreviewWidth,kCardPreviewHeight,QImage::Format_ARGB32);
        ordinary.fill(QColor("#60a49c"));
        const QList<QColor> edges={QColor("#ed284b"),QColor("#2f52e0"),QColor("#e0b52f"),QColor("#a42fed")};
        QPainter painter(&ordinary);
        painter.fillRect(0,0,ordinary.width(),16,edges.at(0));
        painter.fillRect(0,ordinary.height()-16,ordinary.width(),16,edges.at(1));
        painter.fillRect(0,16,16,ordinary.height()-32,edges.at(2));
        painter.fillRect(ordinary.width()-16,16,16,ordinary.height()-32,edges.at(3));
        painter.end();
        QImage tall(80,960,QImage::Format_ARGB32); tall.fill(QColor("#60a49c"));
        QPainter tallPainter(&tall);
        tallPainter.fillRect(0,0,80,80,edges.at(0));
        tallPainter.fillRect(0,880,80,80,edges.at(1));
        tallPainter.end();
        const auto longThumbnail=cardPictureThumbnail(tall,ordinary.size());
        QCOMPARE(longThumbnail.pixelColor(8,90).alpha(),0);
        const QList<QImage> thumbnails={ordinary,longThumbnail};

        auto cache=std::make_shared<ClipboardImageCache>();
        QQmlEngine engine; engine.addImageProvider("clipboard",new ClipboardImageProvider(cache));
        QQmlComponent tokensComponent(&engine,QUrl("qrc:/p02/qml/PanelTokens.qml"));
        QScopedPointer<QObject> tokens(tokensComponent.create()); QVERIFY2(tokens,qPrintable(tokensComponent.errorString()));
        tokens->setProperty("uiFontFamily",QApplication::font().family());
        QQmlComponent component(&engine,QUrl("qrc:/p02/qml/ClipboardCard.qml"));
        const QString artifacts=QDir(RuntimeProfile::rootDir()).filePath("artifacts");
        const QList<QPointF> probes={QPointF(128,8),QPointF(128,172),QPointF(8,90),QPointF(248,90)};
        struct PhotoPresentation { bool dark; bool compactHighContrast; };
        const QList<PhotoPresentation> presentations{{false,false},{true,false},{false,true}};
        for(const auto &presentation:presentations) {
            const bool dark=presentation.dark;
            const bool compactHighContrast=presentation.compactHighContrast;
            tokens->setProperty("dark",dark);
            const QVariantMap contrastPalette=compactHighContrast ? QVariantMap{
                {"active",true},{"window",QColor("#f5e6a8")},{"windowText",QColor("#192e63")},
                {"highlight",QColor("#8d1839")},{"highlightedText",QColor("#fbf3c9")}} : QVariantMap{};
            QVERIFY(tokens->setProperty("contrastPalette",contrastPalette));
            for(int imageIndex=0;imageIndex<thumbnails.size();++imageIndex) {
                QVariantMap entry{{"itemId",QString("edges-%1").arg(imageIndex)},{"contentType",3},
                    {"previewText",QString()},{"title",QString()},{"alias",QStringLiteral("图片说明")},
                    {"sourceApp",QStringLiteral("Synthetic")},{"copiedAt",QDateTime::currentDateTime()},
                    {"pinned",false},{"previewState",0},{"iconUrl",QString()},{"itemColor",QColor(Qt::transparent)},
                    {"imageUrl","image://clipboard/"+cache->publish(QString("edges-%1").arg(imageIndex),thumbnails.at(imageIndex))}};
                QScopedPointer<QObject> object(component.createWithInitialProperties({{"entry",entry},
                    {"tokens",QVariant::fromValue(tokens.data())},{"sourceBoardId",QStringLiteral("Clipboard")},
                    {"compact",compactHighContrast}}));
                QVERIFY2(object,qPrintable(component.errorString()));
                auto *card=qobject_cast<QQuickItem*>(object.data()); QVERIFY(card);
                QQuickWindow window; window.resize(238,240);
                card->setParentItem(window.contentItem()); card->setSize(QSizeF(238,240)); window.show();
                QTest::mouseMove(&window,QPoint(1,1));
                auto *preview=visualItem(card,"cardImage"); QVERIFY(preview);
                auto *viewport=visualItem(card,"cardContentViewport"); QVERIFY(viewport);
                auto *time=visualItem(card,"cardTime"); QVERIFY(time);
                auto *header=visualItem(card,"cardDragHandle"); QVERIFY(header);
                QTRY_COMPARE(preview->property("status").toInt(),1);
                for(const int height:{240,104}) {
                    window.resize(238,height); card->setSize(QSizeF(238,height));
                    viewport->setProperty("contentY",0.0);
                    QTRY_VERIFY(viewport->height()>10 && preview->width()>10 && preview->height()>=72);
                    const qreal inset=card->property("photoInset").toReal();
                    const qreal topInset=card->property("photoTopInset").toReal();
                    QTRY_VERIFY(qAbs(preview->mapToItem(card,QPointF()).x()-inset)<=0.5);
                    QTRY_VERIFY(qAbs(preview->mapToItem(card,QPointF()).y()
                        -header->mapToItem(card,QPointF()).y()-header->height()-topInset)<=0.5);
                    QTRY_VERIFY(qAbs(preview->width()-(card->width()-2*inset))<=0.5);
                    QTRY_VERIFY(preview->implicitWidth()>0 && preview->implicitHeight()>0);
                    const qreal naturalHeight=preview->width()*preview->implicitHeight()/preview->implicitWidth();
                    QTRY_VERIFY(qAbs(preview->height()-qMax(viewport->height(),naturalHeight))<=0.5);
                    const auto fixedHeaderPosition=header->mapToScene(QPointF());
                    QTRY_VERIFY(preview->property("paintedWidth").toReal()>0);
                    QTRY_VERIFY(preview->property("paintedWidth").toReal()<=preview->width()+0.5);
                    QTRY_VERIFY(preview->property("paintedHeight").toReal()<=preview->height()+0.5);
                    QTRY_VERIFY(qAbs(preview->property("paintedWidth").toReal()/preview->property("paintedHeight").toReal()
                        -qreal(kCardPreviewWidth)/kCardPreviewHeight)<0.01);
                    for(int edge=0;edge<(imageIndex==0 ? probes.size() : 2);++edge) {
                        QColor actual;
                        const auto pixelMatches=[&] {
                            // Resizing can polish the layout after the first painted-size update.
                            const qreal paintedWidth=preview->property("paintedWidth").toReal();
                            const qreal paintedHeight=preview->property("paintedHeight").toReal();
                            const QPointF point((preview->width()-paintedWidth)/2+probes.at(edge).x()*paintedWidth/kCardPreviewWidth,
                                (preview->height()-paintedHeight)/2+probes.at(edge).y()*paintedHeight/kCardPreviewHeight);
                            // Reveal each image edge within the scrolling body below the fixed header.
                            const qreal targetY=viewport->property("contentY").toReal()+preview->mapToItem(viewport,point).y()-viewport->height()*0.85;
                            viewport->setProperty("contentY",qBound(0.0,targetY,qMax(0.0,viewport->property("contentHeight").toReal()-viewport->height())));
                            if(!visibleSceneRect(preview).contains(preview->mapToScene(point))) return false;
                            const auto frame=window.grabWindow();
                            if(frame.isNull()) return false;
                            const auto scene=preview->mapToScene(point);
                            actual=frame.pixelColor(qBound(0,qRound(scene.x()*frame.width()/window.width()),frame.width()-1),
                                qBound(0,qRound(scene.y()*frame.height()/window.height()),frame.height()-1));
                            const QColor expected=edges.at(edge);
                            return qAbs(actual.red()-expected.red())<20 && qAbs(actual.green()-expected.green())<20
                                && qAbs(actual.blue()-expected.blue())<20;
                        };
                        QTRY_VERIFY2(pixelMatches(),qPrintable(QString("theme=%1 compactHighContrast=%2 image=%3 height=%4 edge=%5 actual=%6")
                            .arg(dark).arg(compactHighContrast).arg(imageIndex).arg(height).arg(edge).arg(actual.name())));
                        QVERIFY(visibleSceneRect(time).width()>=time->width()-0.5);
                        QVERIFY(visibleSceneRect(time).height()>=time->height()-0.5);
                        QCOMPARE(header->mapToScene(QPointF()),fixedHeaderPosition);
                    }
                    const QString framePrefix=compactHighContrast ? QStringLiteral("p03j-hc-compact") : QStringLiteral("p04b");
                    QVERIFY(window.grabWindow().save(artifacts+QString("/%1-%2-image%3-height%4.png")
                        .arg(framePrefix,dark ? "dark" : "light").arg(imageIndex).arg(height)));
                }
                if(!dark && !compactHighContrast && imageIndex==0) {
                    const QString literalCaption=QStringLiteral("<b>photo</b>");
                    const QString literalSource=QStringLiteral("<b>source</b> &amp;");
                    entry["imageUrl"]=QString();
                    entry["alias"]=literalCaption;
                    entry["sourceApp"]=literalSource;
                    QVERIFY(card->setProperty("entry",entry));
                    window.resize(238,240); card->setSize(QSizeF(238,240));
                    QTRY_COMPARE(preview->property("status").toInt(),0);
                    QQuickItem *caption=nullptr;
                    const auto findVisibleCaption=[&] {
                        for(auto *candidate:viewport->findChildren<QQuickItem*>()) {
                            if(candidate->isVisible() && candidate->property("text").toString()==literalCaption) {
                                caption=candidate;
                                return true;
                            }
                        }
                        return false;
                    };
                    QTRY_VERIFY(findVisibleCaption());
                    QCOMPARE(caption->property("textFormat").toInt(),int(Qt::PlainText));
                    const auto captionReachable=[&] {
                        viewport->setProperty("contentY",qMax(0.0,
                            viewport->property("contentHeight").toReal()-viewport->height()));
                        return caption->height()>0 && caption->width()>0 && viewport->height()>0
                            && visibleSceneRect(caption).height()>=qMin(caption->height(),viewport->height())-0.5;
                    };
                    QTRY_VERIFY(captionReachable());
                    auto *tooltip=header->findChild<QObject*>("cardSourceTooltip"); QVERIFY(tooltip);
                    QTest::mouseMove(&window,visibleSceneRect(header).center().toPoint());
                    QTRY_VERIFY(tooltip->property("visible").toBool());
                    auto *tooltipText=tooltip->property("contentItem").value<QQuickItem*>(); QVERIFY(tooltipText);
                    QCOMPARE(tooltipText->objectName(),QStringLiteral("cardSourceTooltipText"));
                    QCOMPARE(tooltipText->property("textFormat").toInt(),int(Qt::PlainText));
                    QCOMPARE(card->property("sourceDescription").toString(),literalSource);
                    QCOMPARE(QQmlProperty(tooltipText,"text").read().toString(),literalSource);
                }
                window.hide(); card->setParentItem(nullptr);
            }
        }
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::normalPhotoCaptionAndSwatchesRemainReadable() {
        auto *settings=MPasteSettings::getInst(); const auto originalTheme=settings->getThemeMode();
        const auto restoreTheme=qScopeGuard([&] { settings->setThemeMode(originalTheme); });
        ClipboardBoardSession history("P02d-fit");
        QImage pixels(200,140,QImage::Format_ARGB32); pixels.fill(QColor("#60a49c"));
        QMimeData mime; mime.setImageData(pixels); ClipboardItem photo(QPixmap(),&mime); photo.setName("fit-photo");
        photo.setAlias(QStringLiteral("完整显示的图片说明")); photo.setThumbnail(QPixmap::fromImage(pixels)); QVERIFY(history.appendLoaded(photo));
        for(const auto &hex:{"#00b900","#777777","#ffd200","#121212","#3300b900","#26262c","#f6f6f8"}) {
            QMimeData color; color.setColorData(QColor(hex)); ClipboardItem item(QPixmap(),&color); item.setName(hex); QVERIFY(history.appendLoaded(item));
        }
        ClipboardApplication app({{"Clipboard",&history}},&history,nullptr); QuickPanelHost host(&app);
        QString error; QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel(); QCoreApplication::processEvents(); host.window()->resize(1440,360);
        auto *list=host.window()->findChild<QQuickItem*>("clipList"); QVERIFY(list);
        auto *search=host.window()->findChild<QQuickItem*>("searchField"); QVERIFY(search);
        auto *tokens=host.window()->property("presentationTokens").value<QObject*>(); QVERIFY(tokens);
        if (QGuiApplication::platformName() == QStringLiteral("offscreen")
            && QGuiApplication::focusWindow() != host.window())
            host.window()->requestActivate();
        const QString artifacts=QDir(RuntimeProfile::rootDir()).filePath("artifacts");
        QVERIFY(QDir().mkpath(artifacts));
        QTest::mouseMove(host.window(),QPoint(1,180));
        const auto luminance=[](QColor c) {
            const auto linear=[](double x) { return x<=0.04045 ? x/12.92 : std::pow((x+0.055)/1.055,2.4); };
            return 0.2126*linear(c.redF())+0.7152*linear(c.greenF())+0.0722*linear(c.blueF());
        };
        QJsonArray edgeProbes;
        const auto rectJson=[](const QRectF &rect) {
            return QJsonObject{{"x",rect.x()},{"y",rect.y()},{"width",rect.width()},{"height",rect.height()}};
        };
        for(const auto theme:{MPasteSettings::ThemeLight,MPasteSettings::ThemeDark}) {
            settings->setThemeMode(theme);
            const bool dark=theme==MPasteSettings::ThemeDark;
            QTRY_COMPARE(host.dark(),dark);
            QTRY_COMPARE(tokens->property("dark").toBool(),dark);
            for(int i=0;i<history.model()->rowCount();++i) {
                list->forceActiveFocus();
                QTRY_VERIFY(list->hasActiveFocus());
                QTest::keyClick(host.window(),i==0 ? Qt::Key_Home : Qt::Key_Right);
                QTRY_COMPARE(list->property("currentIndex").toInt(),i);
                QQuickItem *card=nullptr;
                const QString id=history.model()->itemAt(i).getName();
                QTRY_VERIFY((card=qobject_cast<QQuickItem*>(list->property("currentItem").value<QObject*>())) && card->property("stableId").toString()==id);
                QTRY_VERIFY(visibleSceneRect(card).width()>=card->width()-0.5);
                const auto background=card->property("color").value<QColor>();
                const auto foreground=card->property("foreground").value<QColor>();
                if(i==0) {
                    auto *caption=visualText(card,QStringLiteral("完整显示的图片说明")); QVERIFY(caption);
                    QTRY_VERIFY(visibleSceneRect(caption).height()>=caption->height()-0.5);
                    QCOMPARE(caption->property("textFormat").toInt(),int(Qt::PlainText));
                    QCOMPARE(foreground,tokens->property("ink").value<QColor>());
                    auto *backing=visualItem(card,"photoHeaderBacking"); QVERIFY(backing);
                    QTRY_VERIFY(!backing->isVisible());
                    auto *headerFill=visualItem(card,"cardHeaderFill"); QVERIFY(headerFill);
                    QVERIFY(headerFill->isVisible());
                    QCOMPARE(headerFill->property("color").value<QColor>(),card->property("headerColor").value<QColor>());
                    for(const auto &name:{"cardType","cardTime","cardSourceFallbackIcon"}) {
                        auto *label=visualItem(card,name); QVERIFY(label);
                        const auto role=QString(name)==QStringLiteral("cardTime") ? "headerSecondary" : "headerForeground";
                        QCOMPARE(label->property("color").value<QColor>(),card->property(role).value<QColor>());
                    }
                } else {
                    QVERIFY2(background.alpha()==255,"Translucent swatches must have a known display backing");
                    const auto a=luminance(background),b=luminance(foreground);
                    QVERIFY2((qMax(a,b)+0.05)/(qMin(a,b)+0.05)>=4.5,qPrintable(id));
                }
                auto *ring=visualItem(card,"cardKeyboardFocusRing"); QVERIFY(ring);
                QTRY_COMPARE(QQmlProperty(ring,"border.color").read().value<QColor>(),foreground);
                QQuickItem *preview=nullptr;
                if(i==0) {
                    preview=visualItem(card,"cardImage"); QVERIFY(preview);
                    QTRY_VERIFY(card->property("photoReady").toBool());
                    QTRY_COMPARE(preview->property("status").toInt(),1);
                    QCOMPARE(preview->property("fillMode").toInt(),1); // Image.PreserveAspectFit
                }
                QImage frame;
                QJsonObject lastProbe;
                const auto edgeRendered=[&](bool focused) {
                    // Full-width photos paint beneath this same inner-ring edge.
                    const auto edge=ring->mapRectToScene(QRectF(0,ring->height()/2-4,1.5,8));
                    lastProbe={{"dark",dark},{"id",id},{"focused",focused}};
                    const auto failAt=[&](const QString &reason) {
                        lastProbe.insert("earlyReturn",reason);
                        lastProbe.insert("ringScene",rectJson(ring->mapRectToScene(QRectF(0,0,ring->width(),ring->height()))));
                        lastProbe.insert("ringVisible",rectJson(visibleSceneRect(ring)));
                        lastProbe.insert("edgeScene",rectJson(edge));
                        return false;
                    };
                    if(!visibleSceneRect(ring).contains(edge)) return failAt("ring-edge-clipped");
                    QColor expectedBacking=background;
                    QRectF painted;
                    if(preview) {
                        const qreal width=preview->property("paintedWidth").toReal();
                        const qreal height=preview->property("paintedHeight").toReal();
                        if(!card->property("photoReady").toBool() || preview->property("status").toInt()!=1
                            || width<=0 || height<=0) return failAt("photo-not-ready-or-invalid");
                        painted=preview->mapRectToScene(QRectF((preview->width()-width)/2,
                            (preview->height()-height)/2,width,height));
                        if(!painted.contains(edge) || !visibleSceneRect(preview).contains(edge)) {
                            lastProbe.insert("paintedImageScene",rectJson(painted));
                            lastProbe.insert("imageVisible",rectJson(visibleSceneRect(preview)));
                            return failAt("photo-does-not-cover-edge");
                        }
                        expectedBacking=pixels.pixelColor(0,0); // The entire synthetic source is #60a49c.
                    }
                    frame=host.window()->grabWindow();
                    if(frame.isNull()) return failAt("window-grab-empty");
                    const qreal sx=qreal(frame.width())/host.window()->width();
                    const qreal sy=qreal(frame.height())/host.window()->height();
                    const QRect probe(QPoint(int(std::floor(edge.left()*sx)),int(std::floor(edge.top()*sy))),
                        QPoint(int(std::ceil(edge.right()*sx))-1,int(std::ceil(edge.bottom()*sy))-1));
                    if(!frame.rect().contains(probe)) {
                        lastProbe.insert("probePixels",rectJson(probe));
                        return failAt("probe-outside-frame");
                    }
                    int inkPixels=0,backingPixels=0;
                    QJsonObject actualColors;
                    const auto matches=[](QColor a,QColor b) {
                        return qAbs(a.red()-b.red())<=2 && qAbs(a.green()-b.green())<=2 && qAbs(a.blue()-b.blue())<=2;
                    };
                    for(int y=probe.top();y<=probe.bottom();++y)
                        for(int x=probe.left();x<=probe.right();++x) {
                            const auto pixel=frame.pixelColor(x,y);
                            inkPixels+=matches(pixel,foreground);
                            backingPixels+=matches(pixel,expectedBacking);
                            const QString color=pixel.name(QColor::HexArgb);
                            actualColors.insert(color,actualColors.value(color).toInt()+1);
                        }
                    lastProbe={{"dark",dark},{"id",id},{"focused",focused},{"edgeScene",rectJson(edge)},
                        {"paintedImageScene",rectJson(painted)},{"probePixels",rectJson(probe)},
                        {"captureWidth",frame.width()},{"captureHeight",frame.height()},
                        {"scaleX",sx},{"scaleY",sy},{"windowDpr",host.window()->devicePixelRatio()},
                        {"foreground",foreground.name()},{"cardBackground",card->property("color").value<QColor>().name()},
                        {"expectedBacking",expectedBacking.name()},{"inkPixels",inkPixels},
                        {"backingPixels",backingPixels},{"actualColors",actualColors},
                        {"ringBorderWidth",QQmlProperty(ring,"border.width").read().toReal()},
                        {"outerSelectionEnabled",card->property("outerSelectionEnabled").toBool()}};
                    return focused ? inkPixels>=4 : inkPixels==0 && backingPixels>=4;
                };
                list->forceActiveFocus();
                QTRY_VERIFY(list->hasActiveFocus() && card->property("current").toBool() && card->property("keyboardFocused").toBool());
                QTRY_COMPARE(QQmlProperty(ring,"border.width").read().toReal(),1.0);
                QTRY_VERIFY2(edgeRendered(true),QJsonDocument(lastProbe).toJson(QJsonDocument::Compact).constData());
                edgeProbes.append(lastProbe);
                if(i==0) QVERIFY(frame.save(artifacts+QString("/p03m-photo-ring-%1-focused.png").arg(dark ? "dark" : "light")));
                if(id==tokens->property("ink").value<QColor>().name())
                    QVERIFY(frame.save(artifacts+QString("/p04i-%1-swatch-focus.png").arg(dark ? "dark" : "light")));
                search->forceActiveFocus();
                QTRY_VERIFY(search->hasActiveFocus() && card->property("current").toBool() && !card->property("keyboardFocused").toBool());
                QTRY_COMPARE(QQmlProperty(ring,"border.width").read().toReal(),0.0);
                QTRY_VERIFY2(edgeRendered(false),QJsonDocument(lastProbe).toJson(QJsonDocument::Compact).constData());
                edgeProbes.append(lastProbe);
                if(i==0) QVERIFY(frame.save(artifacts+QString("/p03m-photo-ring-%1-unfocused.png").arg(dark ? "dark" : "light")));
            }
        }
        QSaveFile output(artifacts+"/p03m-inner-ring-probes.json"); QVERIFY(output.open(QIODevice::WriteOnly));
        const auto bytes=QJsonDocument(edgeProbes).toJson(QJsonDocument::Indented);
        QCOMPARE(output.write(bytes),qint64(bytes.size())); QVERIFY(output.commit());
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::sourceApplicationCardsUseStableAccessibleBrandTint() {
        const auto luminance=[](QColor color) {
            const auto linear=[](double value) { return value<=0.04045 ? value/12.92 : std::pow((value+0.055)/1.055,2.4); };
            return 0.2126*linear(color.redF())+0.7152*linear(color.greenF())+0.0722*linear(color.blueF());
        };
        const auto contrast=[&](QColor foreground,QColor background) {
            const auto a=luminance(foreground),b=luminance(background);
            return (qMax(a,b)+0.05)/(qMin(a,b)+0.05);
        };

        auto imageCache=std::make_shared<ClipboardImageCache>();
        QImage firstIcon(8,8,QImage::Format_ARGB32); firstIcon.fill(QColor("#2563eb"));
        QImage secondIcon(8,8,QImage::Format_ARGB32); secondIcon.fill(QColor("#e11d48"));
        const QString firstIconUrl="image://clipboard/"+imageCache->publish("wechat-blue-icon",firstIcon);
        const QString secondIconUrl="image://clipboard/"+imageCache->publish("wechat-red-icon",secondIcon);
        QVERIFY(firstIconUrl!=secondIconUrl);

        QQmlEngine engine;
        engine.addImageProvider("clipboard",new ClipboardImageProvider(imageCache));
        QQmlComponent tokensComponent(&engine,QUrl("qrc:/p02/qml/PanelTokens.qml"));
        QScopedPointer<QObject> tokens(tokensComponent.create());
        QVERIFY2(tokens,qPrintable(tokensComponent.errorString()));
        tokens->setProperty("uiFontFamily",QApplication::font().family());
        QQmlComponent cardComponent(&engine,QUrl("qrc:/p02/qml/ClipboardCard.qml"));
        QVERIFY2(cardComponent.isReady(),qPrintable(cardComponent.errorString()));

        QVector<QObject*> cards;
        const auto cleanup=qScopeGuard([&] { for(QObject *card:cards) delete card; });
        const auto createCard=[&](const QString &sourceApp,const QString &iconUrl,int contentType,QColor itemColor) {
            QVariantMap entry{{"itemId",sourceApp+iconUrl},{"contentType",contentType},
                {"previewText",QStringLiteral("synthetic clipboard text")},{"title",QString()},
                {"alias",QString()},{"sourceApp",sourceApp},{"copiedAt",QDateTime::currentDateTime()},
                {"pinned",false},{"previewState",0},{"imageUrl",QString()},
                {"iconUrl",iconUrl},{"faviconUrl",QString()},{"itemColor",itemColor},
                {"displayDetail",QString()},{"fileCount",0}};
            QObject *card=cardComponent.createWithInitialProperties({
                {"entry",entry},{"tokens",QVariant::fromValue(tokens.data())},
                {"sourceBoardId",QStringLiteral("Clipboard")}});
            if(card) cards.append(card);
            return card;
        };

        for(const bool dark:{false,true}) {
            tokens->setProperty("dark",dark);
            QObject *chineseName=createCard(QStringLiteral("微信"),firstIconUrl,1,QColor());
            QObject *englishName=createCard(QStringLiteral("  WeChAt  "),secondIconUrl,1,QColor());
            QObject *weixinName=createCard(QStringLiteral("WEIXIN"),firstIconUrl,1,QColor());
            QObject *unknownName=createCard(QStringLiteral("Unlisted Editor"),firstIconUrl,1,QColor());
            QObject *emptyName=createCard(QString(),QString(),1,QColor());
            QObject *swatch=createCard(QStringLiteral("微信"),secondIconUrl,6,QColor("#7b49a7"));
            const QList<QObject*> themeCards{chineseName,englishName,weixinName,unknownName,emptyName,swatch};
            for(QObject *card:themeCards)
                QVERIFY2(card,qPrintable(cardComponent.errorString()));

            QQuickWindow window;
            const auto detach=qScopeGuard([&] {
                for(QObject *card:themeCards) if(auto *item=qobject_cast<QQuickItem*>(card)) item->setParentItem(nullptr);
                window.hide();
            });
            window.resize(500,232);
            window.setColor(dark ? QColor("#25252b") : QColor("#edf2f2f5"));
            auto *chineseItem=qobject_cast<QQuickItem*>(chineseName);
            auto *englishItem=qobject_cast<QQuickItem*>(englishName);
            QVERIFY(chineseItem && englishItem);
            chineseItem->setParentItem(window.contentItem());
            chineseItem->setPosition(QPointF(0,0));
            chineseItem->setSize(QSizeF(238,220));
            englishItem->setParentItem(window.contentItem());
            englishItem->setPosition(QPointF(262,0));
            englishItem->setSize(QSizeF(238,220));
            window.show();
            QCoreApplication::processEvents();
            const QImage rendered=window.grabWindow();
            QVERIFY(!rendered.isNull());
            const QString artifacts=QDir(RuntimeProfile::rootDir()).filePath("artifacts");
            QVERIFY(QDir().mkpath(artifacts));
            const QString themeName=dark ? QStringLiteral("dark") : QStringLiteral("light");
            QVERIFY(rendered.save(artifacts+QStringLiteral("/p02f6-wechat-%1.png").arg(themeName)));
            // Effective visibility must be read while all tested cards have visible parents.
            window.resize(762,464);
            for(int index=0;index<themeCards.size();++index) {
                auto *item=qobject_cast<QQuickItem*>(themeCards.at(index)); QVERIFY(item);
                item->setParentItem(window.contentItem());
                item->setPosition(QPointF((index%3)*262,(index/3)*244));
                item->setSize(QSizeF(238,220)); item->ensurePolished();
            }
            QTRY_VERIFY(window.isVisible() && window.contentItem()->isVisible());

            for(const bool compact:{false,true}) {
                for(QObject *card:themeCards) {
                    QVERIFY(card->setProperty("compact",compact));
                    auto *item=qobject_cast<QQuickItem*>(card); QVERIFY(item);
                    QCOMPARE(item->parentItem(),window.contentItem());
                    QTRY_VERIFY(item->isVisible());
                    QTRY_VERIFY(visibleSceneRect(item).width()>=item->width()-0.5);
                    QTRY_VERIFY(visibleSceneRect(item).height()>=item->height()-0.5);
                }
                const QColor expectedBrand=compact ? tokens->property("wechatCard").value<QColor>()
                    : tokens->property("card").value<QColor>();
                QCOMPARE(chineseName->property("color").value<QColor>(),expectedBrand);
                QCOMPARE(englishName->property("color").value<QColor>(),expectedBrand);
                QCOMPARE(weixinName->property("color").value<QColor>(),expectedBrand);
                const QColor otherBackground=tokens->property(compact ? "note" : "card").value<QColor>();
                QCOMPARE(unknownName->property("color").value<QColor>(),otherBackground);
                QCOMPARE(emptyName->property("color").value<QColor>(),otherBackground);
                QCOMPARE(swatch->property("color").value<QColor>(),QColor("#7b49a7"));
                for(QObject *card:{chineseName,englishName,weixinName}) {
                    QCOMPARE(card->property("headerColor").value<QColor>(),QColor("#2ac557"));
                    auto *item=qobject_cast<QQuickItem*>(card);
                    auto *surface=visualItem(item,"cardSurface"); QVERIFY(surface);
                    QTRY_VERIFY(surface->isVisible());
                    auto *headerFill=visualItem(item,"cardHeaderFill"); QVERIFY(headerFill);
                    QCOMPARE(headerFill->parentItem(),surface);
                    QTRY_COMPARE(headerFill->isVisible(),!compact);
                    qInfo()<<"P03m brand effective visibility"<<dark<<compact<<card->property("stableId")
                        <<"card"<<item->isVisible()<<"surface"<<surface->isVisible()<<"headerFill"<<headerFill->isVisible();
                    for(const QString &role:{QStringLiteral("foreground"),QStringLiteral("secondary")}) {
                        const QColor textColor=card->property(role.toUtf8().constData()).value<QColor>();
                        QVERIFY2(contrast(textColor,expectedBrand)>=4.5,qPrintable(role));
                    }
                }
                QCOMPARE(unknownName->property("headerColor").value<QColor>(),QColor("#f2b600"));
                QCOMPARE(emptyName->property("headerColor").value<QColor>(),QColor("#f2b600"));
                QCOMPARE(swatch->property("headerColor").value<QColor>(),QColor("#7b49a7"));
            }
        }
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::previewLoadingAndUnavailableStatesAreVisible() {
        ClipboardBoardSession history("P02d-preview");
        QImage pixels(24,24,QImage::Format_ARGB32); pixels.fill(Qt::blue); QMimeData mime; mime.setImageData(pixels);
        ClipboardItem photo(QPixmap(),&mime); photo.setName("without-preview"); QVERIFY(history.appendLoaded(photo));
        ClipboardApplication app({{"Clipboard",&history}},&history,nullptr); QuickPanelHost host(&app);
        QString error; QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel();
        auto *list=host.window()->findChild<QQuickItem*>("clipList"); QVERIFY(list);
        QQuickItem *card=nullptr; QTRY_VERIFY((card=qobject_cast<QQuickItem*>(list->property("currentItem").value<QObject*>())));
        auto *message=visualItem(card,"previewMessage"); QVERIFY(message);
        auto *well=visualItem(card,"previewWell"); QVERIFY(well);
        history.model()->setPreviewState(0,ClipboardBoardModel::PreviewLoading);
        QTRY_COMPARE(message->property("text").toString(),QStringLiteral("正在载入预览"));
        QVERIFY(message->isVisible()); QVERIFY(well->isVisible());
        history.model()->setPreviewState(0,ClipboardBoardModel::PreviewUnavailable);
        QTRY_COMPARE(message->property("text").toString(),QStringLiteral("预览暂不可用"));
        QVERIFY(message->isVisible()); QVERIFY(well->isVisible());
        QCOMPARE(history.resolve("without-preview").getContentType(),Image);
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::entranceMotionNeverDelaysHideAndCanBeDisabled() {
        ClipboardBoardSession history("P02d-motion");
        ClipboardApplication app({{"Clipboard",&history}},&history,nullptr); QuickPanelHost host(&app);
        QString error; QVERIFY2(host.initialize(&error),qPrintable(error));
        auto *window=host.window(); QVERIFY(window);
        QVERIFY(QQmlProperty(window,"motionEnabled").write(true));
        host.showPanel(); QTRY_VERIFY(window->property("entering").toBool());
        host.hidePanel(); QVERIFY(window->isVisible());
        QTRY_VERIFY(!window->isVisible());
        QTRY_VERIFY(!window->property("entering").toBool());
        QVERIFY(QQmlProperty(window,"motionEnabled").write(false));
        host.showPanel(); QVERIFY(!window->property("entering").toBool());
        host.hidePanel(); QVERIFY(!window->isVisible());
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::panelAnimationOffPreferenceDisablesHostMotion() {
        ClipboardBoardSession history("P14n-motion-preference");
        ClipboardApplication app({{"Clipboard",&history}},&history,nullptr); QuickPanelHost host(&app);
        QString error; QVERIFY2(host.initialize(&error),qPrintable(error));
        const int previousStyle=host.panelAnimationStyle();
        const int previousDuration=host.motionDuration();
        const bool previousInteractions=host.interactionMotion();
        const auto restoreStyle=qScopeGuard([&] {
            host.setPanelMotion(previousStyle,previousDuration,previousInteractions);
        });
        auto *window=host.window(); QVERIFY(window);
        QSignalSpy changes(&host,&QuickPanelHost::motionPreferencesChanged);
        QVERIFY(host.setPanelMotion(MPasteSettings::PanelAnimationSlide,260,false));
        QCOMPARE(changes.count(),1);
        QVERIFY(!host.setPanelMotion(-1,120,true));
        QVERIFY(!host.setPanelMotion(MPasteSettings::PanelAnimationFade,80,true));
        QCOMPARE(changes.count(),1);
        QCOMPARE(host.motionDuration(),260);
        QVERIFY(!host.interactionMotion());
        QSettings stored(RuntimeProfile::settingsFile(),QSettings::IniFormat);
        QCOMPARE(stored.value("main/panelAnimationStyle").toInt(),int(MPasteSettings::PanelAnimationSlide));
        QCOMPARE(stored.value("main/panelAnimationDuration").toInt(),260);
        QCOMPARE(stored.value("main/panelInteractionMotion").toBool(),false);
        QVERIFY(host.setPanelMotion(MPasteSettings::PanelAnimationScale,120,true));
        QCOMPARE(host.motionDuration(),120);
        QVERIFY(host.interactionMotion());
        host.setPanelAnimationStyle(MPasteSettings::PanelAnimationOff);
        QCOMPARE(host.motionDuration(),120);
        QCOMPARE(host.panelAnimationStyle(),int(MPasteSettings::PanelAnimationOff));
        QVERIFY(!host.animationsEnabled());
        host.showPanel();
        QVERIFY(!window->property("motionEnabled").toBool());
        host.hidePanel();
        QVERIFY(!window->isVisible());
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::dismissalMotionCanReverseBeforeNativeHide() {
        ClipboardBoardSession history("P02g-motion-reversal");
        ClipboardApplication app({{"Clipboard",&history}},&history,nullptr); QuickPanelHost host(&app);
        QString error; QVERIFY2(host.initialize(&error),qPrintable(error));
        auto *window=host.window(); QVERIFY(window);
        QVERIFY(QQmlProperty(window,"motionEnabled").write(true));
        host.showPanel(); QTRY_VERIFY(window->property("entering").toBool());

        host.hidePanel();
        QVERIFY(window->isVisible());

        host.togglePanel();
        QVERIFY(window->isVisible());
        QTRY_VERIFY(window->property("presentationVisible").toBool());
        QTRY_VERIFY(!window->property("entering").toBool());

        host.hidePanel();
        QTRY_VERIFY(!window->isVisible());
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickScrollFadesFollowMotionPreference() {
        QQmlEngine engine;
        QQmlComponent component(&engine);
        component.setData(R"(
            import QtQuick
            import QtQuick.Controls.Basic
            import "qrc:/p02/qml" as Panel
            Item {
                width: 240
                height: 160
                readonly property int alwaysOnPolicy: ScrollBar.AlwaysOn
                readonly property int alwaysOffPolicy: ScrollBar.AlwaysOff
                readonly property int asNeededPolicy: ScrollBar.AsNeeded
                Panel.PanelScrollBar {
                    objectName: "syntheticBar"
                    width: 10
                    height: 120
                    size: 0.25
                }
                Panel.PanelScrollIndicator {
                    objectName: "syntheticIndicator"
                    x: 30
                    width: 6
                    height: 120
                    size: 0.25
                }
            }
        )", QUrl("qrc:/p02/p14d-scroll-contract.qml"));
        QScopedPointer<QObject> fixture(component.create());
        QVERIFY2(fixture, qPrintable(component.errorString()));
        auto *fixtureItem = qobject_cast<QQuickItem *>(fixture.data());
        QVERIFY(fixtureItem);
        QQuickWindow fixtureWindow;
        fixtureItem->setParentItem(fixtureWindow.contentItem());
        const auto detachFixture = qScopeGuard([&] { fixtureItem->setParentItem(nullptr); });
        fixtureWindow.resize(240, 160);
        fixtureWindow.show();

        auto *bar = fixture->findChild<QQuickItem *>("syntheticBar");
        auto *indicator = fixture->findChild<QQuickItem *>("syntheticIndicator");
        QVERIFY(bar && indicator);
        for (auto *control : {bar, indicator}) {
            auto *thumb = qobject_cast<QQuickItem *>(control->property("contentItem").value<QObject *>());
            QVERIFY(thumb);
            QCOMPARE(control->property("motionEnabled").toBool(), false);
            QCOMPARE(thumb->opacity(), 0.0);
            QVERIFY(control->setProperty("active", true));
            QCOMPARE(thumb->opacity(), 0.75);
            QVERIFY(control->setProperty("active", false));
            QCOMPARE(thumb->opacity(), 0.0);

            // Enabled mode holds the Basic opacity through its pause, then fades.
            QVERIFY(control->setProperty("motionEnabled", true));
            QVERIFY(control->setProperty("active", true));
            QVERIFY(control->setProperty("active", false));
            QCOMPARE(thumb->opacity(), 0.75);
            QTest::qWait(150);
            QCOMPARE(thumb->opacity(), 0.75);
            QTRY_VERIFY_WITH_TIMEOUT(thumb->opacity() > 0 && thumb->opacity() < 0.75, 600);
            QTRY_COMPARE_WITH_TIMEOUT(thumb->opacity(), 0.0, 400);

            // Turning the preference off cancels both portions of the group.
            QVERIFY(control->setProperty("active", true));
            QVERIFY(control->setProperty("active", false));
            QTest::qWait(75);
            QCOMPARE(thumb->opacity(), 0.75);
            QVERIFY(control->setProperty("motionEnabled", false));
            QCOMPARE(thumb->opacity(), 0.0);
            QVERIFY(control->setProperty("motionEnabled", true));
            QTest::qWait(75);
            QCOMPARE(thumb->opacity(), 0.0);
            QVERIFY(control->setProperty("active", true));
            QVERIFY(control->setProperty("active", false));
            QTRY_VERIFY_WITH_TIMEOUT(thumb->opacity() > 0 && thumb->opacity() < 0.75, 700);
            QVERIFY(control->setProperty("motionEnabled", false));
            QCOMPARE(thumb->opacity(), 0.0);
            QTest::qWait(75);
            QCOMPARE(thumb->opacity(), 0.0);

            // Reactivation stops a running fade and the next state still works.
            QVERIFY(control->setProperty("motionEnabled", true));
            QVERIFY(control->setProperty("active", true));
            QVERIFY(control->setProperty("active", false));
            QTRY_VERIFY_WITH_TIMEOUT(thumb->opacity() > 0 && thumb->opacity() < 0.75, 700);
            QVERIFY(control->setProperty("active", true));
            QCOMPARE(thumb->opacity(), 0.75);
            QTest::qWait(250);
            QCOMPARE(thumb->opacity(), 0.75);
            QVERIFY(control->setProperty("motionEnabled", false));
            QCOMPARE(thumb->opacity(), 0.75);
            QVERIFY(control->setProperty("active", false));
            QCOMPARE(thumb->opacity(), 0.0);
        }

        auto *barThumb = qobject_cast<QQuickItem *>(bar->property("contentItem").value<QObject *>());
        auto *indicatorThumb = qobject_cast<QQuickItem *>(indicator->property("contentItem").value<QObject *>());
        QVERIFY(barThumb && indicatorThumb);
        QCOMPARE(barThumb->implicitWidth(), 6.0);
        QVERIFY(bar->setProperty("interactive", false));
        QCOMPARE(barThumb->implicitWidth(), 2.0);
        QVERIFY(bar->setProperty("interactive", true));
        QCOMPARE(barThumb->implicitWidth(), 6.0);
        QVERIFY(bar->setProperty("active", true));
        QVERIFY(bar->setProperty("size", 1.0));
        QCOMPARE(barThumb->opacity(), 0.0);
        QVERIFY(bar->setProperty("policy", fixture->property("alwaysOnPolicy")));
        QCOMPARE(barThumb->opacity(), 0.75);
        QVERIFY(bar->setProperty("active", false));
        QVERIFY(bar->setProperty("motionEnabled", true));
        QTest::qWait(75);
        QCOMPARE(barThumb->opacity(), 0.75);
        QVERIFY(bar->setProperty("motionEnabled", false));
        QCOMPARE(barThumb->opacity(), 0.75);
        QVERIFY(bar->setProperty("policy", fixture->property("asNeededPolicy")));
        QCOMPARE(barThumb->opacity(), 0.0);
        QVERIFY(bar->setProperty("size", 0.25));
        QVERIFY(bar->setProperty("active", true));
        QCOMPARE(barThumb->opacity(), 0.75);
        QVERIFY(indicator->setProperty("size", 1.0));
        QVERIFY(!indicatorThumb->isVisible());
        fixtureWindow.hide();

        ClipboardBoardSession history("P14d-scroll-motion");
        const QString longText = QStringLiteral("synthetic scroll content\n").repeated(120);
        for (int index = 0; index < 8; ++index)
            QVERIFY(history.appendLoaded(sample(QStringLiteral("scroll-%1").arg(index), longText)));
        ClipboardApplication application({{"Clipboard", &history}}, &history, nullptr);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        host.showPanel();
        auto *window = host.window();
        QVERIFY(window);
        QVERIFY(QQmlProperty(window, "motionEnabled").write(false));
        auto *list = window->findChild<QQuickItem *>("clipList");
        QVERIFY(list);
        QQuickItem *card = nullptr;
        QTRY_VERIFY((card = qobject_cast<QQuickItem *>(list->property("currentItem").value<QObject *>())));
        auto *viewport = visualItem(card, "cardContentViewport");
        QVERIFY(viewport);
        const auto attachedControl = [](QObject *owner, const QString &property) {
            return QQmlProperty(owner, property, QQmlEngine::contextForObject(owner)).read().value<QObject *>();
        };
        QList<QObject *> liveControls{
            attachedControl(list, "ScrollBar.horizontal"),
            attachedControl(viewport, "ScrollBar.vertical")};
        for (const auto *name : {"expandedPreviewScrollView", "itemEditorScrollView", "colorEditorScrollView",
                                 "ocrResultScrollView"}) {
            auto *scrollView = window->findChild<QQuickItem *>(name);
            QVERIFY2(scrollView, name);
            auto *vertical = attachedControl(scrollView, "ScrollBar.vertical");
            auto *horizontal = attachedControl(scrollView, "ScrollBar.horizontal");
            QVERIFY(vertical && horizontal);
            QCOMPARE(horizontal->property("policy").toInt(), fixture->property("alwaysOffPolicy").toInt());
            liveControls.append(vertical);
            liveControls.append(horizontal);
        }
        auto *filters = window->findChild<QQuickItem *>("searchFilters");
        QVERIFY(filters);
        auto *filterPopup = filters->property("popup").value<QObject *>();
        QVERIFY(filterPopup);
        auto *filterOptions = filterPopup->property("contentItem").value<QObject *>();
        QVERIFY(filterOptions);
        liveControls.append(attachedControl(filterOptions, "ScrollIndicator.vertical"));
        for (auto *control : liveControls) {
            QVERIFY(control);
            QVERIFY(control->property("motionEnabled").isValid());
            QCOMPARE(control->property("motionEnabled").toBool(), false);
            QVERIFY(control->setProperty("active", true));
            QVERIFY(control->setProperty("size", 0.25));
        }
        QVERIFY(QQmlProperty(window, "motionEnabled").write(true));
        for (auto *control : liveControls) {
            QCOMPARE(control->property("motionEnabled").toBool(), true);
            auto *thumb = qobject_cast<QQuickItem *>(control->property("contentItem").value<QObject *>());
            QVERIFY(thumb);
            QCOMPARE(thumb->opacity(), 0.75);
            QVERIFY(control->setProperty("active", false));
        }
        QTest::qWait(75);
        QVERIFY(QQmlProperty(window, "motionEnabled").write(false));
        for (auto *control : liveControls) {
            QCOMPARE(control->property("motionEnabled").toBool(), false);
            auto *thumb = qobject_cast<QQuickItem *>(control->property("contentItem").value<QObject *>());
            QVERIFY(thumb);
            QCOMPARE(thumb->opacity(), 0.0);
        }
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::missingProviderImageShowsUnavailableInsteadOfBlank() {
        ClipboardBoardSession board("P02d-missing-image");
        QImage image(20,20,QImage::Format_ARGB32); image.fill(Qt::blue); QMimeData mime; mime.setImageData(image);
        ClipboardItem item(QPixmap(),&mime); item.setName("missing"); QVERIFY(board.appendLoaded(item));
        ClipboardQuickModel model(&board); QVariantMap entry;
        const auto names=model.roleNames();
        for(auto it=names.begin();it!=names.end();++it) entry[QString::fromUtf8(it.value())]=model.data(model.index(0),it.key());
        entry["imageUrl"]="image://clipboard/expired-token";
        auto cache=std::make_shared<ClipboardImageCache>();
        QImage icon(22,22,QImage::Format_ARGB32); const QColor iconColor("#357ab8"); icon.fill(iconColor);
        const QString iconUrl="image://clipboard/"+cache->publish("source-icon",icon);
        QQmlEngine engine; engine.addImageProvider("clipboard",new ClipboardImageProvider(cache));
        QQmlComponent tokensComponent(&engine,QUrl("qrc:/p02/qml/PanelTokens.qml"));
        QScopedPointer<QObject> tokens(tokensComponent.create()); QVERIFY2(tokens,qPrintable(tokensComponent.errorString()));
        tokens->setProperty("uiFontFamily",QApplication::font().family());
        QQmlComponent component(&engine,QUrl("qrc:/p02/qml/ClipboardCard.qml"));
        for(const bool dark:{false,true}) {
            tokens->setProperty("dark",dark);
            entry["iconUrl"]=QString();
            QTest::ignoreMessage(QtWarningMsg,QRegularExpression(".*Failed to get image from provider: image://clipboard/expired-token.*"));
            QScopedPointer<QObject> object(component.createWithInitialProperties({{"entry",entry},{"tokens",QVariant::fromValue(tokens.data())},
                {"sourceBoardId",QStringLiteral("Clipboard")}}));
            QVERIFY2(object,qPrintable(component.errorString()));
            auto *card=qobject_cast<QQuickItem*>(object.data()); QVERIFY(card);
            QQuickWindow window; window.resize(238,240); card->setParentItem(window.contentItem()); card->setSize(QSizeF(238,240)); window.show();
            auto *preview=visualItem(card,"cardImage"); QVERIFY(preview); QTRY_COMPARE(preview->property("status").toInt(),3);
            auto *message=visualItem(card,"previewMessage"); QVERIFY(message);
            QTRY_VERIFY(message->isVisible()); QCOMPARE(message->property("text").toString(),QStringLiteral("预览暂不可用"));
            auto *well=visualItem(card,"previewWell"); QVERIFY(well); QVERIFY(well->isVisible());
            auto *sourceIcon=visualItem(card,"cardSourceAppIcon"); QVERIFY(sourceIcon);
            auto *fallback=visualItem(card,"cardSourceFallbackIcon"); QVERIFY(fallback);
            auto *type=visualItem(card,"cardType"); QVERIFY(type);
            auto *header=visualItem(card,"cardDragHandle"); QVERIFY(header);
            const QStringList urls={QString(),iconUrl,"image://clipboard/expired-source-icon",iconUrl};
            const QList<int> statuses={0,1,3,1};
            for(int phase=0;phase<urls.size();++phase) {
                if(phase==2) QTest::ignoreMessage(QtWarningMsg,QRegularExpression(
                    ".*Failed to get image from provider: image://clipboard/expired-source-icon.*"));
                entry["iconUrl"]=urls.at(phase); card->setProperty("entry",entry);
                QTRY_COMPARE(sourceIcon->property("status").toInt(),statuses.at(phase));
                const bool ready=statuses.at(phase)==1;
                QTRY_COMPARE(sourceIcon->isVisible(),ready); QTRY_COMPARE(fallback->isVisible(),!ready);
                auto *visibleIcon=ready ? sourceIcon : fallback;
                const auto hasIconPixels=[&] {
                    const auto frame=window.grabWindow();
                    if(frame.isNull()) return false;
                    const auto logical=visibleSceneRect(visibleIcon);
                    if(logical.isEmpty()) return false;
                    const qreal sx=qreal(frame.width())/window.width(),sy=qreal(frame.height())/window.height();
                    const auto rect=QRectF(logical.x()*sx,logical.y()*sy,logical.width()*sx,logical.height()*sy)
                        .toAlignedRect().intersected(frame.rect());
                    const QColor ink=ready ? iconColor : fallback->property("color").value<QColor>();
                    int pixels=0;
                    for(int y=rect.top();y<=rect.bottom();++y) for(int x=rect.left();x<=rect.right();++x) {
                        const auto pixel=frame.pixelColor(x,y);
                        if(qAbs(pixel.red()-ink.red())<20 && qAbs(pixel.green()-ink.green())<20 && qAbs(pixel.blue()-ink.blue())<20) ++pixels;
                    }
                    return pixels>8;
                };
                QTRY_VERIFY(hasIconPixels());
                const qreal iconExtent=ready ? sourceIcon->property("iconExtent").toReal() : fallback->property("size").toReal();
                QCOMPARE(visibleIcon->width(),iconExtent);
                QCOMPARE(visibleIcon->height(),iconExtent);
                QVERIFY(iconExtent>=32.0);
                QVERIFY(visibleSceneRect(header).contains(visibleSceneRect(visibleIcon)));
                QVERIFY(visibleSceneRect(visibleIcon).center().x()>visibleSceneRect(type).center().x());
                QVERIFY(QRectF(QPointF(),window.size()).contains(visibleSceneRect(visibleIcon)));
                const auto path=QDir(RuntimeProfile::rootDir()).filePath(QString("artifacts/p04c-%1-phase%2.png")
                    .arg(dark ? "dark" : "light").arg(phase));
                QVERIFY(window.grabWindow().save(path));
            }
            window.hide(); card->setParentItem(nullptr);
        }
    }

#include "widget/QuickPasteStack.h"

void ApplicationContracts::quickPasteStackRecognizesHexAndRgbColorText() {
    QCOMPARE(QuickPasteStack::swatchColorForText(QStringLiteral("#4A90E2")), QColor(QStringLiteral("#4A90E2")));
    QCOMPARE(QuickPasteStack::swatchColorForText(QStringLiteral("#f0a")), QColor(QStringLiteral("#ff00aa")));
    QCOMPARE(QuickPasteStack::swatchColorForText(QStringLiteral("rgb(255, 128, 0)")), QColor(255, 128, 0));
    QCOMPARE(QuickPasteStack::swatchColorForText(QStringLiteral("rgba(10, 20, 30, 0.5)")), QColor(10, 20, 30));
    QVERIFY(!QuickPasteStack::swatchColorForText(QStringLiteral("rgb(999, 0, 0)")).isValid());
    QVERIFY(!QuickPasteStack::swatchColorForText(QStringLiteral("not a color")).isValid());
}

#endif
