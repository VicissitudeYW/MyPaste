// input: Shared Qt fixtures and helper functions for split application contracts.
// output: One internal-linkage helper set per contract translation unit.
// pos: Tests only; keep fixtures synthetic and profile-isolated.
// update: Keep tests/quick/README.md in sync with shared helper changes.
#pragma once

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
inline qreal expectedQuickPanelSurfaceInset() {
#ifdef Q_OS_WIN
    return 0.0;
#else
    return 8.0;
#endif
}

inline ClipboardItem sample(const QString &name,const QString &text) {
    QMimeData mime; mime.setText(text); mime.setData("application/x-p02", "original-mime");
    ClipboardItem item(QPixmap(),&mime); item.setName(name); return item;
}
inline QMap<QString,QByteArray> exactMimePayloads(ClipboardItem item) {
    QMap<QString,QByteArray> payloads;
    if(const auto *mime=item.getMimeData()) {
        for(const auto &format:mime->formats()) {
            payloads.insert(format,mime->data(format));
        }
    }
    return payloads;
}
inline bool writeKeywordCancellationItem(ClipboardBoardService *service, const QString &name,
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
inline bool writeLegacyPersistenceFixture(const QString &path,quint32 version,const QString &name,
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

inline QJsonObject retentionProbe(const QString &profile) {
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

inline QVariantList retentionStoredValues() {
    QSettings stored(RuntimeProfile::settingsFile(), QSettings::IniFormat);
    stored.setFallbacksEnabled(false);
    QVariantList result;
    for (const auto &key : retentionContractKeys) result.append(stored.value(key).toInt());
    return result;
}

inline QDialog *retentionDialog() {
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
inline QQuickItem *visualItem(QQuickItem *parent,const QString &name) {
    if(parent->objectName()==name) return parent;
    for(auto *child:parent->childItems()) if(auto *found=visualItem(child,name)) return found;
    return nullptr;
}
inline QRectF visibleSceneRect(QQuickItem *item) {
    // TextInput::boundingRect describes painted text (one pixel when empty),
    // not the control's hit area. Use actual item geometry for input/clipping.
    auto rect=item->mapRectToScene(QRectF(0,0,item->width(),item->height()));
    for(auto *parent=item->parentItem();parent;parent=parent->parentItem())
        if(parent->clip()) rect=rect.intersected(parent->mapRectToScene(QRectF(0,0,parent->width(),parent->height())));
    if(auto *window=item->window()) rect=rect.intersected(QRectF(QPointF(),window->size()));
    return item->isVisible() ? rect : QRectF();
}
inline void clickQuickItem(QQuickWindow *window,QQuickItem *item,Qt::MouseButton button=Qt::LeftButton) {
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
inline void restoreOffscreenPopupFocus(QQuickWindow *owner,const QPointer<QQuickWindow> &popup) {
    if(QGuiApplication::platformName()!=QStringLiteral("offscreen")) return;
    QCoreApplication::processEvents();
    if(popup && !popup->isVisible() && QGuiApplication::focusWindow()==popup && owner->isVisible())
        owner->requestActivate();
}
inline void wheelQuickItem(QQuickWindow *window,QQuickItem *item,const QPoint &angleDelta) {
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
inline QQuickItem *visualText(QQuickItem *parent,const QString &text) {
    if(parent->property("text").toString()==text && parent->property("textFormat").isValid()) return parent;
    for(auto *child:parent->childItems()) if(auto *found=visualText(child,text)) return found;
    return nullptr;
}
inline QObject *boardToolTip(QQuickItem *button) {
    for(auto *child:button->children())
        if(child->property("delay").isValid() && child->property("text").isValid()) return child;
    return nullptr;
}
inline QByteArray selectionCommandProbeSource() {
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
                property var itemModel
                property var archivedBoards: []
                property int multiPasteCallCount: 0
                property var lastMultiPasteIds: []
                property var lastMultiPasteEntries: []
                property var selectionSnapshot: []
                property bool searchFiltersActive: false
                property int pasteStackCount: 0
                property int motionDuration: 180
                property var clipboardPreferences: ({})
                function searchSourceOptions() { return [] }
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
