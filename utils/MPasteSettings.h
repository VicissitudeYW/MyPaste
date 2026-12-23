// input: Qt settings values and the selected startup profile.
// output: Checked clipboard preferences, motion, retention and privacy settings.
// pos: utils 层中的 MPasteSettings 接口定义。
// update: 修改本文件时，同步更新文件头注释与所属目录 README.md。
//
// Created by ragdoll on 2021/5/24.
//

#ifndef MPASTE_MPASTESETTINGS_H
#define MPASTE_MPASTESETTINGS_H

#include <QDateTime>
#include <QString>
#include <QNetworkProxy>

class MPasteSettings : public QObject {
    Q_OBJECT

public:
    enum PasteShortcutMode { AutoPasteShortcut = 0, CtrlVShortcut, ShiftInsertShortcut, CtrlShiftVShortcut, AltInsertShortcut };
    enum HistoryRetentionUnit { RetentionDays = 0, RetentionWeeks, RetentionMonths, RetentionYears, RetentionForever };
    enum ThemeMode { ThemeSystem = 0, ThemeLight, ThemeDark };
    enum PanelAnimationStyle { PanelAnimationOff = 0, PanelAnimationFade, PanelAnimationSlide, PanelAnimationScale };
    enum HistoryViewMode { ViewModePaged = 0, ViewModeContinuous };
    enum OcrBackend { OcrWindowsBuiltin = 0, OcrBaiduApi = 1 };
    // What the activation shortcut opens: the bottom panel or the stack by the caret.
    enum ActivationLayout { LayoutPanel = 0, LayoutStack = 1 };
    // How cards look: Still (neutral, content first) or Aurora (the app's colour as light).
    enum CardStyle { CardStill = 0, CardAurora = 1, CardPoster = 2, CardGlow = 3, CardBorealis = 4 };

    static MPasteSettings* getInst();

    static const QString CLIPBOARD_CATEGORY_NAME;
    static const QString CLIPBOARD_CATEGORY_COLOR;
    static const QString STAR_CATEGORY_NAME;
    static const QString STAR_CATEGORY_COLOR;

    const QString &getSaveDir() const;
    void setSaveDir(const QString &dir);

    int getMaxSize() const;
    int getHistoryRetentionValue() const;
    HistoryRetentionUnit getHistoryRetentionUnit() const;
    QDateTime historyRetentionCutoff(const QDateTime &reference = QDateTime::currentDateTime()) const;
    static QDateTime historyRetentionCutoff(int value, HistoryRetentionUnit unit, const QDateTime &reference);
    static bool validateHistoryRetention(int value, HistoryRetentionUnit unit,
                                        const QDateTime &reference, QString *error = nullptr);
    static bool historyRetentionShortens(int oldValue, HistoryRetentionUnit oldUnit,
                                        int newValue, HistoryRetentionUnit newUnit,
                                        const QDateTime &reference);
    bool configureHistoryRetention(int value, HistoryRetentionUnit unit, QString *error = nullptr,
                                   const QDateTime &reference = QDateTime::currentDateTime());
    QString getHistoryRetentionConfigurationError() const;

    QNetworkProxy::ProxyType getProxyType() const;

    const QString &getProxyHost() const;

    int getPort() const;

    bool isAutoPaste() const;

    void setAutoPaste(bool autoPaste);

    PasteShortcutMode getPasteShortcutMode() const;
    void setPasteShortcutMode(PasteShortcutMode mode);
    static QString pasteShortcutModeLabel(PasteShortcutMode mode);

    const QString &getShortcutStr() const;

    ActivationLayout getActivationLayout() const;
    CardStyle getCardStyle() const;
    void setCardStyle(CardStyle style);
    void setActivationLayout(ActivationLayout layout);

    void setShortcutStr(const QString &shortcutStr);

    void setMaxSize(int maxSize);
    void setHistoryRetentionValue(int value);
    void setHistoryRetentionUnit(HistoryRetentionUnit unit);

    int getItemScale() const;
    void setItemScale(int itemScale);
    bool isPlaySound() const;
    void setPlaySound(bool playSound);

