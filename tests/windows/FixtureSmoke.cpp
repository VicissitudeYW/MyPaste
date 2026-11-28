// input: Real ClipboardItem/LocalSaver, Widgets, model and export services.
// output: Synthetic history/UI evidence; explicit Windows mode uses an external ten-round paste receiver.
// pos: Optional Windows integration regression; no system clipboard in default mode.
// update: Keep tests/windows/README.md and tools/windows/verify.ps1 in sync.
#include "FixtureSmoke.h"

#include <QApplication>
#include <QBuffer>
#include <QClipboard>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QItemSelectionModel>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QListView>
#include <QPainter>
#include <QSaveFile>
#include <QSignalSpy>
#include <QTextBrowser>
#include <QTextEdit>
#include <QtTest/QTest>

#include <memory>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include "PasteFocusSmoke.h"
#include "PublicationContract.h"
#endif

#include "data/ClipboardItem.h"
#include "data/LocalSaver.h"
#include "utils/ClipboardBoardService.h"
#include "utils/ClipboardExportService.h"
#include "utils/MPasteSettings.h"
#include "utils/RuntimeProfile.h"
#include "widget/ClipboardBoardModel.h"
#include "widget/ClipboardItemPreviewDialog.h"
#include "widget/ClipboardAppController.h"
#include "widget/ClipboardPasteController.h"
#include "widget/MPasteWidget.h"
#include "widget/ScrollItemsWidget.h"

