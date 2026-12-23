// input: Shared application/session commands, the search model and window events.
// output: Rounded Quick panel, retention window activation, reversible visibility and versioned drafts.
// pos: Quick host; never constructs MPasteWidget or duplicates paste recovery.
// update: Keep quick/README.md and qml/README.md in sync.
#include "QuickPanelHost.h"
#include "app/ClipboardBoardActionService.h"
#include <QScopedValueRollback>
#include "QuickPanelVisibilityPolicy.h"
#include "QuickPanelPresentation.h"
#include "QuickCardIcons.h"
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QGuiApplication>
#include <QQuickItem>
#include <QPainterPath>
#include <QRegion>
#include <QCursor>
#include <QScreen>
#include <QEvent>
#include <QTimer>
#include <QThread>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QActionGroup>
#include <QDialog>
#include <algorithm>
#include <QFontDatabase>
#include <QFontInfo>
#include <QMimeData>
#include <QColor>
#include <QStyleHints>
#include <QDir>
#include <QSet>
#include <QUuid>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <dwmapi.h>
#include <QAbstractNativeEventFilter>
#include <QPlatformSurfaceEvent>
#include "utils/WindowCaptureExclusion.h"
#include <functional>
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
#include <QAccessibilityHints>
#endif
#endif
#include "utils/MPasteSettings.h"
#include "utils/ClipboardExportService.h"
#include "utils/PlatformRelated.h"
#include "utils/RuntimeProfile.h"
#include "widget/WindowBlurHelper.h"

namespace {
QString resolvedMetadataPath(const QString &path) {
    if(!path.isEmpty()) return path;
    if(RuntimeProfile::isTest()) return QDir(RuntimeProfile::rootDir()).filePath(QStringLiteral("pinboards.json"));
    return QDir(QDir::homePath()).filePath(QStringLiteral(".MPaste/pinboards.json"));
}

QString canonicalBoardId(const QString &id) {
    return QUuid(id).toString(QUuid::WithoutBraces).toLower();
}

QVariantMap searchOption(const QString &label, const QVariant &value) {
    return {{QStringLiteral("label"), label}, {QStringLiteral("value"), value}};
}

bool quickTrayIntegrationEnabled() {
    if (RuntimeProfile::desktopIntegrationEnabled()) return true;
#ifdef MPASTE_BUILD_TESTS
    return RuntimeProfile::isTest() && !RuntimeProfile::systemClipboardEnabled()
        && qEnvironmentVariableIntValue("MPASTE_TEST_ENABLE_QUICK_TRAY") == 1;
#else
    return false;
#endif
}
}

#ifdef Q_OS_WIN
class QuickPanelAcrylicBackdrop final : private QAbstractNativeEventFilter {
public:
    explicit QuickPanelAcrylicBackdrop(std::function<void()> scheduleUpdate)
        : scheduleUpdate_(std::move(scheduleUpdate)) {
        qApp->installNativeEventFilter(this);
    }
    ~QuickPanelAcrylicBackdrop() override {
        qApp->removeNativeEventFilter(this);
        detach();
        if (ownsWindowClass_)
            UnregisterClassW(windowClassName(), GetModuleHandleW(nullptr));
    }

    void sync(HWND panel, bool dark, bool excludeFromCapture) {
        if (!IsWindow(panel)) {
            hide();
            return;
        }
        if (panel_ != panel) {
            detach();
            panel_ = panel;
            WindowBlurHelper::disableBlurBehindNativeHandle(reinterpret_cast<WId>(panel));
        }
        if (IsIconic(panel) || !ensureWindow() || !updateCaptureAffinity(excludeFromCapture)) {
            hide();
            return;
        }
        RECT bounds{};
        if (!GetWindowRect(panel, &bounds) || bounds.right <= bounds.left
            || bounds.bottom <= bounds.top || !copyPanelRegion(panel)) {
            hide();
            return;
        }
#ifdef MPASTE_BUILD_TESTS
        const bool noBackdrop = RuntimeProfile::isTest()
            && !RuntimeProfile::systemClipboardEnabled()
            && qEnvironmentVariableIntValue("MPASTE_TEST_QUICK_NO_BACKDROP") == 1;
        const bool useSystemBackdrop = RuntimeProfile::isTest()
            && !RuntimeProfile::systemClipboardEnabled()
            && qEnvironmentVariableIntValue("MPASTE_TEST_QUICK_SYSTEM_BACKDROP") == 1;
        if (noBackdrop) {
            // Keep the diagnostic HWND visible with the same region and z-order,
            // while disabling Accent on this fresh test-only window.
            WindowBlurHelper::disableBlurBehindNativeHandle(reinterpret_cast<WId>(hwnd_));
        } else if (useSystemBackdrop) {
            if (!enableSystemBackdropForTest()) {
                hide();
                return;
            }
        } else
#endif
        {
#ifdef MPASTE_BUILD_TESTS
            bool acrylicReconfigured = false;
#endif
            if (!accentReady_ || accentDark_ != dark) {
                accentReady_ = WindowBlurHelper::enableBlurBehindNativeHandle(
                    reinterpret_cast<WId>(hwnd_), dark);
                accentDark_ = dark;
#ifdef MPASTE_BUILD_TESTS
                acrylicReconfigured = accentReady_;
#endif
            }
            if (!accentReady_) {
                hide();
                return;
            }
#ifdef MPASTE_BUILD_TESTS
            if (acrylicReconfigured && RuntimeProfile::isTest()
                && !RuntimeProfile::systemClipboardEnabled()
                && qEnvironmentVariableIntValue(
                       "MPASTE_TEST_REAPPLY_QUICK_ACRYLIC_REGION") == 1
                && !copyPanelRegion(panel, true)) {
                hide();
                return;
            }
#endif
        }
        UINT flags = SWP_NOACTIVATE;
        const bool visible = IsWindowVisible(panel);
        if (visible != bool(IsWindowVisible(hwnd_)))
            flags |= visible ? SWP_SHOWWINDOW : SWP_HIDEWINDOW;
        RECT current{};
        if (GetWindowRect(hwnd_, &current) && EqualRect(&current, &bounds))
            flags |= SWP_NOMOVE | SWP_NOSIZE;
        if (GetWindow(panel, GW_HWNDNEXT) == hwnd_)
            flags |= SWP_NOZORDER;
        if (flags == (SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER)) return;
        if (!SetWindowPos(hwnd_, panel, bounds.left, bounds.top,
                          bounds.right - bounds.left, bounds.bottom - bounds.top, flags))
            hide();
    }

    void hide() {
        if (hwnd_ && IsWindowVisible(hwnd_)) ShowWindow(hwnd_, SW_HIDE);
    }

    void detach() {
        panel_ = nullptr;
        if (hwnd_) DestroyWindow(hwnd_);
        hwnd_ = nullptr;
        accentReady_ = false;
#ifdef MPASTE_BUILD_TESTS
        systemBackdropAttempted_ = false;
        systemBackdropReady_ = false;
#endif
    }

    quintptr nativeHandle() const { return reinterpret_cast<quintptr>(hwnd_); }

private:
    bool nativeEventFilter(const QByteArray &type, void *message, qintptr *) override {
        if (!panel_ || type != "windows_generic_MSG") return false;
        const auto *msg = static_cast<const MSG *>(message);
        if (msg->hwnd != panel_) return false;
        if (msg->message == WM_DPICHANGED) {
            // Read the new native region after the Windows QPA updates its DPI.
            scheduleUpdate_();
        } else if (msg->message == WM_WINDOWPOSCHANGED) {
            const auto *position = reinterpret_cast<const WINDOWPOS *>(msg->lParam);
            // A pure z-order change need not produce a Qt move or resize event.
            if (position && !(position->flags & SWP_NOZORDER)) scheduleUpdate_();
        }
        return false;
    }

    static const wchar_t *windowClassName() { return L"MyPasteQuickAcrylicBackdrop"; }

    static LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
        switch (message) {
        case WM_NCHITTEST: return HTTRANSPARENT;
        case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
        case WM_ERASEBKGND: return 1;
        case WM_DPICHANGED: return 0; // Only the Quick HWND chooses geometry.
        case WM_PAINT: {
            PAINTSTRUCT paint{};
            BeginPaint(hwnd, &paint);
            EndPaint(hwnd, &paint);
            return 0;
        }
        }
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

    bool ensureWindow() {
        if (hwnd_ && IsWindow(hwnd_)) return true;
        const HINSTANCE instance = GetModuleHandleW(nullptr);
        WNDCLASSEXW windowClass{};
        windowClass.cbSize = sizeof(windowClass);
        windowClass.lpfnWndProc = &QuickPanelAcrylicBackdrop::windowProc;
        windowClass.hInstance = instance;
        windowClass.lpszClassName = windowClassName();
        const ATOM atom = RegisterClassExW(&windowClass);
        if (atom) {
            ownsWindowClass_ = true;
        } else if (GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
            return false;
        } else {
            WNDCLASSEXW existing{};
            existing.cbSize = sizeof(existing);
            if (!GetClassInfoExW(instance, windowClassName(), &existing)
                || existing.lpfnWndProc != &QuickPanelAcrylicBackdrop::windowProc)
                return false;
        }
        hwnd_ = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
            windowClassName(), L"", WS_POPUP, 0, 0, 1, 1,
            nullptr, nullptr, instance, nullptr);
        accentReady_ = false;
#ifdef MPASTE_BUILD_TESTS
        systemBackdropAttempted_ = false;
        systemBackdropReady_ = false;
#endif
        captureExcluded_ = false;
        captureAffinityApplied_ = true;
        return hwnd_ != nullptr;
    }

    bool updateCaptureAffinity(bool excluded) {
        if (captureExcluded_ != excluded) {
            captureExcluded_ = excluded;
            captureAffinityApplied_ = WindowCaptureExclusion::applyToNativeWindow(
                reinterpret_cast<WId>(hwnd_), excluded);
        }
        return !excluded || captureAffinityApplied_;
    }

    bool copyPanelRegion(HWND panelHwnd, bool forceRefresh = false) {
        HRGN source = CreateRectRgn(0, 0, 0, 0);
        if (!source) return false;
        const int sourceType = GetWindowRgn(panelHwnd, source);
        if (sourceType == ERROR || sourceType == NULLREGION) {
            DeleteObject(source);
            return false;
        }
        HRGN current = CreateRectRgn(0, 0, 0, 0);
        if (!current) {
            DeleteObject(source);
            return false;
        }
        const int currentType = GetWindowRgn(hwnd_, current);
        const bool alreadyMatches = currentType != ERROR && EqualRgn(source, current);
        DeleteObject(current);
        if (alreadyMatches && !forceRefresh) {
            DeleteObject(source);
            return true;
        }
        if (!SetWindowRgn(hwnd_, source, TRUE)) {
            DeleteObject(source);
            return false;
        }
        // SetWindowRgn takes ownership of source on success.
        return true;
    }

#ifdef MPASTE_BUILD_TESTS
    bool enableSystemBackdropForTest() {
        if (systemBackdropAttempted_) return systemBackdropReady_;
        systemBackdropAttempted_ = true;
        WindowBlurHelper::disableBlurBehindNativeHandle(reinterpret_cast<WId>(hwnd_));
        // Windows 11 DWMWA_SYSTEMBACKDROP_TYPE / DWMSBT_TRANSIENTWINDOW.
        // Keep these private numeric values for SDKs whose dwmapi.h predates the API.
        const DWORD backdropType = 3;
        const HRESULT result = DwmSetWindowAttribute(hwnd_, 38, &backdropType,
                                                      sizeof(backdropType));
        systemBackdropReady_ = SUCCEEDED(result);
        if (!systemBackdropReady_)
            qWarning() << "Quick system Acrylic test setup failed, HRESULT="
                       << Qt::hex << static_cast<quint32>(result);
        return systemBackdropReady_;
    }
