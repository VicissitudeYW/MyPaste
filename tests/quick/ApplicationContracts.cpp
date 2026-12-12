// input: Shared application/session, QML adapter and synthetic fixtures including distinct original and thumbnail sizes, using an isolated profile.
// output: Isolated contracts for floating-popup input routing, Tab-reachable read-only Widgets body scrolling, focus and close/paste keys, request-scoped Widgets preview close/hide, fallback and image-fit callbacks, conservative presentation-role selection snapshots, original-image loading interaction gates, opt-in real Windows local OCR for known English, Chinese and mixed text and two-process tilted-image persistence with rendered word-border evidence, high-DPI source-icon persistence and image requests, revision-guarded plain text drafts with exact MIME undo, exact-source original publication with retry and v4-v7 offset compatibility, exact compressed light text, fully visible NativeText shortcuts across themes, blocked restores and font changes, short-work-area settings with fixed-title scrolling and revealed Tab/Backtab focus, keyboard-reachable settings switches with contrasting focus tracks and single Space activation, rendered selected-board-color keyboard focus with exclusive repeated Space/mouse activation, readable keyboard-reachable narrow search filters, injected high-contrast palette rendering and restoration after queued host geometry settles, literal Widgets details source titles, literal screen-bounded Widgets preview headers and keyboard-focused preview actions with scoped Space/Enter behavior, checked single/batch board copies with original-source-only payloads, cancellable persisted search, presentation performance, fixed-time ordinary light reference and four-mode type geometry and font evidence with an original photographic fixture, ordinary colored two-row and compact baseline-aligned card headers with shared time, natural-size Fit thumbnails and compact media gradients, Quick current-row recovery, identity-stable deferred result location through keyboard-activated menus and scoped selection/edit keys, ordinary-light selected-card outer-border clipping and focus, semantic status colors, checked deletion/unfavorite, index-ready guarded edits and visible deferred menu undo, OCR and shared retention with spontaneous draft preservation.
// pos: Optional application regression, invoked before any main window is created.
// update: Keep tests/quick/README.md and the matching docs/verification slice report in sync.
#include "ApplicationContracts.h"
#include <QtTest>
#include <QtTest/qtestspontaneevent.h>
#include <QHideEvent>
#include <QShowEvent>
#include <QScreen>
#include <QMouseEvent>
#include <QApplication>
#include <QAccessible>
#include <QMimeData>
#include <QDataStream>
#include <QPointer>
#include <QDir>
#include <QProcess>
#include <QProcessEnvironment>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QHash>
#include <QCryptographicHash>
#include <QSaveFile>
#include <QSettings>
#include <QElapsedTimer>
#include <QTemporaryDir>
#include <QFileInfo>
#include <QListView>
#include <QMenu>
#include <QToolButton>
#include <QStackedWidget>
#include <QScrollArea>
#include <QScrollBar>
#include <QFontMetrics>
#include <QFontDatabase>
#include <QFontInfo>
#include <QLineF>
#include <QScopeGuard>
#include <QSemaphore>
#include <algorithm>
#include <cmath>
#include <limits>
#include <QPainter>
#include <QBuffer>
#include <QTextDocument>
#include <QTextBrowser>
#include <QTextCursor>
#include <QTextCharFormat>
#include <QComboBox>
#include <QSpinBox>
#include <QSlider>
#include <QKeySequenceEdit>
#include <QLineEdit>
#include <QShortcutEvent>
#include <QMetaEnum>
#include <QStyle>
#include <QStyleOptionFrame>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>
#include <QThread>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <shellapi.h>
#include <dwmapi.h>
#include "tests/windows/NativeClipboardSmoke.h"
#endif
#include "tests/quick/FixtureApplicationIcon.h"
#include "utils/RuntimeProfile.h"
#include "utils/MPasteSettings.h"
#include "utils/WindowsHotkeyKey.h"
#include "data/LocalSaver.h"
#include "data/CardPreviewMetrics.h"
#include "app/ClipboardBoardSession.h"
#include "app/ClipboardApplication.h"
#include "app/UiHostSelection.h"
#include "utils/ClipboardMonitor.h"
#include "utils/ClipboardExportService.h"
#include "utils/OcrService.h"
#include "tests/windows/CapturePauseContract.h"
#include "tests/windows/MultiPasteContract.h"
#include "widget/ScrollItemsWidget.h"
#include "widget/MPasteSettingsWidget.h"
#include "widget/ToggleSwitch.h"
#include "widget/HistoryRetentionSettingsWidget.h"
#include "app/ClipboardBoardActionService.h"
#include "app/ClipboardBoardModel.h"
#include "widget/ClipboardBoardProxyModel.h"
#include "widget/ClipboardCardDelegate.h"
#include "widget/ClipboardItemDetailsDialog.h"
#include "widget/ClipboardItemPreviewDialog.h"
#include "widget/ZoomableImageView.h"
#ifdef MPASTE_ENABLE_QUICK_UI
#include "quick/QuickPanelVisibilityPolicy.h"
#include "quick/QuickBoardMetadataStore.h"
#include "quick/ClipboardQuickModel.h"
#include "quick/ClipboardImageProvider.h"
#include "quick/QuickPanelHost.h"
#include "quick/QuickPanelPresentation.h"
#include "quick/QuickCardIcons.h"
#include <QQuickWindow>
#include <QQuickItem>
#include <QCursor>
#include <QInputMethodEvent>
#include <QSortFilterProxyModel>
#include <QtTest/qtestwheel.h>
#include <QAbstractItemModelTester>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlProperty>
#include <QJSValue>
#endif
namespace {
qreal expectedQuickPanelSurfaceInset() {
#ifdef Q_OS_WIN
    return 0.0;
#else
    return 8.0;
#endif
}

ClipboardItem sample(const QString &name,const QString &text) {
    QMimeData mime; mime.setText(text); mime.setData("application/x-p02", "original-mime");
    ClipboardItem item(QPixmap(),&mime); item.setName(name); return item;
}
QMap<QString,QByteArray> exactMimePayloads(ClipboardItem item) {
    QMap<QString,QByteArray> payloads;
    if(const auto *mime=item.getMimeData()) {
        for(const auto &format:mime->formats()) {
            payloads.insert(format,mime->data(format));
        }
    }
    return payloads;
}
bool writeKeywordCancellationItem(ClipboardBoardService *service, const QString &name,
                                  const QString &tail, const QDateTime &time) {
    QMimeData mime;
    mime.setText(QStringLiteral("short plain header"));
    mime.setData(QStringLiteral("application/xml"),
        QByteArrayLiteral("<synthetic>") + QByteArray(128, 'x') + tail.toUtf8()
            + QByteArrayLiteral("</synthetic>"));
    ClipboardItem item(QPixmap(), &mime);
    item.setName(name);
    item.setTime(time);
    const QString path = service->filePathForName(name);
    LocalSaver saver;
    return QDir().mkpath(QFileInfo(path).absolutePath()) && saver.saveToFile(item, path);
}
bool writeLegacyPersistenceFixture(const QString &path,quint32 version,const QString &name,
                                   const QString &alias,bool pinned) {
    if(version<4 || version>6) return false;
    QFile file(path);
    if(!file.open(QIODevice::WriteOnly)) return false;

    QDataStream stream(&file);
    stream << QStringLiteral("MPASTE_CLIP_V%1").arg(version) << version << quint32(0);
    stream << QDateTime::fromString(QStringLiteral("2020-01-02T03:04:05Z"),Qt::ISODate)
           << name << QPixmap() << QPixmap() << QStringLiteral("legacy title")
           << QStringLiteral("https://example.com/legacy");
    if(version>=5) stream << alias;
    if(version>=6) stream << pinned;
    stream << quint32(Text) << QStringLiteral("legacy text body") << quint32(0)
           << QByteArrayLiteral("legacy-fingerprint") << QPixmap();

    const qint64 mimeOffsetPosition=file.pos();
    stream << quint64(0);
    const quint64 mimeOffset=static_cast<quint64>(file.pos());
    stream << quint32(2)
           << QStringLiteral("text/plain") << quint32(0) << QByteArrayLiteral("legacy text body")
           << QStringLiteral("application/x-mpaste-p12") << quint32(1) << QByteArrayLiteral("legacy raw data");
    if(stream.status()!=QDataStream::Ok || !file.seek(mimeOffsetPosition)) return false;
    stream << mimeOffset;
    return stream.status()==QDataStream::Ok;
}
// P13d1 fixtures own only disposable profile settings and their four retention keys.
const QStringList retentionContractKeys{QStringLiteral("main/historyRetentionValueV2"),
    QStringLiteral("main/historyRetentionUnitV2"), QStringLiteral("main/historyRetentionValue"),
    QStringLiteral("main/historyRetentionUnit")};

class RetentionContractState {
public:
    RetentionContractState() : settings(MPasteSettings::getInst()),
        value(settings->getHistoryRetentionValue()), unit(settings->getHistoryRetentionUnit()),
        mode(settings->getHistoryViewMode()), path(RuntimeProfile::settingsFile()),
        backup(path + QStringLiteral(".p13d1-preserved")) {
        QSettings stored(path, QSettings::IniFormat);
        stored.setFallbacksEnabled(false);
        for (const auto &key : retentionContractKeys) {
            existed.append(stored.contains(key));
            values.append(stored.value(key));
        }
    }
    ~RetentionContractState() {
        unblock();
        QSettings stored(path, QSettings::IniFormat);
        stored.setFallbacksEnabled(false);
        for (int i = 0; i < retentionContractKeys.size(); ++i) {
            if (existed.at(i)) stored.setValue(retentionContractKeys.at(i), values.at(i));
            else stored.remove(retentionContractKeys.at(i));
        }
        stored.sync();
        settings->setHistoryRetentionValue(value);
        settings->setHistoryRetentionUnit(unit);
        settings->setHistoryViewMode(mode);
    }
    bool block() {
        if (QFileInfo::exists(backup) || !QFile::rename(path, backup)) return false;
        blocked = true;
        return QDir().mkdir(path);
    }
    bool unblock() {
        if (!blocked) return true;
        if (QFileInfo(path).isDir() && !QDir().rmdir(path)) return false;
        if (!QFile::rename(backup, path)) return false;
        blocked = false;
        return true;
    }
    MPasteSettings *settings;
private:
    int value;
    MPasteSettings::HistoryRetentionUnit unit;
    MPasteSettings::HistoryViewMode mode;
    QString path, backup;
    QVariantList values;
    QList<bool> existed;
    bool blocked = false;
};

QJsonObject retentionProbe(const QString &profile) {
    QString executable = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("profile_tests"));
#ifdef Q_OS_WIN
    executable += QStringLiteral(".exe");
#endif
    QProcess process;
    process.start(executable, {QStringLiteral("--settings-probe"), profile, QStringLiteral("retention")});
    if (!process.waitForStarted(5000))
        return {{QStringLiteral("probeFailure"), process.errorString()}};
    if (!process.waitForFinished(15000)) {
        process.kill();
        process.waitForFinished(5000);
        return {{QStringLiteral("probeFailure"), QStringLiteral("Retention probe timed out")}};
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0)
        return {{QStringLiteral("probeFailure"), QString::fromUtf8(process.readAllStandardError())
            + QString::number(process.exitCode())}};
    QJsonParseError error;
    const auto result = QJsonDocument::fromJson(process.readAllStandardOutput(), &error);
    if (error.error != QJsonParseError::NoError || !result.isObject())
        return {{QStringLiteral("probeFailure"), error.errorString()}};
    return result.object();
}

QVariantList retentionStoredValues() {
    QSettings stored(RuntimeProfile::settingsFile(), QSettings::IniFormat);
    stored.setFallbacksEnabled(false);
    QVariantList result;
    for (const auto &key : retentionContractKeys) result.append(stored.value(key).toInt());
    return result;
}