    ThemeMode getThemeMode() const;
    void setThemeMode(ThemeMode mode);
    PanelAnimationStyle panelAnimationStyle() const;
    int panelAnimationDuration() const { return panelAnimationDuration_; }
    bool panelInteractionMotion() const { return panelInteractionMotion_; }
    bool setPanelMotion(PanelAnimationStyle style, int duration, bool interactions);
    bool plainTextByDefault() const { return plainTextByDefault_; }
    bool useControlForNumbers() const { return useControlForNumbers_; }
    bool stackShortcuts() const { return stackShortcuts_; }
    bool setClipboardPreferences(bool plain, bool control, bool automaticOcr, bool shortcuts);
    qint64 capturePauseDeadline() const { return capturePauseDeadline_; }
    bool waitForLiveCopy() const { return waitForLiveCopy_; }
    bool setCapturePauseState(qint64 deadline, bool waitForLiveCopy);

    HistoryViewMode getHistoryViewMode() const;
    void setHistoryViewMode(HistoryViewMode mode);
    bool isDarkTheme() const;

    OcrBackend getOcrBackend() const;
    void setOcrBackend(OcrBackend backend);
    const QString &getBaiduOcrApiKey() const;
    void setBaiduOcrApiKey(const QString &key);
    const QString &getBaiduOcrSecretKey() const;
    void setBaiduOcrSecretKey(const QString &key);
    bool isAutoOcr() const;
    // Linux, recognition on this computer: "tiny" (in the package) or "small" (downloaded).
    QString getOcrLocalModel() const;
    // The first-run guide shown: 0 never, 1 this one. Settings from before
    // the guide count as seen, so an upgrade does not show it.
    int getOnboardingVersion() const;
    void setOnboardingVersion(int version);
    void setOcrLocalModel(const QString &model);
    void setAutoOcr(bool enabled);

    // Privacy: content a password manager marks as not for history, and
    // anything copied from the listed apps, is never recorded.
    bool isSkipSensitive() const;
    void setSkipSensitive(bool enabled);
    const QStringList &getIgnoredApps() const;
    void setIgnoredApps(const QStringList &apps);
    bool isIgnoredApp(const QString &appName) const;
    // Link cards read the page they point to (title, picture). Off by default:
    // it sends every copied address to its site.
    bool isFetchLinkPreviews() const;
    void setFetchLinkPreviews(bool enabled);
    bool isExcludeFromCapture() const;
    void setExcludeFromCapture(bool enabled);
    bool isTerminalTitle(const QString &title);

    int getCurrFocusWinId() const;

    void setCurrFocusWinId(int currFocusWinId);

    void saveSettings();

signals:
    void themeModeChanged(MPasteSettings::ThemeMode mode);
    void cardStyleChanged(MPasteSettings::CardStyle style);
    void excludeFromCaptureChanged(bool enabled);
    void privacySettingsChanged();
    void historyRetentionConfigurationChanged();

private:
    MPasteSettings();
    void loadSettings();

    QStringList terminalNames;

    const QString profileSettingsFile;
    const QString profileSaveDir;
    QString saveDir;
    int maxSize;
    int historyRetentionValue;
    HistoryRetentionUnit historyRetentionUnit;
    bool historyRetentionConfigurationInvalid = false;

    QNetworkProxy::ProxyType proxyType;
    QString proxyHost;
    int port;

    bool autoPaste;
    PasteShortcutMode pasteShortcutMode;
    QString shortcutStr;
    ActivationLayout activationLayout = LayoutPanel;
    CardStyle cardStyle = CardStill;
    int itemScale;
    bool playSound;
    ThemeMode themeMode;
    PanelAnimationStyle panelAnimationStyle_ = PanelAnimationFade;
    int panelAnimationDuration_ = 180;
    bool panelInteractionMotion_ = true;
    bool plainTextByDefault_ = false;
    bool useControlForNumbers_ = false;
    bool stackShortcuts_ = false;
    qint64 capturePauseDeadline_ = 0;
    bool waitForLiveCopy_ = false;
    HistoryViewMode historyViewMode;
    OcrBackend ocrBackend;
    QString baiduOcrApiKey;
    QString baiduOcrSecretKey;
    bool autoOcr = false;
    QString ocrLocalModel = QStringLiteral("tiny");
    int onboardingVersion = 0;
    bool skipSensitive = true;
    bool fetchLinkPreviews = false;
    bool excludeFromCapture = false;
    QStringList ignoredApps;

    int currFocusWinId;

    static MPasteSettings *inst;
};


#endif //MPASTE_MPASTESETTINGS_H