#endif

    std::function<void()> scheduleUpdate_;
    HWND hwnd_ = nullptr;
    HWND panel_ = nullptr;
    bool ownsWindowClass_ = false;
    bool accentReady_ = false;
    bool accentDark_ = false;
#ifdef MPASTE_BUILD_TESTS
    bool systemBackdropAttempted_ = false;
    bool systemBackdropReady_ = false;
#endif
    bool captureExcluded_ = false;
    bool captureAffinityApplied_ = true;
};
#endif

QuickPanelHost::QuickPanelHost(ClipboardApplication *application,QObject *parent,QString metadataPath)
    :QObject(parent),application_(application),images_(std::make_shared<ClipboardImageCache>()),
      expandedImages_(std::make_shared<ClipboardImageCache>(64 * 1024 * 1024)),
      ocrImages_(std::make_shared<ClipboardImageCache>(64 * 1024 * 1024)),
      metadataStore_(resolvedMetadataPath(metadataPath)),filter_(new QuickBoardSearchFilter(this)) {
    uiFontFamily_=QuickPanelPresentation::chooseQuickUiFontFamily(
        QFontDatabase::families(),QFontInfo(QGuiApplication::font()).family());
    const QStringList initialBoardIds=application->boardIds();
    QString restoreError;
    QList<QuickBoardMetadata> restored;
    metadataWritable_=metadataStore_.load(&restored,&restoreError);
    if(metadataWritable_) {
        for(const QuickBoardMetadata &metadata:restored) {
            if(conflictsWithBuiltinTitle(metadata.title)) {
                metadataWritable_=false;
                restoreError=tr("看板名称不能与内建看板重复：%1").arg(metadata.title);
                break;
            }
        }
    }
    if(metadataWritable_) {
        for(const QuickBoardMetadata &metadata:restored) {
            const QString boardId=canonicalBoardId(metadata.id);
            auto *session=application->board(boardId);
            if(!session) session=application->createBoardSession(boardId);
            if(!session) {
                restoreError=tr("无法恢复 Pinboard：%1").arg(metadata.title);
                continue;
            }
            session->setRetainAfterHistoryExpiry(true);
            customBoards_.append(metadata);
        }
    }
    QSet<QString> customIds;
    for(const QuickBoardMetadata &metadata:customBoards_) customIds.insert(canonicalBoardId(metadata.id));
    const auto appendBase=[this,&initialBoardIds,&customIds](const QString &id) {
        if(initialBoardIds.contains(id) && !customIds.contains(id) && !baseBoardIds_.contains(id)) baseBoardIds_.append(id);
    };
    appendBase(MPasteSettings::CLIPBOARD_CATEGORY_NAME);
    appendBase(MPasteSettings::STAR_CATEGORY_NAME);
    for(const QString &id:initialBoardIds) appendBase(id);
    for(const QString &id:boardIds()) registerBoardModel(id);
    const auto updateSearchBoards = [this] {
        const auto previous = searchBoards();
        filter_->setActiveBoards(boardIds());
        if (previous != searchBoards()) emit searchFiltersChanged();
    };
    connect(this, &QuickPanelHost::navigationBoardsChanged, this, updateSearchBoards);
    updateSearchBoards();
    connect(MPasteSettings::getInst(),&MPasteSettings::themeModeChanged,this,&QuickPanelHost::appearanceChanged);
    connect(QGuiApplication::styleHints(),&QStyleHints::colorSchemeChanged,this,&QuickPanelHost::appearanceChanged);
#ifdef Q_OS_WIN
    qApp->installEventFilter(this);
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    connect(QGuiApplication::styleHints()->accessibility(),
            &QAccessibilityHints::contrastPreferenceChanged, this, &QuickPanelHost::appearanceChanged);
#endif
#endif
    connect(this,&QuickPanelHost::appearanceChanged,this,[this] {
        schedulePanelMaskUpdate();
    });
#ifdef Q_OS_WIN
    connect(MPasteSettings::getInst(), &MPasteSettings::excludeFromCaptureChanged,
            this, &QuickPanelHost::updatePanelMask);
#endif
    connect(application,&ClipboardApplication::publicationFailed,this,[this] {
        setStatus(tr("剪贴板暂时不可用，请重试"));
    });
    connect(application, &ClipboardApplication::ocrPresentationChanged,
            this, &QuickPanelHost::applyOcrPresentation);
    connect(this, &QuickPanelHost::boardChanged, this, &QuickPanelHost::clearOcrResult);
    connect(application->pasteStack(),&PasteStackSession::countChanged,this,[this] {
        emit pasteStackChanged();
    });
    connect(application->pasteStack(),&PasteStackSession::canUndoChanged,this,[this] {
        emit pasteStackChanged();
    });
    connect(application, &ClipboardApplication::pasteStackCollectingChanged,
            this, &QuickPanelHost::pasteStackCollectingChanged);
    connect(application, &ClipboardApplication::captureCountdownChanged, this, &QuickPanelHost::captureStatusChanged);
    connect(application, &ClipboardApplication::historyOcrChanged, this, &QuickPanelHost::historyOcrChanged);
    const auto ids=application->boardIds();
    if(!ids.isEmpty()) selectBoard(ids.contains(MPasteSettings::CLIPBOARD_CATEGORY_NAME) ? MPasteSettings::CLIPBOARD_CATEGORY_NAME : ids.first());
    if(!restoreError.isEmpty()) setStatus(tr("无法加载 Pinboard 元数据：%1").arg(restoreError));
    if(!customBoards_.isEmpty()) emit navigationBoardsChanged();
}
QuickPanelHost::~QuickPanelHost() {
    invalidateLinkAction();
    clearOcrResult();
    if(application_) application_->cancelPublication();
    clearExpandedPreview();
    const auto previewThreads = findChildren<QThread *>(
        QStringLiteral("quickExpandedImageLoader"), Qt::FindDirectChildrenOnly);
    for (QThread *thread : previewThreads) {
        disconnect(thread, nullptr, this, nullptr);
        thread->requestInterruption();
        thread->wait();
    }
    if (historyRetentionDialog_) {
        auto *dialog = historyRetentionDialog_.data();
        dialog->setAttribute(Qt::WA_DeleteOnClose, false);
        dialog->close();
        delete dialog;
    }
#ifdef Q_OS_WIN
    acrylicBackdrop_.reset();
#endif
    engine_.reset();
}
#ifdef MPASTE_BUILD_TESTS
quintptr QuickPanelHost::acrylicBackdropWindowForTesting() const {
#ifdef Q_OS_WIN
    return acrylicBackdrop_ ? acrylicBackdrop_->nativeHandle() : 0;
#else
    return 0;
#endif
}
#endif
QSortFilterProxyModel *QuickPanelHost::displayModel() const { return filter_; }
QStringList QuickPanelHost::boardIds() const {
    QStringList ids=baseBoardIds_;
    for(const QuickBoardMetadata &metadata:customBoards_) {
        const QString id=canonicalBoardId(metadata.id);
        if(!metadata.archived && application_ && application_->board(id) && !ids.contains(id)) ids.append(id);
    }
    return ids;
}
QVariantList QuickPanelHost::navigationBoards() const {
    QVariantList boards;
    for(const QString &id:baseBoardIds_) {
        QString title=id,kind=QStringLiteral("board"),color=QStringLiteral("#8c8c98");
        if(id==MPasteSettings::CLIPBOARD_CATEGORY_NAME) {
            title=tr("剪贴板"); kind=QStringLiteral("history"); color=MPasteSettings::CLIPBOARD_CATEGORY_COLOR;
        } else if(id==MPasteSettings::STAR_CATEGORY_NAME) {
            title=tr("收藏"); kind=QStringLiteral("favorites"); color=MPasteSettings::STAR_CATEGORY_COLOR;
        }
        boards.append(QVariantMap{{"boardId",id},{"title",title},{"kind",kind},{"color",color}});
    }
    for(const QuickBoardMetadata &metadata:customBoards_) {
        const QString id=canonicalBoardId(metadata.id);
        if(!metadata.archived && application_ && application_->board(id))
            boards.append(QVariantMap{{"boardId",id},{"title",metadata.title},
                {"kind",QStringLiteral("board")},{"color",metadata.color}});
    }
    return boards;
}
QVariantList QuickPanelHost::archivedBoards() const {
    QVariantList boards;
    for(const QuickBoardMetadata &metadata:customBoards_) {
        const QString id=canonicalBoardId(metadata.id);
        if(metadata.archived && application_ && application_->board(id))
            boards.append(QVariantMap{{"boardId",id},{"title",metadata.title},{"color",metadata.color}});
    }
    return boards;
}
bool QuickPanelHost::conflictsWithBuiltinTitle(const QString &title) const {
    const QString foldedTitle=title.toCaseFolded();
    return foldedTitle==tr("剪贴板").toCaseFolded() || foldedTitle==tr("收藏").toCaseFolded();
}
void QuickPanelHost::registerBoardModel(const QString &id) {
    if(models_.contains(id) || !application_) return;
    auto *board=application_->board(id);
    if(!board) return;
    auto *model = new ClipboardQuickModel(board, this, images_);
    models_.insert(id, model);
    connect(board, &ClipboardBoardSession::itemEditUndoChanged,
            this, &QuickPanelHost::itemEditUndoChanged);
    connect(board, &ClipboardBoardSession::imageTransformBusyChanged,
            this, &QuickPanelHost::itemImageTransformStateChanged);
    connect(board, &ClipboardBoardSession::itemImageTransformFinished, this,
            [this, id, board](const QString &, bool success, const QString &error) {
        if (!application_ || application_->board(id) != board) return;
        if (success) setStatus(tr("图片处理完成"), StatusTone::Success);
        else setStatus(error.isEmpty() ? tr("图片处理失败，请重试") : error);
        emit itemImageTransformStateChanged();
    });
    filter_->watchBoard(id, board, model);
    auto *service=board->service();
    const auto updateLoading=[this,id,service] {
        const bool value=!service->isIndexReady() || service->pendingCount()>0 || service->deferredLoadActive();
        if(loadingBoards_.value(id,false)!=value) { loadingBoards_[id]=value; if(id==selectedBoard_) emit loadingChanged(); }
    };
    connect(service,&ClipboardBoardService::pendingCountChanged,this,updateLoading);
    connect(service,&ClipboardBoardService::indexReady,this,updateLoading);
    connect(service,&ClipboardBoardService::deferredLoadCompleted,this,[this,id] {
        applyStoredBoardItemOrder(id);
        loadingBoards_[id]=false; if(id==selectedBoard_) emit loadingChanged();
    });
    applyStoredBoardItemOrder(id);
}
bool QuickPanelHost::createBoard(const QString &title,const QString &color) {
    if(!metadataWritable_) {
        setStatus(tr("Pinboard 元数据无法读取，未保存新看板"));
        return false;
    }
    if(conflictsWithBuiltinTitle(title)) {
        setStatus(tr("看板名称不能与内建看板重复"));
        return false;
    }
    QString id;
    do id=QUuid::createUuid().toString(QUuid::WithoutBraces).toLower();
    while(application_ && application_->board(id));
    QList<QuickBoardMetadata> next=customBoards_;
    next.append({id,title,color});
    QString error;
    if(!metadataStore_.save(next,&error)) {
        setStatus(tr("无法保存 Pinboard：%1").arg(error));
        return false;
    }
    auto *session=application_ ? application_->createBoardSession(id) : nullptr;
    if(!session) {
        setStatus(tr("Pinboard 已保存，但无法注册新看板"));
        return false;
    }
    session->setRetainAfterHistoryExpiry(true);
    customBoards_=next;
    registerBoardModel(id);
    session->loadFromSaveDirDeferred();
    emit navigationBoardsChanged();
    selectBoard(id);
    return true;
}
bool QuickPanelHost::updateBoardMetadata(const QString &boardId,const QString &title,const QString &color) {
    if(!metadataWritable_) {
        setStatus(tr("Pinboard 元数据无法读取，未保存看板修改"));
        return false;
    }
    const QUuid uuid(boardId);
    if(uuid.isNull() || boardId!=uuid.toString(QUuid::WithoutBraces).toLower()) {
        setStatus(tr("无法编辑此看板"));
        return false;
    }
    const QString id=uuid.toString(QUuid::WithoutBraces).toLower();
    int boardIndex=-1;
    for(int i=0;i<customBoards_.size();++i) {
        if(canonicalBoardId(customBoards_.at(i).id)==id) {
            boardIndex=i;
            break;
        }
    }
    if(boardIndex<0) {
        setStatus(tr("无法编辑此看板"));
        return false;
    }
    if(conflictsWithBuiltinTitle(title)) {
        setStatus(tr("看板名称不能与内建看板重复"));
        return false;
    }

    QList<QuickBoardMetadata> updated=customBoards_;
    updated[boardIndex].title=title;
    updated[boardIndex].color=color;
    QString error;
    if(!metadataStore_.save(updated,&error)) {
        setStatus(tr("无法保存 Pinboard 修改：%1").arg(error));
        return false;
    }
    customBoards_=updated;
    setStatus({});
    emit navigationBoardsChanged();
    return true;
}
bool QuickPanelHost::archiveBoard(const QString &boardId) {
    const QUuid uuid(boardId);
    const QString id=uuid.toString(QUuid::WithoutBraces).toLower();
    if(uuid.isNull() || boardId!=id || !metadataWritable_) {
        setStatus(metadataWritable_ ? tr("无法归档此看板") : tr("Pinboard 元数据无法读取，未归档看板"));
        return false;
    }
    int boardIndex=-1;
    for(int i=0;i<customBoards_.size();++i) {
        if(canonicalBoardId(customBoards_.at(i).id)==id) { boardIndex=i; break; }
    }
    if(boardIndex<0 || customBoards_.at(boardIndex).archived
        || !application_ || !application_->board(id)) {
        setStatus(tr("无法归档此看板"));
        return false;
    }

    QList<QuickBoardMetadata> updated=customBoards_;
    updated[boardIndex].archived=true;
    QString error;
    if(!metadataStore_.save(updated,&error)) {
        setStatus(tr("无法归档看板：%1").arg(error));
        return false;
    }
    customBoards_=updated;
    if(selectedBoard_==id) {
        const QString clipboardId=MPasteSettings::CLIPBOARD_CATEGORY_NAME;
        const QString fallback=baseBoardIds_.contains(clipboardId) ? clipboardId
            : (baseBoardIds_.isEmpty() ? QString() : baseBoardIds_.first());
        if(!fallback.isEmpty()) selectBoard(fallback);
    }
    setStatus({});
    emit navigationBoardsChanged();
    return true;
}
bool QuickPanelHost::restoreBoard(const QString &boardId) {
    const QUuid uuid(boardId);
    const QString id=uuid.toString(QUuid::WithoutBraces).toLower();
    if(uuid.isNull() || boardId!=id || !metadataWritable_) {
        setStatus(metadataWritable_ ? tr("无法恢复此看板") : tr("Pinboard 元数据无法读取，未恢复看板"));
        return false;
    }
    int boardIndex=-1;
    for(int i=0;i<customBoards_.size();++i) {
        if(canonicalBoardId(customBoards_.at(i).id)==id) { boardIndex=i; break; }
    }
    if(boardIndex<0 || !customBoards_.at(boardIndex).archived
        || !application_ || !application_->board(id)) {
        setStatus(tr("无法恢复此看板"));
        return false;
    }

    QList<QuickBoardMetadata> updated=customBoards_;
    updated[boardIndex].archived=false;
    QString error;
    if(!metadataStore_.save(updated,&error)) {
        setStatus(tr("无法恢复看板：%1").arg(error));
        return false;
    }
    customBoards_=updated;
    registerBoardModel(id);
    setStatus({});
    emit navigationBoardsChanged();
    return true;
}
bool QuickPanelHost::boardMoveIndices(const QString &boardId,int direction,int *boardIndex,int *neighborIndex) const {
    const QUuid uuid(boardId);
    const QString id=uuid.toString(QUuid::WithoutBraces).toLower();
    if(uuid.isNull() || boardId!=id || (direction!=-1 && direction!=1)
        || !metadataWritable_ || !application_ || !application_->board(id)) return false;

    int target=-1;
    for(int i=0;i<customBoards_.size();++i) {
        if(canonicalBoardId(customBoards_.at(i).id)==id && !customBoards_.at(i).archived) {
            target=i;
            break;
        }
    }
    if(target<0) return false;

    int neighbor=-1;
    for(int i=target+direction;i>=0 && i<customBoards_.size();i+=direction) {
        if(!customBoards_.at(i).archived) {
            neighbor=i;
            break;
        }
    }
    if(neighbor<0) return false;
    if(boardIndex) *boardIndex=target;
    if(neighborIndex) *neighborIndex=neighbor;
    return true;
}
bool QuickPanelHost::canMoveBoard(const QString &boardId,int direction) const {
    return boardMoveIndices(boardId,direction,nullptr,nullptr);
}
bool QuickPanelHost::moveBoard(const QString &boardId,int direction) {
    int boardIndex=-1,neighborIndex=-1;
    if(!boardMoveIndices(boardId,direction,&boardIndex,&neighborIndex)) return false;

    QList<QuickBoardMetadata> updated=customBoards_;
    updated.swapItemsAt(boardIndex,neighborIndex);
    QString error;
    if(!metadataStore_.save(updated,&error)) {
        setStatus(tr("无法保存看板顺序：%1").arg(error));
        return false;
    }
    customBoards_=updated;
    setStatus({});
    emit navigationBoardsChanged();
    return true;
}
void QuickPanelHost::applyStoredBoardItemOrder(const QString &boardId) {
    const auto metadata=std::find_if(customBoards_.cbegin(),customBoards_.cend(),[&](const auto &board) {
        return canonicalBoardId(board.id)==boardId;
    });
    auto *session=application_ ? application_->board(boardId) : nullptr;
    if(metadata!=customBoards_.cend() && session) session->applyItemOrder(metadata->itemOrder);
}
bool QuickPanelHost::moveItemWithinBoard(const QString &boardId,const QString &itemId,
        const QString &targetItemId,bool before) {
    const QUuid uuid(boardId);
    const QString id=uuid.toString(QUuid::WithoutBraces).toLower();
    if(uuid.isNull() || boardId!=id || itemId.isEmpty() || targetItemId.isEmpty()
        || itemId==targetItemId || !metadataWritable_ || !application_) return false;

    int boardIndex=-1;
    for(int i=0;i<customBoards_.size();++i) {
        if(canonicalBoardId(customBoards_.at(i).id)==id && !customBoards_.at(i).archived) {
            boardIndex=i;
            break;
        }
    }
    auto *session=application_->board(id);
    if(boardIndex<0 || selectedBoard_!=id || !session || session->service()->deferredLoadActive())
        return false;

    QStringList nextOrder=session->itemNamesInOrder();
    const int sourceIndex=nextOrder.indexOf(itemId);
    const int targetIndex=nextOrder.indexOf(targetItemId);
    if(sourceIndex<0 || targetIndex<0) return false;

    nextOrder.removeAt(sourceIndex);
    int insertionIndex=nextOrder.indexOf(targetItemId);
    if(insertionIndex<0) return false;
    if(!before) ++insertionIndex;
    nextOrder.insert(insertionIndex,itemId);
    if(nextOrder==session->itemNamesInOrder()) return true;

    QList<QuickBoardMetadata> updated=customBoards_;
    updated[boardIndex].itemOrder=nextOrder;
    QString error;
    if(!metadataStore_.save(updated,&error)) {
        setStatus(tr("无法保存看板条目顺序：%1").arg(error));
        return false;
    }

    customBoards_=updated;
    session->applyItemOrder(nextOrder);
    setStatus({});
    return true;
}
ClipboardBoardSession *QuickPanelHost::activeBoard(const QString &boardId) const {
    return application_ && boardIds().contains(boardId) ? application_->board(boardId) : nullptr;
}