QDialog *retentionDialog() {
    for (auto *widget : QApplication::topLevelWidgets())
        if (widget->objectName() == QStringLiteral("historyRetentionDialog"))
            return qobject_cast<QDialog *>(widget);
    return nullptr;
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
class BufferedCaptureMonitor final : public ClipboardMonitor {
public:
    void primeCurrentClipboard() override {}
    void push(const ClipboardItem &item) { emit clipboardUpdated(item,0); }
};
struct HistoryExpirySettings {
    MPasteSettings *settings = MPasteSettings::getInst();
    MPasteSettings::HistoryViewMode mode = settings->getHistoryViewMode();
    int retentionValue = settings->getHistoryRetentionValue();
    MPasteSettings::HistoryRetentionUnit retentionUnit = settings->getHistoryRetentionUnit();
    explicit HistoryExpirySettings(bool paged = false) {
        settings->setHistoryViewMode(paged ? MPasteSettings::ViewModePaged
                                         : MPasteSettings::ViewModeContinuous);
        settings->setHistoryRetentionValue(1);
        settings->setHistoryRetentionUnit(MPasteSettings::RetentionDays);
    }
    ~HistoryExpirySettings() {
        settings->setHistoryViewMode(mode);
        settings->setHistoryRetentionValue(retentionValue);
        settings->setHistoryRetentionUnit(retentionUnit);
    }
};
struct HistoryExpiryFixture {
    std::unique_ptr<ScrollItemsWidget> view;
    std::unique_ptr<ClipboardBoardSession> standalone;
    ClipboardBoardSession *board = nullptr;
    explicit HistoryExpiryFixture(bool widgets = false, const QString &categoryName = QString()) {
        const QString category = categoryName.isEmpty()
            ? QStringLiteral("P12c-") + QUuid::createUuid().toString(QUuid::Id128) : categoryName;
        if (widgets) {
            view = std::make_unique<ScrollItemsWidget>(category, QStringLiteral("#456789"));
            board = view->boardSession();
        } else {
            standalone = std::make_unique<ClipboardBoardSession>(category);
            board = standalone.get();
        }
    }
    ClipboardBoardService *service() const { return board->service(); }
    bool put(const ClipboardItem &item) {
        service()->saveItem(item);
        if (board->model()->rowForName(item.getName()) < 0) board->appendLoaded(item);
        return QFileInfo::exists(service()->filePathForName(item.getName()))
            && board->model()->rowForName(item.getName()) >= 0;
    }
    static ClipboardItem expired(const QString &name) {
        auto item = sample(name, QStringLiteral("synthetic expiry ") + name);
        item.setTime(QDateTime::currentDateTime().addDays(-3));
        return item;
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
void clickQuickItem(QQuickWindow *window,QQuickItem *item,Qt::MouseButton button=Qt::LeftButton) {
    QCoreApplication::processEvents();
    // Positioners can defer their new centered geometry until polish, even
    // after the model/text signal has already reached its final value.
    QList<QQuickItem*> ancestors;
    for(auto *parent=item;parent;parent=parent->parentItem()) ancestors.prepend(parent);
    const auto before=visibleSceneRect(item);
    for(auto *parent:ancestors) parent->ensurePolished();
    if(before!=visibleSceneRect(item)) qInfo()<<"Polished pending click geometry"<<item->objectName()<<before<<visibleSceneRect(item);
    auto *targetWindow = item->window() ? item->window() : window;
    QTest::mouseClick(targetWindow,button,Qt::NoModifier,visibleSceneRect(item).center().toPoint());
}
void wheelQuickItem(QQuickWindow *window,QQuickItem *item,const QPoint &angleDelta) {
    if (item->window()) window = item->window();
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
QByteArray selectionCommandProbeSource() {
    return R"(
            import QtQml
            QtObject {
                property bool dark: false
                property string uiFontFamily: ""
                property var boardIds: ["history"]
                property var navigationBoards: []
                property var boardPalette: []
                property string selectedBoard: "history"
                property string status: ""
                property string searchQuery: ""
                property bool loading: false
                property bool animationsEnabled: false
                property bool presentationVisible: true
                property bool localRelatedItemsEnabled: false
                property var itemModel
                property var archivedBoards: []
                property int multiPasteCallCount: 0
                property var lastMultiPasteIds: []
                property var lastMultiPasteEntries: []
                property var selectionSnapshot: []
                property bool searchFiltersActive: false
                property int pasteStackCount: 0
                property bool pasteStackCanUndo: false
                property bool pasteStackCollecting: false
                property bool globalSearchEnabled: false
                property int editorReadCount: 0
                property int itemUndoCount: 0
                property bool imageEditBusy: false
                property var lastEditorTarget: ({})
                property var lastUndoTarget: ({})
                signal pasteCommand(string itemId, bool plainText)
                signal boardChanged()
                signal searchChanged()
                signal presentationVisibilityChanged()
                function pasteItem(id, plain) { pasteCommand(id, plain); return true }
                function pasteItems(ids) {
                    lastMultiPasteIds = ids
                    multiPasteCallCount += 1
                    return true
                }
                function pasteSearchResults(entries) {
                    lastMultiPasteEntries = entries
                    multiPasteCallCount += 1
                    return true
                }
                function resultBoardId(index) {
                    return index >= 0 && index < selectionSnapshot.length ? selectionSnapshot[index].boardId : ""
                }
                function itemIdAtFilteredIndex(index) {
                    if (selectionSnapshot.length > 0)
                        return index >= 0 && index < selectionSnapshot.length ? selectionSnapshot[index].itemId : ""
                    const ids = ["command-item", "second-command-item"]
                    return index >= 0 && index < ids.length ? ids[index] : ""
                }
                function selectionEntries() {
                    if (selectionSnapshot.length > 0) return selectionSnapshot
                    return [
                        {boardId: "history", itemId: "command-item", contentType: 1, alias: "first alias"},
                        {boardId: "history", itemId: "second-command-item", contentType: 1, alias: "second alias"},
                        {boardId: "history", itemId: "rich-command-item", contentType: 4, alias: "rich alias"},
                        {boardId: "history", itemId: "link-command-item", contentType: 2, alias: "link alias"}
                    ]
                }
                function itemEditorData(board, item) {
                    editorReadCount += 1
                    lastEditorTarget = {boardId: board, itemId: item}
                    return {canEditText: true, text: "probe body", title: "unused body title"}
                }
                function canUndoBoardItemEdit(board, item) { return true }
                function undoBoardItemEdit(board, item) {
                    itemUndoCount += 1
                    lastUndoTarget = {boardId: board, itemId: item}
                    return true
                }
                function boardItemImageTransformBusy(board) { return imageEditBusy }
                function canMoveBoard(id, direction) { return false }
                function moveBoard(id, direction) { return false }
                function createBoard(title, color) { return false }
                function updateBoardMetadata(id, title, color) { return false }
                function archiveBoard(id) { return false }
                function restoreBoard(id) { return false }
                function addItemToBoard(source, item, target) { return false }
                function preparePreview(id) {}
                function prepareBoardPreview(board, id) {}
                function setSearch(text) {
                    if (searchQuery === text) return
                    searchQuery = text
                    itemModel.setFilterFixedString(text)
                    searchChanged()
                }
                function selectBoard(id) { selectedBoard = id; boardChanged() }
                function hidePanel() {}
            })";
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
// input: Real Quick models and Main.qml with counted safe-host snapshot calls.
// output: Cached app-icon accent colors and conservative display-role selection pruning.
// pos: Included in ApplicationContracts private slots; isolated synthetic profiles only.
// update: Keep tests/quick/README.md and the P14l verification report in sync.
#ifdef MPASTE_ENABLE_QUICK_UI
    void quickModelPublishesAccentFromTheDisplayedSourceIcon() {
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

    void quickPresentationChangesAvoidSelectionSnapshots_data() {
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
    void quickPresentationChangesAvoidSelectionSnapshots() {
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
            host.setSearchFilters(Text, {}, QuickPanelHost::AnyTime);
        }
        QQmlApplicationEngine engine;
        QQmlComponent component(&engine);
        QByteArray source = selectionCommandProbeSource();
        source.replace("function selectionEntries()", "function unusedLegacySelectionEntries()");
        source.replace("property bool dark: false", R"(
            property bool dark: false
            property int motionDuration: 0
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
    void windowsLocalOcrRecognizesSyntheticText_data() {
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
    void windowsLocalOcrRecognizesSyntheticText() {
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
    void windowsTiltedOcrPersistsAndReopens() {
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
            const bool accepted = application.requestItemOcr(QStringLiteral("history"), id);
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
    void clipboardCapturePauseContracts() { QVERIFY(runCapturePauseContract()); }
    void clipboardMultiPasteContracts() { QVERIFY(runMultiPasteContract()); }
    void compressedLightTextPreservesUtf16AndStateTransitions() {
        QString text(40000, QChar(u'中'));
        text[0] = QChar(0xfeff);
        text[1] = QChar(0);
        text[511] = QChar(0xd83d);
        text[512] = QChar(0xde42);
        text[700] = QChar(0xd800);
        text[701] = QChar(u'x');
        text += QStringLiteral("Full-Tail-Needle");

        ClipboardItem item;
        item.setLightLoaded(Text, text, {});
        item.setTitle(QStringLiteral("Title-only-marker"));
        item.setAlias(QStringLiteral("Alias-only-marker"));
        item.setUrl(QStringLiteral("https://example.com/url-only-marker"));
        int mimeLoads = 0;
        const QString materialized = QStringLiteral("Materialized MIME text");
        item.setMimeDataLoader([&](ClipboardItem &target) {
            ++mimeLoads;
            auto *mime = new QMimeData;
            mime->setText(materialized);
            target.setMimeData(mime);
        });
        QCOMPARE(item.getNormalizedText(), text);
        QCOMPARE(item.normalizedTextLength(), text.size());
        for (qsizetype length : {qsizetype(0), qsizetype(500), qsizetype(512),
                                 qsizetype(513), qsizetype(-1), qsizetype(-2)}) {
            QCOMPARE(item.getNormalizedTextPreview(length), text.left(length));
        }
        QVERIFY(item.contains(QStringLiteral("full-tail-needle")));
        QVERIFY(item.contains(QStringLiteral("TITLE-ONLY-MARKER")));
        QVERIFY(item.contains(QStringLiteral("ALIAS-ONLY-MARKER")));
        QVERIFY(item.contains(QStringLiteral("URL-ONLY-MARKER")));
        QVERIFY(!item.contains(QStringLiteral("absent-marker")));
        QCOMPARE(item.getContentType(), Text);
        QCOMPARE(item.getPreviewKind(), TextPreview);
        QVERIFY(!item.isMimeDataLoaded());
        QCOMPARE(mimeLoads, 0);

        ClipboardItem copied(item);
        ClipboardItem assigned = sample("old-state", "old body");
        assigned = item;
        QCOMPARE(copied.getNormalizedText(), text);
        QCOMPARE(assigned.getNormalizedText(), text);
        QCOMPARE(copied.normalizedTextLength(), text.size());
        QCOMPARE(assigned.getNormalizedTextPreview(512), text.left(512));
        assigned.setLightLoaded(Text, QStringLiteral("short replacement"), {});
        QCOMPARE(assigned.getNormalizedText(), QStringLiteral("short replacement"));
        QCOMPARE(assigned.normalizedTextLength(), qsizetype(17));
        assigned.setLightLoaded(Text, text, {});
        QCOMPARE(assigned.getNormalizedText(), text);
        QCOMPARE(mimeLoads, 0);
        assigned.ensureMimeDataLoaded();
        QCOMPARE(mimeLoads, 1);
        QVERIFY(assigned.isMimeDataLoaded());
        QCOMPARE(assigned.getNormalizedText(), materialized);
        QCOMPARE(assigned.getNormalizedTextPreview(7), materialized.left(7));
        QCOMPARE(assigned.normalizedTextLength(), materialized.size());
        QVERIFY(!item.isMimeDataLoaded());
        QCOMPARE(item.getNormalizedText(), text);

        QMimeData lightMime;
        lightMime.setText(QStringLiteral("in-memory lightweight"));
        const auto lightweight = ClipboardItem::createLightweight(QPixmap(), &lightMime);
        QCOMPARE(lightweight.getNormalizedTextPreview(9), lightMime.text().left(9));
        QCOMPARE(lightweight.normalizedTextLength(), lightMime.text().size());
    }
    void persistedLongLightTextKeepsModelsPreviewMergeAndMime() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        QString text = QStringLiteral("长文正文 ").repeated(12000);
        text += QStringLiteral("Full-Persisted-Tail-Needle");
        QMimeData mime;
        mime.setText(text);
        mime.setData(QStringLiteral("application/x-p14h"), QByteArray("raw\0payload", 11));
        ClipboardItem original(QPixmap(), &mime);
        original.setName(QStringLiteral("p14h-long-text"));
        const QByteArray fingerprint = original.fingerprint();
        LocalSaver saver;
        const QString path = QDir(temporary.path()).filePath(original.getName() + ".mpaste");
        QVERIFY(saver.saveToFile(original, path));
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray raw = file.readAll();
        file.close();
        auto light = saver.loadFromFileLight(path);
        auto rawLight = saver.loadFromRawDataLight(raw, path);
        for (const auto *loaded : {&light, &rawLight}) {
            QVERIFY(!loaded->isMimeDataLoaded());
            QCOMPARE(loaded->getNormalizedText(), text);
            QCOMPARE(loaded->normalizedTextLength(), text.size());
            QCOMPARE(loaded->fingerprint(), fingerprint);
            QVERIFY(loaded->contains(QStringLiteral("full-persisted-tail-needle")));
        }

        ClipboardBoardSession board("P14h-model-and-merge");
        QVERIFY(board.appendLoaded(light));
        QVERIFY(board.appendLoaded(sample("p14h-second", "second body")));
        auto *model = board.model();
        const QModelIndex first = model->index(0, 0);
        QCOMPARE(model->data(first, ClipboardBoardModel::NormalizedTextRole).toString(), text.left(500));
        QCOMPARE(model->data(first, ClipboardBoardModel::TextLengthRole).toLongLong(), qint64(text.size()));
        QCOMPARE(model->data(first, Qt::DisplayRole).toString(), text);
#ifdef MPASTE_ENABLE_QUICK_UI
        ClipboardQuickModel quickModel(&board);
        QCOMPARE(quickModel.data(quickModel.index(0, 0), ClipboardQuickModel::PreviewTextRole).toString(), text.left(512));
        QCOMPARE(quickModel.data(quickModel.index(0, 0), Qt::DisplayRole).toString(), text.left(512));
#endif
        QString combined;
        const QStringList ids{QStringLiteral("p14h-second"), original.getName()};
        QVERIFY(QMetaObject::invokeMethod(&board, "combinedPlainTextForItems", Qt::DirectConnection,
            Q_RETURN_ARG(QString, combined), Q_ARG(QStringList, ids)));
        QCOMPARE(combined, text + QStringLiteral("\n\nsecond body"));
        QVERIFY(!model->itemPtrAt(0)->isMimeDataLoaded());

        ClipboardItemPreviewDialog dialog;
        const auto closePreview = qScopeGuard([&] { dialog.close(); });
        auto *browser = dialog.findChild<QTextBrowser *>("auroraWell");
        QVERIFY(browser);
        dialog.showItem(light);
        QTRY_COMPARE(browser->toPlainText(), text);
        dialog.close();
        QVERIFY(!light.isMimeDataLoaded());

        QScopedPointer<QMimeData> restored(rawLight.createMimeData());
        QVERIFY(restored);
        QCOMPARE(restored->formats(), mime.formats());
        for (const auto &format : mime.formats()) {
            QCOMPARE(restored->data(format), mime.data(format));
        }
        QCOMPARE(rawLight.getNormalizedText(), text);
        QCOMPARE(rawLight.normalizedTextLength(), text.size());
        QCOMPARE(rawLight.fingerprint(), fingerprint);

        // Keep the valid header and replace only this synthetic file's MIME section.
        const QString fallbackPath = QDir(temporary.path()).filePath("p14h-empty-mime.mpaste");
        QFile fallbackFile(fallbackPath);
        QVERIFY(fallbackFile.open(QIODevice::WriteOnly));
        const QByteArray header = raw.left(qsizetype(light.mimeDataFileOffset()));
        QCOMPARE(fallbackFile.write(header), qint64(header.size()));
        QDataStream fallbackStream(&fallbackFile);
        fallbackStream << quint32(0);
        QCOMPARE(fallbackStream.status(), QDataStream::Ok);
        fallbackFile.close();
        auto fallback = light;
        QVERIFY(LocalSaver::loadMimeSection(fallbackPath, light.mimeDataFileOffset(), fallback));
        QCOMPARE(fallback.getNormalizedText(), text);
        QCOMPARE(fallback.getMimeData()->text(), text);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), raw);
    }
    void widgetsPreviewCloseInvalidatesPending_data() {
        QTest::addColumn<int>("action");
        QTest::addColumn<bool>("dropPayload");
        for (int action = 0; action < 4; ++action) {
            QTest::newRow(qPrintable(QStringLiteral("close-%1-result").arg(action))) << action << false;
            QTest::newRow(qPrintable(QStringLiteral("close-%1-fallback").arg(action))) << action << true;
        }
    }
    void widgetsPreviewCloseInvalidatesPending() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QFETCH(int, action);
        QFETCH(bool, dropPayload);
        ClipboardItemPreviewDialog dialog;
        const auto cleanup = qScopeGuard([&] { dialog.close(); });
        struct Observer : QObject {
            int payloads = 0;
            int shows = 0;
            bool drop = false;
            bool eventFilter(QObject *, QEvent *event) override {
                if (event->type() == QEvent::Show) ++shows;
                if (event->type() == QEvent::MetaCall) {
                    ++payloads;
                    return drop;
                }
                return false;
            }
        } observer;
        observer.drop = dropPayload;
        dialog.installEventFilter(&observer);
        auto *browser = dialog.findChild<QTextBrowser *>("auroraWell");
        QVERIFY(browser);
        const auto item = sample("p14m-closing", "closed synthetic body");
        dialog.showItem(item);
        QVERIFY(!dialog.isVisible());
        const QString loading = browser->toPlainText();
        if (action == 0) dialog.reject();
        if (action == 1) QVERIFY(dialog.close());
        if (action == 2) static_cast<QWidget *>(&dialog)->hide();
        if (action == 3) static_cast<QWidget *>(&dialog)->setVisible(false);
        QTRY_VERIFY(observer.payloads > 0);
        QTest::qWait(450);
        QVERIFY(!dialog.isVisible());
        QCOMPARE(observer.shows, 0);
        QCOMPARE(browser->toPlainText(), loading);
        observer.drop = false;
        dialog.showItem(sample("p14m-reopen", "reopened synthetic body"));
        QTRY_VERIFY(dialog.isVisible());
        QTRY_COMPARE(browser->toPlainText(), QStringLiteral("reopened synthetic body"));
        QCOMPARE(observer.shows, 1);
        dialog.hide();
        QTest::qWait(450);
        QVERIFY(!dialog.isVisible());
        QCOMPARE(observer.shows, 1);
    }
    void widgetsPreviewOldResultCannotReplaceNewItem() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        ClipboardItemPreviewDialog dialog;
        const auto cleanup = qScopeGuard([&] { dialog.close(); });
        auto *browser = dialog.findChild<QTextBrowser *>("auroraWell");
        QVERIFY(browser);
        dialog.showItem(sample("p14m-old", "old synthetic body"));
        dialog.reject();
        dialog.showItem(sample("p14m-new", "new synthetic body"));
        QTRY_VERIFY(dialog.isVisible());
        QTRY_COMPARE(browser->toPlainText(), QStringLiteral("new synthetic body"));
        QTest::qWait(450);
        QVERIFY(dialog.isVisible());
        QCOMPARE(browser->toPlainText(), QStringLiteral("new synthetic body"));
    }
    void widgetsPreviewClosedImageCallbacksKeepZoom() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        ClipboardItemPreviewDialog dialog;
        const auto cleanup = qScopeGuard([&] { dialog.close(); });
        auto *imageView = dialog.findChild<ZoomableImageView *>();
        QVERIFY(imageView);
        QImage image(800, 600, QImage::Format_RGB32);
        image.fill(Qt::cyan);
        QMimeData mime;
        mime.setImageData(image);
        ClipboardItem item(QPixmap(), &mime);
        item.setName("p14m-image");
        QCOMPARE(item.getContentType(), Image);
        dialog.showItem(item);
        // Deliver only the worker result. The two zero-time image fits it
        // posts remain queued until the next delivery, after explicit hide.
        QElapsedTimer wait;
        wait.start();
        while (!imageView->hasImage() && wait.elapsed() < 5000) {
            QThread::msleep(2);
            QCoreApplication::sendPostedEvents(&dialog, QEvent::MetaCall);
        }
        QVERIFY(imageView->hasImage());
        QVERIFY(dialog.isVisible());
        dialog.hide();
        imageView->zoomBy(2.0);
        const QSize zoomed = imageView->widget()->size();
        QCoreApplication::sendPostedEvents(&dialog, QEvent::MetaCall);
        QCOMPARE(imageView->widget()->size(), zoomed);
        QVERIFY(!dialog.isVisible());
        dialog.showItem(sample("p14m-after-image", "text after closed image"));
        auto *browser = dialog.findChild<QTextBrowser *>("auroraWell");
        QTRY_COMPARE(browser->toPlainText(), QStringLiteral("text after closed image"));
        QTRY_VERIFY(dialog.isVisible());
        QTest::qWait(450);
        QCOMPARE(browser->toPlainText(), QStringLiteral("text after closed image"));
    }
    void widgetsDetailsHeaderKeepsLiteralSource() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        ClipboardItemDetailsDialog dialog;
        const auto closeDetails = qScopeGuard([&] {
            dialog.close();
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        });
        auto *title = dialog.findChild<QLabel *>("auroraTitle");
        QVERIFY(title);
        const QStringList sources{QString(), QStringLiteral("<b>Editor</b>"), QStringLiteral("Code&lt;Lab")};
        QString typeLabel;
        for (const QString &source : sources) {
            auto item = sample(QStringLiteral("p04x-details-header"), QStringLiteral("Synthetic details body"));
            item.setSourceApp(source);
            QCOMPARE(item.getContentType(), Text);
            dialog.showItem(item);
            QTRY_VERIFY(dialog.isVisible());
            QVERIFY(title->isVisible());
            if (source.isEmpty()) {
                typeLabel = title->text();
                QVERIFY(!typeLabel.isEmpty());
            } else {
                QCOMPARE(title->text(), source + QStringLiteral(" \u00B7 ") + typeLabel);
            }
            QCOMPARE(title->textFormat(), Qt::PlainText);
            QLabel reference;
            reference.setFont(title->font());
            reference.setTextFormat(Qt::PlainText);
            reference.setText(title->text());
            reference.setContentsMargins(title->contentsMargins());
            reference.setMargin(title->margin());
            reference.setIndent(title->indent());
            reference.setWordWrap(title->wordWrap());
            reference.setAlignment(title->alignment());
            QCOMPARE(title->sizeHint(), reference.sizeHint());
            dialog.close();
            QVERIFY(!dialog.isVisible());
        }
    }
    void widgetsPreviewHeadersKeepLiteralAliasAndSource() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        ClipboardItemPreviewDialog dialog;
        const auto closePreview = qScopeGuard([&] {
            dialog.close();
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        });
        auto *title = dialog.findChild<QLabel *>("auroraTitle");
        auto *subtitle = dialog.findChild<QLabel *>("auroraSubtitle");
        auto *browser = dialog.findChild<QTextBrowser *>("auroraWell");
        QVERIFY(title && subtitle && browser);
        const QString alias = QStringLiteral("<b>预览别名</b> &amp; <i>保留</i>");
        const QString source = QStringLiteral("<b>来源应用</b> &amp; <i>名称</i>");
        const QString separator = QStringLiteral(" \u00B7 ");
        for (bool hasAlias : {true, false}) {
            const QString body = hasAlias ? QStringLiteral("Synthetic alias preview body")
                                          : QStringLiteral("Synthetic source fallback body");
            auto item = sample(QStringLiteral("p04k-preview-header"), body);
            item.setAlias(hasAlias ? alias : QString());
            item.setSourceApp(source);
            item.setTime(QDateTime());
            QCOMPARE(item.getContentType(), Text);
            dialog.showItem(item);
            QTRY_COMPARE(browser->toPlainText(), body);
            QTRY_VERIFY(dialog.isVisible());
            QCOMPARE(title->text(), hasAlias ? alias : source);
            if (hasAlias) {
                QCOMPARE(subtitle->text().section(separator, 0, 0), source);
            } else {
                QVERIFY(!subtitle->text().contains(source));
            }
            for (QLabel *label : {title, subtitle}) {
                QVERIFY(label->isVisible());
                QVERIFY(!label->text().isEmpty());
                QCOMPARE(label->textFormat(), Qt::PlainText);
                QLabel reference;
                reference.setFont(label->font());
                reference.setTextFormat(Qt::PlainText);
                reference.setText(label->text());
                reference.setContentsMargins(label->contentsMargins());
                reference.setMargin(label->margin());
                reference.setIndent(label->indent());
                reference.setWordWrap(label->wordWrap());
                reference.setAlignment(label->alignment());
                QCOMPARE(label->sizeHint(), reference.sizeHint());
            }
            dialog.close();
            QVERIFY(!dialog.isVisible());
        }
    }
    void widgetsPreviewLongHeadersStayWithinScreen_data() {
        QTest::addColumn<bool>("dark");
        QTest::addColumn<int>("headerCase");
        for (bool dark : {false, true}) {
            for (int headerCase : {0, 1, 2}) {
                const QByteArray name = QByteArray(dark ? "dark-" : "light-") + QByteArray::number(headerCase);
                QTest::newRow(name.constData()) << dark << headerCase;
            }
        }
    }
    void widgetsPreviewLongHeadersStayWithinScreen() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QFETCH(bool, dark);
        QFETCH(int, headerCase);
        ClipboardItemPreviewDialog dialog;
        const auto closePreview = qScopeGuard([&] { dialog.close(); });
        auto *title = dialog.findChild<QLabel *>("auroraTitle");
        auto *subtitle = dialog.findChild<QLabel *>("auroraSubtitle");
        auto *browser = dialog.findChild<QTextBrowser *>("auroraWell");
        auto *actions = dialog.findChild<QWidget *>("auroraSegment");
        auto *close = dialog.findChild<QToolButton *>("auroraClose");
        QVERIFY(title && subtitle && browser && actions && close);
        const QString longName = QStringLiteral("<b>Literal&amp;Header</b>_").repeated(100);
        const QString alias = headerCase == 0 ? longName : headerCase == 1 ? QString() : QStringLiteral("Short alias");
        const QString source = headerCase == 0 ? QStringLiteral("Synthetic source") : longName;
        const QString body = QStringLiteral("Synthetic bounded header body");
        auto item = sample(QStringLiteral("p04o-preview-header"), body);
        item.setAlias(alias);
        item.setSourceApp(source);
        item.setTime(QDateTime());
        dialog.showItem(item);
        QTRY_COMPARE(browser->toPlainText(), body);
        QTRY_VERIFY(dialog.isVisible());
        dialog.applyTheme(dark);
        QVERIFY(dialog.screen());
        const QRect available = dialog.screen()->availableGeometry();
        const int maximumWidth = qMin(980, qMax(1, available.width() - 32));
        qInfo() << "P04o headerCase" << headerCase << "dialog" << dialog.geometry()
                << "minimum" << dialog.minimumSize() << "available" << available;
        QVERIFY2(dialog.width() <= maximumWidth, qPrintable(QStringLiteral("Preview width %1 exceeds screen-bound width %2")
            .arg(dialog.width()).arg(maximumWidth)));
        QVERIFY(available.contains(dialog.frameGeometry()));
        QCOMPARE(title->text(), alias.isEmpty() ? source : alias);
        if (!alias.isEmpty()) QVERIFY(subtitle->text().contains(source));
        for (QWidget *widget : QList<QWidget *>{title, subtitle, actions, close}) {
            QVERIFY(widget->isVisible());
            QVERIFY(widget->width() > 0 && widget->height() > 0);
            QVERIFY(dialog.rect().contains(QRect(widget->mapTo(&dialog, QPoint()), widget->size())));
        }
        const QRect titleRect(title->mapTo(&dialog, QPoint()), title->size());
        const QRect subtitleRect(subtitle->mapTo(&dialog, QPoint()), subtitle->size());
        const QRect actionRect(actions->mapTo(&dialog, QPoint()), actions->size());
        QVERIFY(titleRect.right() < actionRect.left());
        QVERIFY(subtitleRect.right() < actionRect.left());
        for (QLabel *label : {title, subtitle}) {
            QCOMPARE(label->textFormat(), Qt::PlainText);
            QTextDocument tooltip;
            tooltip.setHtml(label->toolTip());
            QCOMPARE(tooltip.toPlainText(), label->text());
            const QString shown = label->fontMetrics().elidedText(label->text(), Qt::ElideRight, label->contentsRect().width());
            if (shown == label->text()) continue;
            QVERIFY(shown.endsWith(QChar(0x2026)));
            const QImage actual = label->grab().toImage();
            QLabel reference(&dialog);
            reference.setObjectName(label->objectName());
            reference.setTextFormat(Qt::PlainText);
            reference.setText(shown);
            reference.setFont(label->font());
            reference.setPalette(label->palette());
            reference.setAlignment(label->alignment());
            reference.setContentsMargins(label->contentsMargins());
            reference.setMargin(label->margin());
            reference.setIndent(label->indent());
            reference.setGeometry(label->geometry());
            reference.show();
            QCOMPARE(actual, reference.grab().toImage());
        }
        const QString imageName = QStringLiteral("artifacts/p04o-%1-%2.png").arg(dark ? "dark" : "light").arg(headerCase);
        QVERIFY(dialog.grab().save(QDir(RuntimeProfile::rootDir()).filePath(imageName)));
        dialog.close();
        item.setAlias(QStringLiteral("Short alias"));
        item.setSourceApp(QStringLiteral("Short source"));
        dialog.showItem(item);
        QTRY_VERIFY(dialog.isVisible());
        QTRY_COMPARE(browser->toPlainText(), body);
        QVERIFY(dialog.width() <= maximumWidth);
        QCOMPARE(title->text(), QStringLiteral("Short alias"));
        QVERIFY(subtitle->text().startsWith(QStringLiteral("Short source")));
        for (QLabel *label : {title, subtitle}) {
            QTextDocument tooltip;
            tooltip.setHtml(label->toolTip());
            QCOMPARE(tooltip.toPlainText(), label->text());
        }
    }
    void widgetsPreviewBodySupportsKeyboardScroll_data() {
        QTest::addColumn<bool>("dark");
        QTest::addColumn<bool>("rich");
        for (bool dark : {false, true}) {
            for (bool rich : {false, true}) {
                const QByteArray name = QByteArray(dark ? "dark-" : "light-") + (rich ? "rich" : "plain");
                QTest::newRow(name.constData()) << dark << rich;
            }
        }
    }
    void widgetsPreviewBodySupportsKeyboardScroll() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QFETCH(bool, dark);
        QFETCH(bool, rich);
        ClipboardItemPreviewDialog dialog;
        const auto cleanup = qScopeGuard([&] { dialog.close(); });
        auto *browser = dialog.findChild<QTextBrowser *>("auroraWell");
        auto *close = dialog.findChild<QToolButton *>("auroraClose");
        QVERIFY(browser && close);
        QMimeData mime;
        QStringList lines;
        for (int line = 0; line < 240; ++line) lines << QStringLiteral("Synthetic body line %1").arg(line);
        const QString text = lines.join('\n');
        mime.setText(text);
        if (rich) mime.setHtml(QStringLiteral("<p>%1</p>").arg(lines.join(QStringLiteral("</p><p>"))));
        ClipboardItem item(QPixmap(), &mime);
        item.setName(QStringLiteral("p04r-body"));
        QCOMPARE(item.getContentType(), rich ? RichText : Text);
        const auto tabToBody = [&] {
            for (int step = 0; step < 16 && QApplication::focusWidget() != browser; ++step) {
                auto *focused = QApplication::focusWidget();
                if (!focused) return false;
                QTest::keyClick(focused, Qt::Key_Tab);
            }
            return QApplication::focusWidget() == browser;
        };
        QSignalSpy paste(&dialog, &ClipboardItemPreviewDialog::pasteRequested);
        dialog.showItem(item);
        QTRY_VERIFY(dialog.isVisible());
        QTRY_VERIFY(browser->toPlainText().contains(QStringLiteral("Synthetic body line 239")));
        dialog.applyTheme(dark);
        QTRY_COMPARE(QApplication::focusWidget(), &dialog);
        QVERIFY(browser->isReadOnly());
        QCOMPARE(browser->textInteractionFlags(), Qt::TextInteractionFlags(Qt::TextSelectableByMouse));
        QCOMPARE(browser->focusPolicy(), Qt::TabFocus);
        QVERIFY(browser->tabChangesFocus());
        auto *scrollbar = browser->verticalScrollBar();
        QTRY_VERIFY(scrollbar->maximum() > 0);
        const QRect geometry = browser->geometry();
        QVERIFY(tabToBody());
        QCOMPARE(browser->geometry(), geometry);
        const auto edge = browser->grab().toImage();
        QCOMPARE(edge.pixelColor(edge.width() / 2, 0), QColor(QStringLiteral("#5B8DEF")));
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Down);
        QTRY_VERIFY(scrollbar->value() > 0);
        const int afterDown = scrollbar->value();
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_PageDown);
        QTRY_VERIFY(scrollbar->value() > afterDown);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_End, Qt::ControlModifier);
        QCOMPARE(scrollbar->value(), scrollbar->maximum());
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Home, Qt::ControlModifier);
        QCOMPARE(scrollbar->value(), scrollbar->minimum());
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_End);
        QCOMPARE(scrollbar->value(), scrollbar->maximum());
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Home);
        QCOMPARE(scrollbar->value(), scrollbar->minimum());
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab, Qt::ShiftModifier);
        QTRY_COMPARE(QApplication::focusWidget(), close);
        // Even direct stale delivery must not scroll a browser without focus.
        QKeyEvent stale(QEvent::KeyPress, Qt::Key_End, Qt::ControlModifier);
        QCoreApplication::sendEvent(browser, &stale);
        QCOMPARE(scrollbar->value(), scrollbar->minimum());
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
        QTRY_COMPARE(QApplication::focusWidget(), browser);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
        QVERIFY(QApplication::focusWidget() != browser);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab, Qt::ShiftModifier);
        QTRY_COMPARE(QApplication::focusWidget(), browser);
        QCOMPARE(paste.count(), 0);
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
        QCOMPARE(paste.count(), 1);
        QCOMPARE(qvariant_cast<ClipboardItem>(paste.last().at(0)).getName(), item.getName());
        dialog.close();
        for (int key : {int(Qt::Key_Enter), int(Qt::Key_Space), int(Qt::Key_Escape)}) {
            dialog.showItem(item);
            QTRY_VERIFY(dialog.isVisible());
            QVERIFY(tabToBody());
            const int before = paste.count();
            QTest::keyClick(QApplication::focusWidget(), Qt::Key(key));
            QCOMPARE(paste.count(), before + (key == Qt::Key_Enter ? 1 : 0));
            if (key != Qt::Key_Enter) QTRY_VERIFY(!dialog.isVisible());
            dialog.close();
        }
    }
    void widgetsPreviewActionsSupportKeyboardFocus_data() {
        QTest::addColumn<bool>("dark");
        QTest::addColumn<int>("kind");
        for (bool dark : {false, true}) {
            for (int kind : {int(Text), int(Image), int(Link)}) {
                const QByteArray name = QByteArray(dark ? "dark-" : "light-") + QByteArray::number(kind);
                QTest::newRow(name.constData()) << dark << kind;
            }
        }
    }
    void widgetsPreviewActionsSupportKeyboardFocus() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        QFETCH(bool, dark);
        QFETCH(int, kind);
        ClipboardItemPreviewDialog dialog;
        const auto closePreview = qScopeGuard([&] {
            dialog.close();
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        });
        auto *segment = dialog.findChild<QWidget *>("auroraSegment");
        auto *close = dialog.findChild<QToolButton *>("auroraClose");
        QVERIFY(segment && close);
        const auto actions = segment->findChildren<QPushButton *>(QString(), Qt::FindDirectChildrenOnly);
        QCOMPARE(actions.size(), 5);
        for (auto *button : actions) {
            QCOMPARE(button->focusPolicy(), Qt::TabFocus);
            QVERIFY(!button->autoDefault());
            QVERIFY(!button->isDefault());
        }
        QCOMPARE(close->focusPolicy(), Qt::TabFocus);
        auto item = sample(QStringLiteral("p04n-preview-actions"), kind == int(Link)
            ? QStringLiteral("https://example.invalid/p04n") : QStringLiteral("Synthetic keyboard preview"));
        if (kind == int(Image)) {
            QImage pixels(240, 120, QImage::Format_RGB32);
            pixels.fill(QColor(QStringLiteral("#4682b4")));
            QMimeData mime;
            mime.setImageData(pixels);
            item = ClipboardItem(QPixmap(), &mime);
            item.setName(QStringLiteral("p04n-preview-actions"));
        }
        QCOMPARE(int(item.getContentType()), kind);
        QSignalSpy paste(&dialog, &ClipboardItemPreviewDialog::pasteRequested);
        QSignalSpy copy(&dialog, &ClipboardItemPreviewDialog::copyRequested);
        QSignalSpy ocr(&dialog, &ClipboardItemPreviewDialog::ocrRequested);
        QSignalSpy save(&dialog, &ClipboardItemPreviewDialog::saveRequested);
        const auto requestCount = [&] { return paste.count() + copy.count() + ocr.count() + save.count(); };
        const auto edgeColor = [](QWidget *button) {
            const QImage pixels = button->grab().toImage();
            return pixels.pixelColor(pixels.width() / 2, qRound(pixels.devicePixelRatio()));
        };
        const auto tabTo = [](QWidget *target) {
            for (int step = 0; step < 16 && QApplication::focusWidget() != target; ++step) {
                auto *focused = QApplication::focusWidget();
                if (!focused) return false;
                QTest::keyClick(focused, Qt::Key_Tab);
                QCoreApplication::processEvents();
            }
            return QApplication::focusWidget() == target;
        };
        dialog.showItem(item);
        QTRY_VERIFY(dialog.isVisible());
        dialog.applyTheme(dark);
        QTRY_COMPARE(QApplication::focusWidget(), &dialog);
        QTest::mouseMove(&dialog, QPoint(1, 1));
        QList<QWidget *> visible;
        for (int index = 0; index < actions.size(); ++index) {
            const bool expected = index < 2 || (index == 2 && kind == int(Link))
                || (index == 3 && kind == int(Image)) || (index == 4 && kind != int(Link));
            QCOMPARE(actions.at(index)->isVisible(), expected);
            if (expected) {
                QCOMPARE(actions.at(index)->height(), 28);
                visible << actions.at(index);
            }
        }
        visible << close;
        QCOMPARE(close->size(), QSize(32, 32));
        QList<QColor> unfocusedEdges;
        QList<QRect> geometries;
        for (auto *button : visible) {
            unfocusedEdges << edgeColor(button);
            geometries << button->geometry();
        }
        const QColor focusColor(QStringLiteral("#5B8DEF"));
        for (int index = 0; index < visible.size(); ++index) {
            QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
            QTRY_COMPARE(QApplication::focusWidget(), visible.at(index));
            QTRY_COMPARE(edgeColor(visible.at(index)), focusColor);
            QCOMPARE(visible.at(index)->geometry(), geometries.at(index));
            if (index > 0) QTRY_COMPARE(edgeColor(visible.at(index - 1)), unfocusedEdges.at(index - 1));
            if (visible.at(index) == actions.at(1)) {
                const QString name = QStringLiteral("artifacts/p04n-%1-%2.png").arg(dark ? "dark" : "light").arg(kind);
                QVERIFY(dialog.grab().save(QDir(RuntimeProfile::rootDir()).filePath(name)));
            }
        }
        for (int index = visible.size() - 2; index >= 0; --index) {
            QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab, Qt::ShiftModifier);
            QTRY_COMPARE(QApplication::focusWidget(), visible.at(index));
            QTRY_COMPARE(edgeColor(visible.at(index)), focusColor);
            QTRY_COMPARE(edgeColor(visible.at(index + 1)), unfocusedEdges.at(index + 1));
        }
        dialog.setFocus(Qt::OtherFocusReason);
        QTRY_COMPARE(edgeColor(visible.first()), unfocusedEdges.first());
        QCOMPARE(requestCount(), 0);
        dialog.close();
        for (auto *button : actions) {
            if (!visible.contains(button) || button == actions.at(2)) continue;
            dialog.showItem(item);
            QTRY_VERIFY(dialog.isVisible());
            QTRY_COMPARE(QApplication::focusWidget(), &dialog);
            QVERIFY(tabTo(button));
            const int before = requestCount();
            QSignalSpy clicked(button, &QPushButton::clicked);
            QTest::keyClick(button, Qt::Key_Space);
            QCOMPARE(clicked.count(), 1);
            QCOMPARE(requestCount(), before + 1);
            const auto &requested = button == actions.at(0) ? paste : button == actions.at(1) ? copy
                : button == actions.at(3) ? ocr : save;
            QVERIFY(!requested.isEmpty());
            QCOMPARE(qvariant_cast<ClipboardItem>(requested.last().at(0)).getName(), item.getName());
            QCOMPARE(button->isChecked(), button == actions.at(0));
            dialog.close();
        }
        for (bool focusedCopy : {false, true}) {
            dialog.showItem(item);
            QTRY_VERIFY(dialog.isVisible());
            QTRY_COMPARE(QApplication::focusWidget(), &dialog);
            if (focusedCopy) QVERIFY(tabTo(actions.at(1)));
            const int beforePaste = paste.count();
            const int beforeOther = copy.count() + ocr.count() + save.count();
            QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
            QCOMPARE(paste.count(), beforePaste + 1);
            QCOMPARE(copy.count() + ocr.count() + save.count(), beforeOther);
            dialog.close();
        }
        for (int mode = 0; mode < 3; ++mode) {
            dialog.showItem(item);
            QTRY_VERIFY(dialog.isVisible());
            QTRY_COMPARE(QApplication::focusWidget(), &dialog);
            if (mode == 1) QVERIFY(tabTo(actions.at(1)));
            if (mode == 2) QVERIFY(tabTo(close));
            const int before = requestCount();
            QTest::keyClick(QApplication::focusWidget(), mode == 1 ? Qt::Key_Escape : Qt::Key_Space);
            QTRY_VERIFY(!dialog.isVisible());
            QCOMPARE(requestCount(), before);
        }
    }
    void historyRetentionConfigurationAndCheckedSaveContracts() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        RetentionContractState restore;
        auto *settings = restore.settings;
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString profile = temporary.filePath(QStringLiteral("p13d1-config-profile"));
        auto loaded = retentionProbe(profile);
        QVERIFY2(!loaded.contains("probeFailure"), qPrintable(loaded.value("probeFailure").toString()));
        QCOMPARE(loaded.value("value").toInt(), 1);
        QCOMPARE(loaded.value("unit").toInt(), int(MPasteSettings::RetentionMonths));
        QVERIFY(loaded.value("error").toString().isEmpty());
        const auto verifyLoad = [&](const QVariantList &raw, int value, int unit, bool invalid) {
            {
                QSettings stored(QDir(profile).filePath("settings.ini"), QSettings::IniFormat);
                stored.setFallbacksEnabled(false);
                for (int i = 0; i < retentionContractKeys.size(); ++i) {
                    if (raw.at(i).isValid()) stored.setValue(retentionContractKeys.at(i), raw.at(i));
                    else stored.remove(retentionContractKeys.at(i));
                }
                stored.setValue("main/playSound", false);
                stored.sync();
                QCOMPARE(stored.status(), QSettings::NoError);
            }
            const auto result = retentionProbe(profile);
            QVERIFY2(!result.contains("probeFailure"), qPrintable(result.value("probeFailure").toString()));
            QCOMPARE(result.value("value").toInt(), value);
            QCOMPARE(result.value("unit").toInt(), unit);
            QCOMPARE(!result.value("error").toString().isEmpty(), invalid);
            QSettings stored(QDir(profile).filePath("settings.ini"), QSettings::IniFormat);
            for (int i = 0; i < retentionContractKeys.size(); ++i) {
                QCOMPARE(stored.contains(retentionContractKeys.at(i)), raw.at(i).isValid());
                if (raw.at(i).isValid()) QCOMPARE(stored.value(retentionContractKeys.at(i)).toString(), raw.at(i).toString());
            }
        };
        verifyLoad({{}, {}, {}, {}}, 1, 2, false);
        verifyLoad({{}, {}, 30, 0}, 30, 0, false);
        verifyLoad({1, 3, 12, 2}, 1, 3, false);
        verifyLoad({9999, 3, 9999, 2}, 9999, 3, false);
        verifyLoad({88, 4, 9999, 2}, 88, 4, false);
        verifyLoad({1, 3, 30, 0}, 30, 0, false);
        verifyLoad({1, 4, 9999, 2}, 1, 4, false);
        verifyLoad({1, 0, 1, 0}, 1, 0, false);
        verifyLoad({9999, 1, 9999, 1}, 9999, 1, false);
        const QList<QVariantList> invalidConfigs{
            {1, {}, 30, 0}, {{}, 2, 30, 0}, {{}, {}, 30, {}}, {{}, {}, {}, 0},
            {1, 2, {}, {}}, {0, 2, 30, 0}, {10000, 2, 30, 0}, {1, 5, 30, 0},
            {QStringLiteral("1.5"), 2, 30, 0}, {1.5, 2, 30, 0}, {true, 2, 30, 0},
            {1, 2, QStringLiteral("oops"), 0}, {{}, {}, -1, 0}, {{}, {}, 1, 3},
            {1, QStringLiteral("1.5"), 30, 0}, {{}, {}, 1, QStringLiteral("1.5")},
            {QStringLiteral("999999999999999999999999"), 2, 30, 0}};
        for (const auto &raw : invalidConfigs) verifyLoad(raw, 1, 4, true);

        const QDateTime monthEnd(QDate(2024, 3, 31), QTime(12, 0), Qt::UTC);
        const QDateTime leapDay(QDate(2024, 2, 29), QTime(12, 0), Qt::UTC);
        QCOMPARE(MPasteSettings::historyRetentionCutoff(1, MPasteSettings::RetentionMonths, monthEnd).date(), QDate(2024, 2, 29));
        QCOMPARE(MPasteSettings::historyRetentionCutoff(1, MPasteSettings::RetentionYears, leapDay).date(), QDate(2023, 2, 28));
        QCOMPARE(MPasteSettings::historyRetentionCutoff(7, MPasteSettings::RetentionDays, monthEnd),
                 MPasteSettings::historyRetentionCutoff(1, MPasteSettings::RetentionWeeks, monthEnd));
        QVERIFY(!MPasteSettings::historyRetentionShortens(7, MPasteSettings::RetentionDays, 1, MPasteSettings::RetentionWeeks, monthEnd));
        QVERIFY(!MPasteSettings::historyRetentionShortens(1, MPasteSettings::RetentionWeeks, 7, MPasteSettings::RetentionDays, monthEnd));
        QVERIFY(MPasteSettings::historyRetentionShortens(1, MPasteSettings::RetentionMonths, 30, MPasteSettings::RetentionDays, monthEnd));
        QVERIFY(!MPasteSettings::historyRetentionShortens(30, MPasteSettings::RetentionDays, 1, MPasteSettings::RetentionMonths, leapDay));
        const QDateTime march29(QDate(2024, 3, 29), QTime(12, 0), Qt::UTC);
        QVERIFY(MPasteSettings::historyRetentionShortens(30, MPasteSettings::RetentionDays, 1, MPasteSettings::RetentionMonths, march29));
        QVERIFY(MPasteSettings::historyRetentionShortens(1, MPasteSettings::RetentionYears, 365, MPasteSettings::RetentionDays, leapDay));
        QVERIFY(MPasteSettings::historyRetentionShortens(1, MPasteSettings::RetentionForever, 1, MPasteSettings::RetentionYears, monthEnd));
        QVERIFY(!MPasteSettings::historyRetentionShortens(1, MPasteSettings::RetentionDays, 1, MPasteSettings::RetentionForever, monthEnd));
        QVERIFY(!MPasteSettings::historyRetentionCutoff(1, MPasteSettings::RetentionForever, monthEnd).isValid());
        QString error;
        for (auto unit : {MPasteSettings::RetentionDays, MPasteSettings::RetentionWeeks,
                          MPasteSettings::RetentionMonths, MPasteSettings::RetentionYears}) {
            QVERIFY(MPasteSettings::validateHistoryRetention(1, unit, monthEnd, &error));
            QVERIFY(MPasteSettings::validateHistoryRetention(9999, unit, monthEnd, &error));
        }
        QVERIFY(!MPasteSettings::validateHistoryRetention(1, MPasteSettings::RetentionDays, {}, &error));
        QVERIFY(!error.isEmpty());
        QVERIFY(!MPasteSettings::historyRetentionCutoff(0, MPasteSettings::RetentionDays, monthEnd).isValid());
        QVERIFY(!MPasteSettings::historyRetentionCutoff(1, static_cast<MPasteSettings::HistoryRetentionUnit>(77), monthEnd).isValid());
        const QDateTime earliest = QDateTime::fromMSecsSinceEpoch(
            (std::numeric_limits<qint64>::min)() + 2 * 86400000LL, Qt::UTC);
        QVERIFY(earliest.isValid());
        QVERIFY(!MPasteSettings::historyRetentionCutoff(9999, MPasteSettings::RetentionYears, earliest).isValid());
        QVERIFY(!MPasteSettings::validateHistoryRetention(9999, MPasteSettings::RetentionYears, earliest, &error));
        QVERIFY(settings->configureHistoryRetention(9999, MPasteSettings::RetentionYears, &error));
        QCOMPARE(retentionStoredValues(), QVariantList({9999, 3, 9999, 2}));
        QVERIFY(settings->configureHistoryRetention(99, MPasteSettings::RetentionForever, &error));
        QCOMPARE(retentionStoredValues(), QVariantList({1, 4, 9999, 2}));
        const auto before = retentionStoredValues();
        settings->saveSettings();
        QCOMPARE(retentionStoredValues(), before);
        QSignalSpy saved(settings, &MPasteSettings::historyRetentionConfigurationChanged);
        QVERIFY(!settings->configureHistoryRetention(0, MPasteSettings::RetentionDays, &error));
        QVERIFY(!settings->configureHistoryRetention(10000, MPasteSettings::RetentionDays, &error));
        QVERIFY(!settings->configureHistoryRetention(1, static_cast<MPasteSettings::HistoryRetentionUnit>(-1), &error));
        QVERIFY(!settings->configureHistoryRetention(1, MPasteSettings::RetentionDays, &error, {}));
        QCOMPARE(saved.count(), 0);
        QCOMPARE(settings->getHistoryRetentionUnit(), MPasteSettings::RetentionForever);
        QCOMPARE(retentionStoredValues(), before);

        HistoryRetentionSettingsWidget content;
        auto *value = content.findChild<QSpinBox *>("historyRetentionValue");
        auto *unit = content.findChild<QComboBox *>("historyRetentionUnit");
        auto *save = content.findChild<QPushButton *>("historyRetentionSave");
        auto *status = content.findChild<QLabel *>("historyRetentionStatus");
        QVERIFY(value && unit && save && status);
        value->setValue(8);
        unit->setCurrentIndex(unit->findData(MPasteSettings::RetentionForever));
        QVERIFY(!value->isEnabled());
        QVERIFY(restore.block());
        save->click();
        QCOMPARE(saved.count(), 0);
        QCOMPARE(settings->getHistoryRetentionValue(), 1);
        QCOMPARE(settings->getHistoryRetentionUnit(), MPasteSettings::RetentionForever);
        QCOMPARE(value->value(), 8);
        QVERIFY(!status->text().isEmpty());
        QVERIFY(restore.unblock());
        save->click();
        QCOMPARE(saved.count(), 1);
        QCOMPARE(value->value(), 1);
        QCOMPARE(retentionStoredValues(), before);
        QVERIFY(status->text().contains("saved", Qt::CaseInsensitive)
            || status->text().contains(QStringLiteral("保存")));
        QVERIFY(settings->configureHistoryRetention(2, MPasteSettings::RetentionYears, &error));
        loaded = retentionProbe(RuntimeProfile::rootDir());
        QVERIFY2(!loaded.contains("probeFailure"), qPrintable(loaded.value("probeFailure").toString()));
        QCOMPARE(loaded.value("value").toInt(), 2);
        QCOMPARE(loaded.value("unit").toInt(), 3);
        QVERIFY(loaded.value("error").toString().isEmpty());
    }
    void settingsShortcutTextRemainsFullyVisible() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        auto *settings = MPasteSettings::getInst();
        const auto originalTheme = settings->getThemeMode();
        const QString originalShortcut = settings->getShortcutStr();
        const auto restoreSettings = qScopeGuard([&] {
            settings->setThemeMode(originalTheme);
            settings->setShortcutStr(originalShortcut);
            settings->saveSettings();
        });
        const QKeySequence defaultShortcut(Qt::CTRL | Qt::SHIFT | Qt::Key_V);
        const QKeySequence longShortcut(Qt::CTRL | Qt::META | Qt::SHIFT | Qt::Key_F12);
        const QDir artifacts(QDir(RuntimeProfile::rootDir()).filePath(QStringLiteral("artifacts")));
        QVERIFY(QDir().mkpath(artifacts.path()));
        for (bool dark : {false, true}) {
            const QString themeName = dark ? "dark" : "light";
            settings->setThemeMode(dark ? MPasteSettings::ThemeDark : MPasteSettings::ThemeLight);
            settings->setShortcutStr(defaultShortcut.toString());
            MPasteSettingsWidget widgets;
            const auto closeWidget = qScopeGuard([&] { widgets.close(); });
            auto *shortcut = widgets.findChild<QKeySequenceEdit *>("shortcutEdit");
            auto *editor = shortcut ? shortcut->findChild<QLineEdit *>() : nullptr;
            auto *scroll = widgets.findChild<QScrollArea *>("settingsContentScroll");
            const auto navigation = widgets.findChildren<QToolButton *>("navBtn");
            QVERIFY(shortcut && editor && scroll);
            QCOMPARE(navigation.size(), 6);
            QCOMPARE(shortcut->maximumSequenceLength(), 1);
            const auto textArea = [editor] {
                QStyleOptionFrame option;
                option.initFrom(editor);
                option.rect = editor->contentsRect();
                option.lineWidth = editor->hasFrame()
                                   ? editor->style()->pixelMetric(QStyle::PM_DefaultFrameWidth, &option, editor) : 0;
                option.state |= QStyle::State_Sunken;
                return editor->style()->subElementRect(QStyle::SE_LineEditContents, &option, editor)
                    .marginsRemoved(editor->textMargins());
            };
            const auto fullyRevealed = [scroll](QWidget *control) {
                return scroll->viewport()->rect().contains(
                    QRect(control->mapTo(scroll->viewport(), QPoint()), control->size()));
            };
            const auto tabTo = [](QWidget *target, bool backwards) {
                for (int step = 0; step < 64 && QApplication::focusWidget() != target; ++step) {
                    auto *focused = QApplication::focusWidget();
                    if (!focused) return false;
                    QTest::keyClick(focused, backwards ? Qt::Key_Backtab : Qt::Key_Tab,
                                    backwards ? Qt::ShiftModifier : Qt::NoModifier);
                    QCoreApplication::processEvents();
                }
                return QApplication::focusWidget() == target;
            };
            const auto checkText = [&](const QKeySequence &expected, const QString &stem) {
                const QString nativeText = expected.toString(QKeySequence::NativeText);
                QTRY_COMPARE(editor->displayText(), nativeText);
                const int textWidth = editor->fontMetrics().horizontalAdvance(nativeText);
                const int cursorWidth = editor->style()->pixelMetric(QStyle::PM_TextCursorWidth, nullptr, editor);
                QTRY_VERIFY(textArea().width() >= textWidth + cursorWidth);
                QTRY_COMPARE(scroll->horizontalScrollBar()->maximum(), 0);
                QTRY_VERIFY(fullyRevealed(shortcut));
                QCoreApplication::processEvents();
                editor->setCursorPosition(0);
                QCoreApplication::processEvents();
                const QImage first = editor->grab().toImage();
                const QRectF firstCursor = editor->inputMethodQuery(Qt::ImCursorRectangle).toRectF();
                editor->setCursorPosition(editor->text().size());
                QCoreApplication::processEvents();
                const QImage last = editor->grab().toImage();
                const QRectF lastCursor = editor->inputMethodQuery(Qt::ImCursorRectangle).toRectF();
                QVERIFY(!first.isNull());
                QCOMPARE(first.size(), last.size());
                QVERIFY(first.save(artifacts.filePath(stem + "-start.png")));
                QVERIFY(last.save(artifacts.filePath(stem + "-end.png")));
                const qreal dpr = first.devicePixelRatio();
                int changedPixels = 0;
                for (int y = 0; y < first.height(); ++y) {
                    for (int x = 0; x < first.width(); ++x) {
                        const QPointF logicalPixel((x + 0.5) / dpr, (y + 0.5) / dpr);
                        if (!firstCursor.contains(logicalPixel) && !lastCursor.contains(logicalPixel)
                                && first.pixel(x, y) != last.pixel(x, y)) {
                            ++changedPixels;
                        }
                    }
                }
                qInfo() << "P04v" << stem << "nativeText" << nativeText << "font" << editor->font()
                        << "outer" << shortcut->size() << "editor" << editor->size()
                        << "textArea" << textArea() << "textWidth" << textWidth
                        << "cursor" << firstCursor << lastCursor << "changedPixels" << changedPixels;
                QCOMPARE(changedPixels, 0);
            };
            widgets.show();
            widgets.activateWindow();
            QTRY_VERIFY(widgets.isActiveWindow());
            widgets.applyTheme(dark);
            widgets.showPage(1);
            QCoreApplication::processEvents();
            navigation.at(1)->setFocus(Qt::TabFocusReason);
            QVERIFY(tabTo(shortcut, false));
            checkText(defaultShortcut, "p04v-" + themeName + "-default");
            shortcut->setKeySequence(longShortcut);
            checkText(longShortcut, "p04v-" + themeName + "-long");

            settings->setShortcutStr(longShortcut.toString());
            shortcut->setKeySequence(QKeySequence(Qt::Key_V));
            QCoreApplication::processEvents();
            QSignalSpy restoredShortcut(shortcut, &QKeySequenceEdit::keySequenceChanged);
            // The normal save path rejects a bare key and restores the saved
            // long shortcut while the outer editor's signals are blocked.
            QVERIFY(QMetaObject::invokeMethod(shortcut, "editingFinished", Qt::DirectConnection));
            QCOMPARE(restoredShortcut.count(), 0);
            QCOMPARE(shortcut->keySequence(), longShortcut);
            checkText(longShortcut, "p04v-" + themeName + "-restored");

            const int originalFontPixels = QFontInfo(editor->font()).pixelSize();
            const int enlargedFontPixels = qRound(originalFontPixels * 1.5);
            editor->setStyleSheet(QStringLiteral("font-size: %1px;").arg(enlargedFontPixels));
            QTRY_COMPARE(QFontInfo(editor->font()).pixelSize(), enlargedFontPixels);
            QTRY_VERIFY(QFontInfo(editor->font()).pixelSize() > originalFontPixels);
            checkText(longShortcut, "p04v-" + themeName + "-font");
            QTest::keyClick(shortcut, Qt::Key_Tab);
            QVERIFY(QApplication::focusWidget() != shortcut);
            QCoreApplication::processEvents();
            QTRY_VERIFY(textArea().width() >= editor->fontMetrics().horizontalAdvance(editor->displayText())
                        + editor->style()->pixelMetric(QStyle::PM_TextCursorWidth, nullptr, editor));
            QVERIFY(tabTo(shortcut, true));
            QTRY_VERIFY(fullyRevealed(shortcut));
            QVERIFY(widgets.screen()->availableGeometry().contains(widgets.frameGeometry()));
            QVERIFY(widgets.grab().save(artifacts.filePath("p04v-" + themeName + "-settings.png")));
            widgets.close();
        }
    }
    void settingsFitShortWorkAreaAndRevealFocus() {
        QVERIFY(RuntimeProfile::isTest());
        QVERIFY(!RuntimeProfile::systemClipboardEnabled());
        auto *settings = MPasteSettings::getInst();
        const auto originalTheme = settings->getThemeMode();
        const auto restoreTheme = qScopeGuard([&] {
            settings->setThemeMode(originalTheme);
            settings->saveSettings();
        });
        settings->setThemeMode(MPasteSettings::ThemeLight);
        MPasteSettingsWidget widgets;
        const auto closeWidget = qScopeGuard([&] { widgets.close(); });
        auto *scroll = widgets.findChild<QScrollArea *>("settingsContentScroll");
        auto *stack = widgets.findChild<QStackedWidget *>("settingsStack");
        auto *titleBar = widgets.findChild<QWidget *>("titleBar");
        auto *scale = widgets.findChild<QSlider *>("itemScaleSlider");
        const auto navigation = widgets.findChildren<QToolButton *>("navBtn");
        QVERIFY(scroll && stack && titleBar && scale);
        QCOMPARE(widgets.findChildren<QScrollArea *>().size(), 1);
        QVERIFY(scroll->widget() && scroll->widget()->isAncestorOf(stack));
        QVERIFY(!scroll->isAncestorOf(titleBar));
        QCOMPARE(scroll->frameShape(), QFrame::NoFrame);
        QCOMPARE(stack->count(), 6);
        QCOMPARE(navigation.size(), 6);
        QVERIFY(QGuiApplication::primaryScreen());
        widgets.move(QGuiApplication::primaryScreen()->availableGeometry().bottomRight() + QPoint(60, 60));
        widgets.show();
        widgets.activateWindow();
        QTRY_VERIFY(widgets.isActiveWindow());
        QVERIFY(widgets.screen());
        const QRect available = widgets.screen()->availableGeometry();
        QTRY_VERIFY(available.contains(widgets.frameGeometry()));
        QTRY_COMPARE(scroll->horizontalScrollBar()->maximum(), 0);
        if (widgets.frameGeometry().height() < available.height()) {
            QTRY_COMPARE(scroll->verticalScrollBar()->maximum(), 0);
        }
        const int fittedHeight = widgets.height();
        const int fittedScrollMaximum = scroll->verticalScrollBar()->maximum();
        qInfo() << "P04u screen" << widgets.screen()->name()
                << "geometry" << widgets.screen()->geometry() << "available" << available
                << "dpr" << widgets.devicePixelRatioF() << "font" << QApplication::font()
                << "fittedFrame" << widgets.frameGeometry() << "scrollMaximum" << fittedScrollMaximum
                << "viewport" << scroll->viewport()->size()
                << "contentHint" << scroll->widget()->sizeHint()
                << "horizontalMaximum" << scroll->horizontalScrollBar()->maximum();

        // The same contract exercises overflow on a normal screen as well as a short work area.
        widgets.resize(widgets.width(), qMin(320, fittedHeight - 80));
        QTRY_VERIFY(widgets.height() < fittedHeight);
        QTRY_VERIFY(scroll->verticalScrollBar()->maximum() > 0);
        const QRect fixedTitle = titleBar->geometry();
        const auto fullyRevealed = [scroll](QWidget *control) {
            return scroll->viewport()->rect().contains(
                QRect(control->mapTo(scroll->viewport(), QPoint()), control->size()));
        };
        navigation.at(0)->setFocus(Qt::TabFocusReason);
        QTRY_COMPARE(QApplication::focusWidget(), navigation.at(0));
        for (int page = 1; page < navigation.size(); ++page) {
            QTest::keyClick(navigation.at(page - 1), Qt::Key_Down);
            QTRY_COMPARE(QApplication::focusWidget(), navigation.at(page));
            QCOMPARE(stack->currentIndex(), page);
            QVERIFY(stack->currentWidget()->isVisible());
        }
        for (int page = navigation.size() - 2; page >= 0; --page) {
            QTest::keyClick(navigation.at(page + 1), Qt::Key_Up);
            QTRY_COMPARE(QApplication::focusWidget(), navigation.at(page));
            QCOMPARE(stack->currentIndex(), page);
        }
        scroll->verticalScrollBar()->setValue(0);
        QVERIFY(!fullyRevealed(scale));
        const auto tabTo = [](QWidget *target, bool backwards) {
            for (int step = 0; step < 64 && QApplication::focusWidget() != target; ++step) {
                auto *focused = QApplication::focusWidget();
                if (!focused) return false;
                QTest::keyClick(focused, backwards ? Qt::Key_Backtab : Qt::Key_Tab,
                                backwards ? Qt::ShiftModifier : Qt::NoModifier);
                QCoreApplication::processEvents();
            }
            return QApplication::focusWidget() == target;
        };
        QVERIFY2(tabTo(scale, false), "The lower general-page control must be reachable through Tab");
        QTRY_VERIFY(fullyRevealed(scale));
        QVERIFY(scroll->verticalScrollBar()->value() > 0);
        QTest::keyClick(scale, Qt::Key_Tab);
        QVERIFY(QApplication::focusWidget() != scale);
        scroll->verticalScrollBar()->setValue(0);
        QVERIFY(!fullyRevealed(scale));
        QVERIFY2(tabTo(scale, true), "The lower general-page control must be reachable through Backtab");
        QTRY_VERIFY(fullyRevealed(scale));
        QCOMPARE(titleBar->geometry(), fixedTitle);
        QVERIFY(widgets.rect().contains(titleBar->geometry()));
        QVERIFY(!scroll->viewport()->geometry().isEmpty());
        const int shortHeight = widgets.height();
        widgets.hide();
        widgets.move(available.bottomRight() + QPoint(60, 60));
        widgets.show();
        QTRY_COMPARE(widgets.height(), fittedHeight);
        QTRY_COMPARE(scroll->verticalScrollBar()->maximum(), fittedScrollMaximum);
        QTRY_COMPARE(scroll->horizontalScrollBar()->maximum(), 0);
        QTRY_VERIFY(available.contains(widgets.frameGeometry()));
        qInfo() << "P04u shortHeight" << shortHeight << "restoredFrame" << widgets.frameGeometry()
                << "restoredScrollMaximum" << scroll->verticalScrollBar()->maximum()
                << "viewport" << scroll->viewport()->size()
                << "horizontalMaximum" << scroll->horizontalScrollBar()->maximum();
    }
    void settingsButtonsSupportKeyboardFocus() {
        QVERIFY(RuntimeProfile::isTest());
        auto *settings = MPasteSettings::getInst();
        const auto originalTheme = settings->getThemeMode();
        const bool originalSound = settings->isPlaySound();
        const auto restoreSettings = qScopeGuard([&] {
            settings->setThemeMode(originalTheme);
            settings->setPlaySound(originalSound);
            settings->saveSettings();
        });
        const QColor focusColor(QStringLiteral("#5B8DEF"));
        const auto edgeColor = [](QWidget *button) {
            const QImage pixels = button->grab().toImage();
            return pixels.pixelColor(pixels.width() / 2, qRound(pixels.devicePixelRatio()));
        };
        const auto tabTo = [](QWidget *target, Qt::KeyboardModifiers modifiers = Qt::NoModifier) {
            for (int step = 0; step < 64 && QApplication::focusWidget() != target; ++step) {
                auto *focused = QApplication::focusWidget();
                if (!focused) return false;
                QTest::keyClick(focused, Qt::Key_Tab, modifiers);
                QCoreApplication::processEvents();
            }
            return QApplication::focusWidget() == target;
        };
        const auto trackTopMatches = [](ToggleSwitch *toggle, const QColor &expected) {
            const QImage pixels = toggle->grab().toImage();
            const qreal dpr = pixels.devicePixelRatio();
            // The straight top center stays clear of the knob and rounded antialiased ends.
            const QRect sample(qRound(18 * dpr), qRound(dpr),
                               qMax(1, qRound(8 * dpr)), qMax(1, static_cast<int>(dpr)));
            if (!pixels.rect().contains(sample)) return false;
            for (int y = sample.top(); y <= sample.bottom(); ++y) {
                for (int x = sample.left(); x <= sample.right(); ++x) {
                    if (pixels.pixelColor(x, y) != expected) return false;
                }
            }
            return true;
        };
        for (bool dark : {false, true}) {
            const auto theme = dark ? MPasteSettings::ThemeDark : MPasteSettings::ThemeLight;
            settings->setThemeMode(theme);
            settings->setPlaySound(originalSound);
            MPasteSettingsWidget widgets;
            auto *stack = widgets.findChild<QStackedWidget *>("settingsStack");
            const auto navigation = widgets.findChildren<QToolButton *>("navBtn");
            auto *segment = widgets.findChild<QWidget *>("auroraSegment");
            QVERIFY(stack && segment);
            QCOMPARE(navigation.size(), 6);
            const auto themes = segment->findChildren<QPushButton *>(QString(), Qt::FindDirectChildrenOnly);
            QCOMPARE(themes.size(), 3);
            // Check before focusInEvent can add TabFocus to a programmatically focused button.
            for (auto *button : navigation) QCOMPARE(button->focusPolicy(), Qt::TabFocus);
            for (auto *button : themes) QCOMPARE(button->focusPolicy(), Qt::TabFocus);
            const auto switches = widgets.findChildren<ToggleSwitch *>();
#ifdef Q_OS_WIN
            QCOMPARE(switches.size(), 6);
#else
            QCOMPARE(switches.size(), 5);
#endif
            for (auto *toggle : switches) {
                QCOMPARE(toggle->focusPolicy(), Qt::TabFocus);
                QCOMPARE(toggle->size(), QSize(44, 22));
            }
            const auto generalSwitches = stack->widget(0)->findChildren<ToggleSwitch *>();
            QCOMPARE(generalSwitches.size(), 2);
            ToggleSwitch *soundSwitch = nullptr;
            ToggleSwitch *startupSwitch = nullptr;
            for (auto *toggle : generalSwitches) {
                if (toggle->isEnabled()) soundSwitch = toggle;
                else startupSwitch = toggle;
            }
            QVERIFY(soundSwitch && startupSwitch);
            QVERIFY(!startupSwitch->isEnabled());
            QVERIFY(!startupSwitch->isChecked());
            QCOMPARE(soundSwitch->isChecked(), originalSound);
            widgets.show();
            widgets.activateWindow();
            QTRY_VERIFY(widgets.isActiveWindow());
            widgets.applyTheme(dark);
            const auto surfaceIsDark = [&] {
                const QImage pixels = widgets.grab().toImage();
                const qreal dpr = pixels.devicePixelRatio();
                return qGray(pixels.pixel(qRound(12 * dpr), qRound(widgets.height() * 0.5 * dpr))) < 128;
            };
            QTRY_COMPARE(surfaceIsDark(), dark);
            for (auto *button : navigation) {
                QCOMPARE(button->size(), QSize(180, 40));
            }
            auto *outsideGroup = widgets.findChild<QSlider *>("itemScaleSlider");
            QVERIFY(outsideGroup && outsideGroup->isVisible() && outsideGroup->isEnabled());
            outsideGroup->setFocus(Qt::TabFocusReason);
            QTRY_COMPARE(QApplication::focusWidget(), outsideGroup);
            QVERIFY2(tabTo(navigation.at(0)), "Sidebar is unreachable through Tab navigation");
            // Qt keeps one Tab entry per exclusive group and moves within it with arrows.
            QCOMPARE(navigation.at(0)->focusPolicy(), Qt::TabFocus);
            for (int i = 1; i < navigation.size(); ++i) {
                QCOMPARE(navigation.at(i)->focusPolicy(), Qt::NoFocus);
            }
            QTest::keyClick(navigation.at(0), Qt::Key_Down);
            QCOMPARE(QApplication::focusWidget(), navigation.at(1));
            QTRY_COMPARE(edgeColor(navigation.at(1)), focusColor);
            QTest::keyClick(navigation.at(1), Qt::Key_Space);
            QCOMPARE(stack->currentIndex(), 1);
            QVERIFY(navigation.at(1)->isChecked());
            QCOMPARE(edgeColor(navigation.at(1)), focusColor);
            const QString themeName = dark ? QStringLiteral("dark") : QStringLiteral("light");
            QVERIFY(widgets.grab().save(QDir(RuntimeProfile::rootDir()).filePath("artifacts/p04e-" + themeName + "-nav.png")));
            QTest::keyClick(navigation.at(1), Qt::Key_Up);
            QCOMPARE(QApplication::focusWidget(), navigation.at(0));
            QTRY_VERIFY(edgeColor(navigation.at(1)) != focusColor);
            QCOMPARE(navigation.at(1)->size(), QSize(180, 40));
            QTest::keyClick(navigation.at(0), Qt::Key_Space);
            QCOMPARE(stack->currentIndex(), 0);
            for (int i = 1; i < navigation.size(); ++i) {
                QTest::keyClick(navigation.at(i - 1), Qt::Key_Down);
                QCOMPARE(QApplication::focusWidget(), navigation.at(i));
                QCOMPARE(stack->currentIndex(), i);
                if (i == 3 || i == 4)
                    QVERIFY(widgets.grab().save(QDir(RuntimeProfile::rootDir()).filePath(
                        "artifacts/p04z-" + themeName + "-settings-page-" + QString::number(i) + ".png")));
            }
            for (int i = navigation.size() - 2; i >= 0; --i) {
                QTest::keyClick(navigation.at(i + 1), Qt::Key_Up);
                QCOMPARE(QApplication::focusWidget(), navigation.at(i));
                QCOMPARE(stack->currentIndex(), i);
            }
            const int targetIndex = dark ? 2 : 1;
            QVERIFY2(tabTo(themes.at(0)), "Theme segment is unreachable through Tab navigation");
            QCOMPARE(themes.at(0)->focusPolicy(), Qt::TabFocus);
            QTest::keyClick(themes.at(0), Qt::Key_Space);
            QCOMPARE(settings->getThemeMode(), MPasteSettings::ThemeSystem);
            QTest::keyClick(themes.at(0), Qt::Key_Right);
            QCOMPARE(QApplication::focusWidget(), themes.at(1));
            QCOMPARE(settings->getThemeMode(), MPasteSettings::ThemeLight);
            QTRY_COMPARE(edgeColor(themes.at(1)), focusColor);
            QTest::keyClick(themes.at(1), Qt::Key_Right);
            QCOMPARE(QApplication::focusWidget(), themes.at(2));
            QCOMPARE(settings->getThemeMode(), MPasteSettings::ThemeDark);
            if (!dark) QTest::keyClick(themes.at(2), Qt::Key_Left);
            QCOMPARE(QApplication::focusWidget(), themes.at(targetIndex));
            QTest::keyClick(themes.at(targetIndex), Qt::Key_Space);
            QCOMPARE(settings->getThemeMode(), theme);
            QVERIFY(themes.at(targetIndex)->isChecked());
            QTRY_COMPARE(edgeColor(themes.at(targetIndex)), focusColor);
            const QSize focusedSize = themes.at(targetIndex)->size();
            QCOMPARE(focusedSize.height(), 28);
            QVERIFY(widgets.grab().save(QDir(RuntimeProfile::rootDir()).filePath("artifacts/p04e-" + themeName + "-theme.png")));
            QTest::keyClick(themes.at(targetIndex), Qt::Key_Tab, Qt::ShiftModifier);
            QVERIFY(QApplication::focusWidget() != themes.at(targetIndex));
            QTRY_VERIFY(edgeColor(themes.at(targetIndex)) != focusColor);
            QCOMPARE(themes.at(targetIndex)->size(), focusedSize);

            QSignalSpy soundToggled(soundSwitch, &QAbstractButton::toggled);
            QVERIFY(soundToggled.isValid());
            int enabledSwitchCount = 0;
            for (int pageIndex : {0, 3, 4}) {
                navigation.at(pageIndex)->click();
                QCOMPARE(stack->currentIndex(), pageIndex);
                QTest::mouseMove(&widgets, QPoint(12, 12));
                const auto pageSwitches = stack->currentWidget()->findChildren<ToggleSwitch *>();
                for (auto *toggle : pageSwitches) {
                    if (!toggle->isEnabled()) continue;
                    ++enabledSwitchCount;
                    QVERIFY(toggle->isVisible());
                    navigation.at(pageIndex)->setFocus(Qt::TabFocusReason);
                    QTRY_COMPARE(QApplication::focusWidget(), navigation.at(pageIndex));
                    const bool hovered = toggle->underMouse();
                    const int stateCount = toggle == soundSwitch ? 2 : 1;
                    for (int state = 0; state < stateCount; ++state) {
                        if (state == 1) {
                            QVERIFY2(tabTo(toggle), "Copy sound switch is unreachable before Space activation");
                            QCOMPARE(soundToggled.count(), 0);
                            QTest::keyClick(toggle, Qt::Key_Space);
                            QCOMPARE(soundToggled.count(), 1);
                            QCOMPARE(soundSwitch->isChecked(), !originalSound);
                            QCOMPARE(settings->isPlaySound(), !originalSound);
                            QSettings stored(RuntimeProfile::settingsFile(), QSettings::IniFormat);
                            stored.setFallbacksEnabled(false);
                            QVERIFY(stored.contains("main/playSound"));
                            QCOMPARE(stored.value("main/playSound").toBool(), !originalSound);
                            QTest::keyClick(toggle, Qt::Key_Tab);
                        }
                        const bool checked = toggle->isChecked();
                        QTRY_COMPARE(toggle->property("handlePos").toReal(), checked ? 1.0 : 0.0);
                        const QColor trackColor(checked
                            ? (hovered ? "#006CBC" : "#0078D4")
                            : (hovered ? "#999999" : "#B0B0B0"));
                        const QColor outlineColor(checked ? "#ffffff" : "#26262c");
                        QVERIFY(QApplication::focusWidget() != toggle);
                        QTRY_VERIFY(trackTopMatches(toggle, trackColor));
                        QVERIFY2(tabTo(toggle), "Enabled settings switch is unreachable through Tab navigation");
                        QCOMPARE(toggle->isChecked(), checked);
                        QCOMPARE(toggle->underMouse(), hovered);
                        QTRY_VERIFY(trackTopMatches(toggle, outlineColor));
                        QTest::keyClick(toggle, Qt::Key_Tab);
                        QVERIFY(QApplication::focusWidget() != toggle);
                        QCOMPARE(toggle->isChecked(), checked);
                        QCOMPARE(toggle->underMouse(), hovered);
                        QTRY_VERIFY(trackTopMatches(toggle, trackColor));
                        QVERIFY2(tabTo(toggle, Qt::ShiftModifier),
                                 "Enabled settings switch is unreachable through Shift+Tab navigation");
                        QCOMPARE(toggle->isChecked(), checked);
                        QCOMPARE(toggle->underMouse(), hovered);
                        QTRY_VERIFY(trackTopMatches(toggle, outlineColor));
                        if (toggle == soundSwitch && state == 1) {
                            QVERIFY(widgets.grab().save(QDir(RuntimeProfile::rootDir())
                                .filePath("artifacts/p04m-" + themeName + "-switch.png")));
                        }
                        QTest::keyClick(toggle, Qt::Key_Tab, Qt::ShiftModifier);
                        QVERIFY(QApplication::focusWidget() != toggle);
                        QCOMPARE(toggle->isChecked(), checked);
                        QCOMPARE(toggle->underMouse(), hovered);
                        QTRY_VERIFY(trackTopMatches(toggle, trackColor));
                        QCOMPARE(toggle->size(), QSize(44, 22));
                    }
                }
            }
#ifdef Q_OS_WIN
            QCOMPARE(enabledSwitchCount, 5);
#else
            QCOMPARE(enabledSwitchCount, 4);
#endif
            QCOMPARE(soundToggled.count(), 1);
            QVERIFY(!startupSwitch->isEnabled());
            QVERIFY(!startupSwitch->isChecked());
            widgets.close();
        }
        settings->setThemeMode(originalTheme);
        settings->setPlaySound(originalSound);
        settings->saveSettings();
        QCOMPARE(settings->getThemeMode(), originalTheme);
        QCOMPARE(settings->isPlaySound(), originalSound);
        QSettings restored(RuntimeProfile::settingsFile(), QSettings::IniFormat);
        restored.setFallbacksEnabled(false);
        QVERIFY(restored.contains("main/playSound"));
        QCOMPARE(restored.value("main/playSound").toBool(), originalSound);
    }
    void historyRetentionSharedHostsAndCaptureContracts() {
        QVERIFY(RuntimeProfile::isTest());
        RetentionContractState restore;
        auto *settings = restore.settings;
        const int originalScale = settings->getItemScale();
        const auto restoreScale = qScopeGuard([&] {
            settings->setItemScale(originalScale);
            settings->saveSettings();
        });
        QString error;
        QVERIFY(settings->configureHistoryRetention(30, MPasteSettings::RetentionDays, &error));
        QSignalSpy saved(settings, &MPasteSettings::historyRetentionConfigurationChanged);
        const auto stored = retentionStoredValues();
        MPasteSettingsWidget widgets;
        widgets.show();
        auto *content = widgets.findChild<HistoryRetentionSettingsWidget *>();
        QVERIFY(content);
        auto *value = content->findChild<QSpinBox *>("historyRetentionValue");
        auto *unit = content->findChild<QComboBox *>("historyRetentionUnit");
        auto *save = content->findChild<QPushButton *>("historyRetentionSave");
        QVERIFY(value && unit && save);
        const auto sendSystemHideAndRestore = [&] {
            // Model the spontaneous visibility events sent by window-system minimization.
            QHideEvent hidden;
            QShowEvent restored;
            QSpontaneKeyEvent::setSpontaneous(&hidden);
            QSpontaneKeyEvent::setSpontaneous(&restored);
            const bool hideHandled = qApp->notify(content, &hidden);
            const bool showHandled = qApp->notify(&widgets, &restored);
            return hideHandled && showHandled;
        };
        value->setValue(1);
        unit->setCurrentIndex(unit->findData(MPasteSettings::RetentionDays));
        QVERIFY(sendSystemHideAndRestore());
        QCOMPARE(value->value(), 1);
        QCOMPARE(unit->currentData().toInt(), int(MPasteSettings::RetentionDays));
        QCOMPARE(retentionStoredValues(), stored);
        QCOMPARE(saved.count(), 0);
        auto *scale = widgets.findChild<QSlider *>("itemScaleSlider");
        QVERIFY(scale);
        scale->setValue(scale->value() == scale->maximum() ? scale->minimum() : scale->value() + 1);
        QCOMPARE(value->value(), 1);
        QCOMPARE(retentionStoredValues(), stored);
        QCOMPARE(saved.count(), 0);
        QVERIFY(QMetaObject::invokeMethod(&widgets, "accept", Qt::DirectConnection));
        QCOMPARE(saved.count(), 0);
        QCOMPARE(retentionStoredValues(), stored);
        QCOMPARE(settings->getHistoryRetentionValue(), 30);
        widgets.show();
        QCOMPARE(value->value(), 30);
        value->setValue(1);
        save->click();
        QPointer<QMessageBox> confirmation = widgets.findChild<QMessageBox *>("historyRetentionConfirmation");
        QVERIFY(confirmation && confirmation->isVisible());
        QVERIFY(sendSystemHideAndRestore());
        QVERIFY(confirmation && confirmation->isVisible());
        QCOMPARE(widgets.findChild<QMessageBox *>("historyRetentionConfirmation"), confirmation.data());
        QCOMPARE(value->value(), 1);
        QCOMPARE(saved.count(), 0);
        confirmation->button(QMessageBox::Cancel)->click();
        QTRY_VERIFY(!confirmation);
        QCOMPARE(value->value(), 1);
        QCOMPARE(saved.count(), 0);
        QCOMPARE(retentionStoredValues(), stored);
        save->click();
        confirmation = widgets.findChild<QMessageBox *>("historyRetentionConfirmation");
        QVERIFY(confirmation);
        confirmation->button(QMessageBox::Save)->click();
        QTRY_VERIFY(!confirmation);
        QCOMPARE(saved.count(), 1);
        QCOMPARE(settings->getHistoryRetentionValue(), 1);
        QCOMPARE(settings->getHistoryRetentionUnit(), MPasteSettings::RetentionDays);
        value->setValue(9);
        QVERIFY(settings->configureHistoryRetention(2, MPasteSettings::RetentionWeeks, &error));
        QCOMPARE(value->value(), 9);
        content->beginSession();
        QCOMPARE(value->value(), 2);
        QCOMPARE(unit->currentData().toInt(), int(MPasteSettings::RetentionWeeks));
        QVERIFY(!widgets.findChild<QMessageBox *>("historyRetentionConfirmation"));
        widgets.close();

#ifdef MPASTE_ENABLE_QUICK_UI
        QTemporaryDir metadata;
        QVERIFY(metadata.isValid());
        const QString suffix = QUuid::createUuid().toString(QUuid::Id128);
        ClipboardBoardSession history("p13d1-history-" + suffix);
        BufferedCaptureMonitor *monitor = new BufferedCaptureMonitor;
        ClipboardApplication application({{"history", &history}}, &history, nullptr,
                                         std::unique_ptr<ClipboardMonitor>(monitor));
        auto host = std::make_unique<QuickPanelHost>(&application, nullptr, metadata.filePath("pinboards.json"));
        QVERIFY2(host->initialize(&error), qPrintable(error));
        host->showPanel();
        host->openHistoryRetentionSettings();
        QPointer<QDialog> dialog = retentionDialog();
        QVERIFY(dialog && dialog->isVisible());
        QVERIFY(!host->window()->isVisible());
        QVERIFY(!host->presentationVisible());
        auto *quickContent = dialog->findChild<HistoryRetentionSettingsWidget *>();
        QVERIFY(quickContent);
        auto *quickValue = quickContent->findChild<QSpinBox *>("historyRetentionValue");
        auto *quickUnit = quickContent->findChild<QComboBox *>("historyRetentionUnit");
        auto *quickSave = quickContent->findChild<QPushButton *>("historyRetentionSave");
        QVERIFY(quickValue && quickUnit && quickSave);
        quickValue->setValue(1);
        quickUnit->setCurrentIndex(quickUnit->findData(MPasteSettings::RetentionDays));
        host->openHistoryRetentionSettings();
        QCOMPARE(retentionDialog(), dialog.data());
        QCOMPARE(quickValue->value(), 1);
        host->showPanel();
        host->togglePanel();
        QVERIFY(!host->window()->isVisible());
        quickSave->click();
        confirmation = dialog->findChild<QMessageBox *>("historyRetentionConfirmation");
        QVERIFY(confirmation && confirmation->isVisible());
        host->showPanel();
        host->togglePanel();
        QVERIFY(!host->window()->isVisible());
        // Changing the applied policy during confirmation requires a fresh decision.
        QVERIFY(settings->configureHistoryRetention(3, MPasteSettings::RetentionWeeks, &error));
        auto *firstConfirmation = confirmation.data();
        firstConfirmation->button(QMessageBox::Save)->click();
        QTRY_VERIFY(!confirmation);
        confirmation = dialog->findChild<QMessageBox *>("historyRetentionConfirmation");
        QVERIFY(confirmation && confirmation->isVisible());
        QCOMPARE(settings->getHistoryRetentionValue(), 3);
        confirmation->button(QMessageBox::Cancel)->click();
        QTRY_VERIFY(!confirmation);
        QCOMPARE(quickValue->value(), 1);
        quickSave->click();
        confirmation = dialog->findChild<QMessageBox *>("historyRetentionConfirmation");
        QVERIFY(confirmation);
        confirmation->button(QMessageBox::Save)->click();
        QTRY_VERIFY(!confirmation);
        QCOMPARE(settings->getHistoryRetentionValue(), 1);
        QCOMPARE(settings->getHistoryRetentionUnit(), MPasteSettings::RetentionDays);
        QVERIFY(dialog->isVisible());
        QVERIFY(!host->window()->isVisible());
        const auto appliedValues = retentionStoredValues();
        quickValue->setValue(7);
        dialog->close();
        QTRY_VERIFY(!dialog);
        QCOMPARE(retentionStoredValues(), appliedValues);
        host->openHistoryRetentionSettings();
        dialog = retentionDialog();
        QVERIFY(dialog);
        quickContent = dialog->findChild<HistoryRetentionSettingsWidget *>();
        QVERIFY(quickContent);
        quickValue = quickContent->findChild<QSpinBox *>("historyRetentionValue");
        quickUnit = quickContent->findChild<QComboBox *>("historyRetentionUnit");
        quickSave = quickContent->findChild<QPushButton *>("historyRetentionSave");
        QVERIFY(quickValue && quickUnit && quickSave);
        QCOMPARE(quickValue->value(), 1);
        QVERIFY(settings->configureHistoryRetention(1, MPasteSettings::RetentionForever, &error));
        quickValue->setValue(1);
        quickUnit->setCurrentIndex(quickUnit->findData(MPasteSettings::RetentionDays));
        quickSave->click();
        confirmation = dialog->findChild<QMessageBox *>("historyRetentionConfirmation");
        QVERIFY(confirmation);
        host.reset();
        QVERIFY(!dialog);
        QVERIFY(!confirmation);

        settings->setHistoryViewMode(MPasteSettings::ViewModeContinuous);
        QVERIFY(settings->configureHistoryRetention(1, MPasteSettings::RetentionForever, &error));
        auto expired = sample("p13d1-expired-" + suffix, "p13d1 old capture body");
        expired.setTime(QDateTime::currentDateTime().addDays(-5));
        history.service()->saveItemQuiet(expired);
        history.loadFromSaveDirDeferred();
        QTRY_VERIFY(history.service()->isIndexReady());
        QTRY_VERIFY(!history.service()->deferredLoadActive());
        QTRY_VERIFY(history.model()->rowForName(expired.getName()) >= 0);
        const QString expiredPath = history.service()->filePathForName(expired.getName());
        QVERIFY(settings->configureHistoryRetention(1, MPasteSettings::RetentionDays, &error));
        QVERIFY(QFileInfo::exists(expiredPath));
        QVERIFY(history.model()->rowForName(expired.getName()) >= 0);
        monitor->push(sample("p13d1-new-" + suffix, "p13d1 next normal capture"));
        QTRY_VERIFY(!QFileInfo::exists(expiredPath));
        QTRY_VERIFY(history.model()->rowForName(expired.getName()) < 0);
#else
        QSKIP("Quick lifecycle and normal capture connection require the approved Quick-enabled build");
#endif
    }
    void captureExclusionPreferencePersists() {
        auto *settings = MPasteSettings::getInst();
        const bool originalValue = settings->isExcludeFromCapture();
        QVERIFY(!originalValue);
        const auto restore = qScopeGuard([settings, originalValue]() {
            settings->setExcludeFromCapture(originalValue);
            settings->saveSettings();
        });
        settings->setExcludeFromCapture(false);
        settings->setExcludeFromCapture(true);
        settings->saveSettings();

        QSettings persisted(RuntimeProfile::settingsFile(), QSettings::IniFormat);
        persisted.setFallbacksEnabled(false);
        QCOMPARE(persisted.value(QStringLiteral("privacy/excludeFromCapture")).toBool(), true);
    }
    void widgetSearchFiltersLargeLightweightHistories() {
        const QList<int> historySizes{100, 1000, 10000};
        for (const int historySize : historySizes) {
            ClipboardBoardModel model;
            const QString longText = QString(1024, QLatin1Char('x'));
            for (int row = 0; row < historySize; ++row) {
                QMimeData mime;
                mime.setText(longText + (row == historySize - 1
                    ? QStringLiteral(" target-%1").arg(historySize)
                    : QString()));
                ClipboardItem item = ClipboardItem::createLightweight(QPixmap(), &mime);
                item.setName(QStringLiteral("P14a-%1-%2").arg(historySize).arg(row));
                if (row == 0) item.setAlias(QStringLiteral("needle-alias"));
                if (row == 1) item.setTitle(QStringLiteral("needle-title"));
                if (row == 2) item.setUrl(QStringLiteral("https://example.com/needle-url"));
                model.appendItem(item, false);
            }

            if (historySize >= 3) {
                QVERIFY(model.itemPtrAt(0)->contains(QStringLiteral("NEEDLE-ALIAS")));
                QVERIFY(model.itemPtrAt(1)->contains(QStringLiteral("NEEDLE-TITLE")));
                QVERIFY(model.itemPtrAt(2)->contains(QStringLiteral("NEEDLE-URL")));
            }

            ClipboardBoardProxyModel loadedFilter;
            loadedFilter.setSourceModel(&model);
            ClipboardBoardProxyModel visibleFilter;
            visibleFilter.setSourceModel(&loadedFilter);
            const QString keyword = QStringLiteral("TARGET-%1").arg(historySize);
            QVector<qint64> copiedScanTimings;
            QVector<qint64> proxyFilterTimings;
            const auto measureCopiedScan = [&model, historySize](const QString &query) {
                QElapsedTimer timer;
                timer.start();
                int matches = 0;
                for (int row = 0; row < historySize; ++row) {
                    const ClipboardItem copied = model.data(model.index(row, 0), ClipboardBoardModel::ItemRole)
                                                     .value<ClipboardItem>();
                    if (!copied.getName().isEmpty() && copied.contains(query)) {
                        ++matches;
                    }
                }
                return qMakePair(timer.nsecsElapsed(), matches);
            };
            const auto measureProxyFilter = [&visibleFilter, historySize](const QString &query) {
                QElapsedTimer timer;
                timer.start();
                visibleFilter.setKeyword(query);
                const int count = visibleFilter.rowCount();
                const QString matchName = count == 1
                    ? visibleFilter.index(0, 0).data(ClipboardBoardModel::NameRole).toString()
                    : QString();
                return qMakePair(timer.nsecsElapsed(), qMakePair(count, matchName));
            };

            // Prime model, MIME and allocator paths before collecting paired samples.
            measureCopiedScan(keyword);
            measureProxyFilter(keyword);
            measureCopiedScan(keyword.toLower());
            measureProxyFilter(keyword.toLower());
            for (int round = 0; round < 5; ++round) {
                const QString query = round % 2 == 0 ? keyword : keyword.toLower();
                const auto copiedScan = measureCopiedScan(query);
                QCOMPARE(copiedScan.second, 1);
                copiedScanTimings.append(copiedScan.first);

                const auto proxyFilter = measureProxyFilter(query);
                QCOMPARE(proxyFilter.second.first, 1);
                QCOMPARE(proxyFilter.second.second,
                         QStringLiteral("P14a-%1-%2").arg(historySize).arg(historySize - 1));
                proxyFilterTimings.append(proxyFilter.first);
            }
            std::sort(copiedScanTimings.begin(), copiedScanTimings.end());
            std::sort(proxyFilterTimings.begin(), proxyFilterTimings.end());
            qInfo().noquote() << QStringLiteral("[P14a-search] rows=%1 copiedItemScanMs=%2 proxyFilterAndCountMs=%3")
                                     .arg(historySize)
                                     .arg(copiedScanTimings.at(2) / 1000000.0, 0, 'f', 3)
                                     .arg(proxyFilterTimings.at(2) / 1000000.0, 0, 'f', 3);
        }
    }
    void widgetSearchPaginationUsesFilteredProxyRows() {
        ClipboardBoardModel model;
        for (int row = 0; row < 100; ++row) {
            QMimeData mime;
            const bool matchesPageQuery = row == 10 || row == 50 || row == 90;
            mime.setText(matchesPageQuery ? QStringLiteral("page-match") : QStringLiteral("ordinary"));
            ClipboardItem item = ClipboardItem::createLightweight(QPixmap(), &mime);
            item.setName(QStringLiteral("P14a-page-%1").arg(row));
            model.appendItem(item, false);
        }

        ClipboardBoardProxyModel searchFilter;
        searchFilter.setSourceModel(&model);
        searchFilter.setKeyword(QStringLiteral("page-match"));

        ClipboardBoardProxyModel pageFilter;
        pageFilter.setSourceModel(&searchFilter);
        pageFilter.setPageSize(2);
        pageFilter.setPageIndex(1);

        QCOMPARE(searchFilter.rowCount(), 3);
        QCOMPARE(pageFilter.rowCount(), 1);
        QCOMPARE(pageFilter.index(0, 0).data(ClipboardBoardModel::NameRole).toString(),
                 QStringLiteral("P14a-page-90"));
    }
