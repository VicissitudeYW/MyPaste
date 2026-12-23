// input: Shared application fixtures and export, search, editors, caches and independent-host contracts.
// output: ApplicationContracts slots for export, search, editors, caches and independent-host contracts.
// pos: Isolated synthetic contracts; QTest registration stays in ApplicationContracts.h.
// update: Keep tests/quick/README.md and the relevant verification notes in sync.
#include "ApplicationContractsSupport.h"

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickContentSaveExportsOriginalsAndPreservesFailedTargets() {
        namespace Export = ClipboardBoardActionService;
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const auto readFile = [](const QString &path) {
            QFile file(path);
            if (!file.open(QIODevice::ReadOnly)) {
                return QByteArray();
            }
            return file.readAll();
        };

        const QString textBody = QStringLiteral("文本保存 <b>literal</b>");
        auto text = sample(QStringLiteral("text-export"), textBody);
        const QString textPath = temporary.filePath(QStringLiteral("note.txt"));
        QString error;
        QVERIFY2(Export::exportItemToFile(text, textPath, &error), qPrintable(error));
        QCOMPARE(readFile(textPath), textBody.toUtf8());

        QMimeData richMime;
        const QString html = QStringLiteral("<!DOCTYPE html><html><body><b>保留 HTML</b></body></html>");
        richMime.setText(QStringLiteral("保留 HTML"));
        richMime.setHtml(html);
        ClipboardItem richText(QPixmap(), &richMime);
        richText.setName(QStringLiteral("html-export"));
        QCOMPARE(richText.getContentType(), RichText);
        const QString htmlPath = temporary.filePath(QStringLiteral("note.html"));
        QVERIFY2(Export::exportItemToFile(richText, htmlPath, &error), qPrintable(error));
        QCOMPARE(readFile(htmlPath), html.toUtf8());

        QImage original(640, 480, QImage::Format_RGB32);
        original.fill(QColor(QStringLiteral("#2468ac")));
        original.setPixelColor(639, 479, QColor(QStringLiteral("#ff8040")));
        QMimeData imageMime;
        imageMime.setImageData(original);
        ClipboardItem image(QPixmap(), &imageMime);
        image.setName(QStringLiteral("image-export"));
        image.setThumbnail(QPixmap::fromImage(original.scaled(64, 48)));
        LocalSaver saver;
        const QString persistedPath = temporary.filePath(QStringLiteral("image.mpaste"));
        QVERIFY(saver.saveToFile(image, persistedPath));
        auto lightImage = saver.loadFromFileLight(persistedPath, true);
        QVERIFY(!lightImage.isMimeDataLoaded());
        QVERIFY(!lightImage.thumbnail().isNull());
        QVERIFY(lightImage.thumbnail().width() < original.width());
        QVERIFY(lightImage.thumbnail().height() < original.height());
        const QString imagePath = temporary.filePath(QStringLiteral("original.png"));
        QVERIFY2(Export::exportItemToFile(lightImage, imagePath, &error), qPrintable(error));
        const QImage exported(imagePath);
        QCOMPARE(exported.size(), original.size());
        QCOMPARE(exported.pixelColor(0, 0), original.pixelColor(0, 0));
        QCOMPARE(exported.pixelColor(639, 479), original.pixelColor(639, 479));

        const QString failedPath = temporary.filePath(QStringLiteral("existing.unsupported-image"));
        const QByteArray retainedBytes = QByteArrayLiteral("existing target must survive");
        QFile existing(failedPath);
        QVERIFY(existing.open(QIODevice::WriteOnly));
        QCOMPARE(existing.write(retainedBytes), qint64(retainedBytes.size()));
        existing.close();
        QVERIFY(!Export::exportItemToFile(lightImage, failedPath, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(readFile(failedPath), retainedBytes);

        text.setAlias(QStringLiteral("  导出:草稿?.  "));
        QCOMPARE(Export::exportBaseNameForItem(text), QStringLiteral("导出 草稿"));
        QVERIFY(Export::supportsSaveToFile(Text));
        QVERIFY(Export::supportsSaveToFile(RichText));
        QVERIFY(Export::supportsSaveToFile(Image));
        QVERIFY(!Export::supportsSaveToFile(File));
        QCOMPARE(Export::defaultExportSuffix(Text), QStringLiteral(".txt"));
        QCOMPARE(Export::defaultExportSuffix(RichText), QStringLiteral(".html"));
        QCOMPARE(Export::defaultExportSuffix(Image), QStringLiteral(".png"));
        QVERIFY(Export::defaultExportSuffix(File).isEmpty());
        QVERIFY(!Export::defaultExportDirectory().isEmpty());
        QCOMPARE(Export::suggestedExportPath(text, Export::defaultExportSuffix(Text)),
                 QDir(Export::defaultExportDirectory()).filePath(QStringLiteral("导出 草稿.txt")));
        QCOMPARE(Export::ensureFileSuffix(temporary.filePath(QStringLiteral("plain")), QStringLiteral(".txt")),
                 temporary.filePath(QStringLiteral("plain.txt")));
        QCOMPARE(Export::ensureFileSuffix(temporary.filePath(QStringLiteral("chosen.JPEG")), QStringLiteral(".png")),
                 temporary.filePath(QStringLiteral("chosen.JPEG")));
        QVERIFY(Export::ensureFileSuffix(QString(), QStringLiteral(".txt")).isEmpty());
        QVERIFY(Export::exportNameFilters(Text).contains(QStringLiteral("*.txt")));
        QVERIFY(Export::exportNameFilters(RichText).contains(QStringLiteral("*.htm")));
        QCOMPARE(Export::exportNameFilters(Image), Export::imageSaveFilters());
        QCOMPARE(Export::defaultImageSuffixForFilter(QStringLiteral("JPEG Image (*.jpg *.jpeg)")), QStringLiteral(".jpg"));
        QCOMPARE(Export::defaultImageSuffixForFilter(QStringLiteral("BMP Image (*.bmp)")), QStringLiteral(".bmp"));
        QCOMPARE(Export::defaultImageSuffixForFilter(QStringLiteral("WebP Image (*.webp)")), QStringLiteral(".webp"));
        QCOMPARE(Export::defaultImageSuffixForFilter(QStringLiteral("All Files (*)")), QStringLiteral(".png"));

        const QString categoryToken = QUuid::createUuid().toString(QUuid::Id128);
        ClipboardBoardSession history(QStringLiteral("P11c-history-") + categoryToken);
        ClipboardBoardSession favorites(QStringLiteral("P11c-favorites-") + categoryToken);
        const QString sharedId = QStringLiteral("same-export-id");
        const QString historyText = QStringLiteral("history board content");
        const QString favoritesText = QStringLiteral("favorites board content");
        QVERIFY(history.appendLoaded(sample(sharedId, historyText)));
        QVERIFY(favorites.appendLoaded(sample(sharedId, favoritesText)));
        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}}, &history, &favorites);
        QuickPanelHost host(&application, nullptr, temporary.filePath(QStringLiteral("pinboards.json")));
        host.selectBoard(QStringLiteral("history"));
        const QString favoritesPath = temporary.filePath(QStringLiteral("favorites.txt"));
        const QString historyPath = temporary.filePath(QStringLiteral("history.txt"));
        QVERIFY(host.exportBoardItemToFile(QStringLiteral("favorites"), sharedId, favoritesPath));
        QCOMPARE(readFile(favoritesPath), favoritesText.toUtf8());
        QVERIFY(host.exportBoardItemToFile(QStringLiteral("history"), sharedId, historyPath));
        QCOMPARE(readFile(historyPath), historyText.toUtf8());
        const QString missingPath = temporary.filePath(QStringLiteral("missing.txt"));
        QVERIFY(!host.exportBoardItemToFile(QStringLiteral("history"), QStringLiteral("missing"), missingPath));
        QVERIFY(!QFile::exists(missingPath));
        QVERIFY(!host.exportBoardItemToFile(QStringLiteral("missing-board"), sharedId, missingPath));
        QVERIFY(!QFile::exists(missingPath));
    }