QVariantMap QuickPanelHost::clearClipboardHistory() {
    auto *history = activeBoard(MPasteSettings::CLIPBOARD_CATEGORY_NAME);
    auto *favorites = activeBoard(MPasteSettings::STAR_CATEGORY_NAME);
    auto refused = [this](const QString &reason) {
        setStatus(reason);
        return QVariantMap{{QStringLiteral("ok"), false}, {QStringLiteral("removed"), 0},
                           {QStringLiteral("failed"), 0}, {QStringLiteral("error"), reason}};
    };
    const auto ready = [this](ClipboardBoardSession *board) {
        if (!board || loadingBoards_.value(board->getCategory(), false)) return false;
        auto *service = board->service();
        return service->isIndexReady() && !service->deferredLoadActive() && !service->hasPendingItems()
            && service->indexedItemsMeta().size() == board->model()->rowCount();
    };
    if (!ready(history) || !ready(favorites))
        return refused(tr("历史或收藏尚未加载完成，未清除任何内容"));

    QSet<QByteArray> favoriteFingerprints;
    for (const auto &entry : favorites->service()->indexedItemsMeta()) {
        if (entry.fingerprint.isEmpty()) return refused(tr("无法确认收藏状态，未清除任何内容"));
        favoriteFingerprints.insert(entry.fingerprint);
    }
    QList<ClipboardItem> candidates;
    for (int row = 0; row < history->model()->rowCount(); ++row) {
        const auto item = history->model()->itemAt(row);
        if (item.isPinned() || history->model()->isFavorite(row) || favoriteFingerprints.contains(item.fingerprint())) continue;
        if (history->service()->isItemSavePending(item.getName()))
            return refused(tr("历史仍在保存，未清除任何内容"));
        candidates.append(item);
    }
    QString error;
    const int removed = ClipboardBoardActionService::removeItems(
        history->service(), history->model(), candidates, nullptr, &error);
    const int failed = candidates.size() - removed;
    const QString result = failed == 0
        ? tr("已清除 %1 条历史记录").arg(removed)
        : tr("已清除 %1 条，%2 条失败：%3").arg(removed).arg(failed).arg(error);
    setStatus(result, failed == 0 ? StatusTone::Success : StatusTone::Error);
    return {{QStringLiteral("ok"), failed == 0}, {QStringLiteral("removed"), removed},
            {QStringLiteral("failed"), failed}, {QStringLiteral("error"), error}};
}