#ifdef Q_OS_WIN
    void nativeClipboardSmokeRequiresExplicitPermission_data() {
        QTest::addColumn<QStringList>("options");
        QTest::newRow("smoke-without-permission")<<QStringList{"--p02-native-clipboard-smoke"};
        QTest::newRow("reader-without-permission")<<QStringList{"--p02-native-clipboard-readback"};
        QTest::newRow("conflicting-native-modes")<<QStringList{"--test-system-clipboard",
            "--p02-native-clipboard-smoke","--p02-native-clipboard-readback"};
        QTest::newRow("conflicting-fixture")<<QStringList{"--test-system-clipboard",
            "--p02-native-clipboard-smoke","--fixture-smoke"};
        QTest::newRow("conflicting-application-contracts")<<QStringList{"--test-system-clipboard",
            "--p02-native-clipboard-smoke","--application-contracts"};
    }
    void nativeClipboardSmokeRequiresExplicitPermission() {
        QFETCH(QStringList,options);
        const QString profile=QDir(RuntimeProfile::rootDir()).filePath(
            "native-boundary-"+QUuid::createUuid().toString(QUuid::Id128));
        QProcess child;
        child.start(QCoreApplication::applicationFilePath(),
            QStringList{"--test-profile",profile}+options);
        QVERIFY(child.waitForStarted(3000));
        const bool finished=child.waitForFinished(2500);
        if(!finished) { child.kill(); child.waitForFinished(3000); }
        QVERIFY2(finished,"Native clipboard smoke must reject missing system permission before starting a host");
        QCOMPARE(child.exitCode(),2);
        QVERIFY(child.readAllStandardError().contains("Native clipboard checks require"));
        QVERIFY(!QFileInfo::exists(QDir(profile).filePath("settings.ini")));
    }