namespace {
const QString extraFormat = QStringLiteral("application/x-mypaste-p01");
const QByteArray filePayload = QByteArrayLiteral("MyPaste P01 synthetic local file\n");

struct Fixture {
    QString name;
    ContentType type;
    QString text;
    QString html;
    QList<QUrl> urls;
    QColor color;
    QImage image;
    QByteArray extra;
    ClipboardItem item;
};

QList<Fixture> makeFixtures(const QString &assetPath) {
    QImage image(640, 360, QImage::Format_ARGB32);
    image.fill(QColor(QStringLiteral("#edf3fb")));
    QPainter painter(&image);
    painter.fillRect(QRect(24, 24, 180, 312), QColor(QStringLiteral("#2563eb")));
    painter.fillRect(QRect(228, 24, 388, 140), QColor(QStringLiteral("#f59e0b")));
    painter.fillRect(QRect(228, 188, 388, 148), QColor(QStringLiteral("#10b981")));
    painter.end();

    QList<Fixture> fixtures;
    auto add = [&](const QString &name, ContentType type, const QString &text,
                   const QString &html = QString(), const QList<QUrl> &urls = {},
                   const QColor &color = QColor(), const QImage &img = QImage()) {
        Fixture fixture;
        fixture.name = name;
        fixture.type = type;
        fixture.text = text;
        fixture.html = html;
        fixture.urls = urls;
        fixture.color = color;
        fixture.image = img;
        fixture.extra = QByteArrayLiteral("P01 extra MIME: ") + name.toUtf8();
        QMimeData mime;
        if (!text.isEmpty()) mime.setText(text);
        if (!html.isEmpty()) mime.setHtml(html);
        if (!urls.isEmpty()) mime.setUrls(urls);
        if (color.isValid()) mime.setColorData(color);
        if (!img.isNull()) {
            mime.setImageData(img);
            QByteArray png;
            QBuffer buffer(&png);
            buffer.open(QIODevice::WriteOnly);
            img.save(&buffer, "PNG");
            mime.setData(QStringLiteral("image/png"), png);
        }
        mime.setData(extraFormat, fixture.extra);
        fixture.item = ClipboardItem(QPixmap(), &mime);
        fixture.item.setName(name);
        fixture.item.setSourceApp(QStringLiteral("MyPaste P01 synthetic fixtures"));
        fixture.item.setTime(QDateTime::currentDateTime());
        fixtures.append(fixture);
    };

    add(QStringLiteral("p01-01-chinese"), Text,
        QStringLiteral("P01-ZH-NEEDLE 剪贴板合成样本：你好，世界。"));
    add(QStringLiteral("p01-02-long"), Text,
        QStringLiteral("P01 long text line. 合成长文本，用于验证完整载荷。\n").repeated(160)
            + QStringLiteral("P01-LONG-TAIL-NEEDLE"));
    add(QStringLiteral("p01-03-html"), RichText,
        QStringLiteral("P01-HTML-NEEDLE 富文本样本\n保留粗体与段落。"),
        QStringLiteral("<html><body><p><b>P01-HTML-NEEDLE 富文本样本</b></p>"
                       "<p>保留粗体与段落。</p></body></html>"));
    add(QStringLiteral("p01-04-link"), Link, QStringLiteral("https://example.com/p01-fixture"),
        QString(), {QUrl(QStringLiteral("https://example.com/p01-fixture"))});
    add(QStringLiteral("p01-05-color"), Color, QStringLiteral("#1a2b3c"),
        QString(), {}, QColor(QStringLiteral("#1a2b3c")));
    add(QStringLiteral("p01-06-image"), Image, QString(), QString(), {}, QColor(), image);
    add(QStringLiteral("p01-07-file"), File, QString(), QString(), {QUrl::fromLocalFile(assetPath)});
    return fixtures;
}

bool writeJson(const QString &path, const QJsonObject &object) {
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return false;
    const QByteArray bytes = QJsonDocument(object).toJson(QJsonDocument::Indented);
    return file.write(bytes) == bytes.size() && file.commit();
}

bool sameImage(const QImage &a, const QImage &b) {
    return !a.isNull() && !b.isNull()
        && a.convertToFormat(QImage::Format_ARGB32) == b.convertToFormat(QImage::Format_ARGB32);
}

bool matchesFixture(const Fixture &fixture, const ClipboardItem &item, QString *detail) {
    const QMimeData *mime = item.getMimeData();
    if (item.getName() != fixture.name || !mime) {
        *detail = QStringLiteral("missing item or MIME: %1").arg(fixture.name);
        return false;
    }
    if (item.getContentType() != fixture.type || mime->data(extraFormat) != fixture.extra) {
        *detail = QStringLiteral("type or custom MIME changed: %1").arg(fixture.name);
        return false;
    }
    if ((!fixture.text.isEmpty() && item.getText() != fixture.text)
        || (!fixture.html.isEmpty() && item.getHtml() != fixture.html)
        || (!fixture.urls.isEmpty() && item.getNormalizedUrls() != fixture.urls)
        || (fixture.color.isValid() && item.getColor() != fixture.color)
        || (!fixture.image.isNull() && !sameImage(item.getImage().toImage(), fixture.image))) {
        *detail = QStringLiteral("semantic payload changed: %1").arg(fixture.name);
        return false;
    }
    return true;
}

bool matchesExport(const Fixture &fixture, const QMimeData *mime, QString *detail) {
    if (!mime || mime->data(extraFormat) != fixture.extra) {
        *detail = QStringLiteral("missing export or custom MIME: %1").arg(fixture.name);
        return false;
    }
    if ((!fixture.text.isEmpty() && mime->text() != fixture.text)
        || (!fixture.html.isEmpty() && mime->html() != fixture.html)
        || (!fixture.urls.isEmpty() && mime->urls() != fixture.urls)
        || (fixture.color.isValid() && qvariant_cast<QColor>(mime->colorData()) != fixture.color)) {
        *detail = QStringLiteral("semantic export changed: %1").arg(fixture.name);
        return false;
    }
    if (!fixture.image.isNull()
        && (!sameImage(qvariant_cast<QImage>(mime->imageData()), fixture.image)
            || !sameImage(QImage::fromData(mime->data(QStringLiteral("image/png"))), fixture.image))) {
        *detail = QStringLiteral("full-resolution image export changed");
        return false;
    }
    return true;
}
bool runFullTextSearchSmoke(QJsonArray &checks) {
    bool passed = true;
    auto check = [&](const QString &name, bool ok) {
        checks.append(QJsonObject{{QStringLiteral("name"), QStringLiteral("p01a-") + name},
                                  {QStringLiteral("passed"), ok}});
        qInfo().noquote() << "[fulltext-smoke]" << name << (ok ? "PASS" : "FAIL");
        passed = passed && ok;
        return ok;
    };
    const QString category = QStringLiteral("P01aSearch");
    const QString directory = QDir(RuntimeProfile::dataDir()).filePath(category);
    const QString marker = QDir(RuntimeProfile::rootDir()).filePath(QStringLiteral("fixtures/p01a-search-seed.json"));
    const auto nameFor = [](int i) { return QStringLiteral("p01a-%1").arg(i, 2, 10, QLatin1Char('0')); };
    const QString sharedTail = QStringLiteral("P01A-SHARED-TAIL");
    const QString textTail = QStringLiteral("P01A-TEXT-TAIL");
    const QString htmlTail = QStringLiteral("P01A-HTML-TAIL");
    LocalSaver saver;
    if (!QFileInfo::exists(marker)) {
        if (!check(QStringLiteral("new-search-board-empty"),
                   QDir(directory).entryList({QStringLiteral("*.mpaste")}, QDir::Files).isEmpty()
                   && QDir().mkpath(directory))) return false;
        bool seeded = true;
        for (int i = 0; i < 55; ++i) {
            const QString text = QStringLiteral("P01a synthetic body %1. 中文长文本。\n").arg(i).repeated(100)
                + sharedTail + (i == 53 ? textTail : (i == 54 ? htmlTail : QString()));
            QMimeData mime;
            mime.setText(text);
            if (i == 54) mime.setHtml(QStringLiteral("<html><body><p><b>%1</b></p></body></html>").arg(text));
            ClipboardItem item(QPixmap(), &mime);
            item.setName(nameFor(i));
            item.setTime(QDateTime::fromString(QStringLiteral("2026-01-01T12:00:00Z"), Qt::ISODate).addSecs(-i));
            item.setPinned(i == 2);
            if (i == 0) item.setAlias(QStringLiteral("P01A-ALIAS"));
            seeded = saver.saveToFile(item, QDir(directory).filePath(item.getName() + QStringLiteral(".mpaste"))) && seeded;
        }
        if (!check(QStringLiteral("seed-search-board"), seeded && writeJson(marker, {{QStringLiteral("count"), 55}}))) return false;
    }
    if (!check(QStringLiteral("search-board-restart-count"),
               QDir(directory).entryList({QStringLiteral("*.mpaste")}, QDir::Files).size() == 55)) return false;

    auto *settings = MPasteSettings::getInst();
    const auto originalMode = settings->getHistoryViewMode();
    for (const auto mode : {MPasteSettings::ViewModePaged, MPasteSettings::ViewModeContinuous}) {
        settings->setHistoryViewMode(mode);
        const QString prefix = mode == MPasteSettings::ViewModePaged ? QStringLiteral("paged-") : QStringLiteral("continuous-");
        ScrollItemsWidget board(category, QStringLiteral("#2563eb"));
        auto *service = board.boardServiceRef();
        auto *list = board.findChild<QListView*>(QStringLiteral("boardListView"));
        QSignalSpy results(service, &ClipboardBoardService::keywordMatched);
        const auto visibleNames = [&]() {
            QStringList names;
            for (int row = 0; row < list->model()->rowCount(); ++row)
                names.append(list->model()->index(row, 0).data(ClipboardBoardModel::NameRole).toString());
            return names;
        };
        const auto search = [&](const QString &keyword, const QStringList &names) {
            const int before = results.size();
            board.filterByKeyword(keyword);
            // Every query in this corpus has disk candidates. Drain its one
            // result even when an alias is already visible from the index,
            // so the next scenario starts without older requests in flight.
            return QTest::qWaitFor([&]() {
                return results.size() == before + 1 && visibleNames() == names;
            }, 5000);
        };
        board.loadFromSaveDir();
        // No event dispatch has occurred: the index callback has not run yet.
        board.filterByKeyword(textTail);
        const bool ready = QTest::qWaitFor([&]() { return service->isIndexReady() && !board.boardIsLoading(); }, 5000);
        check(prefix + QStringLiteral("index-ready"), ready);
        if (!ready) continue;
        // Drain the startup query too: continuous loading can make its text
        // visible before the separate disk-search worker answers.
        check(prefix + QStringLiteral("search-during-index-startup"), QTest::qWaitFor([&]() {
            return results.size() == 1 && visibleNames() == QStringList{nameFor(53)};
        }, 5000));
        board.setAllItemVisible();
        if (mode == MPasteSettings::ViewModePaged) {
            check(prefix + QStringLiteral("two-pages-target-outside-first"), board.totalPageCount() == 2
                  && list->model()->rowCount() == 50 && !visibleNames().contains(nameFor(53))
                  && !visibleNames().contains(nameFor(54)) && visibleNames().first() == nameFor(2));
        }
        bool genuineTails = true;
        for (const auto &meta : service->indexedItemsMeta()) {
            if (meta.name == nameFor(53) || meta.name == nameFor(54)) {
                const QString keyword = meta.name == nameFor(53) ? textTail : htmlTail;
                genuineTails = genuineTails && !meta.searchableText.contains(keyword, Qt::CaseInsensitive)
                    && LocalSaver::mimeSectionContainsKeyword(meta.filePath, meta.mimeDataOffset, keyword);
            }
        }
        check(prefix + QStringLiteral("tails-beyond-index-prefix"), genuineTails);
        check(prefix + QStringLiteral("off-page-text-tail"), search(textTail, {nameFor(53)}));
        check(prefix + QStringLiteral("off-page-html-tail"), search(htmlTail, {nameFor(54)}));
        check(prefix + QStringLiteral("alias-search"), search(QStringLiteral("P01A-ALIAS"), {nameFor(0)}));

        const int beforeSwitch = results.size();
        board.filterByKeyword(textTail);
        board.filterByKeyword(htmlTail);
        check(prefix + QStringLiteral("rapid-keyword-switch"),
              QTest::qWaitFor([&]() { return results.size() >= beforeSwitch + 2; }, 5000)
              && visibleNames() == QStringList{nameFor(54)});

        const int beforeType = results.size();
        board.filterByKeyword(sharedTail);
        board.filterByType(RichText);
        check(prefix + QStringLiteral("type-switch-in-flight"),
              QTest::qWaitFor([&]() { return results.size() > beforeType; }, 5000)
              && visibleNames() == QStringList{nameFor(54)} && board.getItemCount() == 1);
        board.filterByType(Text);
        check(prefix + QStringLiteral("type-switch-reuses-matches"),
              board.getItemCount() == 54 && !visibleNames().contains(nameFor(54)));
        board.filterByType(All);
        check(prefix + QStringLiteral("filtered-count-and-pin-order"), board.getItemCount() == 55
              && visibleNames().first() == nameFor(2)
              && (mode != MPasteSettings::ViewModePaged || board.totalPageCount() == 2));

        const int beforeClear = results.size();
        board.filterByKeyword(textTail);
        board.setAllItemVisible();
        if (mode == MPasteSettings::ViewModePaged) board.setCurrentPageNumber(2);
        check(prefix + QStringLiteral("clear-rejects-old-result"),
              QTest::qWaitFor([&]() { return results.size() > beforeClear; }, 5000)
              && board.getItemCount() == 55
              && (mode != MPasteSettings::ViewModePaged || board.currentPageNumber() == 2));
        const int beforeEmpty = results.size();
        board.filterByKeyword(textTail);
        board.filterByKeyword(QString());
        check(prefix + QStringLiteral("empty-keyword-restores-count"),
              QTest::qWaitFor([&]() { return results.size() > beforeEmpty; }, 5000) && board.getItemCount() == 55);
    }
    settings->setHistoryViewMode(originalMode);
    return passed;
}
} // namespace