QVariantMap QuickPanelHost::itemEditorData(const QString &boardId, const QString &itemId) {
    const auto *board = activeBoard(boardId);
    const auto details = board ? board->itemEditDetails(itemId) : QVariantMap{};
    setStatus(details.isEmpty() ? tr("条目已不可用") : details.value("error").toString());
    return details;
}

QString QuickPanelHost::createTextItem(const QString &boardId, const QString &text) {
    auto *board = activeBoard(boardId);
    QString error;
    const QString id = board ? board->createTextItem(text, {}, &error) : QString{};
    setStatus(board ? error : tr("看板已不可用"));
    return id;
}

bool QuickPanelHost::renameItem(const QString &boardId, const QString &itemId, const QString &title) {
    auto *board = activeBoard(boardId);
    QString error;
    const bool saved = board && board->renameItem(itemId, title, &error);
    setStatus(board ? error : tr("看板已不可用"));
    return saved;
}

bool QuickPanelHost::editItemText(const QString &boardId, const QString &itemId, const QString &text) {
    auto *board = activeBoard(boardId);
    QString error;
    const bool saved = board && board->updateItemText(itemId, text, &error);
    setStatus(board ? error : tr("看板已不可用"));
    return saved;
}

bool QuickPanelHost::editItemText(const QString &boardId, const QString &itemId,
                                const QString &text, const QString &expectedRevision) {
    const QByteArray revisionHex = expectedRevision.toLatin1();
    const QByteArray revision = QByteArray::fromHex(revisionHex);
    if (revision.size() != 32 || revision.toHex() != revisionHex.toLower()) {
        setStatus(tr("编辑内容版本无效，请重新打开编辑器"));
        return false;
    }
    auto *board = activeBoard(boardId);
    QString error;
    const bool saved = board && board->updateItemText(itemId, text, revision, &error);
    setStatus(board ? error : tr("看板已不可用"));
    return saved;
}

bool QuickPanelHost::canUndoBoardItemEdit(const QString &boardId, const QString &itemId) const {
    const auto *board = activeBoard(boardId);
    return board && board->canUndoItemEdit(itemId);
}

bool QuickPanelHost::editItemRichText(const QString &boardId, const QString &itemId,
                                    const QString &html, const QString &expectedRevision) {
    const QByteArray revisionHex = expectedRevision.toLatin1();
    const QByteArray revision = QByteArray::fromHex(revisionHex);
    if (revision.size() != 32 || revision.toHex() != revisionHex.toLower()) {
        setStatus(tr("编辑内容版本无效，请重新打开编辑器"));
        return false;
    }
    auto *board = activeBoard(boardId);
    QString error;
    const bool saved = board && board->updateItemRichText(itemId, html, revision, &error);
    setStatus(board ? error : tr("看板已不可用"));
    return saved;
}

bool QuickPanelHost::undoBoardItemEdit(const QString &boardId, const QString &itemId) {
    auto *board = activeBoard(boardId);
    const auto *item = board ? board->model()->itemPtrAt(board->model()->rowForName(itemId)) : nullptr;
    const ContentType contentType = item ? item->getContentType() : All;
    QString error;
    const bool restored = board && board->undoItemEdit(itemId, &error);
    if (restored) {
        if (contentType == Image) setStatus(tr("已撤销图片编辑"), StatusTone::Success);
        else if (contentType == Color) setStatus(tr("已撤销颜色编辑"), StatusTone::Success);
        else setStatus(tr("已撤销正文编辑"), StatusTone::Success);
    } else setStatus(board ? error : tr("看板已不可用"));
    return restored;
}

bool QuickPanelHost::addItemToBoard(const QString &sourceBoardId,const QString &itemId,const QString &targetBoardId) {
    if(!application_ || !metadataWritable_ || sourceBoardId.isEmpty() || itemId.isEmpty()
        || sourceBoardId==targetBoardId) {
        setStatus(tr("无法将条目加入此看板"));
        return false;
    }

    auto *sourceSession=application_->board(sourceBoardId);
    if(!sourceSession) {
        setStatus(tr("无法将条目加入此看板"));
        return false;
    }
    ClipboardItem item=sourceSession->resolve(itemId);
    if(item.getName().isEmpty()) {
        setStatus(tr("无法将条目加入此看板"));
        return false;
    }

    const QUuid targetUuid(targetBoardId);
    const QString canonicalTargetId=targetUuid.toString(QUuid::WithoutBraces).toLower();
    if(targetUuid.isNull() || targetBoardId!=canonicalTargetId) {
        setStatus(tr("无法将条目加入此看板"));
        return false;
    }

    const auto targetMetadata=std::find_if(customBoards_.cbegin(),customBoards_.cend(),[&](const auto &metadata) {
        return canonicalBoardId(metadata.id)==targetBoardId && !metadata.archived;
    });
    if(targetMetadata==customBoards_.cend()) {
        setStatus(tr("无法将条目加入此看板"));
        return false;
    }

    auto *targetSession=application_->board(targetBoardId);
    if(!targetSession) {
        setStatus(tr("无法将条目加入此看板"));
        return false;
    }
    if (!targetSession->service()->isIndexReady()) {
        setStatus(tr("看板仍在载入，请稍后重试"));
        return false;
    }

    const QMimeData *mimeData=item.getMimeData();
    if(!mimeData || mimeData->formats().isEmpty()) {
        setStatus(tr("无法将条目加入此看板"));
        return false;
    }

    const QString targetTitle = targetMetadata->title;
    setStatus(tr("正在加入「%1」").arg(targetTitle), StatusTone::Info);
    const quint64 statusGeneration = statusGeneration_;
    QPointer<QuickPanelHost> guard(this);
    QPointer<ClipboardBoardSession> targetGuard(targetSession);
    QString error;
    const auto result = targetSession->copyItemAsync(item,
        [guard, targetGuard, targetBoardId, targetTitle, statusGeneration](bool success, const QString &error) {
            if (!guard || !targetGuard || !guard->application_
                || guard->application_->board(targetBoardId) != targetGuard.data()
                || guard->statusGeneration_ != statusGeneration) return;
            if (success) guard->setStatus(tr("已加入「%1」").arg(targetTitle), StatusTone::Success);
            else guard->setStatus(error.isEmpty() ? tr("无法将条目加入此看板，请重试") : error);
        }, &error);
    if (result == ClipboardBoardSession::ItemCopyResult::AlreadyPresent) {
        setStatus(tr("此看板已包含该条目"), StatusTone::Info);
        return true;
    }
    if (result == ClipboardBoardSession::ItemCopyResult::Pending) {
        setStatus(tr("此条目正在加入，请稍后重试"), StatusTone::Info);
        return true;
    }
    if (result == ClipboardBoardSession::ItemCopyResult::Rejected) {
        setStatus(error.isEmpty() ? tr("无法将条目加入此看板，请重试") : error);
        return false;
    }
    return true;
}
int QuickPanelHost::addItemsToBoard(const QVariantList &entries,const QString &targetBoardId) {
    const QUuid targetUuid(targetBoardId);
    const QString canonicalTargetId=targetUuid.toString(QUuid::WithoutBraces).toLower();
    if(!application_ || !metadataWritable_ || targetUuid.isNull() || targetBoardId!=canonicalTargetId) {
        setStatus(tr("无法将条目加入此看板"));
        return 0;
    }
    const auto targetMetadata=std::find_if(customBoards_.cbegin(),customBoards_.cend(),[&](const auto &metadata) {
        return canonicalBoardId(metadata.id)==targetBoardId && !metadata.archived;
    });
    auto *targetSession=application_->board(targetBoardId);
    if(targetMetadata==customBoards_.cend() || !targetSession) {
        setStatus(tr("无法将条目加入此看板"));
        return 0;
    }
    if(!targetSession->service()->isIndexReady()) {
        setStatus(tr("看板仍在载入，请稍后重试"));
        return 0;
    }

    QList<QPair<QString,QString>> snapshot;
    QSet<QPair<QString,QString>> seen;
    for(const auto &entry:entries) {
        const auto fields=entry.toMap();
        const QPair<QString,QString> identity(fields.value(QStringLiteral("boardId")).toString(),
                                            fields.value(QStringLiteral("itemId")).toString());
        if(seen.contains(identity)) continue;
        seen.insert(identity);
        snapshot.append(identity);
    }

    struct Batch {
        int started=0;
        int added=0;
        int skipped=0;
        int failed=0;
        int remaining=0;
        bool dispatching=true;
        bool finished=false;
    };
    const auto batch=std::make_shared<Batch>();
    const QString targetTitle=targetMetadata->title;
    const QPointer<QuickPanelHost> guard(this);
    const QPointer<ClipboardBoardSession> targetGuard(targetSession);
    const quint64 statusGeneration=statusGeneration_+1;
    const auto finish=[batch,guard,targetGuard,targetBoardId,targetTitle,statusGeneration] {
        if(batch->dispatching || batch->remaining!=0 || batch->finished) return;
        batch->finished=true;
        if(!guard || !targetGuard || !guard->application_
            || guard->application_->board(targetBoardId)!=targetGuard.data()
            || guard->statusGeneration_!=statusGeneration) return;
        const auto tone=batch->failed>0 ? StatusTone::Error
            : (batch->added>0 ? StatusTone::Success : StatusTone::Info);
        guard->setStatus(tr("已加入 %1 项到「%2」，跳过 %3 项，失败 %4 项")
            .arg(QString::number(batch->added),targetTitle,
                 QString::number(batch->skipped),QString::number(batch->failed)),tone);
    };
    setStatus(tr("正在将所选条目加入「%1」").arg(targetTitle),StatusTone::Info);

    for(const auto &[boardId,itemId]:snapshot) {
        auto *sourceSession=guard ? guard->activeBoard(boardId) : nullptr;
        ClipboardItem item=sourceSession ? sourceSession->resolve(itemId) : ClipboardItem{};
        const auto contentType=item.getContentType();
        if(itemId.isEmpty() || item.getName().isEmpty()
            || (contentType!=Text && contentType!=Link && contentType!=RichText && contentType!=File)) {
            ++batch->failed;
            continue;
        }
        if(boardId==targetBoardId) {
            ++batch->skipped;
            continue;
        }

        const QMimeData *mimeData=item.getMimeData();
        const auto loadedContentType=item.getContentType();
        if(!mimeData || mimeData->formats().isEmpty()
            || (loadedContentType!=Text && loadedContentType!=Link
                && loadedContentType!=RichText && loadedContentType!=File)
            || !guard || !targetGuard || !guard->application_
            || guard->application_->board(targetBoardId)!=targetGuard.data()) {
            ++batch->failed;
            continue;
        }

        // Reserve before dispatch so an immediate completion cannot finish the batch early.
        ++batch->remaining;
        const auto result=targetGuard->copyItemAsync(item,[batch,finish](bool success,const QString &) {
            if(success) ++batch->added;
            else ++batch->failed;
            --batch->remaining;
            finish();
        });
        if(result==ClipboardBoardSession::ItemCopyResult::Started) {
            ++batch->started;
        } else {
            --batch->remaining;
            if(result==ClipboardBoardSession::ItemCopyResult::AlreadyPresent
                || result==ClipboardBoardSession::ItemCopyResult::Pending) ++batch->skipped;
            else ++batch->failed;
        }
    }
    batch->dispatching=false;
    finish();
    return batch->started;
}
bool QuickPanelHost::dark() const { return MPasteSettings::getInst()->isDarkTheme(); }
QVariantMap QuickPanelHost::contrastPalette() const {
#ifdef Q_OS_WIN
    HIGHCONTRASTW contrast{};
    contrast.cbSize = sizeof(contrast);
    if (!SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0)
        || !(contrast.dwFlags & HCF_HIGHCONTRASTON)) return {};

    const COLORREF window = GetSysColor(COLOR_WINDOW);
    const COLORREF windowText = GetSysColor(COLOR_WINDOWTEXT);
    const COLORREF highlight = GetSysColor(COLOR_HIGHLIGHT);
    const COLORREF highlightedText = GetSysColor(COLOR_HIGHLIGHTTEXT);
    return {
        {QStringLiteral("active"), true},
        {QStringLiteral("window"), QColor(GetRValue(window), GetGValue(window), GetBValue(window))},
        {QStringLiteral("windowText"), QColor(GetRValue(windowText), GetGValue(windowText), GetBValue(windowText))},
        {QStringLiteral("highlight"), QColor(GetRValue(highlight), GetGValue(highlight), GetBValue(highlight))},
        {QStringLiteral("highlightedText"), QColor(GetRValue(highlightedText), GetGValue(highlightedText), GetBValue(highlightedText))}
    };