#ifdef MPASTE_ENABLE_QUICK_UI
    void nativeHistoryMarkerRejectsEmptyValueBeforeClipboardAccess() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString profile=QDir(temporary.path()).filePath("empty-history-marker");
        QProcessEnvironment environment=QProcessEnvironment::systemEnvironment();
        environment.insert("QT_QPA_PLATFORM", "offscreen");
        environment.insert("QT_QUICK_BACKEND", "software");
        QProcess child;
        child.setProcessEnvironment(environment);
        child.start(QCoreApplication::applicationFilePath(), {
            "--test-profile", profile,
            "--test-system-clipboard",
            "--ui=quick",
            "--p02-native-clipboard-smoke",
            "--p02f5-history-marker", ""
        });
        QVERIFY(child.waitForStarted(3000));
        const bool finished=child.waitForFinished(3000);
        if(!finished) {
            child.kill();
            child.waitForFinished(3000);
        }
        QVERIFY2(finished, "An empty history marker must be rejected before a clipboard host starts");
        QCOMPARE(child.exitCode(), 2);
        QVERIFY(child.readAllStandardError().contains("history marker must be a non-empty unique value"));
        QVERIFY(!QFileInfo::exists(QDir(profile).filePath("settings.ini")));
        QVERIFY(!QFileInfo::exists(QDir(profile).filePath("native-clipboard-profile.json")));
    }

    void nativeHistoryMarkerRejectsMismatchedProfileBeforeClipboardAccess() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString profile = QDir(temporary.path()).filePath("mismatched-history-marker");
        QVERIFY(QDir().mkpath(QDir(profile).filePath("history")));
        QVERIFY(QDir().mkpath(QDir(profile).filePath("logs")));
        QFile runtimeMarker(QDir(profile).filePath(".mypaste-test-profile"));
        QVERIFY(runtimeMarker.open(QIODevice::WriteOnly));
        QCOMPARE(runtimeMarker.write("MyPaste test profile v1\n"), qint64(24));
        runtimeMarker.close();
        QSaveFile nativeMarker(QDir(profile).filePath("native-clipboard-profile.json"));
        QVERIFY(nativeMarker.open(QIODevice::WriteOnly));
        const QByteArray nativeMarkerBytes = QJsonDocument(QJsonObject{
            {"kind", "p02-native-clipboard"},
            {"schemaVersion", 1},
            {"initialSamples", 1},
            {"historyMarkerSha256", QString(64, QLatin1Char('0'))}
        }).toJson();
        QCOMPARE(nativeMarker.write(nativeMarkerBytes), qint64(nativeMarkerBytes.size()));
        QVERIFY(nativeMarker.commit());

        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        environment.insert("QT_QPA_PLATFORM", "offscreen");
        environment.insert("QT_QUICK_BACKEND", "software");
        QProcess child;
        child.setProcessEnvironment(environment);
        child.start(QCoreApplication::applicationFilePath(), {
            "--test-profile", profile,
            "--test-system-clipboard",
            "--ui=quick",
            "--p02-native-clipboard-smoke",
            "--p02f5-history-marker", "P02f5-MYPASTE-TO-WIN-0123456789abcdef0123456789abcdef"
        });
        QVERIFY(child.waitForStarted(3000));
        QVERIFY2(child.waitForFinished(3000), "A marker-mismatched profile must be rejected promptly");
        QCOMPARE(child.exitCode(), 1);
        const QStringList reports = QDir(QDir(profile).filePath("artifacts")).entryList(
            {"native-clipboard-quick-*.json"}, QDir::Files, QDir::Name);
        QCOMPARE(reports.size(), 1);
        QFile reportFile(QDir(QDir(profile).filePath("artifacts")).filePath(reports.first()));
        QVERIFY(reportFile.open(QIODevice::ReadOnly));
        const QJsonObject report = QJsonDocument::fromJson(reportFile.readAll()).object();
        bool markerRejected = false;
        for (const QJsonValue &value : report.value("checks").toArray()) {
            const QJsonObject check = value.toObject();
            if (check.value("name").toString() == "validate-marker")
                markerRejected = !check.value("passed").toBool();
        }
        QVERIFY(markerRejected);
        QVERIFY(!QFileInfo::exists(QDir(profile).filePath("settings.ini")));
        QVERIFY(QDir(QDir(profile).filePath("history")).entryList(QDir::Files | QDir::NoDotAndDotDot).isEmpty());
    }

    void nativeHistoryMarkerRejectsMissingPersistedEntryBeforeClipboardAccess() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString profile = QDir(temporary.path()).filePath("missing-history-marker-entry");
        QVERIFY(QDir().mkpath(QDir(profile).filePath("history")));
        QVERIFY(QDir().mkpath(QDir(profile).filePath("logs")));
        QFile runtimeMarker(QDir(profile).filePath(".mypaste-test-profile"));
        QVERIFY(runtimeMarker.open(QIODevice::WriteOnly));
        QCOMPARE(runtimeMarker.write("MyPaste test profile v1\n"), qint64(24));
        runtimeMarker.close();

        const QString markerText = QStringLiteral("P02f5-MYPASTE-TO-WIN-0123456789abcdef0123456789abcdef");
        const QString markerSha256 = QString::fromLatin1(
            QCryptographicHash::hash(markerText.toUtf8(), QCryptographicHash::Sha256).toHex());
        QSaveFile nativeMarker(QDir(profile).filePath("native-clipboard-profile.json"));
        QVERIFY(nativeMarker.open(QIODevice::WriteOnly));
        const QByteArray nativeMarkerBytes = QJsonDocument(QJsonObject{
            {"kind", "p02-native-clipboard"},
            {"schemaVersion", 1},
            {"initialSamples", 1},
            {"historyMarkerSha256", markerSha256}
        }).toJson();
        QCOMPARE(nativeMarker.write(nativeMarkerBytes), qint64(nativeMarkerBytes.size()));
        QVERIFY(nativeMarker.commit());

        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        environment.insert("QT_QPA_PLATFORM", "offscreen");
        environment.insert("QT_QUICK_BACKEND", "software");
        QProcess child;
        child.setProcessEnvironment(environment);
        child.start(QCoreApplication::applicationFilePath(), {
            "--test-profile", profile,
            "--test-system-clipboard",
            "--ui=quick",
            "--p02-native-clipboard-smoke",
            "--p02f5-history-marker", markerText
        });
        QVERIFY(child.waitForStarted(3000));
        QVERIFY2(child.waitForFinished(3000), "A marker profile with a missing persisted entry must be rejected promptly");
        QCOMPARE(child.exitCode(), 1);

        const QStringList reports = QDir(QDir(profile).filePath("artifacts")).entryList(
            {"native-clipboard-quick-*.json"}, QDir::Files, QDir::Name);
        QCOMPARE(reports.size(), 1);
        QFile reportFile(QDir(QDir(profile).filePath("artifacts")).filePath(reports.first()));
        QVERIFY(reportFile.open(QIODevice::ReadOnly));
        const QJsonObject report = QJsonDocument::fromJson(reportFile.readAll()).object();
        bool persistedEntryRejected = false;
        for (const QJsonValue &value : report.value("checks").toArray()) {
            const QJsonObject check = value.toObject();
            if (check.value("name").toString() == "validate-persisted-marker")
                persistedEntryRejected = !check.value("passed").toBool();
        }
        QVERIFY(persistedEntryRejected);
        QVERIFY(report.value("readbacks").toArray().isEmpty());
        QVERIFY(!QFileInfo::exists(QDir(profile).filePath("settings.ini")));
        QVERIFY(QDir(QDir(profile).filePath("history")).entryList(QDir::Files | QDir::NoDotAndDotDot).isEmpty());
    }