int runFixtureSmoke(QApplication &app) {
    if (!RuntimeProfile::isTest()) {
        qCritical("Fixture smoke requires --test-profile.");
        return 2;
    }
    app.setQuitOnLastWindowClosed(false);
    const bool systemMode = RuntimeProfile::systemClipboardEnabled();
    const QString root = RuntimeProfile::rootDir();
    const QString artifacts = QDir(root).filePath(QStringLiteral("artifacts"));
    if (!QDir().mkpath(artifacts)) return 2;

    QJsonArray checks;
    QJsonArray observations;
    QJsonArray knownGaps;
    QJsonObject screenshots;
    QJsonObject system{{QStringLiteral("requested"), systemMode},
                       {QStringLiteral("captureVerified"), false},
                       {QStringLiteral("targetReadbackVerified"), false},
                       {QStringLiteral("status"), systemMode ? QStringLiteral("pending") : QStringLiteral("not_run")}};
    bool passed = true;
    bool seedCreated = false;
    int historyCount = 0;
    auto check = [&](const QString &name, bool ok, const QString &detail = QString()) {
        checks.append(QJsonObject{{QStringLiteral("name"), name}, {QStringLiteral("passed"), ok},
                                  {QStringLiteral("detail"), detail}});
        passed = passed && ok;
        qInfo().noquote() << "[fixture-smoke]" << name << (ok ? "PASS" : "FAIL") << detail;
        return ok;
    };
    auto finish = [&]() {
        if (systemMode && !passed) system.insert(QStringLiteral("status"), QStringLiteral("failed"));
        const QJsonObject report{{QStringLiteral("schemaVersion"), 1},
            {QStringLiteral("passed"), passed},
            {QStringLiteral("scope"), QStringLiteral("p01-environment-baseline")},
            {QStringLiteral("outcome"), !passed ? QStringLiteral("failed") :
                (knownGaps.isEmpty() ? QStringLiteral("baseline_passed") : QStringLiteral("baseline_passed_with_known_gaps"))},
            {QStringLiteral("mode"), systemMode ? QStringLiteral("system-clipboard") : QStringLiteral("fixture-only")},
            {QStringLiteral("profileRoot"), root}, {QStringLiteral("seedCreated"), seedCreated},
            {QStringLiteral("fixtureCount"), 7}, {QStringLiteral("historyCount"), historyCount},
            {QStringLiteral("checks"), checks}, {QStringLiteral("screenshots"), screenshots},
            {QStringLiteral("observations"), observations}, {QStringLiteral("knownGaps"), knownGaps},
            {QStringLiteral("systemClipboard"), system}};
        if (!writeJson(QDir(artifacts).filePath(QStringLiteral("fixture-report.json")), report)) {
            qCritical("Cannot save fixture report.");
            return 2;
        }
        return passed ? 0 : 1;
    };

    auto *settings = MPasteSettings::getInst();
    settings->setPlaySound(false);
    settings->setAutoOcr(false);
    settings->setFetchLinkPreviews(false);
    settings->setOnboardingVersion(1);

    const QString assetDir = QDir(root).filePath(QStringLiteral("fixtures"));
    const QString assetPath = QDir(assetDir).filePath(QStringLiteral("p01-local-file.txt"));
    const QString historyDir = QDir(RuntimeProfile::dataDir()).filePath(MPasteSettings::CLIPBOARD_CATEGORY_NAME);
    const QString markerPath = QDir(assetDir).filePath(QStringLiteral("seed.json"));
    const QString mode = systemMode ? QStringLiteral("system-clipboard") : QStringLiteral("fixture-only");
    const bool existingSeed = QFileInfo::exists(markerPath);
    if (!existingSeed) {
        if (!check(QStringLiteral("new-profile-history-empty"),
                   QDir(historyDir).entryList({QStringLiteral("*.mpaste")}, QDir::Files).isEmpty(),
                   QStringLiteral("Refuse reseeding an existing history without its fixture marker"))) return finish();
        if (!check(QStringLiteral("fixture-directories"), QDir().mkpath(assetDir) && QDir().mkpath(historyDir))) return finish();
        QSaveFile asset(assetPath);
        if (!check(QStringLiteral("local-file-seed"), asset.open(QIODevice::WriteOnly)
                   && asset.write(filePayload) == filePayload.size() && asset.commit())) return finish();
    } else {
        QFile marker(markerPath);
        QJsonParseError parseError;
        const bool opened = marker.open(QIODevice::ReadOnly);
        const QJsonObject seed = opened ? QJsonDocument::fromJson(marker.readAll(), &parseError).object() : QJsonObject();
        if (!check(QStringLiteral("seed-marker"), opened && parseError.error == QJsonParseError::NoError
                   && seed.value(QStringLiteral("schemaVersion")).toInt() == 1
                   && seed.value(QStringLiteral("mode")).toString() == mode
                   && seed.value(QStringLiteral("fixtureCount")).toInt() == 7,
                   QStringLiteral("A fixture-only profile cannot be reused for the system clipboard test"))) return finish();
    }
    QFile asset(assetPath);
    if (!check(QStringLiteral("local-file-readback"), asset.open(QIODevice::ReadOnly) && asset.readAll() == filePayload)) return finish();
    const QList<Fixture> fixtures = makeFixtures(assetPath);
    LocalSaver saver;
    if (!existingSeed) {
        for (const Fixture &fixture : fixtures) {
            if (!check(QStringLiteral("seed-%1").arg(fixture.name),
                       saver.saveToFile(fixture.item, QDir(historyDir).filePath(fixture.name + QStringLiteral(".mpaste"))))) return finish();
        }
        if (!check(QStringLiteral("write-seed-marker"), writeJson(markerPath,
                   {{QStringLiteral("schemaVersion"), 1}, {QStringLiteral("mode"), mode},
                    {QStringLiteral("fixtureCount"), 7}}))) return finish();
        seedCreated = true;
    }
    historyCount = QDir(historyDir).entryList({QStringLiteral("*.mpaste")}, QDir::Files).size();
    if (!check(QStringLiteral("history-count-before-load"), systemMode ? historyCount >= 7 : historyCount == 7,
               QString::number(historyCount))) return finish();
    for (const Fixture &fixture : fixtures) {
        const QString path = QDir(historyDir).filePath(fixture.name + QStringLiteral(".mpaste"));
        QString detail;
        const ClipboardItem item = saver.loadFromFile(path);
        if (!check(QStringLiteral("persist-%1").arg(fixture.name),
                   QFileInfo::exists(path) && LocalSaver::isCurrentFormatFile(path)
                       && matchesFixture(fixture, item, &detail), detail)) return finish();
        std::unique_ptr<QMimeData> exported(ClipboardExportService::buildMimeData(item));
        if (!check(QStringLiteral("export-%1").arg(fixture.name), matchesExport(fixture, exported.get(), &detail), detail)) return finish();
    }

#ifdef Q_OS_WIN
    // Run the bounded controller contract before any panel startup/layout work.
    // The exact four-attempt case needs an otherwise idle event loop; UI gates are tested below.
    if (!systemMode && !runPublicationContract(checks)) { passed=false; return finish(); }
#endif
    if (!systemMode && !runFullTextSearchSmoke(checks)) { passed = false; return finish(); }

    // In opt-in mode seed before any monitor is constructed; never inspect or back up the user's clipboard.
    if (systemMode) app.clipboard()->setText(QStringLiteral("P01-SYSTEM-STARTUP synthetic clipboard seed"));
    {
        MPasteWidget panel;
        ScrollItemsWidget *board = nullptr;
        for (auto *candidate : panel.findChildren<ScrollItemsWidget*>()) {
            if (candidate->getCategory() == MPasteSettings::CLIPBOARD_CATEGORY_NAME) board = candidate;
        }
        auto *search = panel.findChild<QLineEdit*>(QStringLiteral("searchEdit"));
        auto *list = board ? board->findChild<QListView*>(QStringLiteral("boardListView")) : nullptr;
        auto *paste = panel.findChild<ClipboardPasteController*>();
        if (!check(QStringLiteral("real-widget-components"), board && search && list && paste)) return finish();
        auto *service = board->boardServiceRef();
        auto *model = board->boardModel();
        panel.show();
        if (!check(QStringLiteral("async-history-load"), QTest::qWaitFor([&]() {
                if (!service->isIndexReady() || board->boardIsLoading() || service->deferredLoadActive()) return false;
                for (const Fixture &fixture : fixtures) if (model->rowForName(fixture.name) < 0) return false;
                return true;
            }, 15000))) return finish();
        if (!check(QStringLiteral("model-history-count"), systemMode ? model->rowCount() >= 7 : model->rowCount() == 7,
                   QString::number(model->rowCount()))) return finish();
        if (!systemMode && !check(QStringLiteral("clipboard-write-blocked"), !paste->setClipboard(fixtures.first().item))) return finish();
#ifdef Q_OS_WIN
        if (!systemMode) {
            // Exercise the real double-click route with publication disabled.
            // Rejected paste must not update order or the persisted timestamp.
            QStringList beforeOrder;
            for(int row=0;row<list->model()->rowCount();++row)
                beforeOrder.append(list->model()->index(row,0).data(ClipboardBoardModel::NameRole).toString());
            const QModelIndex second=list->model()->index(1,0);
            QFile selectedFile(QDir(historyDir).filePath(second.data(ClipboardBoardModel::NameRole).toString()+".mpaste"));
            if(!check("p01d-double-click-file",selectedFile.open(QIODevice::ReadOnly))) return finish();
            const QByteArray beforeBytes=selectedFile.readAll(); selectedFile.close();
            QSignalSpy requested(paste,&ClipboardPasteController::pastingStarted);
            QSignalSpy refused(panel.findChild<ClipboardAppController*>(),&ClipboardAppController::publicationFailed);
            const bool previousAutoPaste=settings->isAutoPaste();
            settings->setAutoPaste(false); // Copy-only must reach publication even with no tracked target.
            if(!check("p01d-double-click-route",QMetaObject::invokeMethod(board,"handleActivatedIndex",
                Qt::DirectConnection,Q_ARG(QModelIndex,second)))) return finish();
            if(!check("p01e-copy-only-completion-is-asynchronous",refused.isEmpty())) return finish();
            if(!check("p01e-double-click-refusal-completed",QTest::qWaitFor([&](){return !refused.isEmpty();},1000))) return finish();
            settings->setAutoPaste(previousAutoPaste);
            QStringList afterOrder;
            for(int row=0;row<list->model()->rowCount();++row)
                afterOrder.append(list->model()->index(row,0).data(ClipboardBoardModel::NameRole).toString());
            const bool diskUnchanged=selectedFile.open(QIODevice::ReadOnly) && selectedFile.readAll()==beforeBytes;
            check("p01d-double-click-refused-no-request",requested.isEmpty() && panel.isVisible());
            if(!check("p01d-double-click-refused-history-unchanged",beforeOrder==afterOrder && diskUnchanged)) return finish();
            // Keep missing-target rejection separate from asynchronous copy-only refusal.
            refused.clear();
            settings->setAutoPaste(true);
            if(!check("p01e-no-target-route",QMetaObject::invokeMethod(board,"handleActivatedIndex",
                Qt::DirectConnection,Q_ARG(QModelIndex,second)))) return finish();
            check("p01e-no-target-refused",refused.size()==1 && requested.isEmpty() && panel.isVisible());
            settings->setAutoPaste(previousAutoPaste);
        }
#endif

        const QString longTail = QStringLiteral("P01-LONG-TAIL-NEEDLE");
        bool longPayloadMatched = false;
        for (const auto &meta : service->indexedItemsMeta()) {
            if (meta.name == fixtures[1].name) {
                longPayloadMatched = LocalSaver::mimeSectionContainsKeyword(meta.filePath, meta.mimeDataOffset, longTail);
                break;
            }
        }
        if (!check(QStringLiteral("long-tail-persisted-payload-search"), longPayloadMatched,
                   QStringLiteral("Search the real saved MIME section beyond the 512-character index prefix"))) return finish();

        auto searchFor = [&](const QString &term, const QString &expectedName) {
            search->setText(term);
            return QTest::qWaitFor([&]() {
                return list->model()->rowCount() == 1
                    && list->model()->index(0, 0).data(ClipboardBoardModel::NameRole).toString() == expectedName;
            }, 15000);
        };
        if (!check(QStringLiteral("search-chinese"), searchFor(QStringLiteral("P01-ZH-NEEDLE"), fixtures[0].name))) return finish();
        if (!check(QStringLiteral("search-long-text-prefix"), searchFor(QStringLiteral("P01 long text line."), fixtures[1].name))) return finish();
        const bool longUiMatched = searchFor(longTail, fixtures[1].name);
        observations.append(QJsonObject{{QStringLiteral("name"), QStringLiteral("search-full-long-text")},
            {QStringLiteral("expectedUiMatched"), true}, {QStringLiteral("uiMatched"), longUiMatched},
            {QStringLiteral("payloadMatched"), longPayloadMatched},
            {QStringLiteral("status"), longUiMatched ? QStringLiteral("matched") : QStringLiteral("failed")},
            {QStringLiteral("task"), QStringLiteral("P01a")},
            {QStringLiteral("detail"), QStringLiteral("Required real paged UI search of the saved long-text tail")}});
        if (!check(QStringLiteral("search-full-long-text"), longUiMatched,
                   QStringLiteral("P01a requires the real paged UI to find the saved tail"))) return finish();
        if (!check(QStringLiteral("search-html"), searchFor(QStringLiteral("P01-HTML-NEEDLE"), fixtures[2].name))) return finish();
        search->clear();
        if (!check(QStringLiteral("clear-search-restores-history"), QTest::qWaitFor([&]() {
                return systemMode ? list->model()->rowCount() >= 7 : list->model()->rowCount() == 7;
            }, 15000))) return finish();
        const QString panelPath = QDir(artifacts).filePath(QStringLiteral("fixture-panel.png"));
        if (!check(QStringLiteral("panel-screenshot"), panel.grab().save(panelPath))) return finish();
        screenshots.insert(QStringLiteral("panel"), QStringLiteral("fixture-panel.png"));

        QModelIndex previewIndex;
        for (int row = 0; row < list->model()->rowCount(); ++row) {
            const QModelIndex index = list->model()->index(row, 0);
            if (index.data(ClipboardBoardModel::NameRole).toString() == fixtures[2].name) previewIndex = index;
        }
        if (!check(QStringLiteral("preview-selection"), previewIndex.isValid())) return finish();
        list->selectionModel()->setCurrentIndex(previewIndex, QItemSelectionModel::ClearAndSelect);
        QTest::keyClick(&panel, Qt::Key_Space);
        ClipboardItemPreviewDialog *preview = nullptr;
        if (!check(QStringLiteral("space-opens-real-preview"), QTest::qWaitFor([&]() {
                preview = panel.findChild<ClipboardItemPreviewDialog*>();
                return preview && preview->isVisible();
            }, 5000))) return finish();
        if (!check(QStringLiteral("preview-content-readback"), QTest::qWaitFor([&]() {
                for (auto *browser : preview->findChildren<QTextBrowser*>()) {
                    if (browser->toPlainText().contains(QStringLiteral("P01-HTML-NEEDLE 富文本样本"))) return true;
                }
                return false;
            }, 5000))) return finish();
        const QString previewPath = QDir(artifacts).filePath(QStringLiteral("fixture-preview.png"));
        if (!check(QStringLiteral("preview-screenshot"), preview->grab().save(previewPath))) return finish();
        screenshots.insert(QStringLiteral("preview"), QStringLiteral("fixture-preview.png"));
        preview->reject();

        if (systemMode) {
            const QString captureText = QStringLiteral("P01-SYSTEM-CAPTURE synthetic monitor readback ")
                + QString::number(QDateTime::currentMSecsSinceEpoch());
            app.clipboard()->setText(captureText);
            QString capturedPath;
            const bool captured = QTest::qWaitFor([&]() {
                for (const auto &meta : service->indexedItemsMeta()) {
                    if (meta.searchableText.contains(captureText.toLower()) && QFileInfo::exists(meta.filePath)) {
                        const ClipboardItem diskItem = saver.loadFromFile(meta.filePath);
                        if (diskItem.getText() == captureText) { capturedPath = meta.filePath; return true; }
                    }
                }
                return false;
            }, 15000);
            system.insert(QStringLiteral("captureVerified"), captured);
            if (!check(QStringLiteral("system-monitor-persisted-capture"), captured, capturedPath)) {
                system.insert(QStringLiteral("status"), QStringLiteral("failed"));
                return finish();
            }
            settings->setAutoPaste(true);
            settings->setPasteShortcutMode(MPasteSettings::CtrlVShortcut);
#ifdef Q_OS_WIN
            if (!runWindowsPasteSmoke(panel,*paste,fixtures[0].item,checks,system)) { passed=false; return finish(); }
#else
            panel.hide();
            QTextEdit receiver;
            receiver.setWindowTitle(QStringLiteral("MyPaste P01 synthetic paste receiver"));
            receiver.resize(640, 240);
            receiver.show();
            receiver.activateWindow();
            receiver.setFocus();
            qInfo() << "[fixture-smoke] waiting for controlled receiver to become the native foreground window";
            if (!check(QStringLiteral("controlled-receiver-focused"), QTest::qWaitFor([&]() {
                    const bool qtFocused = receiver.isActiveWindow() && QApplication::focusWidget() == &receiver;
#ifdef Q_OS_WIN
                    return qtFocused && GetForegroundWindow() == reinterpret_cast<HWND>(receiver.winId());
#else
                    return qtFocused;
#endif
                }, 30000))) return finish();
            settings->setAutoPaste(true);
            settings->setPasteShortcutMode(MPasteSettings::CtrlVShortcut);
            if (!check(QStringLiteral("system-clipboard-export"), paste->setClipboard(fixtures[0].item))) return finish();
            paste->pasteToTarget(receiver.winId());
            const bool readback = QTest::qWaitFor([&]() { return receiver.toPlainText() == fixtures[0].text; }, 8000);
            system.insert(QStringLiteral("targetReadbackVerified"), readback);
            system.insert(QStringLiteral("status"), readback ? QStringLiteral("passed") : QStringLiteral("failed"));
            if (!check(QStringLiteral("sendinput-target-readback"), readback)) return finish();
            if (!check(QStringLiteral("paste-controller-finished"),
                       QTest::qWaitFor([&]() { return !paste->isPasting(); }, 3000))) return finish();
#endif
        }
        historyCount = QDir(historyDir).entryList({QStringLiteral("*.mpaste")}, QDir::Files).size();
        check(QStringLiteral("history-count-after-ui"), systemMode ? historyCount >= 7 : historyCount == 7,
              QString::number(historyCount));
        panel.hide();
    }
    // Board-service destructors join their own workers before the application returns.
    return finish();
}