#else
    return {};
#endif
}
bool QuickPanelHost::autoPasteEnabled() const { return MPasteSettings::getInst()->isAutoPaste(); }
bool QuickPanelHost::animationsEnabled() const {
    return panelAnimationStyle()!=MPasteSettings::PanelAnimationOff && systemMotionEnabled();
}
bool QuickPanelHost::systemMotionEnabled() const {
#ifdef Q_OS_WIN
    BOOL enabled=TRUE;
    if(SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&enabled,0)) return enabled;
#endif
    return true;
}
int QuickPanelHost::panelAnimationStyle() const {
    return static_cast<int>(MPasteSettings::getInst()->panelAnimationStyle());
}
void QuickPanelHost::setPanelAnimationStyle(int style) {
    if (!setPanelMotion(style, motionDuration(), interactionMotion()))
        setStatus(tr("Could not save animation settings."));
}
int QuickPanelHost::motionDuration() const {
    return MPasteSettings::getInst()->panelAnimationDuration();
}
bool QuickPanelHost::interactionMotion() const {
    return MPasteSettings::getInst()->panelInteractionMotion();
}
bool QuickPanelHost::setPanelMotion(int style, int duration, bool interactions) {
    if (style < MPasteSettings::PanelAnimationOff || style > MPasteSettings::PanelAnimationScale) return false;
    if (!MPasteSettings::getInst()->setPanelMotion(
            static_cast<MPasteSettings::PanelAnimationStyle>(style), duration, interactions)) return false;
    emit motionPreferencesChanged();
    return true;
}
void QuickPanelHost::setStatus(const QString &status, StatusTone tone) {
    ++statusGeneration_;
    if (status.isEmpty()) tone = StatusTone::Info;
    if (status_ == status && statusTone_ == tone) return;
    status_ = status;
    statusTone_ = tone;
    emit statusChanged();
}
void QuickPanelHost::setPresentationVisible(bool visible) {
    if(presentationVisible_==visible) return;
    presentationVisible_=visible;
    if(!visible) {
        clearOcrResult();
    }
    emit presentationVisibilityChanged();
}
bool QuickPanelHost::initialize(QString *error) {
    if(engine_) return bool(window_);
    QuickCardIcons::prepareHistoricalIconVariants();
    engine_=std::make_unique<QQmlApplicationEngine>();
    engine_->addImageProvider("clipboard",new ClipboardImageProvider(images_));
    engine_->addImageProvider("expanded",new ClipboardImageProvider(expandedImages_));
    engine_->addImageProvider("ocr",new ClipboardImageProvider(ocrImages_));
    engine_->rootContext()->setContextProperty("panel",this);
    const QColor notepadAccent = QuickCardIcons::notepadIconAccentColor();
    engine_->setInitialProperties({
        {QStringLiteral("textFallbackIconUrl"), QuickCardIcons::notepadIconUrl()},
        {QStringLiteral("textFallbackIconAccent"), notepadAccent.isValid()
            ? notepadAccent.name(QColor::HexRgb) : QString()}});
    engine_->load(QUrl("qrc:/p02/qml/Main.qml"));
    if(!engine_->rootObjects().isEmpty()) window_=qobject_cast<QQuickWindow*>(engine_->rootObjects().first());
    if(!window_) { if(error) *error=tr("QML 面板加载失败；可使用 --ui=widgets 启动"); engine_.reset(); return false; }
    window_->installEventFilter(this);
#ifdef Q_OS_WIN
    panelSurfaceAvailable_ = window_->handle() != nullptr;
    if (QGuiApplication::platformName() == QStringLiteral("windows")) {
        if (panelSurfaceAvailable_)
            WindowBlurHelper::disableBlurBehindNativeHandle(window_->winId());
#ifdef MPASTE_BUILD_TESTS
        // Keep the rejected native material available only for explicit isolated diagnostics.
        if (RuntimeProfile::isTest() && !RuntimeProfile::systemClipboardEnabled()
            && qEnvironmentVariableIntValue("MPASTE_TEST_ENABLE_QUICK_ACRYLIC") == 1
            && qEnvironmentVariableIntValue("MPASTE_TEST_DISABLE_QUICK_ACRYLIC") != 1)
            acrylicBackdrop_ = std::make_unique<QuickPanelAcrylicBackdrop>(
                [this] { schedulePanelMaskUpdate(); });
#endif
    }
    if (auto *surface = window_->findChild<QQuickItem *>(QStringLiteral("panelSurface"))) {
        // Keep the native clipping region aligned with the sole rounded QML surface.
        const auto scheduleMask = [this] { schedulePanelMaskUpdate(); };
        connect(surface, &QQuickItem::xChanged, this, scheduleMask);
        connect(surface, &QQuickItem::yChanged, this, scheduleMask);
        connect(surface, &QQuickItem::widthChanged, this, scheduleMask);
        connect(surface, &QQuickItem::heightChanged, this, scheduleMask);
        connect(window_, &QWindow::visibleChanged, this, scheduleMask);
        connect(window_, &QWindow::screenChanged, this, scheduleMask);
        schedulePanelMaskUpdate();
    }
#endif
    connect(qApp, &QGuiApplication::applicationStateChanged,
            this, &QuickPanelHost::handleApplicationStateChanged);
    connect(window_, &QWindow::activeChanged, this, [this] {
        handlePanelActivationChanged(window_ && window_->isActive());
    });
    connect(window_,&QWindow::screenChanged,this,[this](QScreen *screen) { bindScreen(screen); });
    connect(window_,&QWindow::visibleChanged,this,[this](bool visible) {
        // Native creation can adjust the first requested rectangle. Correct once
        // after showing without recapturing the external paste target.
        if(visible) QTimer::singleShot(0,this,[this] {
            if(window_ && window_->isVisible()) applyPanelGeometry();
        });
    });
    if(quickTrayIntegrationEnabled()) {
        if (!RuntimeProfile::isTest()) scheduleDragExportCleanup();
        const auto trackTrayMenu = [this](QMenu *trackedMenu) {
            connect(trackedMenu, &QMenu::aboutToShow, this, [this, trackedMenu] {
                trayVisibleMenus_.insert(trackedMenu);
                trayContextMenuActive_ = true;
                trayMenuClosePending_ = false;
            });
            connect(trackedMenu, &QMenu::aboutToHide, this, [this] {
                const quint64 capturedCycle = showCycle_;
                const quint64 closeGeneration = ++trayMenuCloseGeneration_;
                trayMenuClosePending_ = true;
                trayMenuCloseCycle_ = capturedCycle;
                QTimer::singleShot(0, this, [this, capturedCycle, closeGeneration] {
                    if (closeGeneration != trayMenuCloseGeneration_) return;
                    bool menuVisible = false;
                    for (auto *menu : trayVisibleMenus_) {
                        if (menu && menu->isVisible()) {
                            menuVisible = true;
                            break;
                        }
                    }
                    trayContextMenuActive_ = menuVisible;
                    if (menuVisible || !quickTrayIntegrationEnabled()) {
                        trayMenuClosePending_ = false;
                        return;
                    }
                    trayVisibleMenus_.clear();
                    QTimer::singleShot(100, this, [this, capturedCycle, closeGeneration] {
                        if (closeGeneration != trayMenuCloseGeneration_) return;
                        if (trayMenuClosePending_ && trayMenuCloseCycle_ == capturedCycle)
                            trayMenuClosePending_ = false;
                        bool applicationActive = QGuiApplication::applicationState() == Qt::ApplicationActive;
#ifdef MPASTE_BUILD_TESTS
                        if (testApplicationActivityOverrideEnabled_)
                            applicationActive = testApplicationActivityOverride_;
#endif
                        evaluateInactiveHide(capturedCycle, applicationActive);
                    });
                });
            });
            connect(trackedMenu, &QObject::destroyed, this, [this, trackedMenu] {
                trayVisibleMenus_.remove(trackedMenu);
                trayContextMenuActive_ = !trayVisibleMenus_.isEmpty();
            });
        };
        auto *tray=new QSystemTrayIcon(QIcon(":/resources/resources/mpaste.svg"),this);
        auto *menu=new QMenu;
        menu->setObjectName(QStringLiteral("quickTrayMenu"));
        trackTrayMenu(menu);
        connect(this,&QObject::destroyed,menu,&QObject::deleteLater);
        menu->addAction(tr("显示面板"),this,&QuickPanelHost::showPanel);
        auto *animationMenu=menu->addMenu(tr("Panel animation"));
        animationMenu->setObjectName(QStringLiteral("trayAnimationMenu"));
        trackTrayMenu(animationMenu);
        auto *animationGroup=new QActionGroup(animationMenu);
        animationGroup->setExclusive(true);
        const QList<QPair<int,QString>> animationStyles{
            {MPasteSettings::PanelAnimationOff,tr("Off")},
            {MPasteSettings::PanelAnimationFade,tr("Fade")},
            {MPasteSettings::PanelAnimationSlide,tr("Soft slide")},
            {MPasteSettings::PanelAnimationScale,tr("Soft scale")}};
        for(const auto &[style,label]:animationStyles) {
            auto *action=animationMenu->addAction(label);
            action->setObjectName(QStringLiteral("panelAnimationStyle_%1").arg(style));
            action->setCheckable(true);
            action->setChecked(panelAnimationStyle()==style);
            connect(animationMenu, &QMenu::aboutToShow, this,
                [this, action = QPointer<QAction>(action), style] {
                    if (action) action->setChecked(panelAnimationStyle() == style);
                });
            animationGroup->addAction(action);
            connect(action,&QAction::triggered,this,[this,style] { setPanelAnimationStyle(style); });
        }
        animationMenu->addSeparator();
        animationMenu->addAction(tr("Animation settings…"),this,[this] {
            if (activateHistoryRetentionSettings()) return;
            if (!presentationVisible_) showPanel();
            if (presentationVisible_) emit motionSettingsRequested();
        });
        menu->addAction(tr("剪贴板设置…"), this, [this] {
            if (activateHistoryRetentionSettings()) return;
            if (!presentationVisible_) showPanel();
            if (presentationVisible_) emit clipboardSettingsRequested();
        });
        menu->addAction(tr("悬浮粘贴队列"), this, &QuickPanelHost::floatingStackRequested);
        auto *pauseMenu = menu->addMenu(tr("暂停采集"));
        trackTrayMenu(pauseMenu);
        connect(application_, &ClipboardApplication::captureStateSaveFailed, tray, [this, tray] {
            const auto warning = tr("采集状态仅在本次运行中生效，无法保存到磁盘。重启后请重新检查。");
            setStatus(warning);
            tray->showMessage(QStringLiteral("MyPaste"), warning, QSystemTrayIcon::Warning);
        });
        for (int minutes : {5, 15, 30, 60}) {
            pauseMenu->addAction(tr("%1 分钟").arg(minutes), this, [this, minutes] { pauseCaptureFor(minutes * 60); });
        }
        pauseMenu->addAction(tr("直到手动恢复"), this, [this] { pauseCaptureFor(-1); });
        auto *pauseAction = menu->addAction(tr("立即恢复采集"));
        pauseAction->setObjectName(QStringLiteral("capturePauseAction"));
        const auto showCaptureState = [this, tray, pauseAction, pauseMenu] {
            pauseAction->setVisible(capturePaused());
            pauseMenu->setTitle(capturePaused() ? captureStatus() : tr("暂停剪贴板采集"));
            tray->setToolTip(capturePaused() ? tr("MyPaste — %1").arg(captureStatus()) : QStringLiteral("MyPaste"));
        };
        connect(pauseAction, &QAction::triggered, this, [this] { pauseCaptureFor(0); });
        connect(this, &QuickPanelHost::captureStatusChanged, tray, showCaptureState);
        showCaptureState();
        if (!configureStackShortcuts(MPasteSettings::getInst()->stackShortcuts()))
            setStatus(tr("队列快捷键被占用，可在剪贴板设置中重新启用"));
        emit clipboardPreferencesChanged();
        auto *retentionAction = menu->addAction(tr("History retention"),
            this, &QuickPanelHost::openHistoryRetentionSettings);
        retentionAction->setObjectName(QStringLiteral("historyRetentionSettingsAction"));
        menu->addAction(tr("退出"),qApp,&QCoreApplication::quit);
#ifdef Q_OS_WIN
        tray->show();
        connect(tray, &QSystemTrayIcon::activated, this,
            [this, tray, menu](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger) {
                    if (menu->isVisible()) menu->close();
                    togglePanel();
                    return;
                }
                if (reason != QSystemTrayIcon::Context || menu->isVisible()) return;
                const QRect trayGeometry = tray->geometry();
                const QPoint anchor = trayGeometry.isValid()
                    ? trayGeometry.center() : QCursor::pos();
                menu->popup(anchor);
                if (QGuiApplication::platformName() != QStringLiteral("offscreen")) {
                    menu->activateWindow();
                    if (const HWND menuHwnd = reinterpret_cast<HWND>(menu->winId()))
                        SetForegroundWindow(menuHwnd);
                }
            });
#else
        tray->setContextMenu(menu);
        tray->show();
        connect(tray, &QSystemTrayIcon::activated, this,
            [this](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger) togglePanel();
            });
