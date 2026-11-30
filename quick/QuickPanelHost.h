// input: Window-independent application commands.
// output: Independent top-level Quick surface, commands always resolve stable IDs.
// pos: Optional Quick top-level surface.
// update: Keep quick/README.md in sync.
#pragma once
#include <QObject>
#include <QQuickWindow>
#include <QSortFilterProxyModel>
#include "app/ClipboardApplication.h"
#include "ClipboardQuickModel.h"
class QQmlApplicationEngine;
class QScreen;
class QuickPanelHost final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QAbstractItemModel* itemModel READ displayModel NOTIFY boardChanged)
    Q_PROPERTY(QStringList boardIds READ boardIds CONSTANT)
    Q_PROPERTY(QVariantList navigationBoards READ navigationBoards CONSTANT)
    Q_PROPERTY(QString selectedBoard READ selectedBoard NOTIFY boardChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QString searchQuery READ filterText NOTIFY searchChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(bool dark READ dark NOTIFY appearanceChanged)
    Q_PROPERTY(bool animationsEnabled READ animationsEnabled NOTIFY motionPreferencesChanged)
    Q_PROPERTY(QString uiFontFamily READ uiFontFamily CONSTANT)
public:
    explicit QuickPanelHost(ClipboardApplication *,QObject *parent=nullptr);
    ~QuickPanelHost() override;
    bool initialize(QString *error=nullptr);
    QQuickWindow *window() const { return window_; }
    QSortFilterProxyModel *displayModel() const { return filter_; }
    QString filterText() const { return filterText_; }
    QStringList boardIds() const;
    QVariantList navigationBoards() const;
    QString selectedBoard() const { return selectedBoard_; }
    QString status() const { return status_; }
    bool dark() const;
    bool loading() const { return loadingBoards_.value(selectedBoard_,false); }
    bool animationsEnabled() const;
    QString uiFontFamily() const { return uiFontFamily_; }
    Q_INVOKABLE void selectBoard(const QString &);
    Q_INVOKABLE void setSearch(const QString &);
    Q_INVOKABLE void showPanel();
    Q_INVOKABLE void hidePanel();
    Q_INVOKABLE bool pasteItem(const QString &,bool plainText=false);
    Q_INVOKABLE void preparePreview(const QString &);
    void togglePanel();
signals:
    void boardChanged();
    void statusChanged();
    void searchChanged();
    void loadingChanged();
    void appearanceChanged();
    void motionPreferencesChanged();
protected:
    bool eventFilter(QObject *,QEvent *) override;
private:
    void setStatus(const QString &);
    void bindScreen(QScreen *);
    void applyPanelGeometry();
    QPointer<ClipboardApplication> application_;
    std::shared_ptr<ClipboardImageCache> images_;
    QMap<QString,ClipboardQuickModel*> models_;
    QMap<QString,bool> loadingBoards_;
    QSortFilterProxyModel *filter_;
    QString selectedBoard_,filterText_,status_;
    std::unique_ptr<QQmlApplicationEngine> engine_;
    QPointer<QQuickWindow> window_;
    QString uiFontFamily_;
    QPointer<QScreen> geometryScreen_;
    QMetaObject::Connection availableGeometryConnection_;
    WId target_=0;
    bool publicationHide_=false;
    bool activatedThisShow_=false;
    quint64 showCycle_=0;
};
