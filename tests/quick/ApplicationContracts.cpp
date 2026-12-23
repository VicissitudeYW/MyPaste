// input: Shared application fixtures and model, OCR and stable runner entry.
// output: ApplicationContracts slots for model, OCR and stable runner entry.
// pos: Isolated synthetic contracts; QTest registration stays in ApplicationContracts.h.
// update: Keep tests/quick/README.md and the relevant verification notes in sync.
#include "ApplicationContractsSupport.h"

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickModelPublishesAccentFromTheDisplayedSourceIcon() {
        ClipboardBoardSession board("P03v-icon-accent-" + QUuid::createUuid().toString(QUuid::Id128));
        auto withIcon = sample("blue-icon", QStringLiteral("Synthetic icon source"));
        QImage icon(24, 24, QImage::Format_ARGB32);
        icon.fill(QColor("#2563eb"));
        withIcon.setIcon(QPixmap::fromImage(icon));
        QVERIFY(board.appendLoaded(withIcon));
        QVERIFY(board.appendLoaded(sample("missing-icon", QStringLiteral("No app icon"))));

        ClipboardQuickModel model(&board);
        const int accentRole = model.roleNames().key("iconAccentColor", -1);
        QCOMPARE(accentRole, ClipboardQuickModel::IconAccentColorRole);
        QCOMPARE(model.data(model.index(0, 0), accentRole).toString(), QString());
        model.ensurePreview(QStringLiteral("blue-icon"));
        QCOMPARE(model.data(model.index(0, 0), accentRole).toString(), QStringLiteral("#2563eb"));
        model.ensurePreview(QStringLiteral("missing-icon"));
        QCOMPARE(model.data(model.index(1, 0), accentRole).toString(), QString());
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPresentationChangesAvoidSelectionSnapshots_data() {
        QTest::addColumn<QString>("change");
        QTest::addColumn<bool>("global");
        for (bool global : {false, true}) {
            for (const auto &change : {"image", "icon", "icon-accent", "favicon", "images", "preview",
                                      "empty", "unknown", "mixed", "item-id", "content-type",
                                      "alias", "preview-text", "source-preview", "source-empty",
                                      "source-unknown", "source-mixed", "source-thumbnail-item",
                                      "source-alias", "source-id", "source-type", "insert", "remove",
                                      "move", "reset", "layout"}) {
                const QByteArray tag = (global ? "global/" : "local/") + QByteArray(change);
                QTest::newRow(tag.constData()) << QString::fromLatin1(change) << global;
            }
        }
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPresentationChangesAvoidSelectionSnapshots() {
        QFETCH(QString, change);
        QFETCH(bool, global);
        const QString category = "P14l-" + QUuid::createUuid().toString(QUuid::Id128);
        ClipboardBoardSession history(category), favorites(category + "-favorites");
        for (int row = 0; row < 3; ++row)
            QVERIFY(history.appendLoaded(sample(QString("item-%1").arg(row), QString("body %1").arg(row))));
        QVERIFY(favorites.appendLoaded(sample("item-1", "independent same-id favorite")));
        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}}, &history, &favorites);
        QuickPanelHost host(&application);
        host.selectBoard("history");
        if (global) {
            host.setGlobalSearchEnabled(true);
            host.setSearchFilters(Text, {}, QuickBoardSearchFilter::AnyTime);
        }
        QQmlApplicationEngine engine;
        QQmlComponent component(&engine);
        QByteArray source = selectionCommandProbeSource();
        source.replace("function selectionEntries()", "function unusedLegacySelectionEntries()");
        source.replace("property bool dark: false", R"(
            property bool dark: false
            property var selectionHost
            property int snapshotReadCount: 0
            property int snapshotRowCount: 0
            function selectionEntries() {
                snapshotReadCount += 1
                const entries = selectionHost.selectionEntries()
                snapshotRowCount += entries.length
                return entries
            }
            function selectionChangeNeedsPrune(roles) {
                return typeof selectionHost.selectionChangeNeedsPrune !== "function"
                    || selectionHost.selectionChangeNeedsPrune(roles)
            }
        )");
        component.setData(source, QUrl());
        QScopedPointer<QObject> probe(component.create());
        QVERIFY2(probe, qPrintable(component.errorString()));
        probe->setProperty("selectionHost", QVariant::fromValue<QObject *>(&host));
        probe->setProperty("itemModel", QVariant::fromValue<QObject *>(host.displayModel()));
        probe->setProperty("navigationBoards", host.navigationBoards());
        probe->setProperty("boardPalette", host.boardPalette());
        probe->setProperty("uiFontFamily", QApplication::font().family());
        probe->setProperty("globalSearchEnabled", global);
        probe->setProperty("searchFiltersActive", global);
        engine.rootContext()->setContextProperty("panel", probe.data());
        engine.load(QUrl("qrc:/p02/qml/Main.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);
        const auto hide = qScopeGuard([window] { window->hide(); delete window; });
        window->show();
        auto *cards = visualItem(window->contentItem(), "clipList");
        QVERIFY(cards);
        QTRY_COMPARE(cards->property("count").toInt(), global ? 4 : 3);
        QVERIFY(QMetaObject::invokeMethod(window, "toggleSelectedItem",
            Q_ARG(QVariant, "history"), Q_ARG(QVariant, "item-1")));
        QVERIFY(QMetaObject::invokeMethod(window, "scheduleSelectionPrune"));
        QTRY_VERIFY(!window->property("selectionPruneScheduled").toBool());
        QTest::qWait(30);
        const auto selection = [window](const char *name) {
            return window->property(name).value<QJSValue>().toVariant();
        };
        const QVariant beforeSelected = selection("selectedItemIds");
        const QVariant beforeAnchor = selection("selectionAnchor");
        const QVariant beforeLead = selection("selectionLead");
        const int beforeCurrent = cards->property("currentIndex").toInt();
        QCOMPARE(beforeSelected.toList().size(), 1);
        probe->setProperty("snapshotReadCount", 0);
        probe->setProperty("snapshotRowCount", 0);
        QSignalSpy schedules(window, SIGNAL(selectionPruneScheduledChanged()));
        QSignalSpy changes(host.displayModel(), &QAbstractItemModel::dataChanged);
        ClipboardQuickModel sourceAdapter(&history);
        QSignalSpy adapterChanges(&sourceAdapter, &QAbstractItemModel::dataChanged);
        const QModelIndex first = host.displayModel()->index(0, 0);
        QList<int> roles;
        const auto imageRoles = QList<int>{ClipboardQuickModel::ImageUrlRole,
            ClipboardQuickModel::IconUrlRole, ClipboardQuickModel::IconAccentColorRole,
            ClipboardQuickModel::FaviconUrlRole};
        bool presentationOnly = true;
        if (change == "image") roles = {ClipboardQuickModel::ImageUrlRole};
        else if (change == "icon") roles = {ClipboardQuickModel::IconUrlRole};
        else if (change == "icon-accent") roles = {ClipboardQuickModel::IconAccentColorRole};
        else if (change == "favicon") roles = {ClipboardQuickModel::FaviconUrlRole};
        else if (change == "images") roles = imageRoles;
        else if (change == "preview") roles = {ClipboardQuickModel::PreviewStateRole};
        else if (change == "source-preview") {
            QVERIFY(history.model()->setPreviewState(1, ClipboardBoardModel::PreviewLoading));
        } else {
            presentationOnly = false;
            if (change == "unknown") roles = {Qt::UserRole + 20000};
            else if (change == "mixed") roles = {ClipboardQuickModel::ImageUrlRole, ClipboardQuickModel::AliasRole};
            else if (change == "item-id") roles = {ClipboardQuickModel::ItemIdRole};
            else if (change == "content-type") roles = {ClipboardQuickModel::TypeRole};
            else if (change == "alias") roles = {ClipboardQuickModel::AliasRole};
            else if (change == "preview-text") roles = {ClipboardQuickModel::PreviewTextRole};
            else if (change.startsWith("source-")) {
                auto *model = history.model();
                if (change == "source-empty" || change == "source-unknown" || change == "source-mixed") {
                    QList<int> sourceRoles;
                    if (change == "source-unknown") sourceRoles = {Qt::UserRole + 20000};
                    if (change == "source-mixed") sourceRoles = {ClipboardBoardModel::PreviewStateRole, ClipboardBoardModel::ItemRole};
                    emit model->dataChanged(model->index(1, 0), model->index(1, 0), sourceRoles);
                } else {
                    ClipboardItem item = model->itemAt(1);
                    if (change == "source-thumbnail-item") {
                        QPixmap image(2, 2); image.fill(Qt::blue);
                        item.setThumbnail(image);
                    } else if (change == "source-alias") item.setAlias("updated alias");
                    else if (change == "source-id") item.setName("replacement-id");
                    else if (change == "source-type") {
                        QMimeData mime;
                        QImage image(2, 2, QImage::Format_ARGB32); image.fill(Qt::green);
                        mime.setImageData(image);
                        item = ClipboardItem(QPixmap(), &mime);
                        item.setName("item-1");
                    }
                    QVERIFY(model->updateItem(1, item));
                }
            } else if (change == "insert") QVERIFY(history.model()->insertItem(0, sample("inserted", "inserted"), false) >= 0);
            else if (change == "remove") QVERIFY(history.model()->removeItemAt(1));
            else if (change == "move") QVERIFY(history.model()->moveItemToRow(1, 0));
            else if (change == "reset") history.model()->clear();
            else if (change == "layout") emit host.displayModel()->layoutChanged();
        }
        if (!change.startsWith("source-") && change != "insert" && change != "remove"
            && change != "move" && change != "reset" && change != "layout")
            emit host.displayModel()->dataChanged(first, first, roles);
        QTest::qWait(30);
        QTRY_VERIFY(!window->property("selectionPruneScheduled").toBool());
        qInfo() << "P14l snapshot" << change << "global" << global
                << "calls" << probe->property("snapshotReadCount").toInt()
                << "rows" << probe->property("snapshotRowCount").toInt()
                << "scheduleTransitions" << schedules.count();
        if (presentationOnly) {
            QVERIFY(changes.count() > 0);
            if (change == "source-preview") {
                const auto delivered = changes.last().at(2).value<QList<int>>();
                QVERIFY(!delivered.isEmpty());
                QVERIFY(delivered.contains(ClipboardQuickModel::PreviewStateRole));
                for (int role : imageRoles) QVERIFY(delivered.contains(role));
            }
            QCOMPARE(probe->property("snapshotReadCount").toInt(), 0);
            QCOMPARE(probe->property("snapshotRowCount").toInt(), 0);
            QCOMPARE(schedules.count(), 0);
            QCOMPARE(selection("selectedItemIds"), beforeSelected);
            QCOMPARE(selection("selectionAnchor"), beforeAnchor);
            QCOMPARE(selection("selectionLead"), beforeLead);
            QCOMPARE(cards->property("currentIndex").toInt(), beforeCurrent);
        } else {
            QVERIFY(probe->property("snapshotReadCount").toInt() > 0);
            QVERIFY(schedules.count() >= 2);
            if (change == "source-id" || change == "source-type" || change == "remove" || change == "reset")
                QVERIFY(selection("selectedItemIds").toList().isEmpty());
            if (change == "move") {
                QCOMPARE(selection("selectionLead"), beforeLead);
                const auto entries = host.selectionEntries();
                int expectedRow = -1;
                for (int row = 0; row < entries.size(); ++row) {
                    const auto entry = entries.at(row).toMap();
                    if (entry.value("boardId") == "history" && entry.value("itemId") == "item-1")
                        expectedRow = row;
                }
                QVERIFY(expectedRow >= 0);
                QCOMPARE(cards->property("currentIndex").toInt(), expectedRow);
            }
            if (change == "source-thumbnail-item" || change == "source-mixed" || change == "source-empty"
                || change == "source-unknown" || change == "source-alias" || change == "source-id" || change == "source-type") {
                QVERIFY(adapterChanges.count() > 0);
                QVERIFY(adapterChanges.last().at(2).value<QList<int>>().isEmpty());
            }
        }
    }

#endif

    void ApplicationContracts::windowsLocalOcrRecognizesSyntheticText_data() {
        QTest::addColumn<QString>("sourceText");
        QTest::addColumn<QString>("fontFamily");
        QTest::addColumn<QString>("artifactStem");
        QTest::addColumn<bool>("stripWordSpacing");
        QTest::newRow("hello-world") << QStringLiteral("HELLO WORLD") << QStringLiteral("Arial")
            << QStringLiteral("p11-local-ocr") << false;
        QTest::newRow("chinese") << QStringLiteral("剪贴板历史记录") << QStringLiteral("Microsoft YaHei")
            << QStringLiteral("p11-local-ocr-chinese") << true;
        QTest::newRow("mixed") << QStringLiteral("Paste 剪贴板 2026") << QStringLiteral("Microsoft YaHei")
            << QStringLiteral("p11-local-ocr-mixed") << true;
    }

    void ApplicationContracts::windowsLocalOcrRecognizesSyntheticText() {
#ifdef Q_OS_WIN
        if (qgetenv("MPASTE_APPLICATION_CONTRACTS_FILTER")
            != QByteArrayLiteral("windowsLocalOcrRecognizesSyntheticText"))
            QSKIP("Windows local OCR requires its exact, single-function filter");
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QVERIFY(!RuntimeProfile::desktopIntegrationEnabled());
        QFETCH(QString, sourceText);
        QFETCH(QString, fontFamily);
        QFETCH(QString, artifactStem);
        QFETCH(bool, stripWordSpacing);
        const QString dataRow = QString::fromLatin1(QTest::currentDataTag());
        const QDir artifacts(QDir(RuntimeProfile::rootDir()).filePath(QStringLiteral("artifacts")));
        QVERIFY(QDir().mkpath(artifacts.path()));
        QImage image(960, 180, QImage::Format_ARGB32);
        image.fill(Qt::white);
        QPainter painter(&image);
        QFont font(fontFamily);
        font.setPixelSize(64);
        painter.setFont(font);
        painter.setPen(Qt::black);
        const QRect sourceBounds = painter.boundingRect(image.rect(), Qt::AlignCenter, sourceText);
        painter.drawText(image.rect(), Qt::AlignCenter, sourceText);
        painter.end();
        QVERIFY(image.save(artifacts.filePath(artifactStem + QStringLiteral("-input.png")), "PNG"));
        QVERIFY2(image.rect().contains(sourceBounds), "Synthetic OCR text must fit completely within the input image");
        const QByteArray digest = OcrService::imageDigest(image);
        auto *settings = MPasteSettings::getInst();
        const auto previousBackend = settings->getOcrBackend();
        const auto restoreBackend = qScopeGuard([&] { settings->setOcrBackend(previousBackend); });
        settings->setOcrBackend(MPasteSettings::OcrWindowsBuiltin);
        OcrService service;
        OcrService::Result result;
        QString receivedId;
        int completions = 0;
        bool callbackOnMainThread = false;
        connect(&service, &OcrService::ocrFinished, &service,
            [&](const QString &id, const OcrService::Result &received) {
                receivedId = id;
                result = received;
                callbackOnMainThread = QThread::currentThread() == qApp->thread();
                ++completions;
            });
        const QString requestId = QStringLiteral("p11-synthetic-") + dataRow;
        QElapsedTimer elapsed;
        elapsed.start();
        service.requestOcr(requestId, image);
        while (completions == 0 && elapsed.elapsed() < 45000) QTest::qWait(25);
        const bool completedInBudget = completions > 0 && elapsed.elapsed() <= 45000;
        QCoreApplication::processEvents();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QJsonArray words;
        bool validWords = !result.words.isEmpty();
        qint64 previousEnd = 0;
        for (const auto &word : result.words) {
            QJsonArray polygon;
            for (const auto &point : word.polygon) {
                validWords = validWords && std::isfinite(point.x()) && std::isfinite(point.y())
                    && QRectF(QPointF(), QSizeF(image.size())).contains(point);
                polygon.append(QJsonArray{point.x(), point.y()});
            }
            const qint64 end = qint64(word.start) + word.length;
            validWords = validWords && word.start >= previousEnd && word.length > 0 && end <= result.text.size()
                && word.line >= 0 && word.polygon.size() == 4 && !word.polygon.boundingRect().isEmpty();
            previousEnd = end;
            words.append(QJsonObject{{"start", word.start}, {"length", word.length}, {"line", word.line},
                {"text", result.text.mid(word.start, word.length)}, {"polygon", polygon}});
        }
        QString normalizedText = result.text.simplified();
        QString expectedNormalizedText = sourceText.simplified();
        if (stripWordSpacing) {
            normalizedText.remove(QChar(u' '));
            expectedNormalizedText.remove(QChar(u' '));
        }
        const QJsonObject evidence{{"dataRow", dataRow}, {"sourceText", sourceText}, {"fontFamily", fontFamily},
            {"resolvedFontFamily", QFontInfo(font).family()}, {"fontPixelSize", font.pixelSize()},
            {"sourceBounds", QJsonArray{sourceBounds.x(), sourceBounds.y(), sourceBounds.width(), sourceBounds.height()}},
            {"normalization", stripWordSpacing ? "unicode-whitespace-removed" : "simplified"},
            {"normalizedText", normalizedText}, {"expectedNormalizedText", expectedNormalizedText},
            {"requestId", requestId}, {"receivedId", receivedId}, {"completions", completions},
            {"budgetMs", 45000}, {"elapsedMs", double(elapsed.elapsed())}, {"completedInBudget", completedInBudget},
            {"callbackOnMainThread", callbackOnMainThread}, {"status", int(result.status)}, {"error", result.errorMessage},
            {"text", result.text}, {"inputWidth", image.width()}, {"inputHeight", image.height()},
            {"resultWidth", result.imageSize.width()}, {"resultHeight", result.imageSize.height()},
            {"inputSha256", QString::fromLatin1(digest.toHex())}, {"resultSha256", QString::fromLatin1(result.imageSha256.toHex())},
            {"validWords", validWords}, {"words", words}, {"backend", "windows-builtin-longest-text-user-language-tie"}};
        QSaveFile file(artifacts.filePath(artifactStem + QStringLiteral("-result.json")));
        const QByteArray bytes = QJsonDocument(evidence).toJson(QJsonDocument::Indented);
        QVERIFY(file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit());
        QVERIFY2(completedInBudget, qPrintable(result.errorMessage));
        QCOMPARE(completions, 1);
        QVERIFY(callbackOnMainThread);
        QCOMPARE(receivedId, requestId);
        QVERIFY2(result.status == OcrService::Ready, qPrintable(result.errorMessage));
        QVERIFY2(result.errorMessage.isEmpty(), qPrintable(result.errorMessage));
        if (stripWordSpacing)
            QCOMPARE(normalizedText, expectedNormalizedText);
        else
            QCOMPARE(result.text.simplified(), QStringLiteral("HELLO WORLD"));
        QCOMPARE(result.imageSize, image.size());
        QCOMPARE(result.imageSha256, digest);
        QVERIFY(validWords);
#else
        QSKIP("Windows built-in OCR requires Windows");
#endif
    }

    void ApplicationContracts::windowsTiltedOcrPersistsAndReopens() {
#if defined(Q_OS_WIN) && defined(MPASTE_ENABLE_QUICK_UI)
        if (qgetenv("MPASTE_APPLICATION_CONTRACTS_FILTER")
            != QByteArrayLiteral("windowsTiltedOcrPersistsAndReopens"))
            QSKIP("Tilted Windows OCR requires its exact, single-function filter");
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QVERIFY(!RuntimeProfile::desktopIntegrationEnabled());
        const QByteArray phase = qgetenv("MPASTE_P11F_PHASE");
        QVERIFY2(phase == "prepare" || phase == "restore", "Set MPASTE_P11F_PHASE to prepare or restore");
        const QString id = QStringLiteral("tilted-ocr-image");
        const QDir artifacts(QDir(RuntimeProfile::rootDir()).filePath(QStringLiteral("artifacts")));
        QVERIFY(QDir().mkpath(artifacts.path()));
        const auto readBytes = [](const QString &path) {
            QFile file(path);
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
        };
        const auto sha256 = [](const QByteArray &bytes) {
            return QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
        };
        const auto resultJson = [](const OcrService::Result &result) {
            QJsonArray words;
            bool valid = !result.words.isEmpty();
            bool tilted = false;
            qint64 previousEnd = 0;
            const QRectF bounds(QPointF(), QSizeF(result.imageSize));
            for (const auto &word : result.words) {
                QJsonArray polygon;
                qreal longestEdge = 0;
                qreal angle = 0;
                for (int pointIndex = 0; pointIndex < word.polygon.size(); ++pointIndex) {
                    const QPointF point = word.polygon.at(pointIndex);
                    valid = valid && std::isfinite(point.x()) && std::isfinite(point.y()) && bounds.contains(point);
                    polygon.append(QJsonArray{point.x(), point.y()});
                    const QLineF edge(point, word.polygon.at((pointIndex + 1) % word.polygon.size()));
                    if (edge.length() > longestEdge) {
                        longestEdge = edge.length();
                        angle = std::abs(std::atan2(edge.dy(), edge.dx()) * 180.0 / std::acos(-1.0));
                        angle = qMin(angle, 180.0 - angle);
                    }
                }
                const qint64 end = qint64(word.start) + word.length;
                valid = valid && word.start >= previousEnd && word.length > 0 && end <= result.text.size()
                    && word.line >= 0 && word.polygon.size() == 4 && !word.polygon.boundingRect().isEmpty();
                previousEnd = end;
                tilted = tilted || (angle > 1.0 && angle < 45.0);
                words.append(QJsonObject{{"start", word.start}, {"length", word.length}, {"line", word.line},
                    {"text", result.text.mid(word.start, word.length)}, {"polygon", polygon}, {"longEdgeAngleDegrees", angle}});
            }
            return QJsonObject{{"status", int(result.status)}, {"text", result.text}, {"error", result.errorMessage},
                {"contentFingerprint", QString::fromLatin1(result.contentFingerprint.toHex())},
                {"width", result.imageSize.width()}, {"height", result.imageSize.height()},
                {"imageSha256", QString::fromLatin1(result.imageSha256.toHex())},
                {"validWords", valid}, {"tiltedWords", tilted}, {"words", words}};
        };
        QJsonObject evidence{{"phase", QString::fromLatin1(phase)}, {"processId", QString::number(QCoreApplication::applicationPid())},
            {"profile", RuntimeProfile::rootDir()}, {"itemId", id}, {"inputText", "PASTE SAMPLE"},
            {"rotationDegreesClockwise", 11}, {"inputWidth", 1200}, {"inputHeight", 700}, {"passed", false}};
        const QString evidencePath = artifacts.filePath(QStringLiteral("p11f-") + QString::fromLatin1(phase) + QStringLiteral(".json"));
        const auto saveEvidence = [&] {
            QSaveFile file(evidencePath);
            const QByteArray bytes = QJsonDocument(evidence).toJson(QJsonDocument::Indented);
            return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.commit();
        };
        const auto evidenceGuard = qScopeGuard([&] {
            if (!saveEvidence()) qWarning() << "Cannot save P11f evidence" << evidencePath;
        });
        auto *settings = MPasteSettings::getInst();
        const auto previousBackend = settings->getOcrBackend();
        const auto previousTheme = settings->getThemeMode();
        const bool previousAutoOcr = settings->isAutoOcr();
        const auto settingsGuard = qScopeGuard([&] {
            settings->setOcrBackend(previousBackend);
            settings->setThemeMode(previousTheme);
            settings->setAutoOcr(previousAutoOcr);
        });
        settings->setOcrBackend(MPasteSettings::OcrWindowsBuiltin);
        settings->setAutoOcr(false);
        settings->setThemeMode(MPasteSettings::ThemeLight);
        ClipboardBoardSession history(QStringLiteral("P11f-tilted-history")), favorites(QStringLiteral("P11f-tilted-favorites"));
        const QString historyPath = history.service()->filePathForName(id);
        const auto diskSnapshot = [&] {
            QJsonObject files;
            for (auto *board : {&history, &favorites}) {
                const QString path = board->service()->filePathForName(id);
                const QByteArray sidecar = readBytes(OcrService::sidecarPath(path));
                files.insert(board == &history ? QStringLiteral("history") : QStringLiteral("favorites"),
                    QJsonObject{{"category", board->getCategory()}, {"path", path}, {"itemSha256", sha256(readBytes(path))},
                        {"sidecarBytes", sidecar.size()}, {"sidecarSha256", sha256(sidecar)},
                        {"sidecar", QJsonDocument::fromJson(sidecar).object()}});
            }
            return files;
        };
        QImage input;
        QJsonObject prepare;
        if (phase == "prepare") {
            for (auto *board : {&history, &favorites}) {
                QVERIFY(QDir(board->service()->saveDir()).entryList(QDir::Files | QDir::NoDotAndDotDot).isEmpty());
                QVERIFY(!QFileInfo::exists(OcrService::sidecarPath(board->service()->filePathForName(id))));
            }
            QVERIFY(!QFileInfo::exists(artifacts.filePath(QStringLiteral("p11f-prepare.json"))));
            QVERIFY(!QFileInfo::exists(artifacts.filePath(QStringLiteral("p11f-restore.json"))));
            const int fontId = QFontDatabase::addApplicationFont(QDir(qEnvironmentVariable("WINDIR")).filePath(QStringLiteral("Fonts/arial.ttf")));
            const auto fontGuard = qScopeGuard([&] { if (fontId >= 0) QFontDatabase::removeApplicationFont(fontId); });
            QFont font(QStringLiteral("Arial"));
            font.setPixelSize(80);
            evidence.insert("fontFamily", QFontInfo(font).family());
            evidence.insert("fontPixelSize", font.pixelSize());
            QVERIFY2(fontId >= 0, "The synthetic input requires the Windows Arial font");
            QCOMPARE(QFontInfo(font).family(), QStringLiteral("Arial"));
            input = QImage(1200, 700, QImage::Format_ARGB32);
            input.fill(Qt::white);
            QPainter painter(&input);
            painter.setRenderHint(QPainter::TextAntialiasing);
            painter.setFont(font);
            painter.setPen(Qt::black);
            painter.translate(600, 350);
            painter.rotate(11);
            painter.drawText(QRect(-600, -350, 1200, 700), Qt::AlignCenter, QStringLiteral("PASTE SAMPLE"));
            painter.end();
            QVERIFY(input.save(artifacts.filePath(QStringLiteral("p11f-input.png")), "PNG"));
            QByteArray png;
            QBuffer buffer(&png);
            QVERIFY(buffer.open(QIODevice::WriteOnly));
            QVERIFY(input.save(&buffer, "PNG"));
            QMimeData mime;
            mime.setData(QStringLiteral("image/png"), png);
            ClipboardItem item(QPixmap(), &mime);
            item.setName(id);
            LocalSaver saver;
            for (auto *board : {&history, &favorites}) {
                const QString path = board->service()->filePathForName(id);
                QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
                QVERIFY(saver.saveToFile(item, path));
                QVERIFY(!QFileInfo::exists(OcrService::sidecarPath(path)));
            }
        } else {
            prepare = QJsonDocument::fromJson(readBytes(artifacts.filePath(QStringLiteral("p11f-prepare.json")))).object();
            evidence.insert("prepareProcessId", prepare.value("processId"));
            input.load(artifacts.filePath(QStringLiteral("p11f-input.png")));
            QVERIFY(prepare.value("passed").toBool());
            QVERIFY(prepare.value("processId").toString() != evidence.value("processId").toString());
            QCOMPARE(prepare.value("profile").toString(), RuntimeProfile::rootDir());
        }
        evidence.insert("inputSha256", QString::fromLatin1(OcrService::imageDigest(input).toHex()));
        const QJsonObject before = diskSnapshot();
        evidence.insert("diskBefore", before);
        QVERIFY(saveEvidence());
        QCOMPARE(input.size(), QSize(1200, 700));
        // The normal loader reads light items and appends through itemsLoaded.
        for (auto *board : {&history, &favorites}) board->loadFromSaveDirDeferred();
        for (auto *board : {&history, &favorites}) {
            QTRY_VERIFY(board->service()->isIndexReady());
            QTRY_VERIFY(!board->service()->deferredLoadActive());
            QTRY_COMPARE(board->model()->rowCount(), 1);
            QCOMPARE(board->resolve(id).getName(), id);
            QVERIFY(!board->resolve(id).isMimeDataLoaded());
        }
        const QByteArray fingerprint = history.resolve(id).fingerprint();
        QCOMPARE(favorites.resolve(id).fingerprint(), fingerprint);
        evidence.insert("fingerprint", QString::fromLatin1(fingerprint.toHex()));
        evidence.insert("normalLightLoadAndIndexReady", true);
        ClipboardApplication::OcrPresentation latest;
        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}}, &history, &favorites);
        QSignalSpy completed(&application, &ClipboardApplication::ocrItemCompleted);
        QSignalSpy failed(&application, &ClipboardApplication::ocrItemFailed);
        connect(&application, &ClipboardApplication::ocrPresentationChanged, &application,
            [&](const ClipboardApplication::OcrPresentation &state) {
                if (state.boardId == QStringLiteral("history") && state.itemId == id) latest = state;
            });
        QVERIFY(!application.findChild<OcrService *>());
        if (phase == "prepare") {
            QElapsedTimer elapsed;
            elapsed.start();
            const bool accepted = application.startHistoryOcr();
            QVERIFY(!application.startHistoryOcr());
            while (completed.isEmpty() && failed.isEmpty() && elapsed.elapsed() < 45000) QTest::qWait(25);
            QCoreApplication::processEvents();
            const bool completedInBudget = accepted && completed.size() == 1 && failed.isEmpty() && elapsed.elapsed() <= 45000;
            const QJsonObject after = diskSnapshot();
            const auto persisted = OcrService::readSidecar(historyPath);
            const QJsonObject callback = resultJson(latest.result);
            evidence.insert("accepted", accepted);
            evidence.insert("applicationRequests", 1);
            evidence.insert("completed", completed.size());
            evidence.insert("failed", failed.size());
            evidence.insert("budgetMs", 45000);
            evidence.insert("completedInBudget", completedInBudget);
            evidence.insert("elapsedMs", double(elapsed.elapsed()));
            evidence.insert("callbackResult", callback);
            evidence.insert("persistedResult", resultJson(persisted));
            evidence.insert("diskAfter", after);
            evidence.insert("ocrServiceInstances", application.findChildren<OcrService *>().size());
            QVERIFY(saveEvidence());
            QVERIFY2(completedInBudget, qPrintable(latest.result.errorMessage));
            QTRY_VERIFY(!application.historyOcrRunning());
            QCOMPARE(completed.constFirst().at(0).toString(), QStringLiteral("history"));
            QCOMPARE(completed.constFirst().at(1).toString(), id);
            QCOMPARE(latest.result.status, OcrService::Ready);
            QVERIFY(latest.result.text.simplified().contains(QStringLiteral("PASTE SAMPLE"), Qt::CaseInsensitive));
            QVERIFY(callback.value("validWords").toBool());
            QVERIFY(callback.value("tiltedWords").toBool());
            QCOMPARE(latest.result.contentFingerprint, fingerprint);
            QCOMPARE(latest.result.imageSize, input.size());
            QCOMPARE(latest.result.imageSha256, OcrService::imageDigest(input));
            QCOMPARE(resultJson(persisted), callback);
            QCOMPARE(application.findChildren<OcrService *>().size(), 1);
            for (const QString &key : {QStringLiteral("history"), QStringLiteral("favorites")}) {
                const auto file = after.value(key).toObject();
                QCOMPARE(file.value("sidecar").toObject().value("version").toInt(), 3);
                QVERIFY(file.value("sidecarBytes").toInt() > 0);
                QCOMPARE(file.value("itemSha256"), before.value(key).toObject().value("itemSha256"));
                QCOMPARE(file.value("sidecarSha256"), after.value("history").toObject().value("sidecarSha256"));
            }
            evidence.insert("passed", true);
            QVERIFY(saveEvidence());
            return;
        }
        const auto persisted = OcrService::readSidecar(historyPath);
        evidence.insert("persistedResult", resultJson(persisted));
        for (const QString &key : {QStringLiteral("history"), QStringLiteral("favorites")})
            QCOMPARE(before.value(key), prepare.value("diskAfter").toObject().value(key));
        QCOMPARE(QString::fromLatin1(fingerprint.toHex()), prepare.value("fingerprint").toString());
        QCOMPARE(evidence.value("inputSha256"), prepare.value("inputSha256"));
        QCOMPARE(resultJson(persisted), prepare.value("persistedResult").toObject());
        QVERIFY(application.startHistoryOcr());
        QVERIFY(!application.historyOcrRunning());
        QVERIFY(!application.findChild<OcrService *>());
        QuickPanelHost host(&application);
        const auto hostGuard = qScopeGuard([&] { host.hidePanel(); });
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        auto *window = host.window();
        QVERIFY(window);
        QVERIFY(QQmlProperty(window, "motionEnabled").write(false));
        host.showPanel();
        QTRY_VERIFY(window->isVisible());
        QTest::qWait(30);
        window->resize(1100, 600);
        QTRY_COMPARE(window->size(), QSize(1100, 600));
        host.selectBoard(QStringLiteral("history"));
        host.setSearch(QStringLiteral("SAMPLE"));
        QTRY_COMPARE(host.displayModel()->rowCount(), 1);
        QCOMPARE(host.resultBoardId(0), QStringLiteral("history"));
        QCOMPARE(host.resultItemId(0), id);
        evidence.insert("normalSearchFoundItem", true);
        host.setSearch(QString());
        auto *dialog = window->findChild<QObject *>(QStringLiteral("ocrResultDialog"));
        QVERIFY(dialog);
        QVERIFY(QMetaObject::invokeMethod(dialog, "openForItem", Qt::DirectConnection,
            Q_ARG(QVariant, QVariant("history")), Q_ARG(QVariant, QVariant(id)),
            Q_ARG(QVariant, QVariant::fromValue(window->contentItem()))));
        QTRY_VERIFY(dialog->property("visible").toBool());
        auto *body = visualItem(window->contentItem(), QStringLiteral("ocrResultBody"));
        auto *query = visualItem(window->contentItem(), QStringLiteral("ocrResultSearchField"));
        auto *viewer = visualItem(window->contentItem(), QStringLiteral("ocrResultImagePreview"));
        QVERIFY(body && query && viewer);
        auto *imageItem = visualItem(viewer, QStringLiteral("expandedPreviewImage"));
        auto *viewport = visualItem(viewer, QStringLiteral("expandedPreviewImageViewport"));
        auto *overlay = visualItem(viewer, QStringLiteral("imageWordBoxOverlay"));
        QVERIFY(imageItem && viewport && overlay);
        QTRY_VERIFY(viewer->property("imageReady").toBool());
        QTRY_VERIFY(!latest.imageLoading && !latest.image.isNull());
        const auto waitFor = [](const auto &condition) {
            QElapsedTimer elapsed;
            elapsed.start();
            while (!condition() && elapsed.elapsed() < 3000) QTest::qWait(20);
            return condition();
        };
        const auto capture = [&](const QString &stage) {
            const bool cleared = query->setProperty("text", QString())
                && waitFor([&] { return !overlay->isVisible(); });
            QTest::qWait(40);
            const QImage baseline = window->grabWindow();
            const bool baselineSaved = baseline.save(artifacts.filePath(QStringLiteral("p11f-") + stage + QStringLiteral("-baseline.png")), "PNG");
            const bool found = query->setProperty("text", QStringLiteral("SAMPLE"))
                && QMetaObject::invokeMethod(dialog, "findNext")
                && waitFor([&] { return overlay->isVisible() && dialog->property("activeMatch").toInt() >= 0; });
            const QJSValue matches = dialog->property("searchMatches").value<QJSValue>();
            const int active = dialog->property("activeMatch").toInt();
            const QJSValue hit = matches.property(quint32(qMax(0, active)));
            const int start = hit.property("start").toInt();
            const int length = hit.property("length").toInt();
            const qreal scale = viewer->property("imageScale").toReal();
            const QRectF clip = visibleSceneRect(viewport);
            const QColor accent = viewer->property("overlayAccent").value<QColor>();
            QJsonArray polygons;
            QList<QPair<int, QPointF>> probes;
            bool fullyVisible = true;
            int wordIndex = 0;
            for (const auto &word : persisted.words) {
                if (word.start >= start + length || start >= word.start + word.length) continue;
                QPolygonF scenePolygon;
                QJsonArray points;
                for (const QPointF &point : word.polygon) {
                    const QPointF scene = imageItem->mapToScene(point * scale);
                    scenePolygon.append(scene);
                    points.append(QJsonArray{scene.x(), scene.y()});
                    fullyVisible = fullyVisible && clip.adjusted(2, 2, -2, -2).contains(scene);
                }
                polygons.append(QJsonObject{{"word", persisted.text.mid(word.start, word.length)}, {"scenePolygon", points}});
                for (int edge = 0; edge < scenePolygon.size(); ++edge) {
                    const QLineF line(scenePolygon.at(edge), scenePolygon.at((edge + 1) % scenePolygon.size()));
                    for (qreal fraction : {0.2, 0.35, 0.5, 0.65, 0.8})
                        probes.append(qMakePair(wordIndex * 4 + edge, line.pointAt(fraction)));
                }
                ++wordIndex;
            }
            const auto inspectPixels = [&](const QImage &frame) {
                QJsonArray samples;
                QSet<int> edges;
                int hits = 0;
                const qreal sx = qreal(frame.width()) / window->width();
                const qreal sy = qreal(frame.height()) / window->height();
                const int radius = qMax(1, int(std::ceil(2 * qMax(sx, sy))));
                if (!frame.isNull() && frame.size() == baseline.size()) for (const auto &probe : probes) {
                    const QPoint center(qRound(probe.second.x() * sx), qRound(probe.second.y() * sy));
                    bool matched = false;
                    QPoint observed;
                    QColor color;
                    QColor previous;
                    for (int dy = -radius; dy <= radius && !matched; ++dy) for (int dx = -radius; dx <= radius; ++dx) {
                        const QPoint point = center + QPoint(dx, dy);
                        if (!frame.rect().contains(point) || !clip.contains(QPointF(point.x() / sx, point.y() / sy))) continue;
                        const QColor candidate = frame.pixelColor(point);
                        const QColor old = baseline.pixelColor(point);
                        const int accentDistance = std::max({std::abs(candidate.red() - accent.red()),
                            std::abs(candidate.green() - accent.green()), std::abs(candidate.blue() - accent.blue())});
                        const int change = std::max({std::abs(candidate.red() - old.red()),
                            std::abs(candidate.green() - old.green()), std::abs(candidate.blue() - old.blue())});
                        if (accentDistance <= 64 && change >= 45) {
                            matched = true;
                            observed = point;
                            color = candidate;
                            previous = old;
                            break;
                        }
                    }
                    if (matched) { ++hits; edges.insert(probe.first); }
                    samples.append(QJsonObject{{"edge", probe.first}, {"scene", QJsonArray{probe.second.x(), probe.second.y()}},
                        {"hit", matched}, {"pixel", QJsonArray{observed.x(), observed.y()}},
                        {"color", color.name(QColor::HexArgb)}, {"baselineColor", previous.name(QColor::HexArgb)}});
                }
                return QJsonObject{{"hits", hits}, {"distinctEdges", edges.size()}, {"samples", samples},
                    {"frameScaleX", sx}, {"frameScaleY", sy}, {"toleranceDip", 2},
                    {"aligned", hits >= 12 && edges.size() >= 3}};
            };
            QMetaObject::invokeMethod(viewer, "repaintWords");
            QImage frame;
            QJsonObject pixels;
            QElapsedTimer painting;
            painting.start();
            int attempts = 0;
            do {
                QTest::qWait(25);
                frame = window->grabWindow();
                pixels = inspectPixels(frame);
                ++attempts;
            } while (!pixels.value("aligned").toBool() && painting.elapsed() < 1000);
            const bool saved = frame.save(artifacts.filePath(QStringLiteral("p11f-") + stage + QStringLiteral(".png")), "PNG");
            const QPointF origin = imageItem->mapToScene(QPointF());
            QJsonObject state{{"saved", saved}, {"baselineSaved", baselineSaved}, {"cleared", cleared}, {"found", found},
                {"selectedText", body->property("selectedText").toString()}, {"activeMatch", active},
                {"searchMatches", QJsonValue::fromVariant(matches.toVariant())}, {"polygons", polygons},
                {"fullyVisible", fullyVisible}, {"imageScale", scale}, {"fitScale", viewer->property("fitScale").toReal()},
                {"fitToWindow", viewer->property("fitToWindow").toBool()}, {"panX", viewer->property("panX").toReal()},
                {"panY", viewer->property("panY").toReal()}, {"imageOrigin", QJsonArray{origin.x(), origin.y()}},
                {"viewport", QJsonArray{clip.x(), clip.y(), clip.width(), clip.height()}}, {"accent", accent.name()},
                {"frameWidth", frame.width()}, {"frameHeight", frame.height()}, {"captureAttempts", attempts}, {"pixels", pixels}};
            state.insert("passed", saved && baselineSaved && cleared && found && fullyVisible && !polygons.isEmpty()
                && body->property("selectedText").toString() == QStringLiteral("SAMPLE") && pixels.value("aligned").toBool());
            return state;
        };
        QVERIFY(QMetaObject::invokeMethod(viewer, "resetView"));
        const QJsonObject fit = capture(QStringLiteral("fit"));
        evidence.insert("fit", fit);
        QVERIFY(saveEvidence());
        QVERIFY(QMetaObject::invokeMethod(viewer, "showOriginalSize"));
        QVERIFY(viewer->setProperty("zoomFactor", viewer->property("fitScale").toReal() * 1.8));
        QVERIFY(viewer->setProperty("panX", qreal(-24)));
        QVERIFY(viewer->setProperty("panY", qreal(6)));
        QVERIFY(QMetaObject::invokeMethod(viewer, "clampPan"));
        const QJsonObject zoom = capture(QStringLiteral("zoom-pan"));
        evidence.insert("zoomPan", zoom);
        const QJsonObject after = diskSnapshot();
        evidence.insert("diskAfter", after);
        evidence.insert("callbackResult", resultJson(latest.result));
        evidence.insert("completed", completed.size());
        evidence.insert("failed", failed.size());
        evidence.insert("ocrServiceInstances", application.findChildren<OcrService *>().size());
        QVERIFY(saveEvidence());
        QCOMPARE(body->property("text").toString(), persisted.text);
        QCOMPARE(resultJson(latest.result), resultJson(persisted));
        QCOMPARE(OcrService::imageDigest(latest.image), OcrService::imageDigest(input));
        QCOMPARE(host.ocrResult().value("words").toList().size(), persisted.words.size());
        QVERIFY2(fit.value("passed").toBool(), "Fit screenshot does not align with the persisted SAMPLE polygon");
        QVERIFY(fit.value("fitToWindow").toBool());
        QVERIFY2(zoom.value("passed").toBool(), "Zoom/pan screenshot does not align with the persisted SAMPLE polygon");
        QVERIFY(!zoom.value("fitToWindow").toBool());
        QVERIFY(zoom.value("imageScale").toDouble() > fit.value("imageScale").toDouble());
        QVERIFY(std::abs(zoom.value("panX").toDouble()) > 0 || std::abs(zoom.value("panY").toDouble()) > 0);
        QCOMPARE(after, before);
        QCOMPARE(completed.size(), 1);
        QVERIFY(failed.isEmpty());
        QVERIFY(!application.findChild<OcrService *>());
        evidence.insert("passed", true);
        QVERIFY(saveEvidence());
#else
        QSKIP("Tilted Windows OCR persistence requires Windows and the Quick UI build");
#endif
    }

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
    QList<QByteArray> arguments{"application-contracts","-o",output};
    const QByteArray requestedFunctions=qgetenv("MPASTE_APPLICATION_CONTRACTS_FILTER");
    if(!requestedFunctions.trimmed().isEmpty()) {
        for(const QByteArray &function:requestedFunctions.split(','))
            if(!function.trimmed().isEmpty()) arguments.append(function.trimmed());
    }
    QVector<char*> argv;
    argv.reserve(arguments.size());
    for(QByteArray &argument:arguments) argv.append(argument.data());
    return QTest::qExec(&tests,argv.size(),argv.data());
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