#endif
    }
    return true;
}

void QuickPanelHost::handlePanelActivationChanged(bool active) {
    if (active) activatedThisShow_ = true;
}

void QuickPanelHost::handleApplicationStateChanged(Qt::ApplicationState state) {
    if (state == Qt::ApplicationActive) emit motionPreferencesChanged();
    if (state == Qt::ApplicationInactive && quickTrayIntegrationEnabled()) {
        if (trayMenuClosePending_) {
            if (trayMenuCloseCycle_ != showCycle_) {
                trayMenuClosePending_ = false;
                return;
            }
            return;
        }
        scheduleInactiveHide();
    }
}

void QuickPanelHost::scheduleInactiveHide() {
    const quint64 capturedCycle = showCycle_;
    QTimer::singleShot(100, this, [this, capturedCycle] {
        bool applicationActive = QGuiApplication::applicationState() == Qt::ApplicationActive;
#ifdef MPASTE_BUILD_TESTS
        if (testApplicationActivityOverrideEnabled_) applicationActive = testApplicationActivityOverride_;
#endif
        evaluateInactiveHide(capturedCycle, applicationActive);
    });
}

void QuickPanelHost::evaluateInactiveHide(quint64 capturedCycle, bool applicationActive) {
#ifdef MPASTE_BUILD_TESTS
    const bool activatedThisShow = testActivationOverrideEnabled_
        ? testActivationOverride_ : activatedThisShow_;
#else
    const bool activatedThisShow = activatedThisShow_;
#endif
    if (window_ && window_->isVisible() && !trayContextMenuActive_
        && !qApp->property("mpasteFileDialogOpen").toBool()
        && QuickPanelVisibilityPolicy::isCurrentShowCycle(capturedCycle, showCycle_)
        && QuickPanelVisibilityPolicy::shouldHideAfterInactive(activatedThisShow, applicationActive))
        hidePanel();
}

#ifdef MPASTE_BUILD_TESTS
void QuickPanelHost::testPanelActivationChanged(bool active) {
    testActivationOverrideEnabled_ = true;
    testActivationOverride_ = active;
    handlePanelActivationChanged(active);
}

void QuickPanelHost::testApplicationInactive(bool applicationActive) {
    testApplicationActivityOverrideEnabled_ = true;
    testApplicationActivityOverride_ = applicationActive;
    scheduleInactiveHide();
}
#endif
void QuickPanelHost::selectBoard(const QString &id) {
    if(!models_.contains(id) || id==selectedBoard_) return;
    invalidateLinkAction();
    if(application_) application_->cancelPublication();
    setStatus({});
    selectedBoard_=id;
    filter_->setBoard(id);
    emit boardChanged();
    emit loadingChanged();
}
void QuickPanelHost::setSearch(const QString &text) {
    setStatus({});
    if(filterText_==text) return;
    invalidateLinkAction();
    if(application_) application_->cancelPublication();
    filterText_=text;
    filter_->setKeyword(text);
    emit searchChanged();
}
bool QuickPanelHost::globalSearchEnabled() const {
    return filter_->globalSearchEnabled();
}
void QuickPanelHost::setGlobalSearchEnabled(bool enabled) {
    if (enabled && !searchBoards().isEmpty()) setSearchBoards({});
    if (enabled == globalSearchEnabled()) return;
    setStatus({});
    invalidateLinkAction();
    if (application_) application_->cancelPublication();
    filter_->setGlobalSearchEnabled(enabled);
    emit globalSearchEnabledChanged();
}
bool QuickPanelHost::searchFiltersActive() const {
    return filter_->searchFiltersActive();
}
bool QuickPanelHost::hasSearchCriteria() const {
    return filter_->hasSearchCriteria();
}
int QuickPanelHost::searchType() const {
    return filter_->searchType();
}
QString QuickPanelHost::searchSourceApp() const {
    return filter_->searchSourceApp();
}
int QuickPanelHost::searchPeriod() const {
    return filter_->searchPeriod();
}
QStringList QuickPanelHost::searchBoards() const { return filter_->searchBoards(); }
QString QuickPanelHost::searchStartDate() const { return filter_->searchStartDate().toString(Qt::ISODate); }
QString QuickPanelHost::searchEndDate() const { return filter_->searchEndDate().toString(Qt::ISODate); }
QVariantList QuickPanelHost::searchBoardOptions() const {
    QVariantList options;
    for (const auto &value : navigationBoards()) {
        const auto entry = value.toMap();
        options.append(searchOption(entry.value(QStringLiteral("title")).toString(), entry.value(QStringLiteral("boardId"))));
    }
    return options;
}
QVariantList QuickPanelHost::searchTypeOptions() const {
    return {searchOption(tr("类型不限"), int(All)), searchOption(tr("文本"), int(Text)),
            searchOption(tr("链接"), int(Link)), searchOption(tr("图片"), int(Image)),
            searchOption(tr("富文本"), int(RichText)), searchOption(tr("文件"), int(File)),
            searchOption(tr("颜色"), int(Color)), searchOption(tr("文档"), int(Office))};
}
QVariantList QuickPanelHost::searchPeriodOptions() const {
    return {searchOption(tr("时间不限"), int(QuickBoardSearchFilter::AnyTime)),
            searchOption(tr("今天"), int(QuickBoardSearchFilter::Today)),
            searchOption(tr("昨天"), int(QuickBoardSearchFilter::Yesterday)),
            searchOption(tr("近七天"), int(QuickBoardSearchFilter::LastSevenDays)),
            searchOption(tr("近30天"), int(QuickBoardSearchFilter::LastThirtyDays)),
            searchOption(tr("本周"), int(QuickBoardSearchFilter::ThisWeek)),
            searchOption(tr("上周"), int(QuickBoardSearchFilter::LastWeek)),
            searchOption(tr("本月"), int(QuickBoardSearchFilter::ThisMonth)),
            searchOption(tr("上月"), int(QuickBoardSearchFilter::LastMonth)),
            searchOption(tr("自定义日期…"), int(QuickBoardSearchFilter::CustomRange))};
}
QVariantList QuickPanelHost::searchSourceOptions() const {
    QVariantList options{searchOption(tr("来源不限"), QString())};
    const auto apps = filter_->sourceApps();
    for (const auto &name : apps) options.append(searchOption(name, name));
    return options;
}
void QuickPanelHost::setSearchFilters(int type, const QString &sourceApp, int period) {
    if (type < All || type > Office || period < QuickBoardSearchFilter::AnyTime
        || period > QuickBoardSearchFilter::CustomRange
        || (period == QuickBoardSearchFilter::CustomRange && searchStartDate().isEmpty())) return;
    const auto appName = sourceApp.trimmed();
    if (type == searchType() && appName == searchSourceApp() && period == searchPeriod()) return;
    setStatus({});
    invalidateLinkAction();
    if (application_) application_->cancelPublication();
    filter_->setFilters(static_cast<ContentType>(type), appName,
                        static_cast<QuickBoardSearchFilter::SearchPeriod>(period));
    emit searchFiltersChanged();
}
void QuickPanelHost::clearSearchFilters() {
    setSearchFilters(All, {}, QuickBoardSearchFilter::AnyTime);
    if (searchBoards().isEmpty() && searchStartDate().isEmpty()) return;
    filter_->clearAdditionalFilters();
    emit searchFiltersChanged();
}
void QuickPanelHost::setSearchBoards(const QStringList &boardIds) {
    if (boardIds == searchBoards()) return;
    invalidateLinkAction();
    if (application_) application_->cancelPublication();
    filter_->setSearchBoards(boardIds);
    if (!searchBoards().isEmpty()) setGlobalSearchEnabled(false);
    emit searchFiltersChanged();
}
bool QuickPanelHost::setCustomSearchDateRange(const QString &startDate, const QString &endDate) {
    const auto start = QDate::fromString(startDate, Qt::ISODate);
    const auto end = QDate::fromString(endDate, Qt::ISODate);
    if (start.toString(Qt::ISODate) != startDate || end.toString(Qt::ISODate) != endDate
        || !filter_->setCustomDateRange(start, end)) return false;
    invalidateLinkAction();
    if (application_) application_->cancelPublication();
    emit searchFiltersChanged();
    return true;
}
void QuickPanelHost::clearSearchCriteria() {
    setGlobalSearchEnabled(false);
    setSearch({});
    clearSearchFilters();
}
QString QuickPanelHost::itemIdAtFilteredIndex(int index) const {
    return resultItemId(index);
}
QString QuickPanelHost::resultBoardId(int row) const {
    if (row < 0 || row >= filter_->rowCount()) return {};
    return filter_->data(filter_->index(row, 0), QuickBoardSearchFilter::ResultBoardIdRole).toString();
}
QString QuickPanelHost::resultItemId(int row) const {
    if (row < 0 || row >= filter_->rowCount()) return {};
    return filter_->data(filter_->index(row, 0), ClipboardQuickModel::ItemIdRole).toString();
}
bool QuickPanelHost::selectionChangeNeedsPrune(const QList<int> &roles) const {
    if (roles.isEmpty()) return true;
    for (int role : roles) {
        switch (role) {
        case ClipboardQuickModel::ImageUrlRole:
        case ClipboardQuickModel::IconUrlRole:
        case ClipboardQuickModel::IconAccentColorRole:
        case ClipboardQuickModel::FaviconUrlRole:
        case ClipboardQuickModel::PreviewStateRole:
            break;
        default:
            return true;
        }
    }
    return false;
}
QVariantList QuickPanelHost::selectionEntries() const {
    QVariantList entries;
    const int count = filter_->rowCount();
    entries.reserve(count);
    for (int row = 0; row < count; ++row) {
        const auto index = filter_->index(row, 0);
        entries.append(QVariantMap{
            {QStringLiteral("boardId"), filter_->data(index, QuickBoardSearchFilter::ResultBoardIdRole)},
            {QStringLiteral("itemId"), filter_->data(index, ClipboardQuickModel::ItemIdRole)},
            {QStringLiteral("contentType"), filter_->data(index, ClipboardQuickModel::TypeRole)},
            {QStringLiteral("alias"), filter_->data(index, ClipboardQuickModel::AliasRole)}
        });
    }
    return entries;
}
QRect QuickPanelHost::availableWorkArea() const {
    return geometryScreen_ ? geometryScreen_->availableGeometry() : QRect();
}
void QuickPanelHost::bindScreen(QScreen *screen) {
    if(geometryScreen_!=screen) {
        disconnect(availableGeometryConnection_);
        geometryScreen_=screen;
        if(screen) availableGeometryConnection_=connect(screen,&QScreen::availableGeometryChanged,
            this,[this](const QRect &) {
                applyPanelGeometry();
                emit workAreaChanged();
            });
        emit workAreaChanged();
    }
    applyPanelGeometry();
}
void QuickPanelHost::applyPanelGeometry() {
    if(!window_ || !geometryScreen_) return;
    const auto geometry = QuickPanelPresentation::bottomPanelGeometry(
        geometryScreen_->availableGeometry(), preferredPanelHeight_);
    if(!geometry.isEmpty() && window_->geometry()!=geometry) window_->setGeometry(geometry);
}
void QuickPanelHost::schedulePanelMaskUpdate() {
#ifdef Q_OS_WIN
    if (panelMaskUpdateQueued_) return;
    panelMaskUpdateQueued_ = true;
    QTimer::singleShot(0, this, [this] {
        panelMaskUpdateQueued_ = false;
        updatePanelMask();
    });
#endif
}
void QuickPanelHost::updatePanelMask() {
#ifdef Q_OS_WIN
    if (!window_) return;
    auto *surface = window_->findChild<QQuickItem *>(QStringLiteral("panelSurface"));
    if (!surface || surface->width() <= 0 || surface->height() <= 0) {
        if (acrylicBackdrop_) acrylicBackdrop_->hide();
        return;
    }
    const QRectF body(surface->x(), surface->y(), surface->width(), surface->height());
    const qreal radius = surface->property("radius").toReal();
    QPainterPath shape;
    shape.addRoundedRect(body, radius, radius);
    // QWindow takes logical coordinates and applies the native screen scale.
    const QRegion mask(shape.toFillPolygon().toPolygon());
    if (window_->mask() != mask) window_->setMask(mask);
    // winId() can create a platform surface; only read it while the surface exists.
    if (acrylicBackdrop_ && panelSurfaceAvailable_ && window_->handle())
        acrylicBackdrop_->sync(reinterpret_cast<HWND>(window_->winId()), dark(),
            MPasteSettings::getInst()->isExcludeFromCapture());
#endif
}