#endif

    void p02f5HistoryMarkerArgumentsAreScopedAndUnique_data() {
        QTest::addColumn<QStringList>("arguments");
        QTest::addColumn<bool>("smokeEnabled");
        QTest::addColumn<bool>("accepted");
        QTest::newRow("marker-absent") << QStringList{"--ui=quick"} << true << true;
        QTest::newRow("single-marker") << QStringList{"--p02-native-clipboard-smoke", "--p02f5-history-marker",
            "P02f5-MYPASTE-TO-WIN-0123456789abcdef0123456789abcdef"} << true << true;
        QTest::newRow("marker-outside-smoke") << QStringList{"--p02f5-history-marker",
            "P02f5-MYPASTE-TO-WIN-0123456789abcdef0123456789abcdef"} << false << false;
        QTest::newRow("missing-value") << QStringList{"--p02-native-clipboard-smoke", "--p02f5-history-marker"}
            << true << false;
        QTest::newRow("empty-value") << QStringList{"--p02-native-clipboard-smoke", "--p02f5-history-marker", ""}
            << true << false;
        QTest::newRow("duplicate-option") << QStringList{"--p02-native-clipboard-smoke", "--p02f5-history-marker",
            "P02f5-MYPASTE-TO-WIN-0123456789abcdef0123456789abcdef", "--p02f5-history-marker",
            "P02f5-MYPASTE-TO-WIN-fedcba9876543210fedcba9876543210"} << true << false;
        QTest::newRow("not-unique-marker") << QStringList{"--p02-native-clipboard-smoke", "--p02f5-history-marker",
            "P02f5-MYPASTE-TO-WIN-short"} << true << false;
    }

    void p02f5HistoryMarkerArgumentsAreScopedAndUnique() {
        QFETCH(QStringList, arguments);
        QFETCH(bool, smokeEnabled);
        QFETCH(bool, accepted);
        QString marker = QStringLiteral("sentinel");
        QString error;
        const bool actual = parseP02f5HistoryMarkerArguments(arguments, smokeEnabled, &marker, &error);
        QCOMPARE(actual, accepted);
        if (accepted && arguments.contains(QStringLiteral("--p02f5-history-marker"))) {
            QCOMPARE(marker, arguments.at(arguments.indexOf(QStringLiteral("--p02f5-history-marker")) + 1));
        } else if (accepted) {
            QVERIFY(marker.isEmpty());
        } else {
            QVERIFY(!error.isEmpty());
            QVERIFY(marker.isEmpty());
        }
    }
