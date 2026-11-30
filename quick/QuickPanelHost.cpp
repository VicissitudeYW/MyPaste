// input: Shared application/session commands and window events.
// output: Independent QML window; publication confirmation gates hide and send.
// pos: Quick host; never constructs MPasteWidget or duplicates paste recovery.
// update: Keep quick/README.md and qml/README.md in sync.
#include "QuickPanelHost.h"
#include "QuickPanelVisibilityPolicy.h"
#include "QuickPanelPresentation.h"
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QGuiApplication>
#include <QQuickItem>
#include <QCursor>
#include <QScreen>
#include <QEvent>
#include <QTimer>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QFontDatabase>
#include <QFontInfo>
#include <QStyleHints>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif
#include "utils/MPasteSettings.h"
#include "utils/PlatformRelated.h"
#include "utils/RuntimeProfile.h"

QuickPanelHost::QuickPanelHost(ClipboardApplication *application,QObject *parent)
    :QObject(parent),application_(application),images_(std::make_shared<ClipboardImageCache>()),
      filter_(new QSortFilterProxyModel(this)) {
    uiFontFamily_=QuickPanelPresentation::chooseQuickUiFontFamily(
        QFontDatabase::families(),QFontInfo(QGuiApplication::font()).family());
    filter_->setFilterCaseSensitivity(Qt::CaseInsensitive);
    filter_->setFilterRole(ClipboardQuickModel::PreviewTextRole);
    for(const auto &id:application->boardIds()) {
        auto *board=application->board(id);
        models_.insert(id,new ClipboardQuickModel(board,this,images_));
        auto *service=board->service();
        const auto updateLoading=[this,id,service] {
            const bool value=!service->isIndexReady() || service->pendingCount()>0 || service->deferredLoadActive();
            if(loadingBoards_.value(id,false)!=value) { loadingBoards_[id]=value; if(id==selectedBoard_) emit loadingChanged(); }
        };
        connect(service,&ClipboardBoardService::pendingCountChanged,this,updateLoading);
        connect(service,&ClipboardBoardService::indexReady,this,updateLoading);
        connect(service,&ClipboardBoardService::deferredLoadCompleted,this,[this,id] {
            loadingBoards_[id]=false; if(id==selectedBoard_) emit loadingChanged();
        });
    }
    connect(MPasteSettings::getInst(),&MPasteSettings::themeModeChanged,this,&QuickPanelHost::appearanceChanged);
    connect(QGuiApplication::styleHints(),&QStyleHints::colorSchemeChanged,this,&QuickPanelHost::appearanceChanged);
    connect(application,&ClipboardApplication::publicationFailed,this,[this] { setStatus(tr("剪贴板暂时不可用，请按 Enter 重试")); });
    const auto ids=application->boardIds();
    if(!ids.isEmpty()) selectBoard(ids.contains(MPasteSettings::CLIPBOARD_CATEGORY_NAME) ? MPasteSettings::CLIPBOARD_CATEGORY_NAME : ids.first());
}
QuickPanelHost::~QuickPanelHost() {
    if(application_) application_->cancelPublication();
    engine_.reset();
}
QStringList QuickPanelHost::boardIds() const { return application_ ? application_->boardIds() : QStringList(); }
QVariantList QuickPanelHost::navigationBoards() const {
    QVariantList boards;
    for(const auto &id:boardIds()) {
        QString title=id,kind=QStringLiteral("board"),color=QStringLiteral("#8c8c98");
        if(id==MPasteSettings::CLIPBOARD_CATEGORY_NAME) {
            title=tr("剪贴板"); kind=QStringLiteral("history"); color=MPasteSettings::CLIPBOARD_CATEGORY_COLOR;
        } else if(id==MPasteSettings::STAR_CATEGORY_NAME) {
            title=tr("收藏"); kind=QStringLiteral("favorites"); color=MPasteSettings::STAR_CATEGORY_COLOR;
        }
        boards.append(QVariantMap{{"boardId",id},{"title",title},{"kind",kind},{"color",color}});
    }
    return boards;
}
bool QuickPanelHost::dark() const { return MPasteSettings::getInst()->isDarkTheme(); }
bool QuickPanelHost::animationsEnabled() const {
#ifdef Q_OS_WIN
    BOOL enabled=TRUE;
    if(SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&enabled,0)) return enabled;