void QuickPanelHost::resizePanelHeight(int preferredHeight) {
    if (!window_ || !geometryScreen_ || !presentationVisible_) return;
    constexpr int minimumHeight = 168;
    const QRect area = geometryScreen_->availableGeometry();
    const int maximumHeight = QuickPanelPresentation::bottomPanelGeometry(area, area.height()).height();
    if (maximumHeight <= 0) return;
    const int height = qBound(qMin(minimumHeight, maximumHeight), preferredHeight, maximumHeight);
    if (height == window_->height()) return;
    preferredPanelHeight_ = height;
    applyPanelGeometry();
}
void QuickPanelHost::showPanel() {
    if (activateHistoryRetentionSettings() || !window_) return;
    filter_->refreshSearchDate();
    hideAnimationPending_=false;
    ++showCycle_;
    activatedThisShow_=false;
    // Capture the external target before showing this window; never refresh it on selection.
    target_=PlatformRelated::previousActiveWindow();
    if(!target_) target_=PlatformRelated::currActiveWindow();
#ifdef Q_OS_WIN
    targetProcessId_=0;
    targetThreadId_=0;
    const HWND targetWindow=reinterpret_cast<HWND>(target_);
    if(targetWindow && IsWindow(targetWindow)) {
        DWORD processId=0;
        const DWORD threadId=GetWindowThreadProcessId(targetWindow,&processId);
        if (processId == GetCurrentProcessId()) {
            target_ = 0;
        } else {
            targetProcessId_=processId;
            targetThreadId_=threadId;
        }
    }
#endif
    auto *screen=QGuiApplication::screenAt(QCursor::pos()); if(!screen) screen=QGuiApplication::primaryScreen();
    if(screen) {
        window_->setScreen(screen);
        bindScreen(screen);
    }
    setStatus({}); emit appearanceChanged(); emit motionPreferencesChanged();
    setPresentationVisible(true);
    window_->show();
    if(QGuiApplication::platformName()!=QStringLiteral("offscreen")) window_->raise();
    updatePanelMask();
    window_->requestActivate();
#ifdef Q_OS_WIN
    if (QGuiApplication::platformName() != QStringLiteral("offscreen")
        && !window_->isActive()) {
        if (const WId id = window_->winId())
            PlatformRelated::activateWindow(id);
    }
#endif
    handlePanelActivationChanged(window_->isActive());
    const quint64 activationCycle = showCycle_;
    QTimer::singleShot(0, this, [this, activationCycle] {
        if (!window_ || !window_->isVisible() || showCycle_ != activationCycle) return;
#ifdef Q_OS_WIN
        if (QGuiApplication::platformName() != QStringLiteral("offscreen")
            && !window_->isActive()
            && QGuiApplication::applicationState() != Qt::ApplicationActive) {
            window_->requestActivate();
            if (const WId id = window_->winId())
                PlatformRelated::activateWindow(id);
        }
#endif
        handlePanelActivationChanged(window_->isActive());
    });
    if(application_) application_->setHostVisible(true);
}
void QuickPanelHost::hidePanel() {
    if(!window_ || hideAnimationPending_) return;
    ++showCycle_;
    activatedThisShow_=false;
    const bool animateDismissal=window_->isVisible() && !publicationHide_
        && window_->property("motionEnabled").toBool() && animationsEnabled();
    hideAnimationPending_=animateDismissal;
    setPresentationVisible(false);
    if(application_) {
        if(!publicationHide_) {
            invalidateLinkAction();
            application_->cancelPublication();
        }
        application_->setHostVisible(false);
    }
    if(animateDismissal) {
        const quint64 dismissalCycle=showCycle_;
        QTimer::singleShot(motionDuration() + 80,this,[this,dismissalCycle] {
            if(hideAnimationPending_ && showCycle_==dismissalCycle) completeAnimatedHide();
        });
        return;
    }
    hideWindowImmediately();
}
void QuickPanelHost::completeAnimatedHide() {
    if(!hideAnimationPending_ || !window_ || !window_->isVisible() || presentationVisible_) return;
    hideAnimationPending_=false;
    hideWindowImmediately();
}
void QuickPanelHost::hideWindowImmediately() {
#ifdef Q_OS_WIN
    const WId panelWindow=window_ && window_->handle() ? WId(window_->winId()) : WId(0);
    const bool restoreTarget=window_ && window_->isVisible() && !publicationHide_
        && target_ && target_!=panelWindow
        && PlatformRelated::currActiveWindow()==panelWindow;
    bool targetIdentityMatches=false;
    if(restoreTarget) {
        const HWND targetWindow=reinterpret_cast<HWND>(target_);
        DWORD processId=0;
        const DWORD threadId=IsWindow(targetWindow) ? GetWindowThreadProcessId(targetWindow,&processId) : 0;
        targetIdentityMatches=threadId!=0 && threadId==targetThreadId_ && processId==targetProcessId_;
    }
    if (acrylicBackdrop_) acrylicBackdrop_->hide();
#endif
    if(window_) window_->hide();
#ifdef Q_OS_WIN
    if(restoreTarget && targetIdentityMatches) PlatformRelated::activateWindow(target_);
#endif
}
void QuickPanelHost::togglePanel() {
    if (activateHistoryRetentionSettings()) return;
    if(hideAnimationPending_) showPanel();
    else if(window_ && window_->isVisible()) hidePanel();
    else showPanel();
}
bool QuickPanelHost::eventFilter(QObject *object,QEvent *event) {
#ifdef Q_OS_WIN
    if (object == qApp && event->type() == QEvent::ApplicationPaletteChange)
        emit appearanceChanged();
    bool geometryOrSurfaceChanged = event->type() == QEvent::Move
        || event->type() == QEvent::Resize || event->type() == QEvent::Show
        || event->type() == QEvent::WindowStateChange
        || event->type() == QEvent::ScreenChangeInternal;
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    geometryOrSurfaceChanged = geometryOrSurfaceChanged
        || event->type() == QEvent::DevicePixelRatioChange;
#endif
    if (object == window_ && event->type() == QEvent::PlatformSurface) {
        const auto *surfaceEvent = static_cast<QPlatformSurfaceEvent *>(event);
        if (surfaceEvent->surfaceEventType() == QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed) {
            panelSurfaceAvailable_ = false;
            if (acrylicBackdrop_) acrylicBackdrop_->detach();
        } else if (surfaceEvent->surfaceEventType() == QPlatformSurfaceEvent::SurfaceCreated) {
            panelSurfaceAvailable_ = true;
            if (QGuiApplication::platformName() == QStringLiteral("windows"))
                WindowBlurHelper::disableBlurBehindNativeHandle(window_->winId());
            schedulePanelMaskUpdate();
        }
    }
    if (object == window_ && geometryOrSurfaceChanged)
        schedulePanelMaskUpdate();
#endif
    if(object==window_ && event->type()==QEvent::Hide) {
#ifdef Q_OS_WIN
        if (acrylicBackdrop_) acrylicBackdrop_->hide();
#endif
        hideAnimationPending_=false;
        setPresentationVisible(false);
        if(application_) {
            if(!publicationHide_) {
                invalidateLinkAction();
                application_->cancelPublication();
            }
            application_->setHostVisible(false);
        }
    }
    return QObject::eventFilter(object,event);
}
bool QuickPanelHost::pasteItem(const QString &id,bool plainText) {
    return pasteBoardItem(selectedBoard_, id, plainText);
}

