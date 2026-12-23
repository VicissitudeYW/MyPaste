// input: 依赖相关 Qt/标准库类型与同层或跨层前置声明。
// output: 设置页接口、完整快捷键文字、自然尺寸与工作区滚动适配，以及共享历史保留内容及本地存储。
// pos: widget 层中的 MPasteSettingsWidget 接口定义。
// update: 修改本文件时，同步更新文件头注释与所属目录 README.md。
#ifndef MPASTESETTINGSWIDGET_H
#define MPASTESETTINGSWIDGET_H

#include <QDialog>
#include <QList>
#include <QMetaObject>
#include <QPoint>
#include <QPointer>

class ToggleSwitch;
class HistoryRetentionSettingsWidget;
class QGridLayout;
class QLabel;
class QComboBox;
class QLineEdit;
class QPushButton;
class QScreen;
class QScrollArea;
class QToolButton;
class QWindow;

namespace Ui {
class MPasteSettingsWidget;
}

class MPasteSettingsWidget : public QDialog
{
    Q_OBJECT

public:
    explicit MPasteSettingsWidget(QWidget *parent = nullptr);
    ~MPasteSettingsWidget();
    void applyTheme(bool dark);
    // 0 General, 1 Shortcuts, 2 Storage, 3 Privacy, 4 Text recognition, 5 About.
    void showPage(int page);
#ifdef MPASTE_BUILD_TESTS
    void setTestAvailableGeometry(const QRect &geometry);
#endif

signals:
    void shortcutChanged(const QString &newShortcut);
    // About → "Show the guide again".
    void onboardingRequested();
    void themeChanged();
    void saveDirChanged();
    void itemScaleChanged(int itemScale);
    void historyViewModeChanged();

public slots:
    void accept() override;

protected:
    void showEvent(QShowEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    // A pill segment of the combo's choices, kept in step with it both ways.
    QWidget *makeSegmentFor(QComboBox *combo, QWidget *parent);
    // The card styles as pictured choices, driving cardStyleCombo_.
    QWidget *makeCardStyleChoices(QWidget *parent);
    void updateCardStyleColumns(int columns);
    void fitToScreen();
    void loadSettings();
    void saveAllSettings();

    Ui::MPasteSettingsWidget *ui;
    QWidget *titleBar_ = nullptr;
    QScrollArea *contentScroll_ = nullptr;
    QPointer<QWindow> screenWindow_;
    QPointer<QScreen> geometryScreen_;
    QMetaObject::Connection screenChangedConnection_;
    QMetaObject::Connection availableGeometryConnection_;
    ToggleSwitch *toggleSwitch_;
    ToggleSwitch *autoStartSwitch_;
    QLabel *pasteShortcutLabel_ = nullptr;
    QComboBox *pasteShortcutCombo_ = nullptr;
    QLabel *activationLayoutLabel_ = nullptr;
    QComboBox *activationLayoutCombo_ = nullptr;
    QLabel *themeLabel_ = nullptr;
    QComboBox *themeCombo_ = nullptr;
    QLabel *cardStyleLabel_ = nullptr;
    QComboBox *cardStyleCombo_ = nullptr;
    QGridLayout *cardStyleLayout_ = nullptr;
    QList<QToolButton *> cardStyleButtons_;
    int cardStyleColumns_ = 0;
    HistoryRetentionSettingsWidget *retentionSettings_ = nullptr;
    QLabel *syncLabel_ = nullptr;
    QLineEdit *syncPathEdit_ = nullptr;
    QPushButton *syncOpenButton_ = nullptr;
    QPushButton *syncChangeButton_ = nullptr;
    QLabel *ocrLabel_ = nullptr;
    QComboBox *ocrBackendCombo_ = nullptr;
    QLabel *autoOcrLabel_ = nullptr;
    ToggleSwitch *autoOcrSwitch_ = nullptr;
    // Linux: what recognition on this computer still needs, with a button
    // that copies the install command; hidden when it is ready.
    class QButtonGroup *navGroup_ = nullptr;
    class QStackedWidget *pageStack_ = nullptr;
    QWidget *ocrStatusRow_ = nullptr;
    void refreshOcrStatus();
    // Linux: which model recognition on this computer uses, and the row that
    // downloads the larger one.
    QLabel *ocrModelLabel_ = nullptr;
    QComboBox *ocrModelCombo_ = nullptr;
    QWidget *ocrModelRow_ = nullptr;
    class OcrModelDownloader *ocrModelDownloader_ = nullptr;
    void refreshOcrModelRow(const QString &error = QString());
    ToggleSwitch *sensitiveSwitch_ = nullptr;
    ToggleSwitch *linkPreviewSwitch_ = nullptr;
    ToggleSwitch *captureExclusionSwitch_ = nullptr;
    QLineEdit *ignoredAppsEdit_ = nullptr;
    QLabel *baiduApiKeyLabel_ = nullptr;
    QLineEdit *baiduApiKeyEdit_ = nullptr;
    QLabel *baiduSecretKeyLabel_ = nullptr;
    QLineEdit *baiduSecretKeyEdit_ = nullptr;
    QPoint dragPos_;
    bool darkTheme_ = false;
#ifdef MPASTE_BUILD_TESTS
    QRect testAvailableGeometry_;
#endif
};

#endif // MPASTESETTINGSWIDGET_H