#endif
    return true;
}
void QuickPanelHost::setStatus(const QString &status) { if(status_!=status) { status_=status; emit statusChanged(); } }
bool QuickPanelHost::initialize(QString *error) {
    if(engine_) return bool(window_);
    engine_=std::make_unique<QQmlApplicationEngine>();
    engine_->addImageProvider("clipboard",new ClipboardImageProvider(images_));
    engine_->rootContext()->setContextProperty("panel",this);
    engine_->load(QUrl("qrc:/p02/qml/Main.qml"));
    if(!engine_->rootObjects().isEmpty()) window_=qobject_cast<QQuickWindow*>(engine_->rootObjects().first());
    if(!window_) { if(error) *error=tr("QML 面板加载失败；可使用 --ui=widgets 启动"); engine_.reset(); return false; }
    window_->installEventFilter(this);
    connect(window_,&QWindow::activeChanged,this,[this] {
        if(window_ && window_->isActive()) activatedThisShow_=true;
    });
    connect(window_,&QWindow::screenChanged,this,[this](QScreen *screen) { bindScreen(screen); });
    connect(window_,&QWindow::visibleChanged,this,[this](bool visible) {
        // Native creation can adjust the first requested rectangle. Correct once
        // after showing without recapturing the external paste target.
        if(visible) QTimer::singleShot(0,this,[this] {
            if(window_ && window_->isVisible()) applyPanelGeometry();
        });
    });
    if(RuntimeProfile::desktopIntegrationEnabled()) {
        auto *tray=new QSystemTrayIcon(QIcon(":/resources/resources/mpaste.svg"),this);
        auto *menu=new QMenu;
        connect(this,&QObject::destroyed,menu,&QObject::deleteLater);
        menu->addAction(tr("显示面板"),this,&QuickPanelHost::showPanel);
        menu->addAction(tr("退出"),qApp,&QCoreApplication::quit);
        tray->setContextMenu(menu); tray->setToolTip("MyPaste"); tray->show();
        connect(tray,&QSystemTrayIcon::activated,this,[this](QSystemTrayIcon::ActivationReason reason) { if(reason==QSystemTrayIcon::Trigger) togglePanel(); });
        connect(qApp,&QGuiApplication::applicationStateChanged,this,[this](Qt::ApplicationState state) {
            if(state==Qt::ApplicationInactive) {
                const quint64 capturedCycle=showCycle_;
                QTimer::singleShot(100,this,[this,capturedCycle] {
                    if(window_ && window_->isVisible()
                        && QuickPanelVisibilityPolicy::isCurrentShowCycle(capturedCycle,showCycle_)
                        && QuickPanelVisibilityPolicy::shouldHideAfterInactive(
                            activatedThisShow_,QGuiApplication::applicationState()==Qt::ApplicationActive))
                        hidePanel();
                });
            }
        });
    }
    return true;
}
void QuickPanelHost::selectBoard(const QString &id) {
    if(!models_.contains(id) || id==selectedBoard_) return;
    if(application_) application_->cancelPublication();
    setStatus({}); selectedBoard_=id; filter_->setSourceModel(models_.value(id)); emit boardChanged(); emit loadingChanged();
}
void QuickPanelHost::setSearch(const QString &text) {
    setStatus({});
    if(filterText_==text) return;
    if(application_) application_->cancelPublication();
    filterText_=text; filter_->setFilterFixedString(text); emit searchChanged();
}
void QuickPanelHost::bindScreen(QScreen *screen) {
    if(geometryScreen_!=screen) {
        disconnect(availableGeometryConnection_);
        geometryScreen_=screen;
        if(screen) availableGeometryConnection_=connect(screen,&QScreen::availableGeometryChanged,
            this,[this](const QRect &) { applyPanelGeometry(); });
    }
    applyPanelGeometry();
}
void QuickPanelHost::applyPanelGeometry() {
    if(!window_ || !geometryScreen_) return;
    const auto geometry=QuickPanelPresentation::bottomPanelGeometry(geometryScreen_->availableGeometry());
    if(!geometry.isEmpty() && window_->geometry()!=geometry) window_->setGeometry(geometry);
}
void QuickPanelHost::showPanel() {
    if(!window_) return;
    ++showCycle_;
    activatedThisShow_=false;
    // Capture the external target before showing this window; never refresh it on selection.
    target_=PlatformRelated::previousActiveWindow();
    if(!target_) target_=PlatformRelated::currActiveWindow();
    auto *screen=QGuiApplication::screenAt(QCursor::pos()); if(!screen) screen=QGuiApplication::primaryScreen();
    if(screen) {
        window_->setScreen(screen);
        bindScreen(screen);
    }
    setStatus({}); emit appearanceChanged(); emit motionPreferencesChanged(); window_->show();
    if(QGuiApplication::platformName()!=QStringLiteral("offscreen")) window_->raise();
    window_->requestActivate();
    if(window_->isActive()) activatedThisShow_=true;
    if(application_) application_->setHostVisible(true);
}
void QuickPanelHost::hidePanel() {
    ++showCycle_;
    activatedThisShow_=false;
    if(application_) { if(!publicationHide_) application_->cancelPublication(); application_->setHostVisible(false); }
    if(window_) window_->hide();
}
void QuickPanelHost::togglePanel() { if(window_ && window_->isVisible()) hidePanel(); else showPanel(); }
bool QuickPanelHost::eventFilter(QObject *object,QEvent *event) {
    if(object==window_ && event->type()==QEvent::Hide && application_) {
        if(!publicationHide_) application_->cancelPublication();
        application_->setHostVisible(false);
    }
    return QObject::eventFilter(object,event);
}
bool QuickPanelHost::pasteItem(const QString &id,bool plainText) {
    if(!application_ || !window_ || !window_->isVisible()) return false;
    setStatus({});
    application_->cancelPublication();
    const bool autoPaste=MPasteSettings::getInst()->isAutoPaste();
    const WId target=autoPaste ? target_ : WId(0);
    if(autoPaste && !target) { setStatus(tr("未找到可粘贴的目标窗口，请重新唤起面板")); return false; }
    const QString board=selectedBoard_;
    const bool accepted=application_->requestItemClipboard(board,id,plainText,target,this,[this,board,id,target] {
        if(!application_) return;
        publicationHide_=true; hidePanel(); publicationHide_=false;
        application_->pasteToTarget(target);
        if(auto *session=application_->board(board)) session->moveItemByNameToFirst(id);
    });
    if(!accepted) setStatus(tr("条目已不可用，请重新选择"));
    return accepted;
}
void QuickPanelHost::preparePreview(const QString &id) {
    if(auto *model=models_.value(selectedBoard_)) model->ensurePreview(id);
}