bool QuickPanelHost::pasteBoardItem(const QString &board, const QString &id, bool plainText) {
    if(!application_ || !window_ || !window_->isVisible()) return false;
    setStatus({});
    invalidateLinkAction();
    application_->cancelPublication();
    const bool autoPaste=MPasteSettings::getInst()->isAutoPaste();
    const WId target=autoPaste ? target_ : WId(0);
    if(autoPaste && !target) { setStatus(tr("未找到可粘贴的目标窗口，请重新唤起面板")); return false; }
    const bool accepted=application_->requestItemClipboard(board,id,plainText,target,this,[this,board,id,target] {
        if(!application_) return;
        publicationHide_=true; hidePanel(); publicationHide_=false;
        application_->pasteToTarget(target);
        if(auto *session=application_->board(board)) session->moveItemByNameToFirst(id);
    });
    if(!accepted) setStatus(tr("条目已不可用，请重新选择"));
    return accepted;
}
bool QuickPanelHost::pasteItems(const QStringList &itemIds) {
    auto *session = application_ ? application_->board(selectedBoard_) : nullptr;
    if (!session) return false;
    QSet<QString> remaining;
    for (const QString &itemId : itemIds) {
        if (itemId.isEmpty()) return pasteCombinedItems({});
        remaining.insert(itemId);
    }
    QList<ClipboardItem> ordered;
    for (int row = 0; row < session->model()->rowCount() && !remaining.isEmpty(); ++row) {
        const ClipboardItem item = session->model()->itemAt(row);
        if (remaining.remove(item.getName())) ordered.append(item);
    }
    return pasteCombinedItems(remaining.isEmpty() ? ordered : QList<ClipboardItem>());
}

bool QuickPanelHost::pasteSearchResults(const QVariantList &entries) {
    if (!application_) return false;
    QSet<QPair<QString, QString>> requested;
    for (const QVariant &entry : entries) {
        const QVariantMap fields = entry.toMap();
        const QString boardId = fields.value(QStringLiteral("boardId")).toString();
        const QString itemId = fields.value(QStringLiteral("itemId")).toString();
        if (boardId.isEmpty() || itemId.isEmpty()) return pasteCombinedItems({});
        requested.insert({boardId, itemId});
    }
    const auto ordered = searchEntriesInDisplayOrder(entries);
    if (ordered.size() != requested.size()) return pasteCombinedItems({});
    QList<ClipboardItem> items;
    for (const auto &[boardId, itemId] : ordered) {
        items.append(application_->resolveItem(boardId, itemId));
    }
    return pasteCombinedItems(items);
}

bool QuickPanelHost::pasteCombinedItems(const QList<ClipboardItem> &items) {
    if(!application_ || !window_ || !window_->isVisible()) return false;
    setStatus({});
    invalidateLinkAction();
    application_->cancelPublication();
    const bool autoPaste=MPasteSettings::getInst()->isAutoPaste();
    const WId target=autoPaste ? target_ : WId(0);
    if(autoPaste && !target) { setStatus(tr("未找到可粘贴的目标窗口，请重新唤起面板")); return false; }

    const std::unique_ptr<QMimeData> mimeData(ClipboardExportService::buildCombinedMimeData(items));
    if (!mimeData) {
        setStatus(tr("请选择至少两条文本片段或本地文件记录；混合类型请使用 Paste Stack 逐项粘贴"));
        return false;
    }

    ClipboardItem combined(QPixmap(),mimeData.get());
    combined.setName(QStringLiteral("quick-multi-paste"));
    application_->requestClipboard(combined,combined.getContentType()!=File,target,this,[this,target] {
        if(!application_) return;
        publicationHide_=true; hidePanel(); publicationHide_=false;
        application_->pasteToTarget(target);
    });
    return true;
}
QAbstractItemModel *QuickPanelHost::pasteStackModel() const {
    return application_ ? application_->pasteStack() : nullptr;
}
int QuickPanelHost::pasteStackCount() const {
    return application_ ? application_->pasteStack()->count() : 0;
}
bool QuickPanelHost::pasteStackCanUndo() const {
    return application_ && application_->pasteStack()->canUndo();
}
bool QuickPanelHost::isPasteStackCollecting() const {
    return application_ && application_->isPasteStackCollecting();
}
QStringList QuickPanelHost::itemIdsInDisplayOrder(const QStringList &itemIds) const {
    QSet<QString> wanted;
    for(const QString &itemId:itemIds) if(!itemId.isEmpty()) wanted.insert(itemId);
    QStringList ordered;
    ordered.reserve(wanted.size());
    for(int row=0;row<filter_->rowCount() && !wanted.isEmpty();++row) {
        const QString itemId=filter_->data(filter_->index(row,0),ClipboardQuickModel::ItemIdRole).toString();
        if(wanted.remove(itemId)) ordered.append(itemId);
    }
    for(const QString &itemId:itemIds) if(wanted.remove(itemId)) ordered.append(itemId);
    return ordered;
}
int QuickPanelHost::addItemsToPasteStack(const QStringList &itemIds) {
    if(!application_ || selectedBoard_.isEmpty()) return 0;
    const int added=application_->addToPasteStack(selectedBoard_,itemIdsInDisplayOrder(itemIds));
    if(added>0) setStatus(tr("已加入 %1 项到 Paste Stack").arg(added), StatusTone::Success);
    else setStatus(tr("没有可加入 Paste Stack 的条目"));
    emit pasteStackChanged();
    return added;
}

QList<QPair<QString, QString>> QuickPanelHost::searchEntriesInDisplayOrder(const QVariantList &entries) const {
    QSet<QPair<QString, QString>> remaining;
    for (const auto &entry : entries) {
        const auto fields = entry.toMap();
        const QString boardId = fields.value(QStringLiteral("boardId")).toString();
        const QString itemId = fields.value(QStringLiteral("itemId")).toString();
        if (!boardId.isEmpty() && !itemId.isEmpty()) remaining.insert({boardId, itemId});
    }
    QList<QPair<QString, QString>> ordered;
    for (int row = 0; row < displayModel()->rowCount() && !remaining.isEmpty(); ++row) {
        const QPair<QString, QString> key(resultBoardId(row), resultItemId(row));
        if (remaining.remove(key)) ordered.append(key);
    }
    return ordered;
}

int QuickPanelHost::addSearchResultsToPasteStack(const QVariantList &entries) {
    if (!application_) return 0;
    int added = 0;
    const auto ordered = searchEntriesInDisplayOrder(entries);
    for (const auto &[boardId, itemId] : ordered)
        added += application_->addToPasteStack(boardId, {itemId});
    setStatus(added > 0 ? tr("已加入 %1 项到 Paste Stack").arg(added)
                        : tr("没有可加入 Paste Stack 的条目"),
              added > 0 ? StatusTone::Success : StatusTone::Error);
    return added;
}

int QuickPanelHost::showSearchResultInBoard(const QString &boardId, const QString &itemId) {
    if (!boardIds().contains(boardId)) return -1;
    auto *session = application_ ? application_->board(boardId) : nullptr;
    if (!session || session->model()->rowForName(itemId) < 0) return -1;
    clearSearchCriteria();
    selectBoard(boardId);
    return session->model()->rowForName(itemId);
}
int QuickPanelHost::showSearchResultInHistory(const QString &boardId, const QString &itemId) {
    const QString historyId = MPasteSettings::CLIPBOARD_CATEGORY_NAME;
    auto *source = activeBoard(boardId);
    auto *history = activeBoard(historyId);
    if (!source || !history || source == history) {
        setStatus(tr("来源条目或历史看板已不可用"));
        return -1;
    }
    const auto item = source->resolve(itemId);
    if (item.getName().isEmpty()) {
        setStatus(tr("来源条目已不可用"));
        return -1;
    }

    const QByteArray fingerprint = item.fingerprint();
    auto *model = history->model();
    int row = model->rowForName(itemId);
    if (fingerprint.isEmpty() || row < 0 || model->itemAt(row).fingerprint() != fingerprint)
        row = model->rowForFingerprint(fingerprint);
    if (row < 0) {
        setStatus(loadingBoards_.value(historyId, false)
            ? tr("历史记录仍在载入，暂未找到匹配内容") : tr("未找到内容一致的历史记录"));
        return -1;
    }
    return showSearchResultInBoard(historyId, model->itemAt(row).getName());
}
bool QuickPanelHost::movePasteStackEntry(int fromRow,int toRow) {
    return application_ && application_->pasteStack()->moveEntry(fromRow,toRow);
}
void QuickPanelHost::reversePasteStack() {
    if(application_) application_->pasteStack()->reverseOrder();
}
bool QuickPanelHost::undoPasteStackConsumption() {
    return application_ && application_->pasteStack()->undoLastConsume();
}
bool QuickPanelHost::setPasteStackCollecting(bool collecting) {
    if (!application_) return false;
    application_->setPasteStackCollecting(collecting);
    return isPasteStackCollecting() == collecting;
}
void QuickPanelHost::clearPasteStack() {
    if (application_) application_->clearPasteStack();
    setStackTextMode(0);
}

bool QuickPanelHost::pasteNextFromStack() {
    if (!application_) return false;
    const QString entryId = application_->pasteStack()->entryIdAt(0);
    return !entryId.isEmpty() && startStackPaste({entryId});
}

bool QuickPanelHost::pasteAllFromStack() {
    if (!application_ || !autoPasteEnabled()) return false;
    QStringList entryIds;
    auto *stack = application_->pasteStack();
    for (int row = 0; row < stack->count(); ++row) entryIds.append(stack->entryIdAt(row));
    return startStackPaste(std::move(entryIds));
}

bool QuickPanelHost::startStackPaste(QStringList entryIds) {
    if (!window_ || !application_ || entryIds.isEmpty()) return false;
    const bool autoPaste = autoPasteEnabled();
    WId target = presentationVisible_ ? target_ : PlatformRelated::currActiveWindow();
#ifdef Q_OS_WIN
    DWORD process = 0;
    const auto thread = GetWindowThreadProcessId(reinterpret_cast<HWND>(target), &process);
    if (!thread || process == GetCurrentProcessId()
        || (presentationVisible_ && (process != targetProcessId_ || thread != targetThreadId_))) target = 0;
#endif
    if (autoPaste && !target) {
        setStatus(tr("未找到可粘贴的目标窗口，请重新唤起面板"));
        return false;
    }
    setStatus({});
    invalidateLinkAction();
    const bool plain = stackTextMode_ == 0 ? MPasteSettings::getInst()->plainTextByDefault() : stackTextMode_ == 1;
    return application_->startPasteStack(std::move(entryIds), autoPaste ? target : WId(0), this,
        [this] {
            if (!presentationVisible_) return;
            const QScopedValueRollback<bool> publishing(publicationHide_, true);
            hidePanel();
        },
        [this, autoPaste](bool success) {
            if (!success) setStatus(tr("粘贴队列已停止，未处理的条目仍在队列中"));
            else if (!autoPaste) setStatus(tr("已复制 Paste Stack 下一项"), StatusTone::Success);
        }, plain);
}

void QuickPanelHost::preparePreview(const QString &id) {
    prepareBoardPreview(selectedBoard_, id);
}

void QuickPanelHost::prepareBoardPreview(const QString &boardId, const QString &itemId) {
    if (auto *model = models_.value(boardId)) model->ensurePreview(itemId);
}