#endif
    void windowsVirtualKeyMappingCoversFunctionAndNavigationKeys() {
        const auto assertMapping = [](int qtKey, unsigned int expectedVirtualKey) {
            const auto actual = WindowsHotkeyKey::virtualKeyFromQtKey(qtKey);
            QVERIFY(actual.has_value());
            QCOMPARE(*actual, expectedVirtualKey);
        };

        assertMapping(Qt::Key_F1, 0x70);
        assertMapping(Qt::Key_F12, 0x7B);
        assertMapping(Qt::Key_F24, 0x87);
        assertMapping(Qt::Key_Escape, 0x1B);
        assertMapping(Qt::Key_PageUp, 0x21);
        assertMapping(Qt::Key_Left, 0x25);
        assertMapping(Qt::Key_Print, 0x2C);
        assertMapping(Qt::Key_V, 0x56);
        QVERIFY(!WindowsHotkeyKey::virtualKeyFromQtKey(Qt::Key_unknown).has_value());
    }

#ifdef MPASTE_ENABLE_QUICK_UI
    void persistedSearchScansLargeMimeAndHtmlAcrossTags() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        LocalSaver saver;

        const QByteArray largeNeedle = QByteArrayLiteral("P06-LARGE-TAIL-NEEDLE");
        constexpr int chunkSize = 64 * 1024;
        QByteArray largeText(2 * 1024 * 1024 + chunkSize - 8, 'x');
        largeText += largeNeedle;
        QMimeData largeMime;
        largeMime.setData(QStringLiteral("text/plain"), largeText);
        ClipboardItem largeItem(QPixmap(), &largeMime);
        largeItem.setName(QStringLiteral("large-search-payload"));
        const QString largePath = QDir(temporary.path()).filePath(QStringLiteral("large-search-payload.mpaste"));
        QVERIFY(saver.saveToFile(largeItem, largePath));
        const auto savedLarge = saver.loadFromFileLight(largePath, false);
        QVERIFY(!savedLarge.getName().isEmpty());
        QVERIFY(LocalSaver::mimeSectionContainsKeyword(savedLarge.sourceFilePath(),
            savedLarge.mimeDataFileOffset(), QStringLiteral("P06-LARGE-TAIL-NEEDLE")));

        QMimeData htmlMime;
        htmlMime.setHtml(QStringLiteral("<html><body><p>Across<b>Inline</b>Tags</p>"
                                        "<span title=\">hidden-attribute\">visible</span>"
                                        "<!-- author's note -->CommentAfterHtmlComment</body></html>"));
        ClipboardItem htmlItem(QPixmap(), &htmlMime);
        htmlItem.setName(QStringLiteral("html-search-payload"));
        const QString htmlPath = QDir(temporary.path()).filePath(QStringLiteral("html-search-payload.mpaste"));
        QVERIFY(saver.saveToFile(htmlItem, htmlPath));
        const auto savedHtml = saver.loadFromFileLight(htmlPath, false);
        QVERIFY(!savedHtml.getName().isEmpty());
        QVERIFY(LocalSaver::mimeSectionContainsKeyword(savedHtml.sourceFilePath(),
            savedHtml.mimeDataFileOffset(), QStringLiteral("AcrossInlineTags")));
        QVERIFY(!LocalSaver::mimeSectionContainsKeyword(savedHtml.sourceFilePath(),
            savedHtml.mimeDataFileOffset(), QStringLiteral("hidden-attribute")));
        QVERIFY(LocalSaver::mimeSectionContainsKeyword(savedHtml.sourceFilePath(),
            savedHtml.mimeDataFileOffset(), QStringLiteral("CommentAfterHtmlComment")));
    }
    void quickBoardStoreWritesVersionThreeAndRoundTripsItemOrder() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString path=QDir(temporary.path()).filePath("pinboards.json");
        QuickBoardMetadataStore store(path);
        QCOMPARE(QuickBoardMetadataStore::colorPalette(),QStringList({
            "#E96766","#E8A847","#DBBF45","#69A77A",
            "#42A9A5","#518FC8","#8071BD","#B56B9D"}));

        const QList<QuickBoardMetadata> expected{
            {"11111111-1111-4111-8111-111111111111",QStringLiteral("工作"),"#518FC8",false,
                {QStringLiteral("work-item-b"),QStringLiteral("work-item-a")}},
            {"22222222-2222-4222-8222-222222222222",QStringLiteral("稍后阅读"),"#69A77A"}};
        QString error;
        QVERIFY2(store.save(expected,&error),qPrintable(error));

        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto serialized=QJsonDocument::fromJson(file.readAll());
        QVERIFY(serialized.isObject());
        QCOMPARE(serialized.object().size(),2);
        QCOMPARE(serialized.object().value(QStringLiteral("version")).toInt(),3);
        const auto serializedBoards=serialized.object().value(QStringLiteral("boards")).toArray();
        QCOMPARE(serializedBoards.size(),expected.size());
        for(int index=0;index<expected.size();++index) {
            const auto entry=serializedBoards.at(index).toObject();
            QCOMPARE(entry.size(),5);
            QCOMPARE(entry.value(QStringLiteral("id")).toString(),expected.at(index).id);
            QCOMPARE(entry.value(QStringLiteral("title")).toString(),expected.at(index).title);
            QCOMPARE(entry.value(QStringLiteral("color")).toString(),expected.at(index).color);
            QCOMPARE(entry.value(QStringLiteral("archived")).toBool(),expected.at(index).archived);
            QStringList itemOrder;
            for(const auto &itemId:entry.value(QStringLiteral("itemOrder")).toArray())
                itemOrder.append(itemId.toString());
            QCOMPARE(itemOrder,expected.at(index).itemOrder);
        }
        file.close();

        QList<QuickBoardMetadata> loaded{{"ffffffff-ffff-4fff-8fff-ffffffffffff","stale","#E96766"}};
        QVERIFY2(store.load(&loaded,&error),qPrintable(error));
        QCOMPARE(loaded.size(),2);
        QCOMPARE(loaded.at(0).id,expected.at(0).id);
        QCOMPARE(loaded.at(0).title,expected.at(0).title);
        QCOMPARE(loaded.at(0).color,expected.at(0).color);
        QCOMPARE(loaded.at(1).id,expected.at(1).id);
        QCOMPARE(loaded.at(1).title,expected.at(1).title);
        QCOMPARE(loaded.at(1).color,expected.at(1).color);
        QCOMPARE(loaded.at(0).itemOrder,expected.at(0).itemOrder);
        QCOMPARE(loaded.at(1).itemOrder,expected.at(1).itemOrder);

        const QJsonObject versionTwoBoard{{QStringLiteral("id"),expected.at(0).id},
            {QStringLiteral("title"),expected.at(0).title},{QStringLiteral("color"),expected.at(0).color},
            {QStringLiteral("archived"),false}};
        const QJsonDocument versionTwo(QJsonObject{{QStringLiteral("version"),2},
            {QStringLiteral("boards"),QJsonArray{versionTwoBoard}}});
        QVERIFY(file.open(QIODevice::WriteOnly|QIODevice::Truncate));
        const QByteArray versionTwoBytes=versionTwo.toJson(QJsonDocument::Compact);
        QCOMPARE(file.write(versionTwoBytes),versionTwoBytes.size());
        file.close();
        QVERIFY2(store.load(&loaded,&error),qPrintable(error));
        QCOMPARE(loaded.size(),1);
        QVERIFY(loaded.first().itemOrder.isEmpty());

        QuickBoardMetadataStore missing(QDir(temporary.path()).filePath("missing.json"));
        loaded=expected;
        QVERIFY2(missing.load(&loaded,&error),qPrintable(error));
        QVERIFY(loaded.isEmpty());
    }
    void quickBoardStoreRejectsMalformedOrUnsupportedMetadataWithoutOverwrite() {
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString path=QDir(temporary.path()).filePath("pinboards.json");
        QuickBoardMetadataStore store(path);
        const auto record=[](const QString &id,const QString &title,const QString &color) {
            return QJsonObject{{QStringLiteral("id"),id},{QStringLiteral("title"),title},{QStringLiteral("color"),color}};
        };
        const auto json=[](const QJsonArray &boards,int version=1) {
            return QJsonDocument(QJsonObject{{QStringLiteral("version"),version},{QStringLiteral("boards"),boards}}).toJson();
        };
        const QString firstId=QStringLiteral("11111111-1111-4111-8111-111111111111");
        const QList<QByteArray> rejected{
            QByteArrayLiteral("{not-json"),
            json({},4),
            json(QJsonArray{record(QStringLiteral("not-a-uuid"),QStringLiteral("Alpha"),QStringLiteral("#E96766"))}),
            json(QJsonArray{record(firstId,QStringLiteral("　\t"),QStringLiteral("#E96766"))}),
            json(QJsonArray{record(firstId,QString(41,QLatin1Char('x')),QStringLiteral("#E96766"))}),
            json(QJsonArray{record(firstId,QStringLiteral("Alpha"),QStringLiteral("#ffffff"))}),
            json(QJsonArray{record(firstId,QStringLiteral("Alpha"),QStringLiteral("#E96766")),
                record(firstId,QStringLiteral("Beta"),QStringLiteral("#E8A847"))}),
            json(QJsonArray{record(firstId,QStringLiteral("Alpha"),QStringLiteral("#E96766")),
                record(QStringLiteral("22222222-2222-4222-8222-222222222222"),QStringLiteral("alpha"),QStringLiteral("#E8A847"))})};

        for(const QByteArray &bytes:rejected) {
            QFile file(path);
            QVERIFY(file.open(QIODevice::WriteOnly|QIODevice::Truncate));
            QCOMPARE(file.write(bytes),bytes.size());
            file.close();
            QList<QuickBoardMetadata> boards{{"ffffffff-ffff-4fff-8fff-ffffffffffff","sentinel","#B56B9D"}};
            QString error;
            QVERIFY2(!store.load(&boards,&error),bytes.constData());
            QVERIFY2(!error.isEmpty(),bytes.constData());
            QCOMPARE(boards.size(),1);
            QCOMPARE(boards.constFirst().title,QString("sentinel"));
            QVERIFY(file.open(QIODevice::ReadOnly));
            QCOMPARE(file.readAll(),bytes);
        }
    }
    void quickBoardStoreDoesNotReplaceExistingDocumentWhenCommitFails() {
#ifndef Q_OS_WIN
        QSKIP("Windows delete-sharing semantics are required to force QSaveFile replacement failure");
#else
        QTemporaryDir temporary;
        QVERIFY(temporary.isValid());
        const QString target=QDir(temporary.path()).filePath("pinboards.json");
        const QByteArray original=QByteArrayLiteral("existing bytes must survive");
        QFile marker(target);
        QVERIFY(marker.open(QIODevice::WriteOnly));
        QCOMPARE(marker.write(original),original.size());
        marker.close();

        const HANDLE locked=CreateFileW(reinterpret_cast<LPCWSTR>(target.utf16()),GENERIC_READ,
            FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        QVERIFY2(locked!=INVALID_HANDLE_VALUE,
            qPrintable(QStringLiteral("CreateFileW failed: %1").arg(GetLastError())));
        const auto closeLocked=qScopeGuard([locked] { CloseHandle(locked); });

        // Prove this fixture reaches the atomic replacement stage: creating and
        // writing the sibling temporary file succeeds, while commit cannot
        // replace the regular destination held without FILE_SHARE_DELETE.
        {
            QSaveFile probe(target);
            probe.setDirectWriteFallback(false);
            QVERIFY2(probe.open(QIODevice::WriteOnly),qPrintable(probe.errorString()));
            const QByteArray replacement=QByteArrayLiteral("replacement must not become visible");
            QCOMPARE(probe.write(replacement),replacement.size());
            QVERIFY2(!probe.commit(),"Locked regular target unexpectedly allowed atomic replacement");
        }
        QVERIFY(marker.open(QIODevice::ReadOnly));
        QCOMPARE(marker.readAll(),original);
        marker.close();

        QuickBoardMetadataStore store(target);
        QString error;
        const QList<QuickBoardMetadata> boards{
            {"11111111-1111-4111-8111-111111111111","Alpha","#E96766"}};
        QVERIFY(!store.save(boards,&error));
        QVERIFY(!error.isEmpty());
        QVERIFY(QFileInfo(target).isFile());
        QVERIFY(marker.open(QIODevice::ReadOnly));
        QCOMPARE(marker.readAll(),original);
#endif
    }
    void quickPanelVisibilityPolicyKeepsUnactivatedShowVisible() {
        QVERIFY(!QuickPanelVisibilityPolicy::shouldHideAfterInactive(false,false));
        QVERIFY(QuickPanelVisibilityPolicy::shouldHideAfterInactive(true,false));
        QVERIFY(!QuickPanelVisibilityPolicy::shouldHideAfterInactive(true,true));
    }
    void quickPanelVisibilityPolicyRejectsStaleHideFromPriorShow() {
        QVERIFY(QuickPanelVisibilityPolicy::isCurrentShowCycle(12,12));
        QVERIFY(!QuickPanelVisibilityPolicy::isCurrentShowCycle(11,12));
    }
#endif
    void legacyHistoryVersionsReadAndRewriteToVersionSeven() {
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
    void startupPreservesEveryCopyWhileHistoryIndexBuilds() {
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
    void originalPublicationKeepsExactSource_data() {
        QTest::addColumn<QString>("state");
        QTest::addColumn<quint32>("version");
        for (const auto *state : {"missing", "corrupt", "no-origin", "resident"})
            QTest::newRow(state) << QString::fromLatin1(state) << quint32(7);
        for (quint32 version = 4; version <= 7; ++version)
            QTest::newRow(qPrintable(QStringLiteral("v%1-offset").arg(version)))
                << QStringLiteral("offset") << version;
    }
    void originalPublicationKeepsExactSource() {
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
    void pasteStackKeepsIndependentSnapshotsAndRestoresConsumedOrder() {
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
    void pasteStackDragConsumesOnlyAnAcceptedCopyAndCanBeUndone() {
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
    void pasteStackCollectsOnlyOptedInLiveCopies() {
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
    void recognizesStandaloneHexColorsWithoutChangingTextMime() {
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
    void applicationCreatesOwnedSessionForNewBoardId() {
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
    void applicationRejectsDuplicateDynamicBoardIds() {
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
    void applicationLoadsRegisteredCustomBoardFromItsOwnCategoryDirectory() {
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
#ifdef MPASTE_ENABLE_QUICK_UI
    void quickHostRestoresCustomBoardOrderAndSelectsCreatedBoard() {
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
    void quickHostSaveFailureKeepsNavigationAndSelectionUnchanged() {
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
    void quickHostRejectsBuiltinTitleMetadataBeforeRestoringAnyCustomBoard() {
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
    void explicitDeletionCommitsActualResults_data() {
        QTest::addColumn<bool>("widgets");
        QTest::addColumn<bool>("paged");
        QTest::newRow("standalone") << false << false;
        QTest::newRow("widgets-continuous") << true << false;
        QTest::newRow("widgets-paged") << true << true;
    }
    void explicitDeletionCommitsActualResults() {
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
    void unfavoriteWaitsForCheckedCopyRemovalInBothHosts_data() {
        QTest::addColumn<bool>("widgets");
        QTest::addColumn<bool>("favoritesSource");
        QTest::newRow("standalone-history") << false << false;
        QTest::newRow("standalone-favorites") << false << true;
        QTest::newRow("widgets-history") << true << false;
        QTest::newRow("widgets-favorites") << true << true;
    }
    void unfavoriteWaitsForCheckedCopyRemovalInBothHosts() {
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
    void checkedHistoryExpiryKeepsLockedItemsAndRetries_data() {
        QTest::addColumn<bool>("widgets");
        QTest::addColumn<bool>("paged");
        QTest::newRow("standalone") << false << false;
        QTest::newRow("widgets-continuous") << true << false;
        QTest::newRow("widgets-paged") << true << true;
    }
    void checkedHistoryExpiryKeepsLockedItemsAndRetries() {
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
    void checkedHistoryExpiryRestoresLockedSelectionAcrossPages_data() {
        QTest::addColumn<int>("filterMode");
        QTest::newRow("unfiltered") << 0;
        QTest::newRow("keyword") << 1;
        QTest::newRow("type") << 2;
    }
    void checkedHistoryExpiryRestoresLockedSelectionAcrossPages() {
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
    void checkedHistoryExpiryHandlesMissingMainAndSidecarFailure() {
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
    void checkedHistoryExpiryDefersPendingAndInflightSaves_data() {
        QTest::addColumn<bool>("inFlight");
        QTest::newRow("pending-queue") << false;
        QTest::newRow("in-flight") << true;
    }
    void checkedHistoryExpiryDefersPendingAndInflightSaves() {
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
    void checkedHistoryExpiryWaitsForIndexAndRawApplication() {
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
    void cardsMatchLightReferenceGeometryAndContent() {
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
        const auto findVisibleText=[](auto &&self,QQuickItem *parent,const QString &value)->QQuickItem* {
            if(parent->isVisible() && parent->property("textFormat").isValid()
                && parent->property("text").toString()==value) return parent;
            for(auto *child:parent->childItems()) if(auto *found=self(self,child,value)) return found;
            return nullptr;
        };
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
                    auto *title=findVisibleText(findVisibleText,card,board.resolve(ids.at(i)).getTitle()); QVERIFY(title);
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
            QVERIFY(qAbs(cardBottomInset-26)<=0.5);
            QCOMPARE(cards.at(2).toObject().value("bodyFontPixelSize").toInt(),15);
            for(int i=0;i<renderedCards.size();++i) {
                const auto *card=renderedCards.at(i);
                QVERIFY(qAbs(card->width()-255)<=0.5);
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
    void sourceApplicationIconsRetainHighDpiPixels() {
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
    void cardsUseTypeSpecificLayoutsAndLiteralTitles() {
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
                    QVERIFY(qAbs(itemRect(surface).bottom()-itemRect(list).bottom()-(compact ? 18 : 26))<=0.5);
                    for(const auto &value:cards) {
                        const auto card=value.toObject();
                        QVERIFY(qAbs(card.value("header").toObject().value("height").toDouble()-(compact ? 22 : 56))<=0.5);
                        if(compact) {
                            QVERIFY(qAbs(card.value("card").toObject().value("width").toDouble()-196)<=0.5);
                            QVERIFY(qAbs(card.value("card").toObject().value("height").toDouble()-196)<=0.5);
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
    void untitledLinksOnSameHostRemainVisuallyDistinguishable() {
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
            auto *label=visualText(card,urls.at(i));
            QVERIFY2(label && label->isVisible(),"Untitled links need visible, distinct content beyond their shared host");
            QCOMPARE(label->property("textFormat").toInt(),int(Qt::PlainText));
            QTRY_VERIFY(!visibleSceneRect(label).isEmpty());
            QVERIFY(visualText(card,"example.com"));
        }
        host.hidePanel();
    }
    void quickSelectedCardOuterBorderKeepsViewportOwnership() {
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
        QTRY_VERIFY(qAbs(viewport->height()-list->height()-4)<=0.5);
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
    void emptySearchAndLoadingStatesFollowActualHost() {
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
    void liveThemeAndErrorRecoveryRefreshPresentation() {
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
            QTRY_COMPARE(surface->property("color").value<QColor>(),tokens->property("surface").value<QColor>());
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
    void quickHighContrastPaletteMapsAndRestores() {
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
        window->resize(1100, 360);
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
        window->resize(1100, 360);
        QTRY_COMPARE(window->size(), QSize(1100, 360));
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
        const QStringList restoredRoles{"surface", "surfaceBorder", "card", "cardBorder", "note", "ink",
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
            QCOMPARE(surface->property("color").value<QColor>(), normalColors.value("surface").value<QColor>());
            for (int i = 0; i < cards.size(); ++i) {
                QCOMPARE(cards.at(i)->property("color").value<QColor>(), normalCardColors.at(i));
                QCOMPARE(cards.at(i)->property("foreground").value<QColor>(), normalForegrounds.at(i));
                QCOMPARE(cards.at(i)->property("headerColor").value<QColor>(), normalHeaderColors.at(i));
                QCOMPARE(visualItem(cards.at(i), "cardType")->property("color").value<QColor>(), normalHeaderForegrounds.at(i));
                QCOMPARE(visualItem(cards.at(i), "cardTime")->property("color").value<QColor>(), normalHeaderSecondaries.at(i));
                QVERIFY(!visualItem(cards.at(i), "photoHeaderBacking")->isVisible());
            }
        }
        host.hidePanel();
    }
    void photoCardsKeepThumbnailEdgesAtDifferentHeights() {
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
    void normalPhotoCaptionAndSwatchesRemainReadable() {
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
                list->setProperty("currentIndex",i);
                QQuickItem *card=nullptr;
                const QString id=history.model()->itemAt(i).getName();
                QTRY_VERIFY((card=qobject_cast<QQuickItem*>(list->property("currentItem").value<QObject*>())) && card->property("stableId").toString()==id);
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
                    if(!visibleSceneRect(ring).contains(edge)) return false;
                    QColor expectedBacking=background;
                    QRectF painted;
                    if(preview) {
                        const qreal width=preview->property("paintedWidth").toReal();
                        const qreal height=preview->property("paintedHeight").toReal();
                        if(!card->property("photoReady").toBool() || preview->property("status").toInt()!=1
                            || width<=0 || height<=0) return false;
                        painted=preview->mapRectToScene(QRectF((preview->width()-width)/2,
                            (preview->height()-height)/2,width,height));
                        if(!painted.contains(edge) || !visibleSceneRect(preview).contains(edge)) return false;
                        expectedBacking=pixels.pixelColor(0,0); // The entire synthetic source is #60a49c.
                    }
                    frame=host.window()->grabWindow();
                    if(frame.isNull()) return false;
                    const qreal sx=qreal(frame.width())/host.window()->width();
                    const qreal sy=qreal(frame.height())/host.window()->height();
                    const QRect probe(QPoint(int(std::floor(edge.left()*sx)),int(std::floor(edge.top()*sy))),
                        QPoint(int(std::ceil(edge.right()*sx))-1,int(std::ceil(edge.bottom()*sy))-1));
                    if(!frame.rect().contains(probe)) return false;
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
    void sourceApplicationCardsUseStableAccessibleBrandTint() {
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
    void previewLoadingAndUnavailableStatesAreVisible() {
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
    void entranceMotionNeverDelaysHideAndCanBeDisabled() {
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
    void dismissalMotionCanReverseBeforeNativeHide() {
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
    void quickScrollFadesFollowMotionPreference() {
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
                                 "ocrResultScrollView", "writingResultScrollView"}) {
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
    void missingProviderImageShowsUnavailableInsteadOfBlank() {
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
    void frontEndVisualMatrixUsesOnlySyntheticContent() {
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
        QCOMPARE(host.window()->property("font").value<QFont>().weight(),QFont::Medium);
        auto *search=host.window()->findChild<QQuickItem*>("searchField"); QVERIFY(search);
        QCOMPARE(search->property("font").value<QFont>().family(),family);
        QCOMPARE(search->property("font").value<QFont>().weight(),QFont::Medium);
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
    void quickAcrylicBackdropCopiesRoundedNativeRegion() {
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
                QTRY_VERIFY(!grip->isVisible());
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
                QVERIFY(grip->property("color").value<QColor>()!=hoverColor);
                QTest::mouseRelease(host.window(),Qt::LeftButton,Qt::NoModifier,hoverPoint);
                QTest::mouseMove(host.window(),restingPoint);
                QTRY_VERIFY(!grip->isVisible());
                QVERIFY(surface->x()>=0 && surface->y()>=0);
                QVERIFY(surface->x()+surface->width()<=size.width());
                QVERIFY(surface->y()+surface->height()<=size.height());
            }
            host.hidePanel();
        }
    }
    void shortCardsKeepHeaderTimeAndBodyVisible() {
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
    void quickPanelPlusOpensAndCancelsCreateBoardDialogWithoutPaste() {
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
    void quickPanelCreatesBoardFromChineseTitleAndPaletteWithoutPaste() {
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
    void quickPanelEditsCustomBoardTitleAndColorFromContextMenu() {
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
        QVERIFY(QMetaObject::invokeMethod(stackDialog,"close"));
        QTRY_VERIFY(!stackDialog->property("visible").toBool());
        QTRY_VERIFY(!contextMenu->property("visible").toBool());
        QCOMPARE(host.selectedBoard(),selectedBoardId);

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
        clickQuickItem(host.window(),editItem);

        auto *dialog=host.window()->findChild<QObject*>("createBoardDialog"); QVERIFY(dialog);
        QTRY_VERIFY(dialog->property("opened").toBool());
        QCOMPARE(dialog->property("editingBoardId").toString(),boardId);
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
        QTRY_VERIFY((editItem=host.window()->findChild<QQuickItem*>("editBoardMenuItem")) && editItem->isVisible());
        clickQuickItem(host.window(),editItem);
        QTRY_VERIFY(dialog->property("opened").toBool());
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
    void quickPanelArchivesAndRestoresCustomBoardWithoutMovingItems() {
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
    void quickPanelReordersCustomBoardsAndPreservesArchivedEntries() {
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
    void quickPanelAddsCardToActiveCustomBoard() {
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
    void checkedBoardCopiesPreserveIdentityPayloadAndOwnerBoundaries() {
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
    void quickPanelAddsSelectedSnapshotToCustomBoard() {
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
        QTRY_COMPARE(cards->property("count").toInt(), 3);
        cards->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QTRY_COMPARE(selected().size(), 3);
        QTRY_VERIFY((card = cards->property("currentItem").value<QQuickItem *>()));
        clickQuickItem(window, card, Qt::RightButton);
        QTRY_VERIFY(menu->property("opened").toBool());
        QVERIFY(!submenu->property("enabled").toBool());
        QVERIFY(!window->findChild<QQuickItem *>("addItemToBoardMenuItem:" + targetId));
        QVERIFY(QMetaObject::invokeMethod(menu, "close"));
        host.hidePanel();
    }
    void quickBatchBoardCopiesAggregateResultsAndIgnoreLateStatus() {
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
    void quickCardCanBeDraggedToActiveCustomBoard() {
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
    void quickPanelReordersCardsAndPersistsCustomBoardOrder() {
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
    void quickNarrowSearchFiltersRemainReadableAndKeyboardReachable() {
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
        QVERIFY(activateOption(QStringLiteral("period"), int(QuickPanelHost::Today)));
        QTRY_VERIFY(!popup->property("visible").toBool());
        QTRY_COMPARE(host.searchPeriod(), int(QuickPanelHost::Today));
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
        QCOMPARE(host.searchPeriod(), int(QuickPanelHost::Today));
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
        QTRY_COMPARE(host.searchPeriod(), int(QuickPanelHost::AnyTime));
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

    void toolbarControlsRemainReachableAtNarrowSizes() {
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
                    QTRY_VERIFY(!nav->property("moving").toBool());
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
    void toolbarContentStaysCenteredAndShowsFullBoardTitlesWhenSpaceAllows() {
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
    void toolbarSelectedBoardTitlesStayReadableInCompactSearchLayout() {
        ClipboardBoardSession history("P02f3-compact-history"),favorites("P02f3-compact-favorites");
        ClipboardApplication application({{"Clipboard",&history},{"Stared",&favorites}},&history,&favorites);
        QuickPanelHost host(&application); QString error;
        QVERIFY2(host.initialize(&error),qPrintable(error)); host.showPanel();
        QCoreApplication::processEvents();
        host.window()->resize(QSize(426,200));
        auto *toolbar=visualItem(host.window()->contentItem(),"panelToolbar"); QVERIFY(toolbar);
        QTRY_COMPARE(host.window()->width(),426);
        QTRY_COMPARE(toolbar->width(),390.0);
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
        QTRY_COMPARE(toolbar->width(),359.0);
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
        QTRY_VERIFY(toolbar->width()<220);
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
        }
        QVERIFY(host.window()->grabWindow().save(artifacts+"/p02f3-toolbar-compact-search.png"));
        host.hidePanel();
    }
    void toolbarOmitsShortcutFooterWhenNoStatusMessageExists() {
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
    void focusedSearchRoutesShiftEnterToPlainTextCommand() {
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
    }
    void quickSelectionRangesFollowStableDisplayedIdentities() {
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
        host.setSearchFilters(Text, {}, QuickPanelHost::AnyTime);
        QVERIFY(selected().isEmpty());
        cards->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
        QVERIFY(!selected().isEmpty());
        host.selectBoard("favorites");
        QVERIFY(selected().isEmpty());
        QVERIFY(identity("selectionAnchor").isEmpty() && identity("selectionLead").isEmpty());
        host.hidePanel();

        // Capture only the normal consumption request arguments at the QML boundary.
        ClipboardBoardSession commandHistory(category + "-commands"), commandFavorites(category + "-command-favorites");
        QVERIFY(commandHistory.appendLoaded(sample("shared", "first command")));
        QVERIFY(commandHistory.appendLoaded(sample("tail", "second command")));
        QVERIFY(commandFavorites.appendLoaded(sample("shared", "independent command")));
        ClipboardApplication commandApplication({{"history", &commandHistory}, {"favorites", &commandFavorites}},
                                                &commandHistory, &commandFavorites);
        QuickPanelHost commandHost(&commandApplication);
        commandHost.selectBoard("history");
        QQmlApplicationEngine engine;
        QQmlComponent component(&engine);
        component.setData(selectionCommandProbeSource(), QUrl());
        QScopedPointer<QObject> probe(component.create());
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
        auto *commandCards = visualItem(commandWindow->contentItem(), "clipList");
        QVERIFY(commandCards);
        QTRY_COMPARE(commandCards->property("count").toInt(), 2);
        commandCards->forceActiveFocus();
        QTest::keyClick(commandWindow, Qt::Key_A, Qt::ControlModifier);
        QTest::keyClick(commandWindow, Qt::Key_Return);
        QCOMPARE(probe->property("multiPasteCallCount").toInt(), 1);
        QCOMPARE(probe->property("lastMultiPasteIds").value<QJSValue>().toVariant().toStringList(),
                 QStringList({"shared", "tail"}));
        commandHost.setGlobalSearchEnabled(true);
        commandHost.setSearchFilters(Text, {}, QuickPanelHost::AnyTime);
        probe->setProperty("selectionSnapshot", commandHost.selectionEntries());
        probe->setProperty("globalSearchEnabled", true);
        probe->setProperty("searchFiltersActive", true);
        QTRY_COMPARE(commandCards->property("count").toInt(), 3);
        commandCards->forceActiveFocus();
        QTest::keyClick(commandWindow, Qt::Key_A, Qt::ControlModifier);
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
    void quickSelectionKeysRespectTextFocusImeAndPopupScope() {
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
    void quickEditKeysUseStableItemTargets() {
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
    void quickEditKeysRespectFocusImeAndSelection() {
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
        QQmlApplicationEngine engine;
        QQmlComponent component(&engine);
        component.setData(selectionCommandProbeSource(), QUrl());
        QScopedPointer<QObject> probe(component.create());
        QVERIFY2(probe, qPrintable(component.errorString()));
        probe->setProperty("itemModel", QVariant::fromValue<QObject *>(&filter));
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
    void quickItemMenuKeepsIconAndLabelColumns() {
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
            QVERIFY(QMetaObject::invokeMethod(submenu, "close"));
            edit->forceActiveFocus();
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
    void quickFloatingSurfacesFitWorkAreaAndCloseWithPanel() {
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
            QVERIFY(previewBody && previewBody->window() && previewBody->window() != window);
            QPointer<QQuickWindow> ownedPreviewWindow(previewBody->window());
            QTRY_VERIFY(host.availableWorkArea().adjusted(7, 7, -7, -7).contains(ownedPreviewWindow->geometry()));
            QVERIFY(ownedPreviewWindow->grabWindow().save(artifacts.filePath("p04z-preview-" + theme + ".png")));
            host.hidePanel();
            QTRY_VERIFY(!preview->property("visible").toBool());
            QTRY_VERIFY(!ownedPreviewWindow || !ownedPreviewWindow->isVisible());
            QVERIFY(host.expandedPreview().isEmpty());
        }
    }
    void quickSpaceOpensReadOnlyPreviewAndRestoresCardFocus() {
        ClipboardBoardSession history("P05c-preview-history");
        auto item = sample("preview", QString(600, 'x') + QStringLiteral("预览正文 <b>纯文本</b>"));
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
        QTRY_VERIFY(popup->property("visible").toBool());
        auto *body = popup->findChild<QQuickItem *>("expandedPreviewBody");
        QVERIFY(body);
        QCOMPARE(body->property("text").toString(), item.getNormalizedText());
        QVERIFY(body->property("readOnly").toBool());
        QTest::keyClick(body->window(), Qt::Key_Escape);
        QTRY_VERIFY(!popup->property("visible").toBool());
        QTRY_VERIFY(cards->hasActiveFocus());
        QVERIFY(host.expandedPreview().isEmpty());
        host.hidePanel();
    }
    void quickOriginalImagePreviewLoadsPixelsAndReleasesClosedRequests() {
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
    void quickOriginalImagePreviewZoomsAndPans() {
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
    void quickImagePreviewBlocksGesturesWhileOriginalLoads() {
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
    void quickOcrGeometryMapsUtf16AndValidatesSidecars() {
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
    void quickOcrCachedResultKeepsBoardIdentityAndCopyFailureVisible() {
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
    void quickOcrSidecarRefreshesActiveSearchAndRejectsStaleFingerprint() {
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
private slots:
    void quickContentSaveExportsOriginalsAndPreservesFailedTargets() {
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
    void persistedSearchPerformanceBaseline() {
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
    void persistedPanelPresentationBaseline() {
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
    void asyncKeywordCancellationKeepsOriginalCompletionAndQueuedBoundary() {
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

    void quickKeywordSearchCancelsObsoleteFileScans_data() {
        QTest::addColumn<int>("change");
        QTest::newRow("replace-query") << 0;
        QTest::newRow("clear-query") << 1;
        QTest::newRow("switch-scope") << 2;
        QTest::newRow("refresh-running-board") << 3;
        QTest::newRow("refresh-other-board") << 4;
        QTest::newRow("destroy-host") << 5;
    }

    void quickKeywordSearchCancelsObsoleteFileScans() {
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

    void quickSearchFindsFullMemoryAndPersistedMime() {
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
    void quickDragUsesOriginalBoardMimeInIsolatedProfile() {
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
    }
    void quickGlobalSearchKeepsDuplicateItemIdsScopedToTheirBoards() {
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
    void quickJumpToHistoryRequiresMatchingContentAndKeepsFailedSearch() {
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
        host.setSearchFilters(Text, {}, QuickPanelHost::LastSevenDays);
        host.setGlobalSearchEnabled(true);
        const auto originalOrder = history.itemNamesInOrder();

        QCOMPARE(host.showSearchResultInHistory(favoritesId, "same-id"), -1);
        QCOMPARE(host.selectedBoard(), favoritesId);
        QCOMPARE(host.filterText(), QStringLiteral("content"));
        QCOMPARE(host.searchType(), int(Text));
        QCOMPARE(host.searchPeriod(), int(QuickPanelHost::LastSevenDays));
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
    void quickLocatedResultKeepsIdentityAcrossDeferredChanges_data() {
        QTest::addColumn<QString>("change");
        for (const auto &change : {"board-insert", "history-insert", "reorder", "delete",
                                  "switch-board", "board-roundtrip", "query-roundtrip",
                                  "filters-roundtrip", "scope-roundtrip", "hide-roundtrip",
                                  "composition-roundtrip", "second-location", "failed-location",
                                  "toggle-selection", "select-all", "popup", "menu-board", "menu-history"})
            QTest::newRow(change) << QString::fromLatin1(change);
    }
    void quickLocatedResultKeepsIdentityAcrossDeferredChanges() {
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
        if (change.startsWith("menu-")) {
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
                    QTest::keyClick(window, Qt::Key_Down);
                    QCoreApplication::processEvents();
                    auto *focused = window->activeFocusItem();
                    qInfo() << "P06f history menu Down" << step + 1
                            << menu->property("currentIndex")
                            << (focused ? focused->objectName() : QString());
                }
            } else {
                QTRY_VERIFY(visibleSceneRect(action).width() > 1 && visibleSceneRect(action).height() > 1);
                action->forceActiveFocus(Qt::TabFocusReason);
            }
            QTRY_VERIFY(action->hasActiveFocus());
            QCOMPARE(window->activeFocusItem(), action);
            QVERIFY(menuContent->isAncestorOf(action));
            QTRY_VERIFY(visibleSceneRect(action).width() > 1 && visibleSceneRect(action).height() > 1);
            QCOMPARE(actionTriggered.count(), 0);
            QTest::keyClick(window, Qt::Key_Return);
            QTRY_COMPARE(actionTriggered.count(), 1);
            QTRY_VERIFY(!menu->property("visible").toBool());
            if (change == "menu-board") expectedBoard = favoritesId;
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
                    host.setSearchFilters(Text, {}, QuickPanelHost::AnyTime);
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
        QCOMPARE(cards->hasActiveFocus(), expectedCardFocus);
        if (expectedLead && expectedId == "shared") {
            QVERIFY(window->property("selectedItemIds").value<QJSValue>().toVariant().toList().isEmpty());
            QVERIFY(window->property("selectionAnchor").value<QJSValue>().toVariant().toMap().isEmpty());
        }
    }
    void quickPlainTextEditorRejectsStaleRevision_data() {
        QTest::addColumn<QString>("change");
        for (const auto *change : {"save-undo", "disk-body", "disk-current-noop", "model-body",
                                  "model-whitespace", "disk-whitespace", "disk-mime-formats",
                                  "stale-light-header", "metadata", "noop-keeps-other-undo",
                                  "legacy-api", "invalid-revision"})
            QTest::newRow(change) << QString::fromLatin1(change);
    }
    void quickPlainTextEditorRejectsStaleRevision() {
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
    void quickTextEditorPersistsTheSelectedBoardAndCompleteText() {
        ClipboardBoardSession history("P10a-history"), favorites("P10a-favorites");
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
    void quickTextEditUndoRestoresMimeAndKeepsLaterMetadata() {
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
    void quickLinkMenuPublishesDerivedTextAndKeepsSource() {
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
    void quickColorEditorKeepsSourceAlphaAndExactMimeUndo() {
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
    void quickImageTransformsKeepOriginalPixelsMetadataAndExactUndo() {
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
    void quickRichTextEditorPreservesMimeAndRejectsStaleRevision() {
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
    void quickSearchCombinesTypeSourceAndLocalCopyDate() {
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
        host.setSearchFilters(Text, "emeditor", QuickPanelHost::LastSevenDays);
        QCOMPARE(host.displayModel()->rowCount(), 2);
        QCOMPARE(host.resultItemId(0), QString("today"));
        QCOMPARE(host.resultItemId(1), QString("six-days"));
        host.setSearchFilters(Text, "EmEditor", QuickPanelHost::Today);
        QCOMPARE(host.displayModel()->rowCount(), 1);
        host.setSearch({});
        host.setGlobalSearchEnabled(true);
        QCOMPARE(host.displayModel()->rowCount(), 2);
        QCOMPARE(host.showSearchResultInBoard("favorites", "other-text"), 0);
        QVERIFY(!host.searchFiltersActive());
        QVERIFY(!host.hasSearchCriteria());
        QVERIFY(!host.globalSearchEnabled());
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
#include "ApplicationContracts.moc"