#endif
#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::persistedSearchPerformanceBaseline() {
        if (qgetenv("MPASTE_APPLICATION_CONTRACTS_FILTER")
            != QByteArrayLiteral("persistedSearchPerformanceBaseline"))
            QSKIP("The persisted performance matrix requires its exact, single-function filter");
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QVERIFY(!RuntimeProfile::desktopIntegrationEnabled());
        QVERIFY(QCoreApplication::arguments().contains(QStringLiteral("--ui=quick")));
        QVERIFY(QCoreApplication::arguments().contains(QStringLiteral("--application-contracts")));
        const QByteArray phase = qgetenv("MPASTE_PERFORMANCE_PHASE");
        QVERIFY2(phase == "prepare" || phase == "measure", "PHASE must be prepare or measure");
        const QByteArray rawSize = qgetenv("MPASTE_PERFORMANCE_SIZE");
        QVERIFY2(rawSize == "100" || rawSize == "1000" || rawSize == "10000",
                 "SIZE must be exactly 100, 1000 or 10000");
        const int size = rawSize.toInt();
        constexpr int ordinaryBytes = 1024;
        constexpr int longBytes = 2 * 1024 * 1024 + 1024;
        constexpr int timeoutMs = 120000;
        constexpr qint64 baseUtcMs = 1767225600000LL;
        const QString historyCategory = QStringLiteral("P14e-history");
        const QString favoritesCategory = QStringLiteral("P14e-favorites");
        const QString summaryNeedle = QStringLiteral("p14e-summary-needle");
        const QString tailNeedle = QStringLiteral("p14e-disk-tail-needle");
        const QString absentNeedle = QStringLiteral("p14e-no-match-needle");
        const auto itemId = [](int index) {
            return QStringLiteral("p14e-%1").arg(index, 6, 10, QLatin1Char('0'));
        };
        QStringList allIds, summaryIds, tailIds;
        for (int index = 0; index < size; ++index) {
            allIds.append(itemId(index));
            if (index % 100 == 0) summaryIds.append(itemId(index));
            if (index % 100 == 98) tailIds.append(itemId(index));
        }
        const QJsonArray queries{
            QJsonObject{{"name", "summary"}, {"text", summaryNeedle},
                        {"expectedIds", QJsonArray::fromStringList(summaryIds)},
                        {"expectedDiskIds", QJsonArray()}},
            QJsonObject{{"name", "disk-tail"}, {"text", tailNeedle},
                        {"expectedIds", QJsonArray::fromStringList(tailIds)},
                        {"expectedDiskIds", QJsonArray::fromStringList(tailIds)}},
            QJsonObject{{"name", "no-match"}, {"text", absentNeedle},
                        {"expectedIds", QJsonArray()}, {"expectedDiskIds", QJsonArray()}}
        };
        const QJsonObject parameters{
            {"groupSize", 100}, {"ordinaryPerGroup", 98}, {"longTextPerGroup", 1}, {"imagePerGroup", 1},
            {"ordinaryTextBytes", ordinaryBytes}, {"longTextBytes", longBytes},
            {"imageWidth", 1200}, {"imageHeight", 900}, {"thumbnailWidth", 96}, {"thumbnailHeight", 72},
            {"baseUtcMs", double(baseUtcMs)}, {"itemTimeStepMs", -1000},
            {"idFormat", "p14e- followed by six zero-padded decimal index digits"},
            {"historyCategory", historyCategory}, {"favoritesCategory", favoritesCategory},
            {"ordinaryPosition", "index modulo 100 is 0 through 97"},
            {"longTextPosition", 98}, {"imagePosition", 99}, {"summaryPosition", 0},
            {"textAlgorithm", "ASCII index/kind prefix, cyclic a-w fill, summary prefix or final tail token"},
            {"imageAlgorithm", "RGB32 pixel ((x+index)%256,(y+index)%256,(x/8+y/8+index)%256)"},
            {"thumbnailAlgorithm", "96x72 IgnoreAspectRatio SmoothTransformation"},
            {"sourceApp", "P14e synthetic corpus"}, {"warmupsPerQuery", 1}, {"samplesPerQuery", 10},
            {"queryDebounceMs", 120}, {"idleMs", 1000}, {"operationTimeoutMs", timeoutMs},
            {"loadBatchSize", 40}, {"fileCacheCleared", false}
        };
        const QString artifacts = QDir(RuntimeProfile::rootDir()).filePath(QStringLiteral("artifacts"));
        QVERIFY(QDir().mkpath(artifacts));
        const QString datasetPath = QDir(artifacts).filePath(QStringLiteral("performance-dataset.json"));
        const QString resultPath = QDir(artifacts).filePath(QStringLiteral("performance-result.json"));
        const QString eventsPath = QDir(artifacts).filePath(QStringLiteral("performance-events.jsonl"));
        const auto writeJson = [](const QString &path, const QJsonObject &value) {
            QSaveFile output(path);
            if (!output.open(QIODevice::WriteOnly)) return false;
            const QByteArray bytes = QJsonDocument(value).toJson(QJsonDocument::Indented);
            return output.write(bytes) == bytes.size() && output.commit();
        };
        ClipboardBoardSession history(historyCategory), favorites(favoritesCategory);
        auto *service = history.service();
        const QString dataDirectory = service->saveDir();
        QVERIFY(QDir().mkpath(dataDirectory));
        QVERIFY(!QFileInfo::exists(resultPath));
        QVERIFY(!QFileInfo::exists(eventsPath));

        if (phase == "prepare") {
            QVERIFY(!QFileInfo::exists(datasetPath));
            QVERIFY(QDir(dataDirectory).entryList({"*.mpaste"}, QDir::Files).isEmpty());
            QJsonArray items;
            QJsonObject types;
            QCryptographicHash datasetDigest(QCryptographicHash::Sha256);
            qint64 totalMimeBytes = 0, totalPersistedBytes = 0;
            LocalSaver saver;
            for (int index = 0; index < size; ++index) {
                const bool isLong = index % 100 == 98;
                const bool isImage = index % 100 == 99;
                const QString kind = isImage ? QStringLiteral("image")
                    : isLong ? QStringLiteral("long-text") : QStringLiteral("ordinary-text");
                QMimeData mime;
                QImage pixels;
                if (isImage) {
                    pixels = QImage(1200, 900, QImage::Format_RGB32);
                    for (int y = 0; y < pixels.height(); ++y) {
                        auto *line = reinterpret_cast<QRgb *>(pixels.scanLine(y));
                        for (int x = 0; x < pixels.width(); ++x)
                            line[x] = qRgb((x + index) % 256, (y + index) % 256,
                                           (x / 8 + y / 8 + index) % 256);
                    }
                    QByteArray png;
                    QBuffer buffer(&png);
                    QVERIFY(buffer.open(QIODevice::WriteOnly));
                    QVERIFY(pixels.save(&buffer, "PNG"));
                    mime.setData(QStringLiteral("image/png"), png);
                } else {
                    QByteArray text(isLong ? longBytes : ordinaryBytes, char('a' + index % 23));
                    const QByteArray prefix = (QStringLiteral("P14e %1 %2 ").arg(itemId(index), kind)
                        + (index % 100 == 0 ? summaryNeedle + QLatin1Char(' ') : QString())).toUtf8();
                    text.replace(0, prefix.size(), prefix);
                    if (isLong) {
                        const auto tail = tailNeedle.toUtf8();
                        text.replace(text.size() - tail.size(), tail.size(), tail);
                    }
                    mime.setData(QStringLiteral("text/plain"), text);
                }
                ClipboardItem item(QPixmap(), &mime);
                item.setName(itemId(index));
                item.setSourceApp(QStringLiteral("P14e synthetic corpus"));
                const auto copied = QDateTime::fromMSecsSinceEpoch(baseUtcMs - qint64(index) * 1000, Qt::UTC);
                item.setTime(copied);
                if (isImage) item.setThumbnail(QPixmap::fromImage(
                    pixels.scaled(96, 72, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)));
                QCOMPARE(item.getContentType(), isImage ? Image : Text);
                QJsonObject formats;
                qint64 itemMimeBytes = 0;
                const auto *payload = item.getMimeData();
                QVERIFY(payload);
                for (const auto &format : payload->formats()) {
                    const auto bytes = payload->data(format);
                    itemMimeBytes += bytes.size();
                    formats.insert(format, QJsonObject{{"bytes", double(bytes.size())},
                        {"sha256", QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex())}});
                }
                const QString path = service->filePathForName(item.getName());
                QVERIFY(saver.saveToFile(item, path));
                QFile saved(path);
                QVERIFY(saved.open(QIODevice::ReadWrite));
                QVERIFY(saved.setFileTime(copied, QFileDevice::FileModificationTime));
                QCryptographicHash fileDigest(QCryptographicHash::Sha256);
                QVERIFY(fileDigest.addData(&saved));
                const qint64 fileBytes = saved.size();
                const QByteArray digest = fileDigest.result().toHex();
                saved.close();
                datasetDigest.addData(item.getName().toUtf8() + '\n' + digest + '\n');
                items.append(QJsonObject{{"id", item.getName()}, {"kind", kind},
                    {"contentType", int(item.getContentType())}, {"copiedUtcMs", double(copied.toMSecsSinceEpoch())},
                    {"mimePayloadBytes", double(itemMimeBytes)}, {"mime", formats},
                    {"normalizedTextUtf8Bytes", double(item.getNormalizedText().toUtf8().size())},
                    {"persistedBytes", double(fileBytes)}, {"sha256", QString::fromLatin1(digest)}});
                auto type = types.value(kind).toObject();
                type.insert("count", type.value("count").toInt() + 1);
                type.insert("mimePayloadBytes", type.value("mimePayloadBytes").toDouble() + itemMimeBytes);
                type.insert("persistedBytes", type.value("persistedBytes").toDouble() + fileBytes);
                types.insert(kind, type);
                totalMimeBytes += itemMimeBytes;
                totalPersistedBytes += fileBytes;
            }
            QCOMPARE(types.value("ordinary-text").toObject().value("count").toInt(), size * 98 / 100);
            QCOMPARE(types.value("long-text").toObject().value("count").toInt(), size / 100);
            QCOMPARE(types.value("image").toObject().value("count").toInt(), size / 100);
            QCOMPARE(QDir(dataDirectory).entryList({"*.mpaste"}, QDir::Files).size(), size);
            const QJsonObject dataset{{"schemaVersion", 1}, {"datasetVersion", "p14e-v1"},
                {"size", size}, {"phase", "prepare"}, {"passed", true},
                {"processId", double(QCoreApplication::applicationPid())}, {"profile", RuntimeProfile::rootDir()},
                {"createdUtcMs", double(QDateTime::currentMSecsSinceEpoch())},
                {"qtVersion", QString::fromLatin1(qVersion())}, {"parameters", parameters}, {"queries", queries},
                {"types", types}, {"mimePayloadBytes", double(totalMimeBytes)},
                {"persistedBytes", double(totalPersistedBytes)},
                {"datasetSha256", QString::fromLatin1(datasetDigest.result().toHex())},
                {"datasetDigestAlgorithm", "SHA256 of ordered UTF-8 id + LF + file SHA256 hex + LF"},
                {"items", items}};
            QVERIFY(writeJson(datasetPath, dataset));
            return;
        }

        QFile datasetFile(datasetPath);
        QVERIFY(datasetFile.open(QIODevice::ReadOnly));
        QByteArray datasetBytes = datasetFile.readAll();
        datasetFile.close();
        QJsonParseError parseError;
        auto document = QJsonDocument::fromJson(datasetBytes, &parseError);
        QCOMPARE(parseError.error, QJsonParseError::NoError);
        QVERIFY(document.isObject());
        auto dataset = document.object();
        QCOMPARE(dataset.value("schemaVersion").toInt(), 1);
        QCOMPARE(dataset.value("datasetVersion").toString(), QStringLiteral("p14e-v1"));
        QCOMPARE(dataset.value("phase").toString(), QStringLiteral("prepare"));
        QCOMPARE(dataset.value("size").toInt(), size);
        QVERIFY(dataset.value("passed").toBool());
        QCOMPARE(dataset.value("profile").toString(), RuntimeProfile::rootDir());
        QVERIFY(dataset.value("processId").toDouble() != double(QCoreApplication::applicationPid()));
        QCOMPARE(dataset.value("parameters").toObject(), parameters);
        QCOMPARE(dataset.value("queries").toArray(), queries);
        auto preparedItems = dataset.value("items").toArray();
        QCOMPARE(preparedItems.size(), size);
        QCOMPARE(QDir(dataDirectory).entryList({"*.mpaste"}, QDir::Files, QDir::Name),
                 [&] { QStringList files; for (const auto &id : allIds) files.append(id + ".mpaste"); return files; }());
        qint64 verifiedBytes = 0;
        QCryptographicHash verifiedDigest(QCryptographicHash::Sha256);
        for (int index = 0; index < size; ++index) {
            const auto entry = preparedItems.at(index).toObject();
            QCOMPARE(entry.value("id").toString(), itemId(index));
            const QFileInfo info(service->filePathForName(itemId(index)));
            QCOMPARE(info.size(), qint64(entry.value("persistedBytes").toDouble()));
            QCOMPARE(info.lastModified().toMSecsSinceEpoch(), baseUtcMs - qint64(index) * 1000);
            verifiedBytes += info.size();
            verifiedDigest.addData(itemId(index).toUtf8() + '\n' + entry.value("sha256").toString().toLatin1() + '\n');
        }
        QCOMPARE(verifiedBytes, qint64(dataset.value("persistedBytes").toDouble()));
        QCOMPARE(QString::fromLatin1(verifiedDigest.result().toHex()), dataset.value("datasetSha256").toString());
        const double prepareProcessId = dataset.value("processId").toDouble();
        const QString datasetSha256 = dataset.value("datasetSha256").toString();
        const QString manifestSha256 = QString::fromLatin1(
            QCryptographicHash::hash(datasetBytes, QCryptographicHash::Sha256).toHex());
        preparedItems = QJsonArray();
        dataset = QJsonObject();
        document = QJsonDocument();
        datasetBytes.clear();
        datasetBytes.squeeze();
        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}}, &history, &favorites);
        QuickPanelHost host(&application, nullptr, QDir(RuntimeProfile::rootDir()).filePath("pinboards.json"));
        host.selectBoard(QStringLiteral("history"));
        QVERIFY(!host.window());
        QFile events(eventsPath);
        QVERIFY(events.open(QIODevice::WriteOnly));
        QJsonArray stages;
        const auto residentState = [&] {
            int mimeLoaded = 0, missingRows = 0;
            for (int row = 0; row < history.model()->rowCount(); ++row) {
                const auto *item = history.model()->itemPtrAt(row);
                if (!item) ++missingRows;
                else if (item->isMimeDataLoaded()) ++mimeLoaded;
            }
            return QJsonObject{{"indexReady", service->isIndexReady()},
                {"indexedCount", service->indexedItemsMeta().size()}, {"totalItemCount", service->totalItemCount()},
                {"rows", history.model()->rowCount()}, {"pendingCount", service->pendingCount()},
                {"deferredLoadActive", service->deferredLoadActive()}, {"mimeLoadedRows", mimeLoaded},
                {"mimeUnloadedRows", history.model()->rowCount() - mimeLoaded - missingRows},
                {"missingRowPointers", missingRows}};
        };
        const auto mark = [&](const QString &name, const QString &event) {
            const qint64 now = QDateTime::currentMSecsSinceEpoch();
            const QJsonObject marker{{"phase", name}, {"event", event}, {"utcMs", double(now)}};
            auto state = residentState();
            state.insert("phase", name);
            state.insert("event", event);
            state.insert("utcMs", double(now));
            stages.append(state);
            const auto line = QJsonDocument(marker).toJson(QJsonDocument::Compact) + '\n';
            return events.write(line) == line.size() && events.flush()
                && state.value("mimeLoadedRows").toInt() == 0 && state.value("missingRowPointers").toInt() == 0;
        };
        QSignalSpy loaded(service, &ClipboardBoardService::deferredLoadCompleted);
        QVERIFY(loaded.isValid());
        QJsonArray loadMilestones;
        QElapsedTimer loadTimer;
        bool firstItemsObserved = false;
        connect(service, &ClipboardBoardService::itemsLoaded, &history, [&](const auto &) {
            if (firstItemsObserved) return;
            firstItemsObserved = true;
            auto state = residentState();
            state.insert("name", "first-itemsLoaded");
            state.insert("elapsedMs", loadTimer.nsecsElapsed() / 1000000.0);
            loadMilestones.append(state);
        });
        connect(service, &ClipboardBoardService::indexReady, &history, [&] {
            auto state = residentState();
            state.insert("name", "indexReady");
            state.insert("elapsedMs", loadTimer.nsecsElapsed() / 1000000.0);
            loadMilestones.append(state);
        });
        QVERIFY(mark(QStringLiteral("load"), QStringLiteral("begin")));
        loadTimer.start();
        history.loadFromSaveDirDeferred();
        QVERIFY2(loaded.wait(timeoutMs), "Normal deferred load did not complete within the measurement budget");
        const double loadMs = loadTimer.nsecsElapsed() / 1000000.0;
        QCOMPARE(loaded.count(), 1);
        QVERIFY(service->isIndexReady());
        QCOMPARE(service->pendingCount(), 0);
        QVERIFY(!service->deferredLoadActive());
        QCOMPARE(history.model()->rowCount(), size);
        QCOMPARE(service->indexedItemsMeta().size(), size);
        QCOMPARE(loadMilestones.size(), 2);
        QCOMPARE(loadMilestones.first().toObject().value("rows").toInt(), 40);
        QVERIFY(mark(QStringLiteral("load"), QStringLiteral("end")));
        QStringList indexedIds, summaryIndexedIds;
        for (const auto &meta : service->indexedItemsMeta()) {
            indexedIds.append(meta.name);
            QVERIFY(!meta.searchableText.contains(tailNeedle));
            QVERIFY(!meta.searchableText.contains(absentNeedle));
            if (meta.searchableText.contains(summaryNeedle)) summaryIndexedIds.append(meta.name);
        }
        indexedIds.sort(); summaryIndexedIds.sort();
        QCOMPARE(indexedIds, allIds);
        QCOMPARE(summaryIndexedIds, summaryIds);
        for (const auto &id : tailIds) QVERIFY(history.model()->rowForName(id) >= 40);
        QVERIFY(mark(QStringLiteral("idle-before"), QStringLiteral("begin")));
        QTest::qWait(1000);
        QVERIFY(mark(QStringLiteral("idle-before"), QStringLiteral("end")));

        QSignalSpy matches(service, &ClipboardBoardService::keywordMatched);
        QVERIFY(matches.isValid());
        quint64 expectedToken = 0;
        QJsonArray measuredQueries;
        QVERIFY(mark(QStringLiteral("search"), QStringLiteral("begin")));
        for (const auto &queryValue : queries) {
            const auto query = queryValue.toObject();
            QStringList expectedIds, expectedDiskIds;
            for (const auto &id : query.value("expectedIds").toArray()) expectedIds.append(id.toString());
            for (const auto &id : query.value("expectedDiskIds").toArray()) expectedDiskIds.append(id.toString());
            QJsonArray runs, rawMs;
            QList<double> samples;
            double warmupMs = 0;
            for (int iteration = 0; iteration < 11; ++iteration) {
                host.setSearch(QString());
                QCOMPARE(host.filterText(), QString());
                QCOMPARE(host.displayModel()->rowCount(), size);
                matches.clear();
                ++expectedToken;
                QElapsedTimer queryTimer;
                queryTimer.start();
                host.setSearch(query.value("text").toString());
                QVERIFY2(matches.wait(timeoutMs), "Search requires its asynchronous keywordMatched barrier, including no-match");
                const double elapsedMs = queryTimer.nsecsElapsed() / 1000000.0;
                QCOMPARE(matches.count(), 1);
                QCOMPARE(matches.first().at(1).toULongLong(), expectedToken);
                auto actualDiskIds = qvariant_cast<QSet<QString>>(matches.first().at(0)).values();
                actualDiskIds.sort();
                QCOMPARE(actualDiskIds, expectedDiskIds);
                QCOMPARE(host.displayModel()->rowCount(), expectedIds.size());
                QStringList actualIds;
                for (int row = 0; row < host.displayModel()->rowCount(); ++row) {
                    QCOMPARE(host.resultBoardId(row), QStringLiteral("history"));
                    actualIds.append(host.resultItemId(row));
                }
                actualIds.sort();
                QCOMPARE(actualIds, expectedIds);
                runs.append(QJsonObject{{"iteration", iteration}, {"warmup", iteration == 0},
                    {"token", double(expectedToken)}, {"elapsedMs", elapsedMs},
                    {"resultIds", QJsonArray::fromStringList(actualIds)},
                    {"diskResultIds", QJsonArray::fromStringList(actualDiskIds)}});
                if (iteration == 0) warmupMs = elapsedMs;
                else { samples.append(elapsedMs); rawMs.append(elapsedMs); }
            }
            std::sort(samples.begin(), samples.end());
            QCOMPARE(samples.size(), 10);
            auto result = query;
            result.insert("warmupMs", warmupMs);
            result.insert("rawMs", rawMs);
            result.insert("p50Ms", samples.at(4));
            result.insert("p95Ms", samples.at(9));
            result.insert("runs", runs);
            measuredQueries.append(result);
        }
        QCOMPARE(expectedToken, quint64(33));
        QVERIFY(mark(QStringLiteral("search"), QStringLiteral("end")));
        host.setSearch(QString());
        QCOMPARE(host.displayModel()->rowCount(), size);
        QVERIFY(mark(QStringLiteral("idle-after"), QStringLiteral("begin")));
        QTest::qWait(1000);
        QVERIFY(mark(QStringLiteral("idle-after"), QStringLiteral("end")));
        events.close();
        QVERIFY(!host.window());
        const QJsonObject result{{"schemaVersion", 1}, {"datasetVersion", "p14e-v1"},
            {"size", size}, {"phase", "measure"}, {"passed", true},
            {"processId", double(QCoreApplication::applicationPid())},
            {"prepareProcessId", prepareProcessId}, {"profile", RuntimeProfile::rootDir()},
            {"qtVersion", QString::fromLatin1(qVersion())}, {"platform", QGuiApplication::platformName()},
            {"quickBackend", QString::fromUtf8(qgetenv("QT_QUICK_BACKEND"))},
            {"logicalProcessors", QThread::idealThreadCount()}, {"parameters", parameters},
            {"datasetSha256", datasetSha256}, {"manifestSha256", manifestSha256},
            {"manifestVerification", "exact parameters, IDs, file names, sizes and modification times, manifest digest recomputed, file contents not rehashed"},
            {"loadMs", loadMs}, {"loadMilestones", loadMilestones}, {"queries", measuredQueries}, {"stages", stages},
            {"percentileMethod", "nearest-rank, ceil(p*n), ten samples give p50=rank5 and p95=rank10"},
            {"searchEndpoint", "setSearch submission until matching keywordMatched observed, followed by exact complete host result identity validation"},
            {"searchTimingIncludes", "normal 120ms debounce, synchronous filter and full asynchronous disk search"},
            {"tailVisibility", "full normalizedText remains in light headers, so a tail result can appear before the disk-completion barrier"},
            {"fileCacheCleared", false}, {"systemClipboardEnabled", false}, {"windowCreated", false}};
        QVERIFY(writeJson(resultPath, result));
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::persistedPanelPresentationBaseline() {
        if (qgetenv("MPASTE_APPLICATION_CONTRACTS_FILTER")
            != QByteArrayLiteral("persistedPanelPresentationBaseline"))
            QSKIP("The persisted presentation matrix requires its exact, single-function filter");
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QVERIFY(!RuntimeProfile::desktopIntegrationEnabled());
        const auto arguments = QCoreApplication::arguments();
        QVERIFY(arguments.contains(QStringLiteral("--ui=quick")));
        QVERIFY(arguments.contains(QStringLiteral("--application-contracts")));
        QVERIFY(arguments.contains(QStringLiteral("--test-profile")));
        QVERIFY(QFileInfo(RuntimeProfile::rootDir()).isAbsolute());
        QCOMPARE(QGuiApplication::platformName(), QStringLiteral("offscreen"));
        QCOMPARE(qgetenv("QT_QUICK_BACKEND"), QByteArrayLiteral("software"));
        QCOMPARE(qgetenv("MPASTE_PERFORMANCE_PHASE"), QByteArrayLiteral("measure"));
        const auto rawSize = qgetenv("MPASTE_PERFORMANCE_SIZE");
        QVERIFY2(rawSize == "100" || rawSize == "1000" || rawSize == "10000",
                 "SIZE must be exactly 100, 1000 or 10000");
        const int size = rawSize.toInt();
        constexpr int timeoutMs = 120000;
        constexpr int observationIntervalMs = 16;
        constexpr int minimumInkPixels = 24;
        constexpr int inkChannelTolerance = 32;
        constexpr qint64 baseUtcMs = 1767225600000LL;
        const QString targetId = QStringLiteral("p14e-000000");
        const QString artifacts = QDir(RuntimeProfile::rootDir()).filePath(QStringLiteral("artifacts"));
        const QString resultPath = QDir(artifacts).filePath(QStringLiteral("presentation-result.json"));
        const QString eventsPath = QDir(artifacts).filePath(QStringLiteral("presentation-events.jsonl"));
        QVERIFY(!QFileInfo::exists(resultPath));
        QVERIFY(!QFileInfo::exists(eventsPath));
        const auto writeJson = [](const QString &path, const QJsonObject &value) {
            QSaveFile output(path);
            if (!output.open(QIODevice::WriteOnly)) return false;
            const auto bytes = QJsonDocument(value).toJson(QJsonDocument::Indented);
            return output.write(bytes) == bytes.size() && output.commit();
        };
        const auto rectJson = [](const QRectF &rect) {
            return QJsonObject{{"x", rect.x()}, {"y", rect.y()},
                {"width", rect.width()}, {"height", rect.height()}};
        };
        ClipboardBoardSession history(QStringLiteral("P14e-history")), favorites(QStringLiteral("P14e-favorites"));
        auto *service = history.service();

        // Reuse the original P14e prepare process and data definition. Verification
        // touches file metadata and manifest bytes, never persisted MIME contents.
        QFile manifest(QDir(artifacts).filePath(QStringLiteral("performance-dataset.json")));
        QVERIFY(manifest.open(QIODevice::ReadOnly));
        auto manifestBytes = manifest.readAll();
        manifest.close();
        QJsonParseError parseError;
        auto document = QJsonDocument::fromJson(manifestBytes, &parseError);
        QCOMPARE(parseError.error, QJsonParseError::NoError);
        QVERIFY(document.isObject());
        auto dataset = document.object();
        QCOMPARE(dataset.value("schemaVersion").toInt(), 1);
        QCOMPARE(dataset.value("datasetVersion").toString(), QStringLiteral("p14e-v1"));
        QCOMPARE(dataset.value("phase").toString(), QStringLiteral("prepare"));
        QCOMPARE(dataset.value("size").toInt(), size);
        QVERIFY(dataset.value("passed").toBool());
        QCOMPARE(dataset.value("profile").toString(), RuntimeProfile::rootDir());
        const double prepareProcessId = dataset.value("processId").toDouble();
        QVERIFY(prepareProcessId > 0 && prepareProcessId != double(QCoreApplication::applicationPid()));
        const QJsonObject datasetParameters{
            {"groupSize", 100}, {"ordinaryPerGroup", 98}, {"longTextPerGroup", 1}, {"imagePerGroup", 1},
            {"ordinaryTextBytes", 1024}, {"longTextBytes", 2 * 1024 * 1024 + 1024},
            {"imageWidth", 1200}, {"imageHeight", 900}, {"thumbnailWidth", 96}, {"thumbnailHeight", 72},
            {"baseUtcMs", double(baseUtcMs)}, {"itemTimeStepMs", -1000},
            {"idFormat", "p14e- followed by six zero-padded decimal index digits"},
            {"historyCategory", "P14e-history"}, {"favoritesCategory", "P14e-favorites"},
            {"ordinaryPosition", "index modulo 100 is 0 through 97"},
            {"longTextPosition", 98}, {"imagePosition", 99}, {"summaryPosition", 0},
            {"textAlgorithm", "ASCII index/kind prefix, cyclic a-w fill, summary prefix or final tail token"},
            {"imageAlgorithm", "RGB32 pixel ((x+index)%256,(y+index)%256,(x/8+y/8+index)%256)"},
            {"thumbnailAlgorithm", "96x72 IgnoreAspectRatio SmoothTransformation"},
            {"sourceApp", "P14e synthetic corpus"}, {"warmupsPerQuery", 1}, {"samplesPerQuery", 10},
            {"queryDebounceMs", 120}, {"idleMs", 1000}, {"operationTimeoutMs", timeoutMs},
            {"loadBatchSize", 40}, {"fileCacheCleared", false}
        };
        QCOMPARE(dataset.value("parameters").toObject(), datasetParameters);
        auto items = dataset.value("items").toArray();
        QCOMPARE(items.size(), size);
        QStringList expectedFiles;
        qint64 verifiedBytes = 0;
        QCryptographicHash verifiedDigest(QCryptographicHash::Sha256);
        for (int index = 0; index < size; ++index) {
            const QString id = QStringLiteral("p14e-%1").arg(index, 6, 10, QLatin1Char('0'));
            const auto entry = items.at(index).toObject();
            QCOMPARE(entry.value("id").toString(), id);
            const auto digest = entry.value("sha256").toString().toLatin1();
            QCOMPARE(digest.size(), 64);
            QCOMPARE(QByteArray::fromHex(digest).toHex(), digest);
            const QFileInfo info(service->filePathForName(id));
            QCOMPARE(info.size(), qint64(entry.value("persistedBytes").toDouble()));
            QCOMPARE(info.lastModified().toMSecsSinceEpoch(), baseUtcMs - qint64(index) * 1000);
            QCOMPARE(entry.value("copiedUtcMs").toDouble(), double(baseUtcMs - qint64(index) * 1000));
            expectedFiles.append(id + QStringLiteral(".mpaste"));
            verifiedBytes += info.size();
            verifiedDigest.addData(id.toUtf8() + '\n' + digest + '\n');
        }
        QCOMPARE(QDir(service->saveDir()).entryList({"*.mpaste"}, QDir::Files, QDir::Name), expectedFiles);
        QVERIFY(QDir(favorites.service()->saveDir()).entryList({"*.mpaste"}, QDir::Files).isEmpty());
        QCOMPARE(verifiedBytes, qint64(dataset.value("persistedBytes").toDouble()));
        const QString datasetSha256 = dataset.value("datasetSha256").toString();
        QCOMPARE(QString::fromLatin1(verifiedDigest.result().toHex()), datasetSha256);
        QByteArray expectedText(1024, 'a');
        const QByteArray prefix("P14e p14e-000000 ordinary-text p14e-summary-needle ");
        expectedText.replace(0, prefix.size(), prefix);
        const QString expectedPreview = QString::fromUtf8(expectedText).left(512);
        const auto firstEntry = items.first().toObject();
        QCOMPARE(firstEntry.value("kind").toString(), QStringLiteral("ordinary-text"));
        QCOMPARE(firstEntry.value("contentType").toInt(), int(Text));
        QCOMPARE(firstEntry.value("normalizedTextUtf8Bytes").toInt(), 1024);
        QCOMPARE(firstEntry.value("mime").toObject().value("text/plain").toObject().value("sha256").toString(),
            QString::fromLatin1(QCryptographicHash::hash(expectedText, QCryptographicHash::Sha256).toHex()));
        const QString manifestSha256 = QString::fromLatin1(
            QCryptographicHash::hash(manifestBytes, QCryptographicHash::Sha256).toHex());
        items = QJsonArray();
        dataset = QJsonObject();
        document = QJsonDocument();
        manifestBytes.clear();
        manifestBytes.squeeze();
        expectedFiles = QStringList();

        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}}, &history, &favorites);
        QuickPanelHost host(&application, nullptr, QDir(RuntimeProfile::rootDir()).filePath("pinboards.json"));
        host.selectBoard(QStringLiteral("history"));
        const auto hideOnExit = qScopeGuard([&] {
            host.hidePanel();
            if (host.window()) host.window()->hide();
        });
        QFile events(eventsPath);
        QVERIFY(events.open(QIODevice::WriteOnly));
        QElapsedTimer lifecycleTimer;
        lifecycleTimer.start();
        QJsonArray stages, loadMilestones;
        const auto residentState = [&] {
            int mimeLoaded = 0, missingRows = 0, favoritesMimeLoaded = 0;
            for (int row = 0; row < history.model()->rowCount(); ++row) {
                const auto *item = history.model()->itemPtrAt(row);
                if (!item) ++missingRows;
                else if (item->isMimeDataLoaded()) ++mimeLoaded;
            }
            for (int row = 0; row < favorites.model()->rowCount(); ++row) {
                const auto *item = favorites.model()->itemPtrAt(row);
                if (item && item->isMimeDataLoaded()) ++favoritesMimeLoaded;
            }
            QJsonObject state{{"indexReady", service->isIndexReady()},
                {"indexedCount", service->indexedItemsMeta().size()}, {"totalItemCount", service->totalItemCount()},
                {"rows", history.model()->rowCount()}, {"displayRows", host.displayModel()->rowCount()},
                {"pendingCount", service->pendingCount()}, {"deferredLoadActive", service->deferredLoadActive()},
                {"mimeLoadedRows", mimeLoaded}, {"missingRowPointers", missingRows},
                {"mimeUnloadedRows", history.model()->rowCount() - mimeLoaded - missingRows},
                {"favoritesRows", favorites.model()->rowCount()}, {"favoritesMimeLoadedRows", favoritesMimeLoaded},
                {"selectedBoard", host.selectedBoard()}, {"searchQuery", host.filterText()},
                {"globalSearchEnabled", host.globalSearchEnabled()}, {"searchType", host.searchType()},
                {"searchSourceApp", host.searchSourceApp()}, {"searchPeriod", host.searchPeriod()},
                {"loading", host.loading()}, {"presentationVisible", host.presentationVisible()},
                {"windowVisible", host.window() && host.window()->isVisible()}};
            if (auto *window = host.window()) {
                state.insert("windowGeometry", rectJson(window->geometry()));
                state.insert("devicePixelRatio", window->devicePixelRatio());
                state.insert("dark", host.dark());
                state.insert("animationsEnabled", host.animationsEnabled());
                state.insert("motionEnabled", window->property("motionEnabled").toBool());
                const auto selected = window->property("selectedItemIds");
                state.insert("selectedEntries", QJsonValue::fromVariant(selected.canConvert<QJSValue>()
                    ? selected.value<QJSValue>().toVariant() : selected));
                if (auto *list = visualItem(window->contentItem(), QStringLiteral("clipList")))
                    state.insert("currentIndex", list->property("currentIndex").toInt());
            }
            return state;
        };
        const auto mark = [&](const QString &phase, const QString &event) {
            const qint64 now = QDateTime::currentMSecsSinceEpoch();
            const QJsonObject marker{{"phase", phase}, {"event", event}, {"utcMs", double(now)}};
            auto state = residentState();
            state.insert("phase", phase);
            state.insert("event", event);
            state.insert("utcMs", double(now));
            state.insert("monotonicMs", lifecycleTimer.nsecsElapsed() / 1000000.0);
            stages.append(state);
            const auto line = QJsonDocument(marker).toJson(QJsonDocument::Compact) + '\n';
            return events.write(line) == line.size() && events.flush()
                && state.value("mimeLoadedRows").toInt() == 0
                && state.value("favoritesMimeLoadedRows").toInt() == 0
                && state.value("missingRowPointers").toInt() == 0;
        };
        QElapsedTimer loadTimer;
        bool firstItemsObserved = false;
        double completeLoadMs = -1;
        const auto milestone = [&](const QString &name) {
            const double elapsedMs = loadTimer.nsecsElapsed() / 1000000.0;
            auto state = residentState();
            state.insert("name", name);
            state.insert("elapsedMs", elapsedMs);
            loadMilestones.append(state);
            return elapsedMs;
        };
        connect(service, &ClipboardBoardService::itemsLoaded, &history, [&](const auto &) {
            if (firstItemsObserved) return;
            firstItemsObserved = true;
            milestone(QStringLiteral("first-itemsLoaded"));
        });
        connect(service, &ClipboardBoardService::indexReady, &history, [&] {
            milestone(QStringLiteral("indexReady"));
        });
        connect(service, &ClipboardBoardService::deferredLoadCompleted, &history, [&] {
            completeLoadMs = milestone(QStringLiteral("deferredLoadCompleted"));
        });
        QSignalSpy loaded(service, &ClipboardBoardService::deferredLoadCompleted);
        QSignalSpy favoritesLoaded(favorites.service(), &ClipboardBoardService::deferredLoadCompleted);
        QVERIFY(loaded.isValid());
        QVERIFY(favoritesLoaded.isValid());
        QVERIFY(mark(QStringLiteral("initialize"), QStringLiteral("begin")));
        QElapsedTimer initializeTimer;
        initializeTimer.start();
        QString error;
        const bool initialized = host.initialize(&error);
        const double initializeMs = initializeTimer.nsecsElapsed() / 1000000.0;
        QVERIFY2(initialized, qPrintable(error));
        QVERIFY(host.window());
        QVERIFY(!host.window()->isVisible());
        QVERIFY(!host.presentationVisible());
        QVERIFY(mark(QStringLiteral("initialize"), QStringLiteral("end")));

        const auto observeReadable = [&](QElapsedTimer &timer, QImage *retainedFrame) {
            int attempts = 0, captures = 0;
            double captureMs = 0, pixelCheckMs = 0, detectionMs = 0, previousObservationMs = 0;
            QJsonObject inspection;
            while (timer.elapsed() < timeoutMs) {
                QTest::qWait(observationIntervalMs);
                ++attempts;
                QElapsedTimer detectionTimer;
                detectionTimer.start();
                QImage frame;
                const auto readable = [&] {
                    auto *window = host.window();
                    auto *model = host.displayModel();
                    inspection = QJsonObject{{"windowVisible", window && window->isVisible()},
                        {"presentationVisible", host.presentationVisible()}, {"displayRows", model->rowCount()}};
                    if (!window || !window->isVisible() || !host.presentationVisible() || model->rowCount() < 1)
                        return false;
                    const auto row = model->index(0, 0);
                    const QString modelId = model->data(row, ClipboardQuickModel::ItemIdRole).toString();
                    const QString modelText = model->data(row, ClipboardQuickModel::PreviewTextRole).toString();
                    inspection.insert("modelItemId", modelId);
                    inspection.insert("modelBoardId", host.resultBoardId(0));
                    inspection.insert("modelTextMatches", modelText == expectedPreview);
                    if (modelId != targetId || host.resultItemId(0) != targetId
                        || host.resultBoardId(0) != QStringLiteral("history") || modelText != expectedPreview)
                        return false;
                    auto *list = visualItem(window->contentItem(), QStringLiteral("clipList"));
                    auto *card = list ? visualItem(list, QStringLiteral("clipboardCard:") + targetId) : nullptr;
                    auto *body = card ? visualItem(card, QStringLiteral("cardText")) : nullptr;
                    auto *viewport = card ? visualItem(card, QStringLiteral("cardContentViewport")) : nullptr;
                    if (!card || !body || !viewport) return false;
                    inspection.insert("delegateItemId", card->property("stableId").toString());
                    inspection.insert("delegateBoardId", card->property("sourceBoardId").toString());
                    inspection.insert("delegateIndex", card->property("index").toInt());
                    inspection.insert("bodyTextMatches", body->property("text").toString() == expectedPreview);
                    if (card->property("stableId").toString() != targetId
                        || card->property("sourceBoardId").toString() != QStringLiteral("history")
                        || card->property("index").toInt() != 0 || list->property("currentIndex").toInt() != 0
                        || qobject_cast<QQuickItem *>(list->property("currentItem").value<QObject *>()) != card
                        || body->property("text").toString() != expectedPreview)
                        return false;
                    const auto bodyRect = visibleSceneRect(body).intersected(visibleSceneRect(viewport))
                        .intersected(visibleSceneRect(card)).adjusted(1, 1, -1, -1);
                    inspection.insert("cardVisibleRect", rectJson(visibleSceneRect(card)));
                    inspection.insert("viewportVisibleRect", rectJson(visibleSceneRect(viewport)));
                    inspection.insert("bodyVisibleRect", rectJson(bodyRect));
                    if (bodyRect.width() < 32 || bodyRect.height() < 12) return false;
                    const auto ink = body->property("color").value<QColor>();
                    const auto background = card->property("color").value<QColor>();
                    inspection.insert("foreground", ink.name(QColor::HexArgb));
                    inspection.insert("background", background.name(QColor::HexArgb));
                    if (!ink.isValid() || !background.isValid()) return false;
                    QElapsedTimer captureTimer;
                    captureTimer.start();
                    frame = window->grabWindow();
                    captureMs += captureTimer.nsecsElapsed() / 1000000.0;
                    ++captures;
                    if (frame.isNull()) return false;
                    QElapsedTimer pixelTimer;
                    pixelTimer.start();
                    const qreal sx = qreal(frame.width()) / window->width();
                    const qreal sy = qreal(frame.height()) / window->height();
                    const auto roi = QRectF(bodyRect.x() * sx, bodyRect.y() * sy,
                        bodyRect.width() * sx, bodyRect.height() * sy).toAlignedRect().intersected(frame.rect());
                    int inkPixels = 0, minX = roi.right(), maxX = roi.left(), minY = roi.bottom(), maxY = roi.top();
                    for (int y = roi.top(); y <= roi.bottom(); ++y) {
                        for (int x = roi.left(); x <= roi.right(); ++x) {
                            const auto pixel = frame.pixelColor(x, y);
                            const int backgroundDistance = qMax(qAbs(pixel.red() - background.red()),
                                qMax(qAbs(pixel.green() - background.green()), qAbs(pixel.blue() - background.blue())));
                            if (pixel.alpha() >= 240 && backgroundDistance >= 64
                                && qAbs(pixel.red() - ink.red()) <= inkChannelTolerance
                                && qAbs(pixel.green() - ink.green()) <= inkChannelTolerance
                                && qAbs(pixel.blue() - ink.blue()) <= inkChannelTolerance) {
                                ++inkPixels;
                                minX = qMin(minX, x); maxX = qMax(maxX, x);
                                minY = qMin(minY, y); maxY = qMax(maxY, y);
                            }
                        }
                    }
                    pixelCheckMs += pixelTimer.nsecsElapsed() / 1000000.0;
                    inspection.insert("captureWidth", frame.width());
                    inspection.insert("captureHeight", frame.height());
                    inspection.insert("captureImageDpr", frame.devicePixelRatio());
                    inspection.insert("captureScaleX", sx);
                    inspection.insert("captureScaleY", sy);
                    inspection.insert("pixelRegion", rectJson(roi));
                    inspection.insert("foregroundPixels", inkPixels);
                    inspection.insert("foregroundSpanWidth", inkPixels ? maxX - minX + 1 : 0);
                    inspection.insert("foregroundSpanHeight", inkPixels ? maxY - minY + 1 : 0);
                    return inkPixels >= minimumInkPixels && maxX - minX + 1 >= 8 && maxY - minY + 1 >= 3;
                }();
                detectionMs += detectionTimer.nsecsElapsed() / 1000000.0;
                const double observedMs = timer.nsecsElapsed() / 1000000.0;
                inspection.insert("passed", readable);
                inspection.insert("elapsedMs", observedMs);
                inspection.insert("previousObservationMs", previousObservationMs);
                inspection.insert("lastObservationGapMs", observedMs - previousObservationMs);
                inspection.insert("attempts", attempts);
                inspection.insert("captures", captures);
                inspection.insert("captureMs", captureMs);
                inspection.insert("pixelCheckMs", pixelCheckMs);
                inspection.insert("detectionMs", detectionMs);
                if (readable) {
                    if (retainedFrame) *retainedFrame = frame;
                    inspection.insert("state", residentState());
                    return inspection;
                }
                previousObservationMs = observedMs;
            }
            inspection.insert("failureReason", "Timed out waiting for exact history first-card text and foreground pixels");
            return inspection;
        };
        QImage firstFrame, lastReshowFrame;
        QVERIFY(mark(QStringLiteral("first-show"), QStringLiteral("begin")));
        const auto firstStartState = residentState();
        double showEntryMs = -1;
        loadTimer.start();
        application.loadFromSaveDir();
        QTimer::singleShot(0, &host, [&] {
            showEntryMs = loadTimer.nsecsElapsed() / 1000000.0;
            host.showPanel();
        });
        auto firstShow = observeReadable(loadTimer, &firstFrame);
        firstShow.insert("startState", firstStartState);
        firstShow.insert("showEntryMs", showEntryMs);
        QVERIFY2(firstShow.value("passed").toBool(), qPrintable(QString::fromUtf8(QJsonDocument(firstShow).toJson())));
        QVERIFY(mark(QStringLiteral("first-show"), QStringLiteral("end")));
        QVERIFY(mark(QStringLiteral("load-rest"), QStringLiteral("begin")));
        while ((loaded.isEmpty() || favoritesLoaded.isEmpty()) && loadTimer.elapsed() < timeoutMs)
            QTest::qWait(observationIntervalMs);
        QCOMPARE(loaded.count(), 1);
        QCOMPARE(favoritesLoaded.count(), 1);
        QVERIFY(service->isIndexReady());
        QCOMPARE(service->pendingCount(), 0);
        QVERIFY(!service->deferredLoadActive());
        QCOMPARE(history.model()->rowCount(), size);
        QCOMPARE(host.displayModel()->rowCount(), size);
        QCOMPARE(service->indexedItemsMeta().size(), size);
        QCOMPARE(loadMilestones.size(), 3);
        QCOMPARE(loadMilestones.first().toObject().value("name").toString(), QStringLiteral("first-itemsLoaded"));
        QCOMPARE(loadMilestones.first().toObject().value("rows").toInt(), 40);
        QVERIFY(completeLoadMs >= 0);
        QVERIFY(mark(QStringLiteral("load-rest"), QStringLiteral("end")));

        const auto hideFully = [&] {
            host.hidePanel();
            QElapsedTimer hideTimer;
            hideTimer.start();
            while ((host.window()->isVisible() || host.presentationVisible()) && hideTimer.elapsed() < timeoutMs)
                QTest::qWait(observationIntervalMs);
            return !host.window()->isVisible() && !host.presentationVisible();
        };
        QJsonArray reshowRuns, rawMs;
        QList<double> sortedMs;
        QVERIFY(mark(QStringLiteral("reshow"), QStringLiteral("begin")));
        for (int iteration = 0; iteration < 10; ++iteration) {
            QVERIFY2(hideFully(), "Each reshow requires complete native-window and presentation hiding");
            const auto startState = residentState();
            QCOMPARE(startState.value("rows").toInt(), size);
            QVERIFY(startState.value("indexReady").toBool());
            QVERIFY(!startState.value("deferredLoadActive").toBool());
            QVERIFY(!startState.value("loading").toBool());
            QCOMPARE(startState.value("pendingCount").toInt(), 0);
            QCOMPARE(host.selectedBoard(), QStringLiteral("history"));
            QVERIFY(host.filterText().isEmpty());
            QVERIFY(!host.hasSearchCriteria());
            QCOMPARE(startState.value("selectedEntries").toArray().size(), 0);
            QElapsedTimer showTimer;
            showTimer.start();
            host.showPanel();
            auto run = observeReadable(showTimer, iteration == 9 ? &lastReshowFrame : nullptr);
            run.insert("iteration", iteration);
            run.insert("startState", startState);
            QVERIFY2(run.value("passed").toBool(), qPrintable(QString::fromUtf8(QJsonDocument(run).toJson())));
            reshowRuns.append(run);
            const auto elapsedMs = run.value("elapsedMs").toDouble();
            rawMs.append(elapsedMs);
            sortedMs.append(elapsedMs);
        }
        QVERIFY(mark(QStringLiteral("reshow"), QStringLiteral("end")));
        QVERIFY(hideFully());
        QVERIFY(mark(QStringLiteral("idle-after"), QStringLiteral("begin")));
        QTest::qWait(1000);
        QVERIFY(!host.window()->isVisible());
        QVERIFY(!host.presentationVisible());
        QVERIFY(mark(QStringLiteral("idle-after"), QStringLiteral("end")));
        events.close();
        QCOMPARE(stages.size(), 10);
        std::sort(sortedMs.begin(), sortedMs.end());
        QCOMPARE(sortedMs.size(), 10);
        const QString firstPng = QDir(artifacts).filePath(QStringLiteral("presentation-first-show.png"));
        const QString lastPng = QDir(artifacts).filePath(QStringLiteral("presentation-last-reshow.png"));
        QVERIFY(firstFrame.save(firstPng, "PNG"));
        QVERIFY(lastReshowFrame.save(lastPng, "PNG"));
        QJsonObject screen;
        if (auto *actualScreen = host.window()->screen()) {
            screen = QJsonObject{{"name", actualScreen->name()}, {"geometry", rectJson(actualScreen->geometry())},
                {"availableGeometry", rectJson(actualScreen->availableGeometry())},
                {"devicePixelRatio", actualScreen->devicePixelRatio()}};
        }
        double totalCaptureMs = firstShow.value("captureMs").toDouble();
        double totalPixelCheckMs = firstShow.value("pixelCheckMs").toDouble();
        double totalDetectionMs = firstShow.value("detectionMs").toDouble();
        int totalAttempts = firstShow.value("attempts").toInt();
        for (const auto &value : reshowRuns) {
            const auto run = value.toObject();
            totalCaptureMs += run.value("captureMs").toDouble();
            totalPixelCheckMs += run.value("pixelCheckMs").toDouble();
            totalDetectionMs += run.value("detectionMs").toDouble();
            totalAttempts += run.value("attempts").toInt();
        }
        const QJsonObject result{{"schemaVersion", 1}, {"datasetVersion", "p14e-v1"},
            {"size", size}, {"phase", "measure"}, {"passed", true}, {"scenario", "presentation"},
            {"processId", double(QCoreApplication::applicationPid())}, {"prepareProcessId", prepareProcessId},
            {"profile", RuntimeProfile::rootDir()}, {"qtVersion", QString::fromLatin1(qVersion())},
            {"platform", QGuiApplication::platformName()}, {"quickBackend", QString::fromUtf8(qgetenv("QT_QUICK_BACKEND"))},
            {"renderLoopEnvironment", QString::fromUtf8(qgetenv("QSG_RENDER_LOOP"))},
            {"qpaPlatformEnvironment", QString::fromUtf8(qgetenv("QT_QPA_PLATFORM"))},
            {"qpaPlatformPluginPath", QString::fromUtf8(qgetenv("QT_QPA_PLATFORM_PLUGIN_PATH"))},
            {"logicalProcessors", QThread::idealThreadCount()}, {"screen", screen},
            {"datasetSha256", datasetSha256}, {"manifestSha256", manifestSha256},
            {"manifestVerification", "exact P14e parameters, profile, independent PID, ordered IDs, file set, sizes and times, recomputed manifest digest, first deterministic text digest, file contents not rehashed"},
            {"datasetParameters", datasetParameters},
            {"parameters", QJsonObject{{"firstShowSamples", 1}, {"reshowSamples", 10},
                {"observationIntervalMs", observationIntervalMs}, {"operationTimeoutMs", timeoutMs},
                {"idleMs", 1000}, {"minimumBodyWidthDip", 32}, {"minimumBodyHeightDip", 12},
                {"bodyInsetDip", 1}, {"minimumInkPixels", minimumInkPixels},
                {"inkChannelTolerance", inkChannelTolerance}, {"minimumBackgroundChannelDistance", 64},
                {"minimumPixelAlpha", 240}, {"minimumInkSpanWidthPx", 8}, {"minimumInkSpanHeightPx", 3},
                {"retainedFrames", 2}, {"animationPreferencesOverridden", false}}},
            {"target", QJsonObject{{"boardId", "history"}, {"itemId", targetId}, {"modelRow", 0},
                {"expectedPreviewText", expectedPreview}, {"expectedPreviewCharacters", 512},
                {"expectedPreviewSha256", QString::fromLatin1(QCryptographicHash::hash(
                    expectedPreview.toUtf8(), QCryptographicHash::Sha256).toHex())},
                {"expectationSource", "deterministic p14e-v1 ordinary index-zero algorithm, no MIME read"}}},
            {"initializeMs", initializeMs}, {"loadMs", completeLoadMs}, {"loadMilestones", loadMilestones},
            {"firstShow", firstShow}, {"reshow", QJsonObject{{"runs", reshowRuns}, {"rawMs", rawMs},
                {"p50Ms", sortedMs.at(4)}, {"p95Ms", sortedMs.at(9)}}}, {"stages", stages},
            {"detectionTotals", QJsonObject{{"attempts", totalAttempts}, {"captureMs", totalCaptureMs},
                {"pixelCheckMs", totalPixelCheckMs}, {"detectionMs", totalDetectionMs}}},
            {"screenshots", QJsonObject{{"firstShow", firstPng}, {"lastReshow", lastPng},
                {"encodedAfterIdle", true}}},
            {"percentileMethod", "nearest-rank, ceil(p*n), ten reshow samples give p50=rank5 and p95=rank10, first show is one raw sample"},
            {"firstShowEndpoint", "before application.loadFromSaveDir until exact first-card foreground pixels observed after normal zero-delay showPanel"},
            {"reshowEndpoint", "showPanel submission after fully hidden until the same exact first-card foreground pixels observed"},
            {"timingIncludes", "normal event processing and 16ms waits, model/delegate/geometry checks, frame capture, pixel checks and load milestone observation overhead"},
            {"timingExcludes", "function-entry QApplication/font/theme initialization, corpus prepare, manifest preflight, result serialization, PNG encoding and post-observation snapshots"},
            {"measurementBoundary", "offscreen software rendering, warm file cache, captured pixels at reported surface scale, no native desktop/compositor or process cold-start claim"},
            {"fileCacheCleared", false}, {"systemClipboardEnabled", false}, {"desktopIntegrationEnabled", false},
            {"cleanup", QJsonObject{{"windowVisible", host.window()->isVisible()},
                {"presentationVisible", host.presentationVisible()}, {"idleMs", 1000},
                {"finalState", residentState()}, {"processExitVerificationOwner", "runner"}}}};
        QVERIFY(writeJson(resultPath, result));
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::asyncKeywordCancellationKeepsOriginalCompletionAndQueuedBoundary() {
        QVERIFY(RuntimeProfile::isTest());
        QCOMPARE(QGuiApplication::platformName(), QStringLiteral("offscreen"));
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QVERIFY(!RuntimeProfile::desktopIntegrationEnabled());
        ClipboardBoardSession board(QStringLiteral("P14g-service-")
            + QUuid::createUuid().toString(QUuid::Id128));
        auto *service = board.service();
        const QString keyword = QStringLiteral("p14g-service-tail");
        const QDateTime base = QDateTime::fromString(QStringLiteral("2026-01-02T03:04:05Z"), Qt::ISODate);
        QList<QPair<QString, quint64>> candidates;
        QSet<QString> expected;
        LocalSaver saver;
        for (int index = 0; index < 3; ++index) {
            const QString name = QStringLiteral("candidate-%1").arg(index);
            QVERIFY(writeKeywordCancellationItem(service, name, keyword, base.addSecs(-index)));
            const auto item = saver.loadFromFileLight(service->filePathForName(name), false);
            QVERIFY(!item.getName().isEmpty());
            QVERIFY(!item.contains(keyword));
            QVERIFY(!item.isMimeDataLoaded());
            candidates.append(qMakePair(item.sourceFilePath(), item.mimeDataFileOffset()));
            expected.insert(name);
        }
        // Empty paths neither read a file nor invoke the read hook.
        candidates.prepend(qMakePair(QString(), quint64(0)));
        auto reads = std::make_shared<std::atomic_int>(0);
        QVERIFY(service->setKeywordSearchFileReadHookForTest([reads] { reads->fetch_add(1); }));
        const auto clearHook = qScopeGuard([service] {
            service->setKeywordSearchFileReadHookForTest({});
        });
        QSignalSpy matches(service, &ClipboardBoardService::keywordMatched);
        QVERIFY(matches.isValid());
        auto cancelled = std::make_shared<std::atomic_bool>(true);
        constexpr quint64 preCancelledToken = 71401;
        service->startAsyncKeywordSearch(candidates, keyword, preCancelledToken, cancelled);
        QTRY_COMPARE(matches.count(), 1);
        QCOMPARE(matches.first().at(1).toULongLong(), preCancelledToken);
        QVERIFY(qvariant_cast<QSet<QString>>(matches.first().at(0)).isEmpty());
        QCOMPARE(reads->load(), 0);

        // Block GUI delivery until QThread::finished proves the worker has posted its result.
        auto workerFinished = std::make_shared<QSemaphore>();
        QVERIFY(service->setKeywordSearchFileReadHookForTest([reads, workerFinished] {
            if (reads->fetch_add(1) + 1 == 3) {
                QObject::connect(QThread::currentThread(), &QThread::finished,
                    QThread::currentThread(), [workerFinished] { workerFinished->release(); },
                    Qt::DirectConnection);
            }
        }));
        matches.clear();
        cancelled = std::make_shared<std::atomic_bool>(false);
        constexpr quint64 queuedToken = 71402;
        service->startAsyncKeywordSearch(candidates, keyword, queuedToken, cancelled);
        QVERIFY2(workerFinished->tryAcquire(1, 5000), "Keyword worker must finish within the finite barrier budget");
        QCOMPARE(reads->load(), 3);
        QCOMPARE(matches.count(), 0);
        cancelled->store(true);
        QTRY_COMPARE(matches.count(), 1);
        QCOMPARE(matches.first().at(1).toULongLong(), queuedToken);
        QVERIFY(qvariant_cast<QSet<QString>>(matches.first().at(0)).isEmpty());

        // A later legacy three-argument request still completes normally on the same service.
        matches.clear();
        reads->store(0);
        QVERIFY(service->setKeywordSearchFileReadHookForTest([reads] { reads->fetch_add(1); }));
        constexpr quint64 compatibleToken = 71403;
        service->startAsyncKeywordSearch(candidates, keyword, compatibleToken);
        QTRY_COMPARE(matches.count(), 1);
        QCOMPARE(matches.first().at(1).toULongLong(), compatibleToken);
        QCOMPARE(qvariant_cast<QSet<QString>>(matches.first().at(0)), expected);
        QCOMPARE(reads->load(), 3);
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickKeywordSearchCancelsObsoleteFileScans_data() {
        QTest::addColumn<int>("change");
        QTest::newRow("replace-query") << 0;
        QTest::newRow("clear-query") << 1;
        QTest::newRow("switch-scope") << 2;
        QTest::newRow("refresh-running-board") << 3;
        QTest::newRow("refresh-other-board") << 4;
        QTest::newRow("destroy-host") << 5;
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickKeywordSearchCancelsObsoleteFileScans() {
        QFETCH(int, change);
        QVERIFY(RuntimeProfile::isTest());
        QCOMPARE(QGuiApplication::platformName(), QStringLiteral("offscreen"));
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QVERIFY(!RuntimeProfile::desktopIntegrationEnabled());
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString suffix = QUuid::createUuid().toString(QUuid::Id128);
        ClipboardBoardSession history(QStringLiteral("P14g-history-") + suffix);
        ClipboardBoardSession favorites(QStringLiteral("P14g-favorites-") + suffix);
        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}}, &history, &favorites);
        auto panel = std::make_unique<QuickPanelHost>(&application, nullptr, temporary.filePath("boards.json"));
        const QString runningId = panel->boardIds().first();
        const QString otherId = runningId == QStringLiteral("history")
            ? QStringLiteral("favorites") : QStringLiteral("history");
        auto *running = application.board(runningId);
        auto *other = application.board(otherId);
        auto *service = running->service();
        const QString oldQuery = QStringLiteral("p14g-old-xml-tail");
        const QString currentQuery = QStringLiteral("p14g-current-xml-tail");
        const QDateTime base = QDateTime::fromString(QStringLiteral("2026-01-02T03:04:05Z"), Qt::ISODate);
        for (auto *board : {running, other}) {
            QVERIFY(writeKeywordCancellationItem(board->service(), QStringLiteral("shared-id"),
                board == running ? oldQuery : currentQuery, base));
            QVERIFY(writeKeywordCancellationItem(board->service(), QStringLiteral("old-only"),
                board == running ? QStringLiteral("neutral") : oldQuery, base.addSecs(-1)));
            QVERIFY(writeKeywordCancellationItem(board->service(), QStringLiteral("neutral"),
                QStringLiteral("neutral"), base.addSecs(-2)));
            board->loadFromSaveDirDeferred();
            QTRY_VERIFY(board->service()->isIndexReady());
            QTRY_COMPARE(board->model()->rowCount(), 3);
            QTRY_VERIFY(!board->service()->deferredLoadActive());
            QCOMPARE(board->service()->indexedItemsMeta().size(), 3);
            QCOMPARE(board->service()->indexedItemsMeta().first().name, QStringLiteral("shared-id"));
            for (const auto &meta : board->service()->indexedItemsMeta()) {
                QVERIFY(!meta.searchableText.contains(oldQuery));
                QVERIFY(!meta.searchableText.contains(currentQuery));
                QVERIFY(!board->resolve(meta.name).isMimeDataLoaded());
            }
        }

        struct FirstFileBarrier {
            std::atomic_int reads{0};
            std::atomic_bool timedOut{false};
            QSemaphore reached;
            QSemaphore resume;
        };
        auto barrier = std::make_shared<FirstFileBarrier>();
        auto laterReads = std::make_shared<std::atomic_int>(0);
        auto otherReads = std::make_shared<std::atomic_int>(0);
        const auto releaseWorkers = qScopeGuard([&] {
            barrier->resume.release();
            service->setKeywordSearchFileReadHookForTest({});
            other->service()->setKeywordSearchFileReadHookForTest({});
        });
        QVERIFY(service->setKeywordSearchFileReadHookForTest([barrier] {
            if (barrier->reads.fetch_add(1) == 0) {
                barrier->reached.release();
                if (!barrier->resume.tryAcquire(1, 5000)) barrier->timedOut.store(true);
            }
        }));
        QVERIFY(other->service()->setKeywordSearchFileReadHookForTest([otherReads] {
            otherReads->fetch_add(1);
        }));
        QSignalSpy runningMatches(service, &ClipboardBoardService::keywordMatched);
        QSignalSpy otherMatches(other->service(), &ClipboardBoardService::keywordMatched);
        QVERIFY(runningMatches.isValid());
        QVERIFY(otherMatches.isValid());
        panel->setGlobalSearchEnabled(true);
        panel->setSearch(oldQuery);
        QTRY_VERIFY_WITH_TIMEOUT(barrier->reached.available() > 0, 3000);
        QVERIFY(barrier->reached.tryAcquire());
        QCOMPARE(barrier->reads.load(), 1);
        QCOMPARE(panel->displayModel()->rowCount(), 0);
        // The existing worker retains its hook snapshot when later requests receive a new one.
        QVERIFY(service->setKeywordSearchFileReadHookForTest([laterReads] { laterReads->fetch_add(1); }));

        QSet<QString> expected{otherId + QStringLiteral("/old-only")};
        if (change == 0) expected = {otherId + QStringLiteral("/shared-id")};
        if (change == 1) {
            expected.clear();
            const QString boardId = panel->selectedBoard();
            for (const auto &itemId : {QStringLiteral("shared-id"), QStringLiteral("old-only"), QStringLiteral("neutral")})
                expected.insert(boardId + QLatin1Char('/') + itemId);
        }
        if (change == 4) expected.insert(runningId + QStringLiteral("/shared-id"));
        bool staleResultObserved = false;
        const auto resultIds = [&] {
            QSet<QString> ids;
            if (panel) for (int row = 0; row < panel->displayModel()->rowCount(); ++row)
                ids.insert(panel->resultBoardId(row) + QLatin1Char('/') + panel->resultItemId(row));
            return ids;
        };
        QObject resultObserver;
        const auto observeResults = [&] {
            const auto check = [&] {
                for (const auto &id : resultIds()) if (!expected.contains(id)) staleResultObserved = true;
            };
            connect(panel->displayModel(), &QAbstractItemModel::rowsInserted, &resultObserver, check);
            connect(panel->displayModel(), &QAbstractItemModel::modelReset, &resultObserver, check);
            connect(panel->displayModel(), &QAbstractItemModel::dataChanged, &resultObserver, check);
        };
        observeResults();
        if (change == 0) panel->setSearch(currentQuery);
        else if (change == 1) panel->setSearch({});
        else if (change == 2) {
            panel->setGlobalSearchEnabled(false);
            panel->selectBoard(otherId);
        } else if (change == 3) {
            QVERIFY(writeKeywordCancellationItem(service, QStringLiteral("shared-id"), currentQuery, base));
            service->refreshIndexedItemForPath(service->filePathForName(QStringLiteral("shared-id")));
        } else if (change == 4) {
            other->service()->refreshIndexedItemForPath(other->service()->filePathForName(QStringLiteral("shared-id")));
        } else panel.reset();
        // Let the real 120 ms debounce expire while the old worker still owns the scan slot.
        QTest::qWait(180);
        QCOMPARE(barrier->reads.load(), 1);
        QCOMPARE(laterReads->load(), 0);
        QCOMPARE(otherReads->load(), 0);
        QCOMPARE(runningMatches.count(), 0);
        QCOMPARE(otherMatches.count(), 0);
        barrier->resume.release();
        QTRY_VERIFY(runningMatches.count() >= 1);
        QCOMPARE(runningMatches.first().at(1).toULongLong(), quint64(1));
        const QSet<QString> oldMatches = change == 4 ? QSet<QString>{QStringLiteral("shared-id")} : QSet<QString>{};
        QCOMPARE(qvariant_cast<QSet<QString>>(runningMatches.first().at(0)), oldMatches);
        QCOMPARE(barrier->reads.load(), change == 4 ? 3 : 1);
        QVERIFY(!barrier->timedOut.load());

        int expectedRunningCompletions = change == 0 || change == 3 ? 2 : 1;
        int expectedOtherCompletions = change == 1 || change == 5 ? 0 : 1;
        QTRY_COMPARE(runningMatches.count(), expectedRunningCompletions);
        QTRY_COMPARE(otherMatches.count(), expectedOtherCompletions);
        QCOMPARE(laterReads->load(), change == 0 || change == 3 ? 3 : 0);
        QCOMPARE(otherReads->load(), expectedOtherCompletions * 3);
        if (panel) {
            QTRY_COMPARE(resultIds(), expected);
            QCOMPARE(panel->displayModel()->rowCount(), expected.size());
        }
        QVERIFY(!staleResultObserved);

        // Clearing a query and destroying its host must both leave the service available to a new query.
        if (change == 1 || change == 5) {
            expected = {otherId + QStringLiteral("/shared-id")};
            if (!panel) {
                panel = std::make_unique<QuickPanelHost>(&application, nullptr, temporary.filePath("replacement.json"));
                panel->selectBoard(otherId);
                observeResults();
            } else ++expectedRunningCompletions;
            ++expectedOtherCompletions;
            panel->setSearch(currentQuery);
            QTRY_COMPARE(runningMatches.count(), expectedRunningCompletions);
            QTRY_COMPARE(otherMatches.count(), expectedOtherCompletions);
            QTRY_COMPARE(resultIds(), expected);
            QCOMPARE(panel->displayModel()->rowCount(), 1);
            QVERIFY(!staleResultObserved);
        }
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickSearchFindsFullMemoryAndPersistedMime() {
        ClipboardBoardSession history("P06b-search-history"), favorites("P06b-search-favorites");
        const QString diskNeedle = QStringLiteral("persisted-tail-keyword");
        QMimeData diskMime;
        diskMime.setText("short header");
        diskMime.setData("application/xml", QByteArray(2 * 1024 * 1024, 'x') + diskNeedle.toUtf8());
        ClipboardItem diskItem(QPixmap(), &diskMime);
        diskItem.setName("disk-item");
        const QString path = history.service()->filePathForName(diskItem.getName());
        QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
        LocalSaver saver;
        QVERIFY(saver.saveToFile(diskItem, path));
        history.loadFromSaveDirDeferred();
        QTRY_VERIFY(history.service()->isIndexReady());
        QTRY_COMPARE(history.model()->rowCount(), 1);
        QVERIFY(!history.resolve("disk-item").contains(diskNeedle));
        QVERIFY(history.appendLoaded(sample("memory-item", QString(600, 'x') + QStringLiteral("memory-keyword"))));
        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}}, &history, &favorites);
        QuickPanelHost host(&application);
        host.selectBoard("history");
        host.setSearch("memory-keyword");
        QCOMPARE(host.itemIdAtFilteredIndex(0), QString("memory-item"));
        host.setSearch(diskNeedle);
        QTRY_COMPARE(host.itemIdAtFilteredIndex(0), QString("disk-item"));
        host.selectBoard("favorites");
        QCOMPARE(host.displayModel()->rowCount(), 0);
        host.selectBoard("history");
        host.setSearch("no-such-keyword");
        QCOMPARE(host.displayModel()->rowCount(), 0);
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickDragUsesOriginalBoardMimeInIsolatedProfile() {
        ClipboardBoardSession history("P05d-drag-history"), favorites("P05d-drag-favorites");
        QMimeData source;
        source.setText(QStringLiteral("拖放样本"));
        source.setHtml(QStringLiteral("<b>拖放样本</b>"));
        source.setData("application/x-mypaste-drag", QByteArray("original-format"));
        ClipboardItem item(QPixmap(), &source);
        item.setName("same-id");
        QVERIFY(history.appendLoaded(sample("same-id", "other board")));
        QVERIFY(favorites.appendLoaded(item));
        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}}, &history, &favorites);
        QuickPanelHost host(&application);
        const auto mime = host.nativeItemDragMimeData("favorites", "same-id");
        QVERIFY(mime);
        QCOMPARE(mime->text(), source.text());
        QCOMPARE(mime->html(), source.html());
        QCOMPARE(mime->data("application/x-mypaste-drag"), QByteArray("original-format"));
        QVERIFY(!host.nativeItemDragMimeData("missing", "same-id"));
        QVERIFY(!host.startNativeItemDrag("favorites", "same-id"));
        QImage pixels(246, 137, QImage::Format_ARGB32);
        pixels.fill(QColor(255, 0, 0, 128));
        pixels.setPixelColor(44, 28, Qt::transparent);
        QMimeData screenshot;
        screenshot.setImageData(pixels);
        ClipboardItem imageItem(QPixmap(), &screenshot);
        imageItem.setName("drag-image");
        QVERIFY(history.appendLoaded(imageItem));
        auto exported = host.nativeItemDragMimeData("history", "drag-image");
        QVERIFY(exported && exported->hasImage() && exported->hasUrls());
        QCOMPARE(exported->urls().size(), 1);
        const QString fileName = exported->urls().constFirst().toLocalFile();
        QVERIFY(fileName.startsWith(RuntimeProfile::rootDir()));
        const QImage decoded(fileName);
        QCOMPARE(decoded.size(), pixels.size());
        QCOMPARE(decoded.pixelColor(0, 0), pixels.pixelColor(0, 0));
        QCOMPARE(decoded.pixelColor(44, 28).alpha(), 0);
        const auto repeated = host.nativeItemDragMimeData("history", "drag-image");
        QVERIFY(repeated && repeated->hasUrls());
        QVERIFY(QFileInfo(repeated->urls().constFirst().toLocalFile()).fileName() != QFileInfo(fileName).fileName());
        exported.reset();
        QVERIFY(!QFileInfo::exists(fileName));
        QVERIFY(!QFileInfo::exists(QFileInfo(fileName).absolutePath()));
        QVERIFY(!history.resolve("drag-image").getMimeData()->hasUrls());
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickGlobalSearchKeepsDuplicateItemIdsScopedToTheirBoards() {
        ClipboardBoardSession history("P06c-global-history"), favorites("P06c-global-favorites");
        const QString keyword = QStringLiteral("global-sample");
        QVERIFY(history.appendLoaded(sample("same-id", keyword + " from history")));
        QVERIFY(favorites.appendLoaded(sample("same-id", keyword + " from favorites")));
        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}}, &history, &favorites);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        host.selectBoard("history");
        host.setSearch(keyword);
        QCOMPARE(host.displayModel()->rowCount(), 1);
        host.setGlobalSearchEnabled(true);
        host.setSearchBoards({"favorites"});
        QVERIFY(!host.globalSearchEnabled());
        QCOMPARE(host.searchBoards(), QStringList{"favorites"});
        QCOMPARE(host.displayModel()->rowCount(), 1);
        QCOMPARE(host.resultBoardId(0), QString("favorites"));
        QVERIFY(!host.setCustomSearchDateRange("2026-02-29", "2026-03-01"));
        QVERIFY(!host.setCustomSearchDateRange("2026-03-02", "2026-03-01"));
        QVERIFY(host.setCustomSearchDateRange("2024-02-29", "2024-02-29"));
        QCOMPARE(host.searchStartDate(), QString("2024-02-29"));
        QCOMPARE(host.searchEndDate(), QString("2024-02-29"));
        host.setGlobalSearchEnabled(true);
        QVERIFY(host.searchBoards().isEmpty());
        host.clearSearchFilters();
        QVERIFY(host.searchStartDate().isEmpty() && host.searchEndDate().isEmpty());
        QTRY_COMPARE(host.displayModel()->rowCount(), 2);
        const int favoritesRow = host.resultBoardId(0) == "favorites" ? 0 : 1;
        const int historyRow = 1 - favoritesRow;
        QCOMPARE(host.resultBoardId(favoritesRow), QString("favorites"));
        QCOMPARE(host.resultBoardId(historyRow), QString("history"));
        QCOMPARE(host.resultItemId(favoritesRow), QString("same-id"));
        QCOMPARE(host.resultItemId(historyRow), QString("same-id"));
        host.showPanel();
        auto *cards = visualItem(host.window()->contentItem(), "clipList");
        QVERIFY(cards);
        QTRY_COMPARE(cards->property("count").toInt(), 2);
        QVERIFY(cards->setProperty("currentIndex", favoritesRow));
        QQuickItem *current = nullptr;
        QTRY_VERIFY((current = cards->property("currentItem").value<QQuickItem *>())
                    && current->property("sourceBoardId").toString() == "favorites");
        QCOMPARE(current->property("sourceBoardTitle").toString(), QString("favorites"));
        QVERIFY(host.openBoardExpandedPreview("favorites", "same-id"));
        QCOMPARE(host.expandedPreview().value("body").toString(), keyword + " from favorites");
        const QVariantList entries{
            QVariantMap{{"boardId", "history"}, {"itemId", "same-id"}},
            QVariantMap{{"boardId", "favorites"}, {"itemId", "same-id"}}
        };
        QCOMPARE(host.addSearchResultsToPasteStack(entries), 2);
        auto *stack = application.pasteStack();
        QCOMPARE(stack->itemForEntryId(stack->entryIdAt(favoritesRow)).getText(), keyword + " from favorites");
        QCOMPARE(host.showSearchResultInBoard("favorites", "same-id"), 0);
        QCOMPARE(host.selectedBoard(), QString("favorites"));
        QVERIFY(!host.globalSearchEnabled());
        QVERIFY(host.filterText().isEmpty());
        QCOMPARE(host.displayModel()->rowCount(), 1);
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickJumpToHistoryRequiresMatchingContentAndKeepsFailedSearch() {
        ClipboardBoardSession history("P06e-history"), favorites("P06e-favorites"), pinboard("P06e-pinboard");
        const QString historyId = MPasteSettings::CLIPBOARD_CATEGORY_NAME;
        const QString favoritesId = MPasteSettings::STAR_CATEGORY_NAME;
        const QString pinboardId = QStringLiteral("83e38f91-d262-425d-8219-afdaab7e6d7a");
        const auto conflictingHistory = sample("same-id", "unrelated historical content");
        const auto originalHistory = sample("actual-history-id", "retained matching content");
        auto pinboardCopy = originalHistory;
        pinboardCopy.setName("different-pinboard-id");
        pinboardCopy.setAlias(QStringLiteral("独立看板别名"));
        auto pinboardCollision = originalHistory;
        pinboardCollision.setName("same-id");
        QVERIFY(history.appendLoaded(conflictingHistory));
        QVERIFY(history.appendLoaded(originalHistory));
        QVERIFY(favorites.appendLoaded(sample("same-id", "favorite content with a reused id")));
        QVERIFY(favorites.appendLoaded(sample("expired-id", "content whose history has expired")));
        QVERIFY(favorites.appendLoaded(originalHistory));
        QVERIFY(pinboard.appendLoaded(pinboardCopy));
        QVERIFY(pinboard.appendLoaded(pinboardCollision));
        ClipboardApplication application({{historyId, &history}, {favoritesId, &favorites},
                                           {pinboardId, &pinboard}}, &history, &favorites);
        QTemporaryDir metadata;
        QVERIFY(metadata.isValid());
        QuickPanelHost host(&application, nullptr, metadata.filePath("pinboards.json"));
        host.selectBoard(favoritesId);
        host.setSearch("content");
        host.setSearchFilters(Text, {}, QuickBoardSearchFilter::LastSevenDays);
        host.setGlobalSearchEnabled(true);
        const auto originalOrder = history.itemNamesInOrder();

        QCOMPARE(host.showSearchResultInHistory(favoritesId, "same-id"), -1);
        QCOMPARE(host.selectedBoard(), favoritesId);
        QCOMPARE(host.filterText(), QStringLiteral("content"));
        QCOMPARE(host.searchType(), int(Text));
        QCOMPARE(host.searchPeriod(), int(QuickBoardSearchFilter::LastSevenDays));
        QVERIFY(host.globalSearchEnabled());
        QVERIFY(!host.status().isEmpty());
        QCOMPARE(host.showSearchResultInHistory(favoritesId, "expired-id"), -1);
        QCOMPARE(host.selectedBoard(), favoritesId);
        QCOMPARE(host.filterText(), QStringLiteral("content"));
        QVERIFY(host.searchFiltersActive());
        QVERIFY(host.globalSearchEnabled());

        QCOMPARE(host.showSearchResultInHistory(pinboardId, "same-id"), 1);
        QCOMPARE(host.selectedBoard(), historyId);
        QVERIFY(!host.hasSearchCriteria());
        QVERIFY(!host.globalSearchEnabled());

        QCOMPARE(host.resultItemId(1), QStringLiteral("actual-history-id"));
        QCOMPARE(host.showSearchResultInHistory(pinboardId, "different-pinboard-id"), 1);
        QCOMPARE(host.showSearchResultInHistory(favoritesId, "actual-history-id"), 1);
        QCOMPARE(history.itemNamesInOrder(), originalOrder);
        QCOMPARE(history.resolve("actual-history-id").getTime(), originalHistory.getTime());
        QCOMPARE(pinboard.resolve("different-pinboard-id").getAlias(), QStringLiteral("独立看板别名"));
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickLocatedResultKeepsIdentityAcrossDeferredChanges_data() {
        QTest::addColumn<QString>("change");
        for (const auto &change : {"board-insert", "history-insert", "reorder", "delete",
                                  "switch-board", "board-roundtrip", "query-roundtrip",
                                  "filters-roundtrip", "scope-roundtrip", "hide-roundtrip",
                                  "composition-roundtrip", "second-location", "failed-location",
                                  "toggle-selection", "select-all", "popup", "menu-board", "menu-history",
                                  "shortcut-search", "shortcut-cards", "shortcut-local", "menu-shortcut"})
            QTest::newRow(change) << QString::fromLatin1(change);
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickLocatedResultKeepsIdentityAcrossDeferredChanges() {
        QFETCH(QString, change);
        const QString category = "P06f-locate-" + QUuid::createUuid().toString(QUuid::Id128);
        const QString historyId = MPasteSettings::CLIPBOARD_CATEGORY_NAME;
        const QString favoritesId = MPasteSettings::STAR_CATEGORY_NAME;
        ClipboardBoardSession history(category), favorites(category + "-favorites");
        const auto target = sample("shared", "located history target");
        auto copy = target;
        copy.setName("history-copy");
        QVERIFY(history.appendLoaded(sample("sentinel", "history sentinel")));
        QVERIFY(history.appendLoaded(target));
        QVERIFY(history.appendLoaded(sample("tail", "history tail")));
        QVERIFY(favorites.appendLoaded(sample("sentinel", "favorite sentinel")));
        QVERIFY(favorites.appendLoaded(sample("shared", "located favorite with reused id")));
        QVERIFY(favorites.appendLoaded(copy));
        ClipboardApplication application({{historyId, &history}, {favoritesId, &favorites}}, &history, &favorites);
        QTemporaryDir metadata;
        QVERIFY(metadata.isValid());
        QuickPanelHost host(&application, nullptr, metadata.filePath("pinboards.json"));
        const auto hideOnExit = qScopeGuard([&] { host.hidePanel(); });
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        host.selectBoard(favoritesId);
        host.showPanel();
        auto *window = host.window();
        window->resize(1200, 720);
        auto *cards = visualItem(window->contentItem(), "clipList");
        auto *search = visualItem(window->contentItem(), "searchField");
        auto *toolbar = visualItem(window->contentItem(), "panelToolbar");
        QVERIFY(cards && search && toolbar);
        const auto identity = [](const QString &board, const QString &id) {
            return QVariantMap{{"boardId", board}, {"itemId", id}};
        };
        const auto lead = [window] {
            return window->property("selectionLead").value<QJSValue>().toVariant().toMap();
        };
        const auto currentIdentity = [&] {
            const auto entries = host.selectionEntries();
            const int row = cards->property("currentIndex").toInt();
            if (row < 0 || row >= entries.size()) return QVariantMap{};
            const auto entry = entries.at(row).toMap();
            return identity(entry.value("boardId").toString(), entry.value("itemId").toString());
        };
        const auto reveal = [window](int row) {
            return QMetaObject::invokeMethod(window, "revealLocatedItem", Qt::DirectConnection, Q_ARG(QVariant, row));
        };
        QTRY_VERIFY(window->isVisible() && host.presentationVisible());
        QTRY_COMPARE(cards->property("count").toInt(), 3);
        QVERIFY(search->setProperty("text", "located"));
        host.setGlobalSearchEnabled(true);
        QTRY_COMPARE(host.selectionEntries().size(), 3);
        QTRY_VERIFY(!window->property("selectionPruneScheduled").toBool());

        QString expectedBoard = historyId;
        QString expectedId = "shared";
        bool expectedLead = true;
        bool expectedCardFocus = true;
        if (change.startsWith("shortcut-")) {
            if (change == "shortcut-local") {
                host.setGlobalSearchEnabled(false);
                QTRY_COMPARE(host.selectionEntries().size(), 2);
                expectedBoard = favoritesId;
            }
            const auto entries = host.selectionEntries();
            int sourceRow = -1;
            for (int row = 0; row < entries.size(); ++row) {
                const auto entry = entries.at(row).toMap();
                if (entry.value("boardId") == expectedBoard && entry.value("itemId") == expectedId)
                    sourceRow = row;
            }
            QVERIFY(sourceRow >= 0);
            cards->forceActiveFocus();
            QTRY_VERIFY(cards->hasActiveFocus());
            QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
            QVERIFY(window->property("selectedItemIds").value<QJSValue>().toVariant().toList().size() > 1);
            QTest::keyClick(window, Qt::Key_G, Qt::ControlModifier);
            QCOMPARE(host.filterText(), QStringLiteral("located"));
            QVERIFY(QMetaObject::invokeMethod(window, "clearSelectedItems"));
            QVERIFY(cards->setProperty("currentIndex", sourceRow));
            if (change == "shortcut-search") {
                search->forceActiveFocus();
                QTRY_VERIFY(search->hasActiveFocus());
                QInputMethodEvent composing(QStringLiteral("定"), {});
                QCoreApplication::sendEvent(search, &composing);
                QVERIFY(toolbar->property("selectionInputPending").toBool());
                QTest::keyClick(window, Qt::Key_G, Qt::ControlModifier);
                QCOMPARE(host.filterText(), QStringLiteral("located"));
                QInputMethodEvent cancel;
                QCoreApplication::sendEvent(search, &cancel);
                QTRY_VERIFY(!toolbar->property("selectionInputPending").toBool());
            }
            QTest::keyClick(window, Qt::Key_G, Qt::ControlModifier);
            QTRY_VERIFY(host.filterText().isEmpty() && !host.globalSearchEnabled());
            QCOMPARE(host.selectedBoard(), expectedBoard);
        } else if (change.startsWith("menu-")) {
            // A real menu activation must close the popup before the normal deferred location runs.
            const QString sourceId = change == "menu-history" ? "history-copy" : "shared";
            const auto entries = host.selectionEntries();
            int sourceRow = -1;
            for (int row = 0; row < entries.size(); ++row) {
                const auto entry = entries.at(row).toMap();
                if (entry.value("boardId").toString() == favoritesId
                    && entry.value("itemId").toString() == sourceId) sourceRow = row;
            }
            QVERIFY(sourceRow >= 0);
            QVERIFY(cards->setProperty("currentIndex", sourceRow));
            QQuickItem *sourceCard = nullptr;
            QTRY_VERIFY((sourceCard = cards->property("currentItem").value<QQuickItem *>())
                && sourceCard->property("sourceBoardId").toString() == favoritesId
                && sourceCard->property("stableId").toString() == sourceId);
            clickQuickItem(window, sourceCard, Qt::RightButton);
            auto *menu = window->findChild<QObject *>("itemContextMenu");
            QVERIFY(menu);
            QTRY_VERIFY(menu->property("opened").toBool());
            QCOMPARE(menu->property("sourceBoardId").toString(), favoritesId);
            QCOMPARE(menu->property("itemId").toString(), sourceId);
            QVERIFY(menu->property("globalResult").toBool());
            QVERIFY(window->property("popupOpen").toBool());
            auto *action = window->findChild<QQuickItem *>(change == "menu-history"
                ? "showSearchResultInHistory" : "showSearchResultInBoard");
            QVERIFY(action && action->isVisible() && action->isEnabled());
            auto *menuWindow = action->window();
            QVERIFY(menuWindow && menuWindow != window);
            auto *menuContent = menu->property("contentItem").value<QQuickItem *>();
            QVERIFY(menuContent && menuContent->isAncestorOf(action));
            QSignalSpy actionTriggered(action, SIGNAL(triggered()));
            QVERIFY(actionTriggered.isValid());
            if (change == "menu-history") {
                // Menu navigation scrolls its ListView to an initially clipped action.
                const int maxSteps = menu->property("count").toInt();
                QVERIFY(maxSteps > 0);
                QTRY_VERIFY(menu->property("activeFocus").toBool());
                QCoreApplication::processEvents();
                for (int step = 0; step < maxSteps && !action->hasActiveFocus(); ++step) {
                    QTest::keyClick(menuWindow, Qt::Key_Down);
                    QCoreApplication::processEvents();
                    auto *focused = menuWindow->activeFocusItem();
                    qInfo() << "P06f history menu Down" << step + 1
                            << menu->property("currentIndex")
                            << (focused ? focused->objectName() : QString());
                }
            } else {
                QTRY_VERIFY(visibleSceneRect(action).width() > 1 && visibleSceneRect(action).height() > 1);
                action->forceActiveFocus(Qt::TabFocusReason);
            }
            QTRY_VERIFY(action->hasActiveFocus());
            QCOMPARE(menuWindow->activeFocusItem(), action);
            QVERIFY(menuContent->isAncestorOf(action));
            QTRY_VERIFY(visibleSceneRect(action).width() > 1 && visibleSceneRect(action).height() > 1);
            QCOMPARE(actionTriggered.count(), 0);
            const QPointer<QQuickWindow> closingMenuWindow = menuWindow;
            if (change == "menu-shortcut") {
                QCOMPARE(action->property("shortcutHint").toString(), QStringLiteral("Ctrl+G"));
                auto *shortcut = action->findChild<QObject *>("menuItemShortcut");
                QVERIFY(shortcut && shortcut->property("enabled").toBool());
                QSignalSpy activated(shortcut, SIGNAL(activated()));
                QVERIFY(activated.isValid());
                QTest::keyClick(menuWindow, Qt::Key_G, Qt::ControlModifier);
                QTRY_COMPARE(activated.count(), 1);
                QTRY_VERIFY(host.filterText().isEmpty());
            } else {
                QTest::keyClick(menuWindow, Qt::Key_Return);
                QTRY_COMPARE(actionTriggered.count(), 1);
            }
            QTRY_VERIFY(!menu->property("visible").toBool());
            restoreOffscreenPopupFocus(window, closingMenuWindow);
            if (change != "menu-history") expectedBoard = favoritesId;
        } else {
            const int row = change == "history-insert"
                ? host.showSearchResultInHistory(favoritesId, "history-copy")
                : host.showSearchResultInBoard(historyId, "shared");
            QCOMPARE(row, 1);
            QCOMPARE(host.selectedBoard(), historyId);
            QVERIFY(cards->setProperty("currentIndex", 0));
            QVERIFY(reveal(row));
            // Keep each mutation synchronous so it precedes Qt.callLater without a test hook.
            if (change.endsWith("-insert")) {
                QVERIFY(history.addOneItem(sample("inserted", "new captured item")));
                QCOMPARE(history.model()->rowForName("shared"), 2);
            } else if (change == "reorder") {
                QVERIFY(history.model()->moveItemToRow(history.model()->rowForName("shared"), 2));
                QCOMPARE(history.model()->rowForName("shared"), 2);
            } else if (change == "second-location") {
                QVERIFY(reveal(host.showSearchResultInBoard(historyId, "tail")));
                expectedId = "tail";
            } else {
                expectedId = "sentinel";
                expectedLead = false;
                expectedCardFocus = false;
                if (change == "delete") {
                    QVERIFY(history.model()->removeItemAt(history.model()->rowForName("shared")));
                } else if (change == "switch-board" || change == "board-roundtrip") {
                    host.selectBoard(favoritesId);
                    expectedBoard = favoritesId;
                    if (change == "board-roundtrip") {
                        host.selectBoard(historyId);
                        expectedBoard = historyId;
                    }
                } else if (change == "query-roundtrip") {
                    QVERIFY(search->setProperty("text", "later query"));
                    QVERIFY(search->setProperty("text", ""));
                } else if (change == "filters-roundtrip") {
                    host.setSearchFilters(Text, {}, QuickBoardSearchFilter::AnyTime);
                    host.clearSearchFilters();
                } else if (change == "scope-roundtrip") {
                    host.setGlobalSearchEnabled(true);
                    host.setGlobalSearchEnabled(false);
                } else if (change == "hide-roundtrip") {
                    host.hidePanel();
                    host.showPanel();
                } else if (change == "composition-roundtrip") {
                    QInputMethodEvent preedit(QStringLiteral("中"), {});
                    QCoreApplication::sendEvent(search, &preedit);
                    QVERIFY(toolbar->property("selectionInputPending").toBool());
                    QInputMethodEvent cancel;
                    QCoreApplication::sendEvent(search, &cancel);
                    QVERIFY(!toolbar->property("selectionInputPending").toBool());
                } else if (change == "failed-location") {
                    const int missing = host.showSearchResultInBoard(historyId, "missing");
                    QCOMPARE(missing, -1);
                    QVERIFY(reveal(missing));
                } else if (change == "toggle-selection") {
                    QVERIFY(QMetaObject::invokeMethod(window, "toggleSelectedItem",
                        Q_ARG(QVariant, historyId), Q_ARG(QVariant, QString("sentinel"))));
                    expectedLead = true;
                    expectedCardFocus = true;
                } else if (change == "select-all") {
                    cards->forceActiveFocus();
                    QVERIFY(QMetaObject::invokeMethod(window, "selectAllItems"));
                    expectedLead = true;
                    expectedCardFocus = true;
                } else if (change == "popup") {
                    auto *editor = window->findChild<QObject *>("itemEditorDialog");
                    QVERIFY(editor);
                    QVERIFY(QMetaObject::invokeMethod(editor, "openNew", Q_ARG(QVariant, historyId),
                        Q_ARG(QVariant, QVariant::fromValue(search))));
                    QVERIFY(editor->property("visible").toBool());
                }
            }
        }

        QSignalSpy deferredLeadChanges(window, SIGNAL(selectionLeadChanged()));
        QVERIFY(deferredLeadChanges.isValid());
        // Complete the ordinary deferred queue before checking skipped requests as well as successes.
        QVERIFY(QMetaObject::invokeMethod(window, "scheduleSelectionPrune"));
        QTRY_VERIFY(!window->property("selectionPruneScheduled").toBool());
        const auto expected = identity(expectedBoard, expectedId);
        QTRY_COMPARE(currentIdentity(), expected);
        QCOMPARE(lead(), expectedLead ? expected : QVariantMap{});
        if (change == "second-location") QCOMPARE(deferredLeadChanges.count(), 1);
        QQuickItem *currentCard = nullptr;
        QTRY_VERIFY((currentCard = cards->property("currentItem").value<QQuickItem *>())
            && currentCard->property("sourceBoardId").toString() == expectedBoard
            && currentCard->property("stableId").toString() == expectedId);
        auto *text = visualItem(currentCard, "cardText");
        QVERIFY(text && text->isVisible());
        auto *board = expectedBoard == historyId ? &history : &favorites;
        QCOMPARE(text->property("text").toString(), board->resolve(expectedId).getNormalizedText());
        QVERIFY(currentCard->property("current").toBool());
        QTRY_COMPARE(cards->hasActiveFocus(), expectedCardFocus);
        if (expectedLead && expectedId == "shared") {
            QVERIFY(window->property("selectedItemIds").value<QJSValue>().toVariant().toList().isEmpty());
            QVERIFY(window->property("selectionAnchor").value<QJSValue>().toVariant().toMap().isEmpty());
        }
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPlainTextEditorRejectsStaleRevision_data() {
        QTest::addColumn<QString>("change");
        for (const auto *change : {"save-undo", "disk-body", "disk-current-noop", "model-body",
                                  "model-whitespace", "disk-whitespace", "disk-mime-formats",
                                  "stale-light-header", "metadata", "noop-keeps-other-undo",
                                  "legacy-api", "invalid-revision"})
            QTest::newRow(change) << QString::fromLatin1(change);
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickPlainTextEditorRejectsStaleRevision() {
        QFETCH(QString, change);
        ClipboardBoardSession history(QStringLiteral("P10h-plain-")
            + QUuid::createUuid().toString(QUuid::Id128));
        const QString id = QStringLiteral("plain-editor");
        const QString otherId = QStringLiteral("other-edit");
        const QString plainFormat = QStringLiteral("text/plain");
        const QString charsetFormat = QStringLiteral("text/plain;charset=utf-8");
        const QByteArray originalBytes = QStringLiteral("  原始正文\n保留字节  \n").toUtf8();
        const QByteArray externalBytes = QStringLiteral("磁盘最新正文\n外部末行\n").toUtf8();
        const auto makeItem = [&](const QString &name, const QByteArray &bytes, bool charset) {
            QMimeData mime;
            mime.setData(plainFormat, bytes);
            if (charset) mime.setData(charsetFormat, bytes);
            ClipboardItem item(QPixmap(), &mime);
            item.setName(name);
            item.setAlias(QStringLiteral("打开时别名"));
            item.setSourceApp(QStringLiteral("P10h original source"));
            item.setTime(QDateTime::fromString(QStringLiteral("2026-12-01T08:00:00Z"), Qt::ISODate));
            return item;
        };
        const auto original = makeItem(id, originalBytes, true);
        const auto other = makeItem(otherId, QByteArray("other original body\r\n"), true);
        const auto originalMime = exactMimePayloads(original);
        auto expectedDiskMime = originalMime;
        auto otherUndoMime = exactMimePayloads(other);
        const QString path = history.service()->filePathForName(id);
        const QString otherPath = history.service()->filePathForName(otherId);
        LocalSaver saver;
        QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
        QVERIFY(saver.saveToFile(original, path));
        QVERIFY(saver.saveToFile(other, otherPath));
        QVERIFY(history.appendLoaded(saver.loadFromFileLight(path)));
        QVERIFY(history.appendLoaded(saver.loadFromFileLight(otherPath)));
        history.service()->startAsyncLoad(1, 0);
        QTRY_VERIFY(history.service()->isIndexReady());
        QVERIFY(!history.resolve(id).isMimeDataLoaded());
        const auto readFile = [](const QString &filePath) {
            QFile file(filePath);
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
        };
        const QByteArray originalFile = readFile(path);
        QVERIFY(!originalFile.isEmpty());
        QString error;
        QVERIFY2(history.updateItemText(otherId, QStringLiteral("other first edited body"), &error),
            qPrintable(error));
        QVERIFY(history.canUndoItemEdit(otherId));

        QTemporaryDir metadata;
        QVERIFY(metadata.isValid());
        ClipboardApplication application({{"history", &history}}, &history, nullptr);
        QuickPanelHost host(&application, nullptr, metadata.filePath(QStringLiteral("pinboards.json")));
        const auto hideOnExit = qScopeGuard([&] { host.hidePanel(); });
        QVERIFY2(host.initialize(&error), qPrintable(error));
        host.selectBoard(QStringLiteral("history"));
        host.showPanel();
        QTRY_VERIFY(host.window()->isVisible());
        auto *editor = host.window()->findChild<QObject *>("itemEditorDialog");
        auto *body = host.window()->findChild<QQuickItem *>("itemEditorBodyField");
        auto *status = host.window()->findChild<QObject *>("itemEditorStatus");
        auto *save = host.window()->findChild<QQuickItem *>("saveItemEditorButton");
        QVERIFY(editor && body && status && save);

        if (change == "stale-light-header") {
            const auto external = makeItem(id, externalBytes, true);
            expectedDiskMime = exactMimePayloads(external);
            QVERIFY(saver.saveToFile(external, path));
            QVERIFY(!history.resolve(id).isMimeDataLoaded());
            QCOMPARE(history.resolve(id).fingerprint(), original.fingerprint());
            QVERIFY(history.resolve(id).fingerprint() != saver.loadFromFileLight(path).fingerprint());
        }
        const QVariantMap details = host.itemEditorData(QStringLiteral("history"), id);
        const QString openingRevision = details.value("editRevision").toString();
        const bool blockedAtOpen = change == "stale-light-header";
        QCOMPARE(details.value("canEditText").toBool(), !blockedAtOpen);
        QVERIFY(!details.value("canEditRichText").toBool());
        if (blockedAtOpen) {
            QVERIFY(openingRevision.isEmpty());
            QCOMPARE(details.value("error").toString(), ClipboardBoardSession::tr(
                "The item changed. Reopen the editor to load its current content."));
        } else {
            QCOMPARE(openingRevision.size(), 64);
            QCOMPARE(QByteArray::fromHex(openingRevision.toLatin1()).size(), 32);
            QCOMPARE(QString::fromLatin1(QByteArray::fromHex(openingRevision.toLatin1()).toHex()),
                openingRevision);
            QCOMPARE(details.value("text").toString(), QString::fromUtf8(originalBytes));
        }
        QVERIFY(!history.resolve(id).isMimeDataLoaded());
        QVERIFY(QMetaObject::invokeMethod(editor, "openText", Qt::DirectConnection,
            Q_ARG(QVariant, QVariant("history")), Q_ARG(QVariant, QVariant(id)),
            Q_ARG(QVariant, QVariant::fromValue(host.window()->contentItem()))));
        QTRY_VERIFY(editor->property("opened").toBool());
        QCOMPARE(editor->property("operation").toString(), QStringLiteral("text"));
        QCOMPARE(editor->property("sourceBoardId").toString(), QStringLiteral("history"));
        QCOMPARE(editor->property("itemId").toString(), id);
        QCOMPARE(editor->property("textEditingAllowed").toBool(), !blockedAtOpen);
        QCOMPARE(editor->property("editRevision").toString(), openingRevision);
        QCOMPARE(body->property("text").toString(), blockedAtOpen ? QString() : QString::fromUtf8(originalBytes));

        QString draft = QStringLiteral("  保存后的新正文\n末行  \n");
        if (change == "noop-keeps-other-undo") draft = QString::fromUtf8(originalBytes);
        if (change == "disk-current-noop") draft = QString::fromUtf8(externalBytes);
        if (blockedAtOpen) draft.clear();
        if (!blockedAtOpen) QVERIFY(body->setProperty("text", draft));
        QString expectedEditorRevision = openingRevision;

        if (change == "disk-body" || change == "disk-current-noop") {
            const auto external = makeItem(id, externalBytes, true);
            expectedDiskMime = exactMimePayloads(external);
            QVERIFY(saver.saveToFile(external, path));
        } else if (change == "disk-whitespace" || change == "disk-mime-formats") {
            const QByteArray bytes = change == "disk-whitespace"
                ? QStringLiteral("\t原始正文\r\n保留字节\t\r\n").toUtf8() : originalBytes;
            const auto changed = makeItem(id, bytes, change != "disk-mime-formats");
            QCOMPARE(changed.fingerprint(), original.fingerprint());
            QVERIFY(exactMimePayloads(changed) != originalMime);
            expectedDiskMime = exactMimePayloads(changed);
            QVERIFY(saver.saveToFile(changed, path));
        } else if (change == "model-body" || change == "model-whitespace") {
            const QByteArray bytes = change == "model-body" ? QByteArray("materialized model body")
                : QStringLiteral("\t原始正文\r\n保留字节\t\r\n").toUtf8();
            auto changed = makeItem(id, bytes, true);
            changed.setSourceFilePath(path);
            changed.setMimeDataFileOffset(history.resolve(id).mimeDataFileOffset());
            if (change == "model-whitespace") QCOMPARE(changed.fingerprint(), original.fingerprint());
            else QVERIFY(changed.fingerprint() != original.fingerprint());
            QVERIFY(history.model()->updateItem(history.model()->rowForName(id), changed, true));
            QVERIFY(history.resolve(id).isMimeDataLoaded());
            QCOMPARE(exactMimePayloads(history.resolve(id)), exactMimePayloads(changed));
            QCOMPARE(readFile(path), originalFile);
        } else if (change == "metadata") {
            QVERIFY2(history.renameItem(id, QStringLiteral("打开后最新别名"), &error), qPrintable(error));
            const int row = history.model()->rowForName(id);
            QVERIFY(row >= 0);
            QVERIFY(ClipboardBoardActionService::applyPinnedState(history.model(), history.service(), row, 0, true));
            auto latest = saver.loadFromFile(path);
            latest.setTime(original.getTime().addSecs(3600));
            latest.setSourceApp(QStringLiteral("P10h latest disk source"));
            QVERIFY(saver.saveToFile(latest, path));
            QCOMPARE(host.itemEditorData(QStringLiteral("history"), id).value("editRevision").toString(),
                openingRevision);
        } else if (change == "legacy-api") {
            const QString sessionText = QStringLiteral("session 即时编辑\n");
            QVERIFY2(history.updateItemText(id, sessionText, &error), qPrintable(error));
            const QMap<QString, QByteArray> sessionMime{{plainFormat, sessionText.toUtf8()}};
            QCOMPARE(exactMimePayloads(saver.loadFromFile(path)), sessionMime);
            QCOMPARE(exactMimePayloads(history.resolve(id)), sessionMime);
            const QString hostText = QStringLiteral("host 即时编辑\n");
            QVERIFY2(host.editItemText(QStringLiteral("history"), id, hostText), qPrintable(host.status()));
            const QMap<QString, QByteArray> hostMime{{plainFormat, hostText.toUtf8()}};
            QCOMPARE(exactMimePayloads(saver.loadFromFile(path)), hostMime);
            QCOMPARE(exactMimePayloads(history.resolve(id)), hostMime);
            expectedDiskMime = hostMime;
            otherUndoMime = exactMimePayloads(history.resolve(otherId));
            QVERIFY2(history.updateItemText(otherId, QStringLiteral("other second edited body"), &error),
                qPrintable(error));
        }

        const QByteArray beforeFile = readFile(path);
        QVERIFY(!beforeFile.isEmpty());
        auto beforeDisk = saver.loadFromFileLight(path);
        QVERIFY(LocalSaver::loadMimeSection(path, beforeDisk.mimeDataFileOffset(), beforeDisk, false, true));
        const auto beforeDiskMime = exactMimePayloads(beforeDisk);
        QCOMPARE(beforeDiskMime, expectedDiskMime);
        if (change == "metadata") {
            QCOMPARE(beforeDisk.getAlias(), QStringLiteral("打开后最新别名"));
            QVERIFY(beforeDisk.isPinned());
            QCOMPARE(beforeDisk.getTime(), original.getTime().addSecs(3600));
            QCOMPARE(beforeDisk.getSourceApp(), QStringLiteral("P10h latest disk source"));
        }
        const auto beforeModel = history.resolve(id);
        const bool modelWasLoaded = beforeModel.isMimeDataLoaded();
        QCOMPARE(modelWasLoaded, change == "model-body" || change == "model-whitespace");
        const auto beforeModelMime = modelWasLoaded ? exactMimePayloads(beforeModel) : QMap<QString, QByteArray>();
        const int beforeRow = history.model()->rowForName(id);
        const bool noChange = change == "noop-keeps-other-undo";
        const bool saved = change == "save-undo" || change == "metadata" || noChange;
        QVERIFY(history.canUndoItemEdit(otherId));

        if (change == "invalid-revision") {
            const QStringList invalidRevisions{QString(), QStringLiteral("zz"), QString(63, QLatin1Char('a')),
                QString(64, QLatin1Char('g')), QString(64, QLatin1Char('0'))};
            for (const auto &invalid : invalidRevisions) {
                QVERIFY(editor->setProperty("editRevision", invalid));
                QVERIFY(QMetaObject::invokeMethod(editor, "submit", Qt::DirectConnection));
                QVERIFY(editor->property("visible").toBool());
                QCOMPARE(editor->property("editRevision").toString(), invalid);
                QCOMPARE(body->property("text").toString(), draft);
                QVERIFY(!host.status().isEmpty());
                QCOMPARE(editor->property("errorText").toString(), host.status());
                QCOMPARE(readFile(path), beforeFile);
                QVERIFY(history.canUndoItemEdit(otherId));
                expectedEditorRevision = invalid;
            }
            for (const auto &invalid : {QByteArray(), QByteArray(31, 'x'), QByteArray(33, 'x'), QByteArray(32, '\0')}) {
                QVERIFY(!history.updateItemText(id, draft, invalid, &error));
                QVERIFY(!error.isEmpty());
                QCOMPARE(readFile(path), beforeFile);
                QVERIFY(history.canUndoItemEdit(otherId));
            }
        } else {
            QVERIFY(QMetaObject::invokeMethod(editor, "submit", Qt::DirectConnection));
        }

        if (saved) {
            QTRY_VERIFY(!editor->property("visible").toBool());
            QTRY_VERIFY(editor->property("sourceBoardId").toString().isEmpty());
            if (!noChange) {
                const QMap<QString, QByteArray> editedMime{{plainFormat, draft.toUtf8()}};
                const auto edited = saver.loadFromFile(path);
                QCOMPARE(exactMimePayloads(edited), editedMime);
                QCOMPARE(exactMimePayloads(history.resolve(id)), editedMime);
                QCOMPARE(edited.getName(), id);
                QCOMPARE(edited.getAlias(), beforeDisk.getAlias());
                QCOMPARE(edited.isPinned(), beforeDisk.isPinned());
                QCOMPARE(edited.getTime(), beforeDisk.getTime());
                QCOMPARE(edited.getSourceApp(), beforeDisk.getSourceApp());
                const auto editedModel = history.resolve(id);
                QCOMPARE(editedModel.getName(), id);
                QCOMPARE(editedModel.getAlias(), beforeDisk.getAlias());
                QCOMPARE(editedModel.isPinned(), beforeDisk.isPinned());
                QCOMPARE(editedModel.getTime(), beforeDisk.getTime());
                QCOMPARE(editedModel.getSourceApp(), beforeDisk.getSourceApp());
                QVERIFY(history.canUndoItemEdit(id));
                QVERIFY(host.undoBoardItemEdit(QStringLiteral("history"), id));
                auto restored = saver.loadFromFileLight(path);
                QVERIFY(LocalSaver::loadMimeSection(path, restored.mimeDataFileOffset(), restored, false, true));
                QCOMPARE(exactMimePayloads(restored), beforeDiskMime);
                QCOMPARE(exactMimePayloads(history.resolve(id)), beforeDiskMime);
                QCOMPARE(restored.getAlias(), beforeDisk.getAlias());
                QCOMPARE(restored.isPinned(), beforeDisk.isPinned());
                QCOMPARE(restored.getTime(), beforeDisk.getTime());
                QCOMPARE(restored.getSourceApp(), beforeDisk.getSourceApp());
                const auto restoredModel = history.resolve(id);
                QCOMPARE(restoredModel.getAlias(), beforeDisk.getAlias());
                QCOMPARE(restoredModel.isPinned(), beforeDisk.isPinned());
                QCOMPARE(restoredModel.getTime(), beforeDisk.getTime());
                QCOMPARE(restoredModel.getSourceApp(), beforeDisk.getSourceApp());
                QVERIFY(!history.canUndoItemEdit(id));
            }
        } else {
            QVERIFY(editor->property("visible").toBool());
            QCOMPARE(body->property("text").toString(), draft);
            QCOMPARE(editor->property("editRevision").toString(), expectedEditorRevision);
            QCOMPARE(editor->property("sourceBoardId").toString(), QStringLiteral("history"));
            QCOMPARE(editor->property("itemId").toString(), id);
            QVERIFY(!editor->property("errorText").toString().isEmpty());
            QCOMPARE(status->property("text").toString(), editor->property("errorText").toString());
            if (blockedAtOpen) {
                QCOMPARE(editor->property("errorText").toString(), details.value("error").toString());
                QVERIFY(!save->isEnabled());
            } else {
                QCOMPARE(editor->property("errorText").toString(), host.status());
                if (change != "invalid-revision") QCOMPARE(host.status(), ClipboardBoardSession::tr(
                    "The item changed. Reopen the editor to load its current content."));
            }
            QVERIFY(QMetaObject::invokeMethod(editor, "close", Qt::DirectConnection));
            QTRY_VERIFY(editor->property("sourceBoardId").toString().isEmpty());
        }
        if (!saved || noChange) {
            QCOMPARE(readFile(path), beforeFile);
            auto unchangedDisk = saver.loadFromFileLight(path);
            QVERIFY(LocalSaver::loadMimeSection(path, unchangedDisk.mimeDataFileOffset(), unchangedDisk, false, true));
            QCOMPARE(exactMimePayloads(unchangedDisk), beforeDiskMime);
            const auto unchangedModel = history.resolve(id);
            QCOMPARE(history.model()->rowForName(id), beforeRow);
            QCOMPARE(unchangedModel.isMimeDataLoaded(), modelWasLoaded);
            QCOMPARE(unchangedModel.getName(), beforeModel.getName());
            QCOMPARE(unchangedModel.getNormalizedText(), beforeModel.getNormalizedText());
            QCOMPARE(unchangedModel.fingerprint(), beforeModel.fingerprint());
            QCOMPARE(unchangedModel.sourceFilePath(), beforeModel.sourceFilePath());
            QCOMPARE(unchangedModel.mimeDataFileOffset(), beforeModel.mimeDataFileOffset());
            QCOMPARE(unchangedModel.getAlias(), beforeModel.getAlias());
            QCOMPARE(unchangedModel.isPinned(), beforeModel.isPinned());
            QCOMPARE(unchangedModel.getTime(), beforeModel.getTime());
            QCOMPARE(unchangedModel.getSourceApp(), beforeModel.getSourceApp());
            if (modelWasLoaded) QCOMPARE(exactMimePayloads(unchangedModel), beforeModelMime);
            QVERIFY(history.canUndoItemEdit(otherId));
            QVERIFY(host.undoBoardItemEdit(QStringLiteral("history"), otherId));
            auto restoredOther = saver.loadFromFileLight(otherPath);
            QVERIFY(LocalSaver::loadMimeSection(otherPath, restoredOther.mimeDataFileOffset(), restoredOther, false, true));
            QCOMPARE(exactMimePayloads(restoredOther), otherUndoMime);
            QCOMPARE(exactMimePayloads(history.resolve(otherId)), otherUndoMime);
            QVERIFY(!history.canUndoItemEdit(otherId));
            QCOMPARE(readFile(path), beforeFile);
        }
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickTextEditorPersistsTheSelectedBoardAndCompleteText() {
        const QString token = QUuid::createUuid().toString(QUuid::Id128);
        ClipboardBoardSession history(QStringLiteral("P10a-history-") + token),
            favorites(QStringLiteral("P10a-favorites-") + token);
        history.service()->startAsyncLoad(1, 0);
        favorites.service()->startAsyncLoad(1, 0);
        QTRY_VERIFY(history.service()->isIndexReady());
        QTRY_VERIFY(favorites.service()->isIndexReady());
        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}}, &history, &favorites);
        QuickPanelHost host(&application);
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        host.selectBoard("favorites");
        const QString body = "  first line\n" + QString(70000, QLatin1Char('x')) + " tail  \n";
        const QString id = host.createTextItem("history", body);
        QVERIFY2(!id.isEmpty(), qPrintable(host.status()));
        QCOMPARE(host.itemEditorData("history", id).value("text").toString(), body);
        QVERIFY(host.renameItem("history", id, "独立别名"));
        QVERIFY(!host.editItemText("favorites", id, "wrong board"));
        QVERIFY(host.editItemText("history", id, "replacement\n"));
        const auto file = history.service()->filePathForItem(history.resolve(id));
        auto saved = history.service()->loadItemLight(file);
        QCOMPARE(saved.getName(), id);
        QCOMPARE(saved.getAlias(), QStringLiteral("独立别名"));
        QCOMPARE(saved.getMimeData()->text(), QStringLiteral("replacement\n"));
        QVERIFY(history.appendLoaded(sample("mixed", "protected")));
        QVERIFY(!host.editItemText("history", "mixed", "discard extra format"));
        const QVariantMap unsupported = host.itemEditorData("history", "mixed");
        QVERIFY(!unsupported.value("canEditText").toBool());
        QVERIFY(!unsupported.value("error").toString().isEmpty());
        auto *editor = host.window()->findChild<QObject *>("itemEditorDialog");
        QVERIFY(editor);
        QVERIFY(QMetaObject::invokeMethod(editor, "openText", Qt::DirectConnection,
            Q_ARG(QVariant, QVariant("history")), Q_ARG(QVariant, QVariant("mixed")),
            Q_ARG(QVariant, QVariant::fromValue(host.window()->contentItem()))));
        QTRY_VERIFY(editor->property("visible").toBool());
        auto *editorStatus = host.window()->findChild<QObject *>("itemEditorStatus");
        auto *saveButton = host.window()->findChild<QObject *>("saveItemEditorButton");
        QVERIFY(editorStatus && saveButton);
        QCOMPARE(editorStatus->property("text").toString(), unsupported.value("error").toString());
        QVERIFY(!saveButton->property("enabled").toBool());
        QVERIFY(QMetaObject::invokeMethod(editor, "close"));
        host.setSearch("replacement");
        host.setGlobalSearchEnabled(true);
        QTRY_COMPARE(host.displayModel()->rowCount(), 1);
        QCOMPARE(host.resultBoardId(0), QStringLiteral("history"));
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickTextEditUndoRestoresMimeAndKeepsLaterMetadata() {
        const QString token = QUuid::createUuid().toString(QUuid::Id128);
        ClipboardBoardSession history(QStringLiteral("P10c-undo-") + token);
        const QString id = QStringLiteral("undo-text");
        const QString plainFormat = QStringLiteral("text/plain");
        const QString charsetFormat = QStringLiteral("text/plain;charset=utf-8");
        const QByteArray originalBytes = QStringLiteral("  原始正文\r\n保留字节  ").toUtf8();
        QMimeData mime;
        mime.setData(plainFormat, originalBytes);
        mime.setData(charsetFormat, originalBytes);
        ClipboardItem original(QPixmap(), &mime);
        original.setName(id);
        original.setTime(QDateTime::fromString(QStringLiteral("2026-12-01T08:00:00Z"), Qt::ISODate));
        original.setAlias(QStringLiteral("原始别名"));
        original.setSourceApp(QStringLiteral("P10c synthetic source"));
        const QString path = history.service()->filePathForName(id);
        QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
        LocalSaver saver;
        QVERIFY(saver.saveToFile(original, path));
        QVERIFY(history.appendLoaded(saver.loadFromFileLight(path)));
        history.service()->startAsyncLoad(1, 0);
        QTRY_VERIFY(history.service()->isIndexReady());
        QTemporaryDir metadata;
        QVERIFY(metadata.isValid());
        ClipboardApplication application({{"history", &history}}, &history, nullptr);
        QuickPanelHost host(&application, nullptr, metadata.filePath(QStringLiteral("pinboards.json")));
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        auto *contextMenu = host.window()->findChild<QObject *>("itemContextMenu");
        auto *undoMenuItem = host.window()->findChild<QObject *>("undoItemEditMenuItem");
        QVERIFY(contextMenu && undoMenuItem);
        QVERIFY(contextMenu->setProperty("sourceBoardId", QStringLiteral("history")));
        QVERIFY(contextMenu->setProperty("itemId", id));
        QVERIFY(contextMenu->setProperty("contentType", int(Text)));
        QVERIFY(QMetaObject::invokeMethod(contextMenu, "refreshEditUndo", Qt::DirectConnection));
        QVERIFY(!undoMenuItem->property("enabled").toBool());
        QSignalSpy undoChanged(&history, &ClipboardBoardSession::itemEditUndoChanged);
        QSignalSpy hostUndoChanged(&host, &QuickPanelHost::itemEditUndoChanged);
        const auto readFile = [](const QString &filePath) {
            QFile file(filePath);
            if (!file.open(QIODevice::ReadOnly)) {
                return QByteArray();
            }
            return file.readAll();
        };

        QVERIFY(!history.canUndoItemEdit(id));
        QVERIFY2(history.updateItemText(id, QStringLiteral("first edited body"), &error), qPrintable(error));
        QVERIFY(history.canUndoItemEdit(id));
        QVERIFY(host.canUndoBoardItemEdit(QStringLiteral("history"), id));
        QVERIFY(!host.canUndoBoardItemEdit(QStringLiteral("missing-board"), id));
        QVERIFY(!undoChanged.isEmpty());
        QVERIFY(!hostUndoChanged.isEmpty());
        QVERIFY(QMetaObject::invokeMethod(contextMenu, "refreshEditUndo", Qt::DirectConnection));
        QVERIFY(undoMenuItem->property("enabled").toBool());
        undoChanged.clear();
        hostUndoChanged.clear();
        QVERIFY(host.undoBoardItemEdit(QStringLiteral("history"), id));
        QVERIFY(!history.canUndoItemEdit(id));
        QVERIFY(!host.canUndoBoardItemEdit(QStringLiteral("history"), id));
        QVERIFY(!undoChanged.isEmpty());
        QVERIFY(!hostUndoChanged.isEmpty());
        QVERIFY(QMetaObject::invokeMethod(contextMenu, "refreshEditUndo", Qt::DirectConnection));
        QVERIFY(!undoMenuItem->property("enabled").toBool());
        auto restored = saver.loadFromFile(path);
        QCOMPARE(restored.getName(), original.getName());
        QCOMPARE(restored.getTime(), original.getTime());
        QCOMPARE(restored.getAlias(), original.getAlias());
        QCOMPARE(restored.getSourceApp(), original.getSourceApp());
        QStringList restoredFormats = restored.getMimeData()->formats();
        QStringList originalFormats{plainFormat, charsetFormat};
        restoredFormats.sort();
        originalFormats.sort();
        QCOMPARE(restoredFormats, originalFormats);
        QCOMPARE(restored.getMimeData()->data(plainFormat), originalBytes);
        QCOMPARE(restored.getMimeData()->data(charsetFormat), originalBytes);

        QVERIFY2(history.updateItemText(id, QStringLiteral("second edited body"), &error), qPrintable(error));
        const QString laterAlias = QStringLiteral("编辑后修改的别名");
        QVERIFY2(history.renameItem(id, laterAlias, &error), qPrintable(error));
        const int row = history.model()->rowForName(id);
        QVERIFY(row >= 0);
        QVERIFY(ClipboardBoardActionService::applyPinnedState(history.model(), history.service(), row, 0, true));
        QVERIFY(history.canUndoItemEdit(id));
        QCOMPARE(history.resolve(id).getAlias(), laterAlias);
        QVERIFY(history.resolve(id).isPinned());

#ifdef Q_OS_WIN
        const QByteArray beforeFailedUndo = readFile(path);
        QVERIFY(!beforeFailedUndo.isEmpty());
        {
            const HANDLE locked = CreateFileW(reinterpret_cast<LPCWSTR>(path.utf16()), GENERIC_READ,
                FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            QVERIFY2(locked != INVALID_HANDLE_VALUE,
                qPrintable(QStringLiteral("CreateFileW failed: %1").arg(GetLastError())));
            const auto closeLocked = qScopeGuard([locked] { CloseHandle(locked); });
            QVERIFY(!history.undoItemEdit(id, &error));
            QVERIFY(!error.isEmpty());
            QVERIFY(history.canUndoItemEdit(id));
            QCOMPARE(history.resolve(id).getNormalizedText(), QStringLiteral("second edited body"));
            QCOMPARE(readFile(path), beforeFailedUndo);
        }
#endif
        QVERIFY2(history.undoItemEdit(id, &error), qPrintable(error));
        QVERIFY(!history.canUndoItemEdit(id));
        restored = saver.loadFromFile(path);
        QCOMPARE(restored.getName(), original.getName());
        QCOMPARE(restored.getTime(), original.getTime());
        QCOMPARE(restored.getAlias(), laterAlias);
        QVERIFY(restored.isPinned());
        QCOMPARE(restored.getMimeData()->data(plainFormat), originalBytes);
        QCOMPARE(restored.getMimeData()->data(charsetFormat), originalBytes);

        QVERIFY2(history.updateItemText(id, QStringLiteral("third edited body"), &error), qPrintable(error));
        QMimeData externalMime;
        externalMime.setText(QStringLiteral("external disk content"));
        ClipboardItem external(original.getIcon(), &externalMime);
        external.setName(id);
        external.setTime(original.getTime());
        external.setAlias(laterAlias);
        external.setPinned(true);
        QVERIFY(saver.saveToFile(external, path));
        const QByteArray externalFileBytes = readFile(path);
        QVERIFY(!externalFileBytes.isEmpty());
        QVERIFY(!history.undoItemEdit(id, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(readFile(path), externalFileBytes);
        QCOMPARE(saver.loadFromFile(path).getNormalizedText(), QStringLiteral("external disk content"));

        const QList<QPair<QString, QByteArray>> whitespaceBodies{
            {QStringLiteral("undo-whitespace"), QByteArray("  undo whitespace body\r\n")},
            {QStringLiteral("undo-link"), QByteArray(" https://example.com/undo-link \r\n")}
        };
        for (const auto &entry : whitespaceBodies) {
            QMimeData whitespaceMime;
            whitespaceMime.setData(charsetFormat, entry.second);
            ClipboardItem whitespaceOriginal(QPixmap(), &whitespaceMime);
            whitespaceOriginal.setName(entry.first);
            const QString whitespacePath = history.service()->filePathForName(entry.first);
            QVERIFY(saver.saveToFile(whitespaceOriginal, whitespacePath));
            QVERIFY(history.appendLoaded(saver.loadFromFileLight(whitespacePath)));
            const QString editedText = QString::fromUtf8(entry.second).trimmed();
            QVERIFY2(history.updateItemText(entry.first, editedText, &error), qPrintable(error));
            QCOMPARE(history.resolve(entry.first).fingerprint(), whitespaceOriginal.fingerprint());
            QVERIFY(history.canUndoItemEdit(entry.first));
            QCOMPARE(history.itemEditDetails(entry.first).value("text").toString(), editedText);
            QCOMPARE(history.resolve(entry.first).getMimeData()->formats(), QStringList{plainFormat});
            QCOMPARE(history.resolve(entry.first).getMimeData()->data(plainFormat), editedText.toUtf8());
            QVERIFY2(history.undoItemEdit(entry.first, &error), qPrintable(error));
            QVERIFY(!history.canUndoItemEdit(entry.first));
            QCOMPARE(history.itemEditDetails(entry.first).value("text").toString(), QString::fromUtf8(entry.second));
            QCOMPARE(history.resolve(entry.first).getMimeData()->formats(), QStringList{charsetFormat});
            QCOMPARE(history.resolve(entry.first).getMimeData()->data(charsetFormat), entry.second);
            const auto whitespaceRestored = saver.loadFromFile(whitespacePath);
            QCOMPARE(whitespaceRestored.getMimeData()->formats(), QStringList{charsetFormat});
            QCOMPARE(whitespaceRestored.getMimeData()->data(charsetFormat), entry.second);
        }

        const QString whitespaceId = QStringLiteral("undo-whitespace");
        const QString guardedBody = QStringLiteral("model whitespace guard");
        QVERIFY2(history.updateItemText(whitespaceId, guardedBody, &error), qPrintable(error));
        QVERIFY(history.canUndoItemEdit(whitespaceId));
        const QString guardedPath = history.service()->filePathForName(whitespaceId);
        const QByteArray guardedFileBytes = readFile(guardedPath);
        QVERIFY(!guardedFileBytes.isEmpty());
        auto modelChanged = history.resolve(whitespaceId);
        modelChanged.ensureMimeDataLoaded();
        const QByteArray modelChangedBytes = QByteArray("  ") + guardedBody.toUtf8() + QByteArray("\r\n");
        modelChanged.setMimeFormat(plainFormat, modelChangedBytes);
        QVERIFY(history.model()->updateItem(history.model()->rowForName(whitespaceId), modelChanged, true));
        QVERIFY(!history.canUndoItemEdit(whitespaceId));
        QVERIFY(!history.undoItemEdit(whitespaceId, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(history.resolve(whitespaceId).getMimeData()->data(plainFormat), modelChangedBytes);
        QCOMPARE(readFile(guardedPath), guardedFileBytes);
        QCOMPARE(saver.loadFromFile(guardedPath).getMimeData()->data(plainFormat), guardedBody.toUtf8());
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickLinkMenuPublishesDerivedTextAndKeepsSource() {
#ifdef Q_OS_WIN
        class Monitor final : public ClipboardMonitor {
        public:
            void primeCurrentClipboard() override {}
            void disconnectMonitor() override {}
            void connectMonitor() override {}
            void setSelfPasteGuardFromMimeData(const QMimeData *) override {}
        };
        class Publisher final : public ClipboardPasteController::PublicationBackend {
        public:
            bool allowed = true;
            bool confirm = false;
            quint32 sequence = 1;
            std::unique_ptr<QMimeData> payload;
            bool enabled() const override { return allowed; }
            WId foreground() const override { return WId(111); }
            WindowsPasteSession::Target identify(WId window) const override {
                return {quintptr(window), 71U, 8U};
            }
            quint32 clipboardSequence() const override { return sequence; }
            bool escapePressed() const override { return false; }
            bool publish(QMimeData *data) override {
                payload.reset(data);
                if (!confirm) {
                    payload.reset();
                    return false;
                }
                ++sequence;
                return true;
            }
        };
        const auto readFile = [](const QString &path) {
            QFile file(path);
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
        };
        const QString token = QUuid::createUuid().toString(QUuid::Id128);
        ClipboardBoardSession history(QStringLiteral("P10g-history-") + token);
        ClipboardBoardSession favorites(QStringLiteral("P10g-favorites-") + token);
        const QString itemId = QStringLiteral("same-link-id");
        const QString businessValue(66000, QLatin1Char('x'));
        const QString address = QStringLiteral("https://example.test/a(b)?utm_source=p10g&share_token=")
            + businessValue + QStringLiteral("&q=%28x%29#片段");
        const QString encodedTail = QStringLiteral("?utm_source=p10g&share_token=") + businessValue
            + QStringLiteral("&q=%28x%29#%E7%89%87%E6%AE%B5");
        const QString clean = QStringLiteral("https://example.test/a(b)?share_token=") + businessValue
            + QStringLiteral("&q=%28x%29#%E7%89%87%E6%AE%B5");
        const QString markdown = QStringLiteral("[A\\[B\\]\\\\C](https://example.test/a%28b%29")
            + encodedTail + QLatin1Char(')');
        LocalSaver saver;
        QStringList paths;
        QList<QByteArray> originalFiles;
        const QList<ClipboardBoardSession *> boards{&history, &favorites};
        for (int index = 0; index < boards.size(); ++index) {
            QMimeData mime;
            mime.setUrls({QUrl(index == 0 ? QStringLiteral("https://other.example.test/original") : address)});
            mime.setData(QStringLiteral("application/x-p10g-original"), QByteArrayLiteral("preserved"));
            ClipboardItem item(QPixmap(), &mime);
            item.setName(itemId);
            item.setTitle(index == 0 ? QStringLiteral("Other title") : QStringLiteral("A[B]\\C"));
            QCOMPARE(item.getContentType(), Link);
            const QString path = boards.at(index)->service()->filePathForName(itemId);
            QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
            QVERIFY(saver.saveToFile(item, path));
            QVERIFY(boards.at(index)->appendLoaded(saver.loadFromFileLight(path)));
            paths.append(path);
            originalFiles.append(readFile(path));
        }
        auto backend = std::make_unique<Publisher>();
        auto *publisher = backend.get();
        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}}, &history,
            &favorites, std::make_unique<Monitor>(), nullptr, std::move(backend));
        QTemporaryDir metadata;
        QVERIFY(metadata.isValid());
        QuickPanelHost host(&application, nullptr, metadata.filePath(QStringLiteral("pinboards.json")));
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        auto *settings = MPasteSettings::getInst();
        const bool wasAutoPaste = settings->isAutoPaste();
        const auto restoreSettings = qScopeGuard([&] { settings->setAutoPaste(wasAutoPaste); });
        settings->setAutoPaste(false);
        host.setGlobalSearchEnabled(true);
        host.setSearch(QStringLiteral("example.test"));
        host.showPanel();
        QTRY_COMPARE(host.displayModel()->rowCount(), 2);
        int sourceRow = -1;
        for (int row = 0; row < host.displayModel()->rowCount(); ++row)
            if (host.resultBoardId(row) == QStringLiteral("favorites")) sourceRow = row;
        QVERIFY(sourceRow >= 0);
        auto *cards = visualItem(host.window()->contentItem(), QStringLiteral("clipList"));
        QVERIFY(cards && cards->setProperty("currentIndex", sourceRow));
        QQuickItem *card = nullptr;
        QTRY_VERIFY((card = cards->property("currentItem").value<QQuickItem *>()));
        clickQuickItem(host.window(), card, Qt::RightButton);
        auto *menu = host.window()->findChild<QObject *>("itemContextMenu");
        QVERIFY(menu);
        QTRY_VERIFY(menu->property("opened").toBool());
        QCOMPARE(menu->property("sourceBoardId").toString(), QStringLiteral("favorites"));
        const QStringList actions{QStringLiteral("copyCleanLinkMenuItem"),
            QStringLiteral("copyLinkMarkdownMenuItem"), QStringLiteral("copyLinkTitleMenuItem"),
            QStringLiteral("pasteLinkMarkdownMenuItem")};
        const QStringList expected{clean, markdown, QStringLiteral("A[B]\\C"), markdown};
        for (int index = 0; index < actions.size(); ++index) {
            if (!host.window()->isVisible()) host.showPanel();
            QVERIFY(menu->setProperty("sourceBoardId", QStringLiteral("favorites")));
            QVERIFY(menu->setProperty("itemId", itemId));
            QVERIFY(menu->setProperty("contentType", int(Link)));
            QVERIFY(QMetaObject::invokeMethod(menu, "refreshLinkActions", Qt::DirectConnection));
            if (!menu->property("opened").toBool())
                QVERIFY(QMetaObject::invokeMethod(menu, "open", Qt::DirectConnection));
            QTRY_VERIFY(menu->property("opened").toBool());
            auto *action = host.window()->findChild<QQuickItem *>(actions.at(index));
            QVERIFY(action && action->isVisible() && action->isEnabled());
            publisher->confirm = false;
            QVERIFY(QMetaObject::invokeMethod(action, "triggered", Qt::DirectConnection));
            QVERIFY(QMetaObject::invokeMethod(menu, "close", Qt::DirectConnection));
            QTRY_VERIFY(host.property("linkActionPending").toBool());
            QVERIFY(host.window()->isVisible());
            publisher->confirm = true;
            QTRY_VERIFY(!host.property("linkActionPending").toBool());
            QVERIFY(!host.window()->isVisible());
            QVERIFY(publisher->payload);
            QCOMPARE(publisher->payload->text(), expected.at(index));
            QVERIFY(!publisher->payload->hasUrls() && !publisher->payload->hasHtml());
            QVERIFY(!publisher->payload->hasFormat(QStringLiteral("application/x-p10g-original")));
        }
        host.showPanel();
        QSignalSpy failed(&application, &ClipboardApplication::publicationFailed);
        publisher->allowed = false;
        QVERIFY(host.performItemLinkAction(QStringLiteral("favorites"), itemId, QStringLiteral("copyTitle")));
        QTRY_COMPARE(failed.count(), 1);
        QVERIFY(host.window()->isVisible());
        QVERIFY(!host.property("linkActionPending").toBool());
        QVERIFY(!host.status().isEmpty());
        publisher->allowed = true;
        publisher->confirm = false;
        QVERIFY(host.performItemLinkAction(QStringLiteral("favorites"), itemId, QStringLiteral("copyTitle")));
        QVERIFY(host.property("linkActionPending").toBool());
        host.setSearch(QStringLiteral("Other"));
        QVERIFY(!host.property("linkActionPending").toBool());
        QVERIFY(host.performItemLinkAction(QStringLiteral("favorites"), itemId, QStringLiteral("copyTitle")));
        QCoreApplication::processEvents();
        QVERIFY(host.property("linkActionPending").toBool());
        publisher->confirm = true;
        QTRY_VERIFY(!host.property("linkActionPending").toBool());
        QVERIFY(!host.window()->isVisible());
        QCOMPARE(publisher->payload->text(), QStringLiteral("A[B]\\C"));
        QVERIFY(host.openBoardExpandedPreview("favorites", itemId));
        QCOMPARE(host.expandedPreview().value("linkDomain").toString(), QString("example.test"));
        QMimeData multipleUrls;
        multipleUrls.setUrls({QUrl("https://one.example.test"), QUrl("https://two.example.test")});
        ClipboardItem multiple(QPixmap(), &multipleUrls);
        multiple.setName("multiple-link-preview");
        QCOMPARE(multiple.getContentType(), Link);
        QVERIFY(history.appendLoaded(multiple));
        QVERIFY(host.openBoardExpandedPreview("history", multiple.getName()));
        QVERIFY(!host.expandedPreview().contains("linkUrl"));
        QVERIFY(host.expandedPreview().value("body").toString().contains("two.example.test"));
        for (int index = 0; index < paths.size(); ++index) {
            const auto original = saver.loadFromRawData(originalFiles.at(index));
            const auto current = saver.loadFromFile(paths.at(index));
            QCOMPARE(current.getName(), original.getName());
            QCOMPARE(current.getTitle(), original.getTitle());
            QCOMPARE(current.fingerprint(), original.fingerprint());
            QCOMPARE(current.getMimeData()->formats(), original.getMimeData()->formats());
            for (const auto &format : original.getMimeData()->formats())
                QCOMPARE(current.getMimeData()->data(format), original.getMimeData()->data(format));
        }
#else
        QSKIP("Uses the Windows controller's in-memory publication boundary.");
#endif
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickColorEditorKeepsSourceAlphaAndExactMimeUndo() {
        const auto readFile = [](const QString &path) {
            QFile file(path);
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
        };
        const QString token = QUuid::createUuid().toString(QUuid::Id128);
        ClipboardBoardSession history(QStringLiteral("P10f-text-") + token);
        ClipboardBoardSession favorites(QStringLiteral("P10f-native-") + token);
        const QString id = QStringLiteral("same-color-id");
        const QStringList boardIds{QStringLiteral("history"), QStringLiteral("favorites")};
        const QList<ClipboardBoardSession *> boards{&history, &favorites};
        const QList<QColor> originalColors{QColor(QStringLiteral("#123456")), QColor(36, 104, 172, 128)};
        auto *textMime = new QMimeData;
        const QByteArray originalText("  #123456\r\n");
        textMime->setData(QStringLiteral("text/plain"), originalText);
        textMime->setData(QStringLiteral("text/plain;charset=utf-8"), originalText);
        auto *nativeMime = new QMimeData;
        nativeMime->setColorData(originalColors.at(1));
        nativeMime->setData(QStringLiteral("application/x-p10f-private"), QByteArray::fromHex("000102ff636f6c6f72"));
        ClipboardItem textOriginal;
        textOriginal.setMimeData(textMime);
        ClipboardItem nativeOriginal;
        nativeOriginal.setMimeData(nativeMime);
        QList<ClipboardItem> originals{textOriginal, nativeOriginal};
        QList<QMap<QString, QByteArray>> originalPayloads;
        QStringList paths;
        LocalSaver saver;
        for (int source = 0; source < boards.size(); ++source) {
            auto &original = originals[source];
            original.setName(id);
            original.setTime(QDateTime::fromString(QStringLiteral("2026-12-05T10:00:00Z"), Qt::ISODate));
            original.setAlias(QStringLiteral("原色 %1").arg(source));
            original.setSourceApp(QStringLiteral("P10f synthetic source %1").arg(source));
            QCOMPARE(original.getContentType(), Color);
            const QString path = boards.at(source)->service()->filePathForName(id);
            QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
            QVERIFY(saver.saveToFile(original, path));
            auto light = saver.loadFromFileLight(path);
            QVERIFY(!light.isMimeDataLoaded());
            QCOMPARE(light.getColor(), originalColors.at(source));
            QVERIFY(!light.isMimeDataLoaded());
            QVERIFY(boards.at(source)->appendLoaded(light));
            QMap<QString, QByteArray> payloads;
            for (const QString &format : original.getMimeData()->formats())
                payloads.insert(format, original.getMimeData()->data(format));
            originalPayloads.append(payloads);
            paths.append(path);
        }
        for (auto *board : boards) {
            board->service()->startAsyncLoad(1, 0);
        }
        for (auto *board : boards) {
            QTRY_VERIFY(board->service()->isIndexReady());
        }

        QTemporaryDir metadata;
        QVERIFY(metadata.isValid());
        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}}, &history, &favorites);
        QuickPanelHost host(&application, nullptr, metadata.filePath(QStringLiteral("pinboards.json")));
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        host.selectBoard(QStringLiteral("history"));
        host.showPanel();
        QTRY_VERIFY(host.window()->isVisible());
        auto *menu = host.window()->findChild<QObject *>("itemContextMenu");
        auto *editAction = host.window()->findChild<QQuickItem *>("editItemColorMenuItem");
        auto *undoAction = host.window()->findChild<QObject *>("undoItemEditMenuItem");
        auto *editor = host.window()->findChild<QObject *>("colorEditorDialog");
        auto *hex = host.window()->findChild<QQuickItem *>("colorEditorHexField");
        auto *alpha = host.window()->findChild<QQuickItem *>("colorEditorAlphaField");
        auto *swatch = host.window()->findChild<QQuickItem *>("colorEditorSwatch");
        auto *cancel = host.window()->findChild<QObject *>("cancelColorEditorButton");
        auto *save = host.window()->findChild<QObject *>("saveColorEditorButton");
        QVERIFY(menu && editAction && undoAction && editor && hex && alpha && swatch && cancel && save);
        const auto openFromMenu = [&](const QString &boardId) {
            return menu->setProperty("sourceBoardId", boardId)
                && menu->setProperty("itemId", id)
                && menu->setProperty("contentType", int(Color))
                && QMetaObject::invokeMethod(editAction, "triggered", Qt::DirectConnection)
                && QMetaObject::invokeMethod(menu, "close", Qt::DirectConnection);
        };
        auto *cards = visualItem(host.window()->contentItem(), QStringLiteral("clipList"));
        QVERIFY(cards);
        QVERIFY(cards->setProperty("currentIndex", 0));
        QQuickItem *card = nullptr;
        QTRY_VERIFY((card = cards->property("currentItem").value<QQuickItem *>()));
        clickQuickItem(host.window(), card, Qt::RightButton);
        QTRY_VERIFY(menu->property("opened").toBool());
        QCOMPARE(menu->property("contentType").toInt(), int(Color));
        QVERIFY(editAction->isVisible() && editAction->isEnabled());

        for (int source = 0; source < boards.size(); ++source) {
            auto &board = *boards.at(source);
            const QString boardId = boardIds.at(source);
            const QString path = paths.at(source);
            const auto &original = originals.at(source);
            const QByteArray beforeEdit = readFile(path);
            QVERIFY(!beforeEdit.isEmpty());
            QVERIFY(openFromMenu(boardId));
            QTRY_VERIFY(editor->property("opened").toBool());
            QCOMPARE(editor->property("sourceBoardId").toString(), boardId);
            QCOMPARE(editor->property("itemId").toString(), id);
            QCOMPARE(editor->property("nativeColor").toBool(), source == 1);
            QCOMPARE(editor->property("editRevision").toString().size(), 64);
            QCOMPARE(hex->property("text").toString().toLower(), originalColors.at(source).name(QColor::HexRgb));
            QCOMPARE(alpha->property("text").toString().toInt(), originalColors.at(source).alpha());
            QCOMPARE(swatch->property("color").value<QColor>(), originalColors.at(source));
            QVERIFY(hex->setProperty("text", QStringLiteral("#112233")));
            QVERIFY(QMetaObject::invokeMethod(cancel, "clicked", Qt::DirectConnection));
            QTRY_VERIFY(editor->property("sourceBoardId").toString().isEmpty());
            QCOMPARE(readFile(path), beforeEdit);
            QVERIFY(!board.canUndoItemEdit(id));

            QVERIFY(openFromMenu(boardId));
            QTRY_VERIFY(editor->property("opened").toBool());
            QVERIFY(hex->setProperty("text", originalColors.at(source).name(QColor::HexRgb).mid(1)));
            QVERIFY(QMetaObject::invokeMethod(editor, "submit", Qt::DirectConnection));
            QTRY_VERIFY(editor->property("sourceBoardId").toString().isEmpty());
            QCOMPARE(readFile(path), beforeEdit);
            QVERIFY(!board.canUndoItemEdit(id));

            QVERIFY(openFromMenu(boardId));
            QTRY_VERIFY(editor->property("opened").toBool());
            QVERIFY(hex->setProperty("text", QStringLiteral("invalid")));
            QVERIFY(!save->property("enabled").toBool());
            QVERIFY(QMetaObject::invokeMethod(editor, "submit", Qt::DirectConnection));
            QVERIFY(editor->property("visible").toBool());
            QCOMPARE(readFile(path), beforeEdit);
            const QString changedRgb = source == 0 ? QStringLiteral("a1b2c3") : QStringLiteral("#abcdef");
            const QColor changedColor = source == 0 ? QColor(QStringLiteral("#A1B2C3")) : QColor(171, 205, 239, 64);
            QVERIFY(hex->setProperty("text", changedRgb));
            if (source == 1) {
                QVERIFY(alpha->setProperty("text", QStringLiteral("256")));
                QVERIFY(!save->property("enabled").toBool());
                QVERIFY(QMetaObject::invokeMethod(editor, "submit", Qt::DirectConnection));
                QCOMPARE(readFile(path), beforeEdit);
                QVERIFY(!host.editItemColor(boardId, id, changedRgb, 1.5,
                    editor->property("editRevision").toString()));
                QCOMPARE(readFile(path), beforeEdit);
                QVERIFY(alpha->setProperty("text", QStringLiteral("64")));
            } else {
                hex->forceActiveFocus();
                QInputMethodEvent composing(QStringLiteral("颜"), {});
                QCoreApplication::sendEvent(hex, &composing);
                QVERIFY(hex->property("inputMethodComposing").toBool());
                QVERIFY(!save->property("enabled").toBool());
                QVERIFY(QMetaObject::invokeMethod(editor, "submit", Qt::DirectConnection));
                QCOMPARE(readFile(path), beforeEdit);
                QInputMethodEvent clearComposition;
                QCoreApplication::sendEvent(hex, &clearComposition);
                QTRY_VERIFY(!hex->property("inputMethodComposing").toBool());
            }
            QVERIFY(save->property("enabled").toBool());
            QCOMPARE(swatch->property("color").value<QColor>(), changedColor);
            const QString laterAlias = QStringLiteral("打开颜色草稿后改名 %1").arg(source);
            QVERIFY2(board.renameItem(id, laterAlias, &error), qPrintable(error));
            const int row = board.model()->rowForName(id);
            QVERIFY(row >= 0);
            QVERIFY(ClipboardBoardActionService::applyPinnedState(board.model(), board.service(), row, 0, true));
            const QString otherPath = paths.at(1 - source);
            const QByteArray otherFileBefore = readFile(otherPath);
            host.selectBoard(boardIds.at(1 - source));
            QCOMPARE(editor->property("sourceBoardId").toString(), boardId);
            QVERIFY(QMetaObject::invokeMethod(editor, "submit", Qt::DirectConnection));
            QTRY_VERIFY(editor->property("sourceBoardId").toString().isEmpty());
            QCOMPARE(readFile(otherPath), otherFileBefore);
            QVERIFY2(board.canUndoItemEdit(id), qPrintable(host.status()));

            auto edited = saver.loadFromFileLight(path);
            QVERIFY(!edited.isMimeDataLoaded());
            QCOMPARE(edited.getColor(), changedColor);
            QVERIFY(!edited.isMimeDataLoaded());
            QVERIFY(LocalSaver::loadMimeSection(path, edited.mimeDataFileOffset(), edited, false, true));
            QCOMPARE(edited.getName(), original.getName());
            QCOMPARE(edited.getTime(), original.getTime());
            QCOMPARE(edited.getSourceApp(), original.getSourceApp());
            QCOMPARE(edited.getAlias(), laterAlias);
            QVERIFY(edited.isPinned());
            QCOMPARE(edited.getMimeData()->hasColor(), source == 1);
            if (source == 0) {
                QCOMPARE(edited.getMimeData()->formats(), QStringList{QStringLiteral("text/plain")});
                QCOMPARE(edited.getMimeData()->text(), changedColor.name(QColor::HexRgb).toUpper());
            } else {
                QCOMPARE(qvariant_cast<QColor>(edited.getMimeData()->colorData()), changedColor);
                QCOMPARE(edited.getMimeData()->text(), changedColor.name(QColor::HexArgb).toUpper());
                QVERIFY(!edited.getMimeData()->hasFormat(QStringLiteral("application/x-p10f-private")));
            }
            const std::unique_ptr<QMimeData> exported(ClipboardExportService::buildMimeData(board.resolve(id)));
            QVERIFY(exported);
            QCOMPARE(exported->hasColor(), source == 1);
            QCOMPARE(exported->text(), edited.getMimeData()->text());
            if (source == 1) QCOMPARE(qvariant_cast<QColor>(exported->colorData()), changedColor);
            host.selectBoard(boardId);
            QTRY_COMPARE(host.displayModel()->rowCount(), 1);
            QCOMPARE(host.displayModel()->index(0, 0).data(ClipboardQuickModel::ColorRole).value<QColor>(), changedColor);
            host.setSearch(changedColor.name(QColor::HexRgb).mid(1));
            QTRY_COMPARE(host.displayModel()->rowCount(), 1);
            host.setSearch(QString());

            const QByteArray beforeNoOp = readFile(path);
            QVERIFY(openFromMenu(boardId));
            QTRY_VERIFY(editor->property("opened").toBool());
            QVERIFY(QMetaObject::invokeMethod(editor, "submit", Qt::DirectConnection));
            QTRY_VERIFY(editor->property("sourceBoardId").toString().isEmpty());
            QCOMPARE(readFile(path), beforeNoOp);
            QVERIFY(board.canUndoItemEdit(id));
            QVERIFY(QMetaObject::invokeMethod(menu, "refreshEditUndo", Qt::DirectConnection));
            QVERIFY(undoAction->property("enabled").toBool());
            QVERIFY(QMetaObject::invokeMethod(undoAction, "triggered", Qt::DirectConnection));
            QTRY_VERIFY(!board.canUndoItemEdit(id));
            auto restored = saver.loadFromFileLight(path);
            QVERIFY(!restored.isMimeDataLoaded());
            QCOMPARE(restored.getColor(), originalColors.at(source));
            QVERIFY(!restored.isMimeDataLoaded());
            QVERIFY(LocalSaver::loadMimeSection(path, restored.mimeDataFileOffset(), restored, false, true));
            QStringList restoredFormats = restored.getMimeData()->formats();
            restoredFormats.sort();
            QCOMPARE(restoredFormats, originalPayloads.at(source).keys());
            const auto restoredModel = board.resolve(id);
            for (auto payload = originalPayloads.at(source).cbegin(); payload != originalPayloads.at(source).cend(); ++payload) {
                QCOMPARE(restored.getMimeData()->data(payload.key()), payload.value());
                QCOMPARE(restoredModel.getMimeData()->data(payload.key()), payload.value());
            }
            QCOMPARE(restored.getName(), original.getName());
            QCOMPARE(restored.getTime(), original.getTime());
            QCOMPARE(restored.getSourceApp(), original.getSourceApp());
            QCOMPARE(restored.getAlias(), laterAlias);
            QVERIFY(restored.isPinned());
        }

        QVERIFY(openFromMenu(QStringLiteral("favorites")));
        QTRY_VERIFY(editor->property("opened").toBool());
        auto *externalMime = new QMimeData;
        externalMime->setColorData(QColor(36, 104, 172, 129));
        externalMime->setData(QStringLiteral("application/x-p10f-private"), originalPayloads.at(1).value(
            QStringLiteral("application/x-p10f-private")));
        ClipboardItem external;
        external.setMimeData(externalMime);
        external.setName(id);
        external.setTime(originals.at(1).getTime());
        external.setSourceApp(originals.at(1).getSourceApp());
        external.setAlias(favorites.resolve(id).getAlias());
        external.setPinned(true);
        QVERIFY(saver.saveToFile(external, paths.at(1)));
        const QByteArray externalBytes = readFile(paths.at(1));
        QVERIFY(hex->setProperty("text", QStringLiteral("#334455")));
        QVERIFY(QMetaObject::invokeMethod(editor, "submit", Qt::DirectConnection));
        QVERIFY(editor->property("visible").toBool());
        QVERIFY(!editor->property("errorText").toString().isEmpty());
        QCOMPARE(hex->property("text").toString(), QStringLiteral("#334455"));
        QCOMPARE(readFile(paths.at(1)), externalBytes);
        QVERIFY(!favorites.canUndoItemEdit(id));
        auto changedAlpha = saver.loadFromFileLight(paths.at(1));
        QVERIFY(!changedAlpha.isMimeDataLoaded());
        QCOMPARE(changedAlpha.getColor(), QColor(36, 104, 172, 129));
        QVERIFY(!changedAlpha.isMimeDataLoaded());
        QVERIFY(QMetaObject::invokeMethod(cancel, "clicked", Qt::DirectConnection));
        QTRY_VERIFY(editor->property("sourceBoardId").toString().isEmpty());
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickImageTransformsKeepOriginalPixelsMetadataAndExactUndo() {
        const auto encodeImage = [](const QImage &image, const char *format) {
            QByteArray bytes;
            QBuffer buffer(&bytes);
            if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, format)) return QByteArray();
            return bytes;
        };
        const auto readFile = [](const QString &path) {
            QFile file(path);
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
        };
        const auto pixelsMatch = [](const QImage &actual, const QImage &expected) {
            if (actual.isNull() || actual.size() != expected.size()) return false;
            for (int y = 0; y < expected.height(); ++y) {
                for (int x = 0; x < expected.width(); ++x) {
                    if (actual.pixelColor(x, y) != expected.pixelColor(x, y)) return false;
                }
            }
            return true;
        };

        QImage originalPixels(5, 3, QImage::Format_ARGB32);
        for (int y = 0; y < originalPixels.height(); ++y) {
            for (int x = 0; x < originalPixels.width(); ++x) {
                const int pixel = y * originalPixels.width() + x;
                // These channels also survive QPixmap's premultiplied-alpha round trip exactly.
                originalPixels.setPixelColor(x, y, QColor(15 * (pixel + 1), 15 * (15 - pixel),
                    pixel % 2 ? 255 : 0, 17 * (pixel + 1)));
            }
        }
        const QByteArray originalPng = encodeImage(originalPixels, "PNG");
        const QByteArray originalJpeg = encodeImage(originalPixels, "JPEG");
        QVERIFY(!originalPng.isEmpty());
        QVERIFY(!originalJpeg.isEmpty());
        const QMap<QString, QByteArray> originalPayloads{
            {QStringLiteral("image/png"), originalPng},
            {QStringLiteral("image/jpeg"), originalJpeg},
            {QStringLiteral("application/x-p10e-private"), QByteArray::fromHex("000102ff504e470d0a")}
        };
        QStringList originalFormats = originalPayloads.keys();
        originalFormats.sort();
        QStringList transformedFormats{
            QStringLiteral("image/png"), QStringLiteral("application/x-qt-image"),
            QStringLiteral("application/x-qt-windows-mime;value=\"PNG\"")
        };
        transformedFormats.sort();

        const QString token = QUuid::createUuid().toString(QUuid::Id128);
        ClipboardBoardSession history(QStringLiteral("P10e-image-category-") + token);
        const QString id = QStringLiteral("image-transform-original");
        auto *originalMime = new QMimeData;
        for (auto payload = originalPayloads.cbegin(); payload != originalPayloads.cend(); ++payload)
            originalMime->setData(payload.key(), payload.value());
        ClipboardItem original;
        original.setMimeData(originalMime);
        original.setName(id);
        original.setTime(QDateTime::fromString(QStringLiteral("2026-12-05T08:00:00Z"), Qt::ISODate));
        original.setAlias(QStringLiteral("原始图片别名"));
        original.setSourceApp(QStringLiteral("P10e synthetic source"));
        QImage smallThumbnail(2, 1, QImage::Format_RGB32);
        smallThumbnail.fill(Qt::magenta);
        original.setThumbnail(QPixmap::fromImage(smallThumbnail));
        QCOMPARE(original.getContentType(), Image);
        const QString path = history.service()->filePathForName(id);
        QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
        LocalSaver saver;
        QVERIFY(saver.saveToFile(original, path));
        auto initial = saver.loadFromFileLight(path, true);
        QVERIFY(!initial.isMimeDataLoaded());
        // The saver rebuilds card thumbnails. Keep this deliberately tiny
        // presentation thumbnail in the lazy model to distinguish it from the source.
        initial.setThumbnail(QPixmap::fromImage(smallThumbnail));
        QCOMPARE(initial.thumbnail().size(), QSize(2, 1));
        QVERIFY(history.appendLoaded(initial));

        // A unique 5x3 image cannot produce a no-op, so use one symmetric pixel on the same board.
        const QString noOpId = QStringLiteral("image-transform-no-op");
        QImage noOpPixels(1, 1, QImage::Format_ARGB32);
        noOpPixels.fill(QColor(120, 60, 240, 255));
        auto *noOpMime = new QMimeData;
        noOpMime->setData(QStringLiteral("image/png"), encodeImage(noOpPixels, "PNG"));
        noOpMime->setData(QStringLiteral("application/x-p10e-private"), QByteArray("keep no-op bytes"));
        ClipboardItem noOpItem;
        noOpItem.setMimeData(noOpMime);
        noOpItem.setName(noOpId);
        noOpItem.setThumbnail(QPixmap::fromImage(noOpPixels));
        const QString noOpPath = history.service()->filePathForName(noOpId);
        QVERIFY(saver.saveToFile(noOpItem, noOpPath));
        QVERIFY(history.appendLoaded(saver.loadFromFileLight(noOpPath, true)));
        history.service()->startAsyncLoad(1, 0);
        QTRY_VERIFY(history.service()->isIndexReady());

        QTemporaryDir metadata;
        QVERIFY(metadata.isValid());
        ClipboardApplication application({{"history", &history}}, &history, nullptr);
        QuickPanelHost host(&application, nullptr, metadata.filePath(QStringLiteral("pinboards.json")));
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        host.selectBoard(QStringLiteral("history"));
        host.showPanel();
        QTRY_VERIFY(host.window()->isVisible());
        auto *menu = host.window()->findChild<QObject *>("itemContextMenu");
        auto *undoMenuItem = host.window()->findChild<QObject *>("undoItemEditMenuItem");
        QVERIFY(menu && undoMenuItem);
        QVERIFY(menu->setProperty("sourceBoardId", QStringLiteral("history")));
        QVERIFY(menu->setProperty("itemId", id));
        QVERIFY(menu->setProperty("contentType", int(Image)));
        QSignalSpy finished(&history, &ClipboardBoardSession::itemImageTransformFinished);
        QSignalSpy edited(&history, &ClipboardBoardSession::itemEdited);
        QVERIFY(finished.isValid());
        QVERIFY(edited.isValid());
        std::function<void()> changeWhileBusy;
        connect(&history, &ClipboardBoardSession::imageTransformBusyChanged, &history, [&] {
            if (!history.imageTransformBusy() || !changeWhileBusy) return;
            // Main.qml defers the request. Queue this before its worker starts, so it runs
            // after request acceptance and before the worker's GUI completion callback.
            QMetaObject::invokeMethod(&history, [change = changeWhileBusy] { change(); }, Qt::QueuedConnection);
        });

        const QStringList menuNames{
            QStringLiteral("rotateImageClockwiseMenuItem"),
            QStringLiteral("rotateImageCounterclockwiseMenuItem"),
            QStringLiteral("flipImageHorizontalMenuItem"),
            QStringLiteral("flipImageVerticalMenuItem")
        };
        for (int operation = 0; operation < menuNames.size(); ++operation) {
            QImage expected(operation < 2 ? originalPixels.size().transposed() : originalPixels.size(),
                QImage::Format_ARGB32);
            for (int y = 0; y < originalPixels.height(); ++y) {
                for (int x = 0; x < originalPixels.width(); ++x) {
                    QPoint target;
                    switch (operation) {
                    case 0: target = QPoint(originalPixels.height() - 1 - y, x); break;
                    case 1: target = QPoint(y, originalPixels.width() - 1 - x); break;
                    case 2: target = QPoint(originalPixels.width() - 1 - x, y); break;
                    case 3: target = QPoint(x, originalPixels.height() - 1 - y); break;
                    }
                    expected.setPixelColor(target, originalPixels.pixelColor(x, y));
                }
            }
            const QString laterAlias = QStringLiteral("处理期间的新别名 %1").arg(operation);
            const bool laterPinned = !history.resolve(id).isPinned();
            bool busyObserved = false;
            bool renamed = false;
            bool pinned = false;
            QString metadataError;
            changeWhileBusy = [&] {
                busyObserved = history.imageTransformBusy()
                    && host.boardItemImageTransformBusy(QStringLiteral("history"));
                renamed = history.renameItem(id, laterAlias, &metadataError);
                const int row = history.model()->rowForName(id);
                pinned = ClipboardBoardActionService::applyPinnedState(
                    history.model(), history.service(), row, 0, laterPinned);
            };
            finished.clear();
            auto *operationMenuItem = host.window()->findChild<QObject *>(menuNames.at(operation));
            QVERIFY(operationMenuItem);
            QVERIFY(QMetaObject::invokeMethod(menu, "refreshImageTransformState", Qt::DirectConnection));
            QVERIFY(operationMenuItem->property("enabled").toBool());
            QVERIFY(QMetaObject::invokeMethod(operationMenuItem, "triggered", Qt::DirectConnection));
            QTRY_COMPARE(finished.count(), 1);
            changeWhileBusy = {};
            QCOMPARE(finished.at(0).at(0).toString(), id);
            QVERIFY2(finished.at(0).at(1).toBool(), qPrintable(finished.at(0).at(2).toString()));
            QVERIFY(finished.at(0).at(2).toString().isEmpty());
            QVERIFY(busyObserved);
            QVERIFY2(renamed, qPrintable(metadataError));
            QVERIFY(pinned);
            QVERIFY(!history.imageTransformBusy());
            QVERIFY(!host.boardItemImageTransformBusy(QStringLiteral("history")));
            QVERIFY(history.canUndoItemEdit(id));

            auto transformed = saver.loadFromFileLight(path, true);
            QVERIFY(LocalSaver::loadMimeSection(path, transformed.mimeDataFileOffset(), transformed, false, true));
            QCOMPARE(transformed.getName(), original.getName());
            QCOMPARE(transformed.getTime(), original.getTime());
            QCOMPARE(transformed.getSourceApp(), original.getSourceApp());
            QCOMPARE(transformed.getAlias(), laterAlias);
            QCOMPARE(transformed.isPinned(), laterPinned);
            QStringList diskFormats = transformed.getMimeData()->formats();
            diskFormats.sort();
            QCOMPARE(diskFormats, transformedFormats);
            const QByteArray transformedPng = transformed.getMimeData()->data(QStringLiteral("image/png"));
            QVERIFY(!transformedPng.isEmpty());
            for (const QString &format : transformedFormats)
                QCOMPARE(transformed.getMimeData()->data(format), transformedPng);
            const QImage savedPixels = QImage::fromData(transformedPng, "PNG");
            QCOMPARE(savedPixels.size(), expected.size());
            QVERIFY(pixelsMatch(savedPixels, expected));
            const auto modelItem = history.resolve(id);
            QCOMPARE(modelItem.getName(), original.getName());
            QCOMPARE(modelItem.getTime(), original.getTime());
            QCOMPARE(modelItem.getSourceApp(), original.getSourceApp());
            QCOMPARE(modelItem.getAlias(), laterAlias);
            QCOMPARE(modelItem.isPinned(), laterPinned);
            const std::unique_ptr<QMimeData> exported(ClipboardExportService::buildMimeData(modelItem));
            QVERIFY(exported);
            const QImage exportedPixels = QImage::fromData(exported->data(QStringLiteral("image/png")), "PNG");
            QCOMPARE(exportedPixels.size(), expected.size());
            QVERIFY(pixelsMatch(exportedPixels, expected));

            if (operation == menuNames.size() - 1) {
                const QByteArray beforeNoOp = readFile(noOpPath);
                QVERIFY(!beforeNoOp.isEmpty());
                finished.clear();
                edited.clear();
                QVERIFY(menu->setProperty("itemId", noOpId));
                QVERIFY(QMetaObject::invokeMethod(menu, "refreshImageTransformState", Qt::DirectConnection));
                auto *flip = host.window()->findChild<QObject *>("flipImageHorizontalMenuItem");
                QVERIFY(flip && flip->property("enabled").toBool());
                QVERIFY(QMetaObject::invokeMethod(flip, "triggered", Qt::DirectConnection));
                QTRY_COMPARE(finished.count(), 1);
                QCOMPARE(finished.at(0).at(0).toString(), noOpId);
                QVERIFY2(finished.at(0).at(1).toBool(), qPrintable(finished.at(0).at(2).toString()));
                QCOMPARE(edited.count(), 0);
                QCOMPARE(readFile(noOpPath), beforeNoOp);
                QVERIFY(!history.imageTransformBusy());
                QVERIFY(!history.canUndoItemEdit(noOpId));
                QVERIFY(history.canUndoItemEdit(id));
                QVERIFY(menu->setProperty("itemId", id));
            }

            QVERIFY(QMetaObject::invokeMethod(menu, "refreshImageTransformState", Qt::DirectConnection));
            QVERIFY(undoMenuItem->property("enabled").toBool());
            QVERIFY(QMetaObject::invokeMethod(undoMenuItem, "triggered", Qt::DirectConnection));
            QTRY_VERIFY(!history.canUndoItemEdit(id));
            auto restored = saver.loadFromFileLight(path, true);
            QVERIFY(LocalSaver::loadMimeSection(path, restored.mimeDataFileOffset(), restored, false, true));
            QStringList restoredFormats = restored.getMimeData()->formats();
            restoredFormats.sort();
            QCOMPARE(restoredFormats, originalFormats);
            const auto restoredModel = history.resolve(id);
            QStringList restoredModelFormats = restoredModel.getMimeData()->formats();
            restoredModelFormats.sort();
            QCOMPARE(restoredModelFormats, originalFormats);
            for (auto payload = originalPayloads.cbegin(); payload != originalPayloads.cend(); ++payload) {
                QCOMPARE(restored.getMimeData()->data(payload.key()), payload.value());
                QCOMPARE(restoredModel.getMimeData()->data(payload.key()), payload.value());
            }
            QCOMPARE(restored.getName(), original.getName());
            QCOMPARE(restored.getTime(), original.getTime());
            QCOMPARE(restored.getSourceApp(), original.getSourceApp());
            QCOMPARE(restored.getAlias(), laterAlias);
            QCOMPARE(restored.isPinned(), laterPinned);
            QVERIFY(pixelsMatch(QImage::fromData(restored.getMimeData()->data(QStringLiteral("image/png")), "PNG"),
                originalPixels));
        }

        QImage externalPixels = originalPixels;
        externalPixels.setPixelColor(4, 2, QColor(15, 30, 45, 255));
        const QByteArray externalPng = encodeImage(externalPixels, "PNG");
        QVERIFY(!externalPng.isEmpty());
        bool externalSaved = false;
        QByteArray externalFileBytes;
        changeWhileBusy = [&] {
            ClipboardItem external = original;
            const auto latest = history.resolve(id);
            external.setAlias(latest.getAlias());
            external.setPinned(latest.isPinned());
            external.setMimeFormat(QStringLiteral("image/png"), externalPng);
            externalSaved = saver.saveToFile(external, path);
            externalFileBytes = readFile(path);
        };
        finished.clear();
        edited.clear();
        QVERIFY(QMetaObject::invokeMethod(menu, "refreshImageTransformState", Qt::DirectConnection));
        auto *rotate = host.window()->findChild<QObject *>("rotateImageClockwiseMenuItem");
        QVERIFY(rotate && rotate->property("enabled").toBool());
        QVERIFY(QMetaObject::invokeMethod(rotate, "triggered", Qt::DirectConnection));
        QTRY_COMPARE(finished.count(), 1);
        changeWhileBusy = {};
        QVERIFY(externalSaved);
        QVERIFY(!externalFileBytes.isEmpty());
        QCOMPARE(finished.at(0).at(0).toString(), id);
        QVERIFY(!finished.at(0).at(1).toBool());
        QVERIFY(!finished.at(0).at(2).toString().isEmpty());
        QVERIFY(!history.imageTransformBusy());
        QVERIFY(!host.boardItemImageTransformBusy(QStringLiteral("history")));
        QCOMPARE(edited.count(), 0);
        QCOMPARE(readFile(path), externalFileBytes);
        QCOMPARE(history.resolve(id).getMimeData()->data(QStringLiteral("image/png")), originalPng);
        auto external = saver.loadFromFileLight(path);
        QVERIFY(LocalSaver::loadMimeSection(path, external.mimeDataFileOffset(), external, false, true));
        QCOMPARE(external.getMimeData()->data(QStringLiteral("image/png")), externalPng);
        QVERIFY(!history.canUndoItemEdit(id));
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickRichTextEditorPreservesMimeAndRejectsStaleRevision() {
        ClipboardBoardSession history(QStringLiteral("P10d-rich-") + QUuid::createUuid().toString(QUuid::Id128));
        const QString id = QStringLiteral("rich-editor");
        const QString plainFormat = QStringLiteral("text/plain");
        const QString charsetFormat = QStringLiteral("text/plain;charset=utf-8");
        const QString htmlFormat = QStringLiteral("text/html");
        const QByteArray htmlPage = QStringLiteral(
            "<!DOCTYPE html><html><body><!--StartFragment--><!-- keep original bytes -->"
            "<p><b>原始粗体</b> <span style=\"color:#145a8d\">原始颜色</span> "
            "<a href=\"https://example.com/original\">原始链接</a></p><!--EndFragment--></body></html>").toUtf8();
        const auto cfHtmlHeader = [](qsizetype htmlStart, qsizetype htmlEnd,
                                     qsizetype fragmentStart, qsizetype fragmentEnd) {
            return QByteArray("Version:1.0\r\nStartHTML:")
                + QByteArray::number(htmlStart).rightJustified(10, '0')
                + "\r\nEndHTML:" + QByteArray::number(htmlEnd).rightJustified(10, '0')
                + "\r\nStartFragment:" + QByteArray::number(fragmentStart).rightJustified(10, '0')
                + "\r\nEndFragment:" + QByteArray::number(fragmentEnd).rightJustified(10, '0') + "\r\n";
        };
        const qsizetype htmlStart = cfHtmlHeader(0, 0, 0, 0).size();
        const qsizetype fragmentStart = htmlStart + htmlPage.indexOf("<!--StartFragment-->")
            + QByteArray("<!--StartFragment-->").size();
        const qsizetype fragmentEnd = htmlStart + htmlPage.indexOf("<!--EndFragment-->");
        const QByteArray originalHtml = cfHtmlHeader(htmlStart, htmlStart + htmlPage.size(),
            fragmentStart, fragmentEnd) + htmlPage + "\r\nP10d raw bytes after EndHTML\r\n";
        QTextDocument originalDocument;
        originalDocument.setHtml(QString::fromUtf8(htmlPage));
        const QByteArray originalPlain = originalDocument.toPlainText().toUtf8();
        QMimeData originalMime;
        originalMime.setData(plainFormat, originalPlain);
        originalMime.setData(charsetFormat, originalPlain);
        originalMime.setData(htmlFormat, htmlPage);
        ClipboardItem original(QPixmap(), &originalMime);
        // Inject a legacy on-disk payload after capture normalization.
        original.setMimeFormat(htmlFormat, originalHtml);
        original.setName(id);
        original.setAlias(QStringLiteral("原始富文本别名"));
        original.setSourceApp(QStringLiteral("P10d synthetic source"));
        original.setTime(QDateTime::fromString(QStringLiteral("2026-12-01T08:00:00Z"), Qt::ISODate));
        QCOMPARE(original.getContentType(), RichText);
        LocalSaver saver;
        const QString path = history.service()->filePathForName(id);
        QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
        QVERIFY(saver.saveToFile(original, path));
        QVERIFY(history.appendLoaded(saver.loadFromFileLight(path)));
        history.service()->startAsyncLoad(1, 0);
        QTRY_VERIFY(history.service()->isIndexReady());
        const auto readFile = [](const QString &filePath) {
            QFile file(filePath);
            return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
        };
        const QByteArray originalFileBytes = readFile(path);
        QVERIFY(!originalFileBytes.isEmpty());
        auto rawOriginal = saver.loadFromFileLight(path);
        QVERIFY(LocalSaver::loadMimeSection(path, rawOriginal.mimeDataFileOffset(), rawOriginal, false, true));
        QCOMPARE(rawOriginal.getMimeData()->data(htmlFormat), originalHtml);
        QTemporaryDir metadata;
        QVERIFY(metadata.isValid());
        ClipboardApplication application({{"history", &history}}, &history, nullptr);
        QuickPanelHost host(&application, nullptr, metadata.filePath(QStringLiteral("pinboards.json")));
        QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        auto *editor = host.window()->findChild<QObject *>("itemEditorDialog");
        auto *body = host.window()->findChild<QQuickItem *>("itemEditorBodyField");
        auto *cancel = host.window()->findChild<QQuickItem *>("cancelItemEditorButton");
        QVERIFY(editor && body && cancel);
        const auto openEditor = [&] {
            return QMetaObject::invokeMethod(editor, "openText", Qt::DirectConnection,
                Q_ARG(QVariant, QVariant("history")), Q_ARG(QVariant, QVariant(id)),
                Q_ARG(QVariant, QVariant::fromValue(host.window()->contentItem())));
        };

        {
            host.selectBoard(QStringLiteral("history"));
            host.showPanel();
            QTRY_VERIFY(host.window()->isVisible());
            auto *cards = visualItem(host.window()->contentItem(), QStringLiteral("clipList"));
            QVERIFY(cards);
            QVERIFY(cards->setProperty("currentIndex", 0));
            QQuickItem *card = nullptr;
            QTRY_VERIFY((card = cards->property("currentItem").value<QQuickItem *>()));
            clickQuickItem(host.window(), card, Qt::RightButton);
            auto *menu = host.window()->findChild<QObject *>("itemContextMenu");
            QVERIFY(menu);
            QTRY_VERIFY(menu->property("opened").toBool());
            QCOMPARE(menu->property("contentType").toInt(), int(RichText));
            auto *editAction = host.window()->findChild<QQuickItem *>("editItemTextMenuItem");
            QVERIFY(editAction && editAction->isVisible() && editAction->isEnabled());
            clickQuickItem(host.window(), editAction);
            QTRY_VERIFY(editor->property("opened").toBool());
            QCOMPARE(editor->property("operation").toString(), QStringLiteral("richText"));
            QVERIFY(editor->property("textEditingAllowed").toBool());
            QVERIFY(!editor->property("editRevision").toString().isEmpty());
            QVERIFY(QMetaObject::invokeMethod(editor, "submit", Qt::DirectConnection));
            QTRY_VERIFY(!editor->property("visible").toBool());
            QTRY_VERIFY(editor->property("sourceBoardId").toString().isEmpty());
            QCOMPARE(readFile(path), originalFileBytes);
            QVERIFY(!history.canUndoItemEdit(id));

            QVERIFY(openEditor());
            QTRY_VERIFY(editor->property("opened").toBool());
            QVERIFY(body->setProperty("text", QStringLiteral("<p>取消的富文本草稿</p>")));
            clickQuickItem(host.window(), cancel);
            QTRY_VERIFY(editor->property("sourceBoardId").toString().isEmpty());
            QCOMPARE(readFile(path), originalFileBytes);
            QVERIFY(!history.canUndoItemEdit(id));

            QVERIFY(openEditor());
            QTRY_VERIFY(editor->property("opened").toBool());
            body->forceActiveFocus();
            QInputMethodEvent composing(QStringLiteral("编"), {});
            QCoreApplication::sendEvent(body, &composing);
            QVERIFY(body->property("inputMethodComposing").toBool());
            QTest::keyClick(body->window(), Qt::Key_Return, Qt::ControlModifier);
            QVERIFY(editor->property("visible").toBool());
            QCOMPARE(readFile(path), originalFileBytes);
            QInputMethodEvent commit;
            commit.setCommitString(QStringLiteral("已修改 "));
            QCoreApplication::sendEvent(body, &commit);
            QTRY_VERIFY(!body->property("inputMethodComposing").toBool());
            QTest::keyClick(body->window(), Qt::Key_Return, Qt::ControlModifier);
            QTRY_VERIFY(!editor->property("visible").toBool());
            QTRY_VERIFY(editor->property("sourceBoardId").toString().isEmpty());
            QVERIFY2(history.canUndoItemEdit(id), qPrintable(host.status()));
        }

        {
            const auto edited = saver.loadFromFile(path);
            QCOMPARE(edited.getName(), original.getName());
            QCOMPARE(edited.getTime(), original.getTime());
            QCOMPARE(edited.getAlias(), original.getAlias());
            QCOMPARE(edited.getSourceApp(), original.getSourceApp());
            const QMimeData *editedMime = edited.getMimeData();
            QVERIFY(editedMime);
            QStringList formats = editedMime->formats();
            formats.sort();
            QStringList canonicalFormats{plainFormat, htmlFormat};
            canonicalFormats.sort();
            QCOMPARE(formats, canonicalFormats);
            QTextDocument document;
            document.setHtml(QString::fromUtf8(editedMime->data(htmlFormat)));
            QCOMPARE(editedMime->data(plainFormat), document.toPlainText().toUtf8());
            QVERIFY(document.toPlainText().contains(QStringLiteral("已修改 ")));
            const QTextCursor bold = document.find(QStringLiteral("原始粗体"));
            const QTextCursor colored = document.find(QStringLiteral("原始颜色"));
            const QTextCursor link = document.find(QStringLiteral("原始链接"));
            QVERIFY(!bold.isNull() && !colored.isNull() && !link.isNull());
            QCOMPARE(bold.charFormat().fontWeight(), int(QFont::Bold));
            QCOMPARE(colored.charFormat().foreground().color(), QColor(QStringLiteral("#145a8d")));
            QCOMPARE(link.charFormat().anchorHref(), QStringLiteral("https://example.com/original"));
            const QString laterAlias = QStringLiteral("编辑后更新的别名");
            QVERIFY2(history.renameItem(id, laterAlias, &error), qPrintable(error));
            const int row = history.model()->rowForName(id);
            QVERIFY(row >= 0);
            QVERIFY(ClipboardBoardActionService::applyPinnedState(history.model(), history.service(), row, 0, true));
            QVERIFY(host.undoBoardItemEdit(QStringLiteral("history"), id));
            auto restored = saver.loadFromFileLight(path);
            QVERIFY(LocalSaver::loadMimeSection(path, restored.mimeDataFileOffset(), restored, false, true));
            QCOMPARE(restored.getName(), original.getName());
            QCOMPARE(restored.getTime(), original.getTime());
            QCOMPARE(restored.getSourceApp(), original.getSourceApp());
            QCOMPARE(restored.getAlias(), laterAlias);
            QVERIFY(restored.isPinned());
            QStringList restoredFormats = restored.getMimeData()->formats();
            QStringList originalFormats = original.getMimeData()->formats();
            restoredFormats.sort();
            originalFormats.sort();
            QCOMPARE(restoredFormats, originalFormats);
            for (const QString &format : originalFormats) {
                QCOMPARE(restored.getMimeData()->data(format), original.getMimeData()->data(format));
                QCOMPARE(history.resolve(id).getMimeData()->data(format), original.getMimeData()->data(format));
            }
            QVERIFY(!history.canUndoItemEdit(id));
        }

        {
            const QVariantMap beforeExternalChange = host.itemEditorData(QStringLiteral("history"), id);
            QVERIFY(beforeExternalChange.value("canEditRichText").toBool());
            const QString staleRevision = beforeExternalChange.value("editRevision").toString();
            QVERIFY(!staleRevision.isEmpty());
            auto styleChanged = saver.loadFromFile(path);
            QByteArray changedHtml = originalHtml;
            changedHtml.replace("#145a8d", "#9a275a");
            styleChanged.setMimeFormat(htmlFormat, changedHtml);
            QCOMPARE(styleChanged.fingerprint(), history.resolve(id).fingerprint());
            QVERIFY(saver.saveToFile(styleChanged, path));
            const QByteArray externalStyleBytes = readFile(path);
            QVERIFY(!externalStyleBytes.isEmpty());
            QVERIFY(!host.editItemRichText(QStringLiteral("history"), id,
                QStringLiteral("<p>过期的编辑草稿</p>"), staleRevision));
            QVERIFY(!host.status().isEmpty());
            QCOMPARE(readFile(path), externalStyleBytes);

            const QList<QPair<QString, QString>> rejectedHtml{
                {QStringLiteral("custom-rich"), QStringLiteral("<p>受保护的正文</p>")},
                {QStringLiteral("resource-rich"), QStringLiteral(
                    "<p>受保护的正文<img src=\"file:///mpaste-p10d-unavailable.png\" /></p>")}
            };
            for (const auto &entry : rejectedHtml) {
                QMimeData rejectedMime;
                rejectedMime.setText(QStringLiteral("受保护的正文"));
                rejectedMime.setHtml(entry.second);
                if (entry.first == QStringLiteral("custom-rich")) {
                    rejectedMime.setData(QStringLiteral("application/x-p10d-body"), QByteArray("private body"));
                }
                ClipboardItem rejected(QPixmap(), &rejectedMime);
                rejected.setName(entry.first);
                const QString rejectedPath = history.service()->filePathForName(entry.first);
                QVERIFY(saver.saveToFile(rejected, rejectedPath));
                QVERIFY(history.appendLoaded(saver.loadFromFileLight(rejectedPath)));
                const QByteArray rejectedFileBytes = readFile(rejectedPath);
                QVERIFY(!rejectedFileBytes.isEmpty());
                const QVariantMap details = host.itemEditorData(QStringLiteral("history"), entry.first);
                QVERIFY(!details.value("canEditRichText").toBool());
                QVERIFY(!details.value("error").toString().isEmpty());
                QVERIFY(!history.updateItemRichText(entry.first, QStringLiteral("<p>不应覆盖</p>"),
                    QByteArray(32, '\0'), &error));
                QVERIFY(!error.isEmpty());
                QCOMPARE(readFile(rejectedPath), rejectedFileBytes);
            }
        }
        host.hidePanel();
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickSearchCombinesTypeSourceAndLocalCopyDate() {
        ClipboardBoardSession history("P06d-history"), favorites("P06d-favorites");
        const QDate today = QDate::currentDate();
        const auto add = [&](ClipboardBoardSession &board, const QString &id, const QString &text,
                             const QString &source, int daysAgo) {
            auto item = sample(id, text);
            item.setSourceApp(source);
            item.setTime(QDateTime(today.addDays(-daysAgo), QTime(0, 0)));
            return board.appendLoaded(item);
        };
        QVERIFY(add(history, "today", "garden note", "EmEditor", 0));
        QVERIFY(add(history, "six-days", "garden earlier", "EmEditor", 6));
        QVERIFY(add(history, "seven-days", "garden outside range", "EmEditor", 7));
        QVERIFY(add(history, "other-app", "garden note", "Notepad", 0));
        QVERIFY(add(history, "link", "https://example.com/garden", "EmEditor", 0));
        QVERIFY(add(favorites, "other-text", "unrelated note", "EmEditor", 0));
        ClipboardApplication application({{"history", &history}, {"favorites", &favorites}}, &history, &favorites);
        QuickPanelHost host(&application);
        host.selectBoard("history");
        host.setSearch("garden");
        host.setSearchFilters(Text, "emeditor", QuickBoardSearchFilter::LastSevenDays);
        QCOMPARE(host.displayModel()->rowCount(), 2);
        QCOMPARE(host.resultItemId(0), QString("today"));
        QCOMPARE(host.resultItemId(1), QString("six-days"));
        host.setSearchFilters(Text, "EmEditor", QuickBoardSearchFilter::Today);
        QCOMPARE(host.displayModel()->rowCount(), 1);
        host.setSearch({});
        host.setGlobalSearchEnabled(true);
        QCOMPARE(host.displayModel()->rowCount(), 2);
        QCOMPARE(host.showSearchResultInBoard("favorites", "other-text"), 0);
        QVERIFY(!host.searchFiltersActive());
        QVERIFY(!host.hasSearchCriteria());
        QVERIFY(!host.globalSearchEnabled());

        QuickBoardSearchFilter filter(nullptr);
        ClipboardQuickModel historyModel(&history), favoritesModel(&favorites);
        filter.watchBoard("history", &history, &historyModel);
        filter.watchBoard("favorites", &favorites, &favoritesModel);
        filter.setBoard("history");
        filter.setActiveBoards({"history", "favorites"});
        filter.setKeyword("garden");
        filter.setSearchBoards({"favorites"});
        QCOMPARE(filter.rowCount(), 0);
        QVERIFY(favorites.appendLoaded(sample("garden-favorite", "garden from favorite")));
        QTRY_COMPARE(filter.rowCount(), 1);
        QCOMPARE(filter.data(filter.index(0, 0), QuickBoardSearchFilter::ResultBoardIdRole).toString(),
                 QStringLiteral("favorites"));
        const auto yesterday = today.addDays(-1);
        QVERIFY(filter.setCustomDateRange(yesterday, today));
        QCOMPARE(filter.rowCount(), 1);
        QVERIFY(!filter.setCustomDateRange(today, yesterday));
        QCOMPARE(filter.rowCount(), 1);
        filter.setSearchBoards({});
        QCOMPARE(filter.rowCount(), 3);
        filter.setFilters(All, {}, QuickBoardSearchFilter::Yesterday);
        QVERIFY(filter.setCustomDateRange(yesterday, yesterday));
        QCOMPARE(filter.rowCount(), 0);
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::independentQuickHostRendersAndDefersImeSearchAndFailedPaste() {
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
        QCOMPARE(host.itemIdAtFilteredIndex(0),QStringLiteral("zh"));
        QVERIFY(host.itemIdAtFilteredIndex(1).isEmpty());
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

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickRolesTrackRealRowsAndDoNotExposeMime() {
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

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::lightImageLoadsThumbnailFromDiskOnceOnDemand() {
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

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::imageCacheRejectsStaleVersionsAndEvicts() {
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

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::imageCacheAlsoBoundsTinyEntryOverhead() {
        ClipboardImageProvider images(1024*1024);
        QImage tiny(1,1,QImage::Format_ARGB32); tiny.fill(Qt::green);
        const auto first=images.publish("first",tiny);
        for(int i=0;i<520;++i) images.publish(QString::number(i),tiny);
        QVERIFY(images.requestImage(first,nullptr,QSize()).isNull());
    }

#endif

#if (defined(MPASTE_ENABLE_QUICK_UI))
    void ApplicationContracts::quickStartupUsesRealIndependentHostAndExitsCleanly() {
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

    void ApplicationContracts::quickImagePasteAndCopyAsFileContracts() {
        struct Publisher final : ClipboardPasteController::PublicationBackend {
            bool allowed = true;
            bool confirm = true;
            quint32 sequence = 1;
            std::unique_ptr<QMimeData> payload;
            bool enabled() const override { return allowed; }
            WId foreground() const override { return WId(111); }
            WindowsPasteSession::Target identify(WId window) const override { return {quintptr(window), 71U, 8U}; }
            quint32 clipboardSequence() const override { return sequence; }
            bool escapePressed() const override { return false; }
            bool publish(QMimeData *data) override {
                payload.reset(data);
                if (!confirm) { payload.reset(); return false; }
                ++sequence;
                return true;
            }
        };
        ClipboardBoardSession history("P02-img-file");
        QImage img(16, 12, QImage::Format_ARGB32);
        img.fill(QColor(0x22, 0x88, 0xdd));
        QMimeData imgMime; imgMime.setImageData(img);
        ClipboardItem imgItem(QPixmap(), &imgMime); imgItem.setName("img-1");
        QVERIFY(history.appendLoaded(imgItem));

        QMimeData textMime; textMime.setText("plain-text");
        ClipboardItem textItem(QPixmap(), &textMime); textItem.setName("txt-1");
        QVERIFY(history.appendLoaded(textItem));

        auto backend = std::make_unique<Publisher>();
        auto *publisher = backend.get();
        ClipboardApplication application({{"Clipboard", &history}}, &history, nullptr,
            nullptr, nullptr, std::move(backend));
        QuickPanelHost host(&application); QString error;
        QVERIFY2(host.initialize(&error), qPrintable(error));
        host.showPanel(); QCoreApplication::processEvents();

        QVERIFY(!host.copyImageAsFile("Clipboard", "txt-1"));
        QVERIFY(!host.pasteImageAsFile("Clipboard", "txt-1"));

        publisher->confirm = false;
        QVERIFY(host.copyImageAsFile("Clipboard", "img-1"));
        QTRY_VERIFY(host.property("linkActionPending").toBool());
        publisher->confirm = true;
        QTRY_VERIFY(!host.property("linkActionPending").toBool());
        QVERIFY(publisher->payload && publisher->payload->hasUrls() && publisher->payload->urls().size() == 1);
        const QString localPath = publisher->payload->urls().first().toLocalFile();
        QVERIFY(QFileInfo::exists(localPath));
        QCOMPARE(QImage(localPath).size(), QSize(16, 12));

        publisher->allowed = false;
        QVERIFY(host.copyImageAsFile("Clipboard", "img-1"));
        QTRY_VERIFY(!host.property("linkActionPending").toBool());
        QVERIFY(!host.status().isEmpty());

        auto *menu = host.window()->findChild<QObject*>(QStringLiteral("itemContextMenu"));
        QVERIFY(menu);
        QVERIFY(menu->setProperty("contentType", int(Image)));
        QVERIFY(QMetaObject::invokeMethod(menu, "open", Qt::DirectConnection));
        QTRY_VERIFY(menu->property("opened").toBool());
        auto *pasteFileItem = host.window()->findChild<QObject*>(QStringLiteral("pasteImageAsFileMenuItem"));
        auto *copyFileItem = host.window()->findChild<QObject*>(QStringLiteral("copyImageAsFileMenuItem"));
        QVERIFY(pasteFileItem && copyFileItem);
        QVERIFY(pasteFileItem->property("visible").toBool());
        QVERIFY(copyFileItem->property("visible").toBool());
        QVERIFY(menu->setProperty("contentType", int(Text)));
        QVERIFY(!pasteFileItem->property("visible").toBool());
        QVERIFY(!copyFileItem->property("visible").toBool());
        QVERIFY(QMetaObject::invokeMethod(menu, "close", Qt::DirectConnection));
        host.hidePanel();
    }

#endif
