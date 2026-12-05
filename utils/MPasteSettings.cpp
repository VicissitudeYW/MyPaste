// input: RuntimeProfile and either the original native settings or an isolated INI.
// output: Profile-local consent, checked calendar retention saves and privacy changes.
// pos: utils 层中的 MPasteSettings 实现文件。
// update: 修改本文件时，同步更新文件头注释与所属目录 README.md。
//
// Created by ragdoll on 2021/5/24.
//

#include "MPasteSettings.h"
#include "RuntimeProfile.h"
#include <QStandardPaths>
#include <QDir>
#include <iostream>
#include <QSettings>
#include <QGuiApplication>
#include <QPalette>
#include <QStyleHints>
#include <memory>
#include <QRegularExpression>

namespace {
std::unique_ptr<QSettings> openSettings(const QString &filename) {
    if (filename.isEmpty()) return std::make_unique<QSettings>(QStringLiteral("MPaste"), QStringLiteral("MPaste"));
    auto settings = std::make_unique<QSettings>(filename, QSettings::IniFormat);
    settings->setFallbacksEnabled(false);
    return settings;
}
const QStringList retentionKeys{QStringLiteral("main/historyRetentionValueV2"),
    QStringLiteral("main/historyRetentionUnitV2"), QStringLiteral("main/historyRetentionValue"),
    QStringLiteral("main/historyRetentionUnit")};

bool retentionInteger(const QVariant &raw, int minimum, int maximum, int *result) {
    const int type = raw.metaType().id();
    if (type != QMetaType::QString && type != QMetaType::Int && type != QMetaType::UInt
        && type != QMetaType::LongLong && type != QMetaType::ULongLong) return false;
    static const QRegularExpression integer(QStringLiteral("^[+-]?[0-9]+$"));
    const QString text = raw.toString();
    if (!integer.match(text).hasMatch()) return false;
    bool ok = false;
    const qlonglong value = text.toLongLong(&ok);
    if (!ok || value < minimum || value > maximum) return false;
    *result = static_cast<int>(value);
    return true;
}

QPair<int, int> retentionProjection(int value, MPasteSettings::HistoryRetentionUnit unit) {
    if (unit == MPasteSettings::RetentionYears)
        return {qMin(value * 12, 9999), MPasteSettings::RetentionMonths};
    if (unit == MPasteSettings::RetentionForever)
        return {9999, MPasteSettings::RetentionMonths};
    return {value, static_cast<int>(unit)};
}
}

MPasteSettings *MPasteSettings::inst = nullptr;

const QString MPasteSettings::CLIPBOARD_CATEGORY_NAME = "Clipboard";
const QString MPasteSettings::CLIPBOARD_CATEGORY_COLOR = "#4A90E2";

const QString MPasteSettings::STAR_CATEGORY_NAME = "Stared";
const QString MPasteSettings::STAR_CATEGORY_COLOR = "#fc9867";

MPasteSettings *MPasteSettings::getInst() {
    if (inst == nullptr) {
        MPasteSettings::inst = new MPasteSettings();
    }
    return inst;
}

const QString &MPasteSettings::getSaveDir() const {
    return saveDir;
}

void MPasteSettings::setSaveDir(const QString &dir) {
    saveDir = profileSaveDir.isEmpty() ? dir : profileSaveDir;
}

MPasteSettings::MPasteSettings()
    : profileSettingsFile(RuntimeProfile::settingsFile())
    , profileSaveDir(RuntimeProfile::dataDir())
    , saveDir(profileSaveDir.isEmpty() ? QDir::homePath() + QDir::separator() + ".MPaste" : profileSaveDir)
    , maxSize(-1)
    , historyRetentionValue(1)
    , historyRetentionUnit(RetentionMonths)
    , proxyType(QNetworkProxy::NoProxy)
    , ocrBackend(OcrWindowsBuiltin)
{
    this->proxyType = QNetworkProxy::HttpProxy;
    this->proxyHost = "127.0.0.1";
    this->port = 7890;

    this->autoPaste = true;
    this->pasteShortcutMode = AutoPasteShortcut;
#ifdef Q_OS_WIN
    this->shortcutStr = "Ctrl+Meta+Shift+V";
#else
    this->shortcutStr = "Alt+Q";
#endif
    this->itemScale = 100;
    this->playSound = true;
    this->themeMode = ThemeDark;
    this->historyViewMode = ViewModePaged;

    this->terminalNames << tr("Terminal");
    // Password managers, by the names their windows report (GNOME's app name,
    // the executable's description on Windows).
    this->ignoredApps = {QStringLiteral("Bitwarden"), QStringLiteral("KeePassXC"),
                         QStringLiteral("KeePass"), QStringLiteral("1Password")};

    this->loadSettings();

    // this helps to create the configuration file
    this->saveSettings();
}

int MPasteSettings::getMaxSize() const {
    return maxSize;
}

int MPasteSettings::getHistoryRetentionValue() const {
    return historyRetentionValue;
}

MPasteSettings::HistoryRetentionUnit MPasteSettings::getHistoryRetentionUnit() const {
    return historyRetentionUnit;
}

QDateTime MPasteSettings::historyRetentionCutoff(const QDateTime &reference) const {
    return historyRetentionCutoff(historyRetentionValue, historyRetentionUnit, reference);
}

QDateTime MPasteSettings::historyRetentionCutoff(int value, HistoryRetentionUnit unit,
                                               const QDateTime &reference) {
    if (value < 1 || value > 9999 || !reference.isValid()) return {};
    switch (unit) {
        case RetentionDays: return reference.addDays(-value);
        case RetentionWeeks: return reference.addDays(-qint64(value) * 7);
        case RetentionMonths: return reference.addMonths(-value);
        case RetentionYears: return reference.addYears(-value);
        case RetentionForever: return {};
    }
    return {};
}

bool MPasteSettings::validateHistoryRetention(int value, HistoryRetentionUnit unit,
                                             const QDateTime &reference, QString *error) {
    if (error) error->clear();
    if (value < 1 || value > 9999 || unit < RetentionDays || unit > RetentionForever) {
        if (error) *error = tr("Choose a whole retention value from 1 to 9999 and a supported unit.");
        return false;
    }
    if (!reference.isValid() || (unit != RetentionForever
            && !historyRetentionCutoff(value, unit, reference).isValid())) {
        if (error) *error = tr("The retention date could not be calculated. Check the date and retry.");
        return false;
    }
    return true;
}

bool MPasteSettings::historyRetentionShortens(int oldValue, HistoryRetentionUnit oldUnit,
                                             int newValue, HistoryRetentionUnit newUnit,
                                             const QDateTime &reference) {
    if (!validateHistoryRetention(oldValue, oldUnit, reference)
        || !validateHistoryRetention(newValue, newUnit, reference)
        || newUnit == RetentionForever) return false;
    return oldUnit == RetentionForever
        || historyRetentionCutoff(newValue, newUnit, reference)
            > historyRetentionCutoff(oldValue, oldUnit, reference);
}

QString MPasteSettings::getHistoryRetentionConfigurationError() const {
    return historyRetentionConfigurationInvalid
        ? tr("The saved retention configuration is invalid. History is kept forever until you explicitly save a valid policy.")
        : QString();
}

bool MPasteSettings::configureHistoryRetention(int value, HistoryRetentionUnit unit,
                                               QString *error, const QDateTime &reference) {
    if (!validateHistoryRetention(value, unit, reference, error)) return false;
    if (unit == RetentionForever) value = 1;
    const auto projected = retentionProjection(value, unit);
    const QVariantList values{value, static_cast<int>(unit), projected.first, projected.second};
    const auto backend = openSettings(profileSettingsFile);
    QSettings &settings = *backend;
    QVariantList oldValues;
    QList<bool> existed;
    for (const QString &key : retentionKeys) {
        existed.append(settings.contains(key));
        oldValues.append(settings.value(key));
    }
    for (int index = 0; index < retentionKeys.size(); ++index)
        settings.setValue(retentionKeys.at(index), values.at(index));
    settings.sync();
    if (settings.status() != QSettings::NoError) {
        for (int index = 0; index < retentionKeys.size(); ++index) {
            if (existed.at(index)) settings.setValue(retentionKeys.at(index), oldValues.at(index));
            else settings.remove(retentionKeys.at(index));
        }
        settings.sync();
        if (error) *error = tr("History retention could not be saved. Check profile permissions and retry.");
        return false;
    }
    historyRetentionValue = value;
    historyRetentionUnit = unit;
    historyRetentionConfigurationInvalid = false;
    emit historyRetentionConfigurationChanged();
    return true;
}

QNetworkProxy::ProxyType MPasteSettings::getProxyType() const {
    return proxyType;
}

const QString &MPasteSettings::getProxyHost() const {
    return proxyHost;
}

int MPasteSettings::getPort() const {
    return port;
}

void MPasteSettings::loadSettings() {
    const auto backend = openSettings(profileSettingsFile);
    QSettings &settings = *backend;
    // Settings with no guide mark are from before the guide: seen.
    this->onboardingVersion = settings.value("main/onboardingVersion", settings.allKeys().isEmpty() ? 0 : 1).toInt();

    // maxSize is no longer configurable via UI; remove stale registry
    // key and keep the field at its default (-1 = disabled).
    if (settings.contains("main/historySize")) {
        settings.remove("main/historySize");
    }
    const bool hasValueV2 = settings.contains(retentionKeys.at(0));
    const bool hasUnitV2 = settings.contains(retentionKeys.at(1));
    const bool hasOldValue = settings.contains(retentionKeys.at(2));
    const bool hasOldUnit = settings.contains(retentionKeys.at(3));
    if (settings.status() != QSettings::NoError) {
        historyRetentionValue = 1;
        historyRetentionUnit = RetentionForever;
        historyRetentionConfigurationInvalid = true;
    } else if (hasValueV2 || hasUnitV2 || hasOldValue || hasOldUnit) {
        int valueV2 = 0, unitV2 = 0, oldValue = 0, oldUnit = 0;
        const bool oldValid = hasOldValue && hasOldUnit
            && retentionInteger(settings.value(retentionKeys.at(2)), 1, 9999, &oldValue)
            && retentionInteger(settings.value(retentionKeys.at(3)), 0, 2, &oldUnit);
        const bool v2Valid = hasValueV2 && hasUnitV2
            && retentionInteger(settings.value(retentionKeys.at(0)), 1, 9999, &valueV2)
            && retentionInteger(settings.value(retentionKeys.at(1)), 0, 4, &unitV2);
        if (oldValid && ((!hasValueV2 && !hasUnitV2) || v2Valid)) {
            const bool useV2 = v2Valid && retentionProjection(valueV2,
                static_cast<HistoryRetentionUnit>(unitV2)) == qMakePair(oldValue, oldUnit);
            historyRetentionValue = useV2 ? valueV2 : oldValue;
            historyRetentionUnit = static_cast<HistoryRetentionUnit>(useV2 ? unitV2 : oldUnit);
        } else {
            historyRetentionValue = 1;
            historyRetentionUnit = RetentionForever;
            historyRetentionConfigurationInvalid = true;
        }
    }
    setSaveDir(settings.value("main/saveDir", this->saveDir).toString());
    this->autoPaste = settings.value("main/autoPaste", this->autoPaste).toBool();
    this->pasteShortcutMode = static_cast<PasteShortcutMode>(settings.value("main/pasteShortcutMode", static_cast<int>(this->pasteShortcutMode)).toInt());
    this->activationLayout = settings.value("main/activationLayout", static_cast<int>(LayoutPanel)).toInt() == LayoutStack
        ? LayoutStack : LayoutPanel;
    this->shortcutStr = settings.value("main/shortcut", this->shortcutStr).toString();
    this->itemScale = settings.value("main/itemScale", this->itemScale).toInt();
    this->playSound = settings.value("main/playSound", this->playSound).toBool();
    const int savedCardStyle = settings.value("main/cardStyle", static_cast<int>(CardStill)).toInt();
    this->cardStyle = savedCardStyle >= CardStill && savedCardStyle <= CardBorealis ? static_cast<CardStyle>(savedCardStyle) : CardStill;
    this->themeMode = static_cast<ThemeMode>(
        settings.value("main/themeMode", static_cast<int>(this->themeMode)).toInt());
    this->historyViewMode = static_cast<HistoryViewMode>(
        settings.value("main/historyViewMode", static_cast<int>(this->historyViewMode)).toInt());
    this->ocrBackend = static_cast<OcrBackend>(
        settings.value("ocr/backend", static_cast<int>(this->ocrBackend)).toInt());
    this->baiduOcrApiKey = settings.value("ocr/baiduApiKey").toString();
    this->baiduOcrSecretKey = settings.value("ocr/baiduSecretKey").toString();
    this->autoOcr = settings.value("ocr/autoOcr", false).toBool();
    this->ocrLocalModel = settings.value("ocr/localModel", QStringLiteral("tiny")).toString();
    this->skipSensitive = settings.value("privacy/skipSensitive", this->skipSensitive).toBool();
    setIgnoredApps(settings.value("privacy/ignoredApps", this->ignoredApps).toStringList());
    this->fetchLinkPreviews = settings.value("privacy/fetchLinkPreviews", this->fetchLinkPreviews).toBool();
    this->excludeFromCapture = settings.value("privacy/excludeFromCapture", this->excludeFromCapture).toBool();
    this->localWritingEnabled = settings.value("localWriting/enabled", false).toBool();
    this->localRelatedItemsEnabled = settings.value("localWriting/relatedEnabled", false).toBool();
    this->localWritingEnginePath = settings.value("localWriting/enginePath").toString();
    this->localWritingModelPath = settings.value("localWriting/modelPath").toString();
    this->folderShareFolder = settings.value("folderSharing/folder").toString();
    this->folderSharePublisherId = settings.value("folderSharing/publisherId").toString();
}

void MPasteSettings::saveSettings() {
    const auto backend = openSettings(profileSettingsFile);
    QSettings &settings = *backend;

    // maxSize is no longer persisted — only retention-based cleanup is active.
    settings.setValue("main/saveDir", this->saveDir);
    settings.setValue("main/autoPaste", this->autoPaste);
    settings.setValue("main/pasteShortcutMode", static_cast<int>(this->pasteShortcutMode));
    settings.setValue("main/activationLayout", static_cast<int>(this->activationLayout));
    settings.setValue("main/shortcut", this->shortcutStr);
    settings.setValue("main/itemScale", this->itemScale);
    settings.setValue("main/playSound", this->playSound);
    settings.setValue("main/themeMode", static_cast<int>(this->themeMode));
    settings.setValue("main/cardStyle", static_cast<int>(this->cardStyle));
    settings.setValue("main/historyViewMode", static_cast<int>(this->historyViewMode));
    settings.setValue("ocr/backend", static_cast<int>(this->ocrBackend));
    settings.setValue("ocr/baiduApiKey", this->baiduOcrApiKey);
    settings.setValue("ocr/baiduSecretKey", this->baiduOcrSecretKey);
    settings.setValue("ocr/autoOcr", this->autoOcr);
    settings.setValue("ocr/localModel", this->ocrLocalModel);
    settings.setValue("main/onboardingVersion", this->onboardingVersion);
    settings.setValue("privacy/skipSensitive", this->skipSensitive);
    settings.setValue("privacy/ignoredApps", this->ignoredApps);
    settings.setValue("privacy/fetchLinkPreviews", this->fetchLinkPreviews);
    settings.setValue("privacy/excludeFromCapture", this->excludeFromCapture);
    settings.setValue("localWriting/enabled", this->localWritingEnabled);
    settings.setValue("localWriting/relatedEnabled", this->localRelatedItemsEnabled);
    settings.setValue("localWriting/enginePath", this->localWritingEnginePath);
    settings.setValue("localWriting/modelPath", this->localWritingModelPath);
    settings.setValue("folderSharing/folder", this->folderShareFolder);
    settings.setValue("folderSharing/publisherId", this->folderSharePublisherId);
}

const QString &MPasteSettings::getFolderShareFolder() const {
    return folderShareFolder;
}

void MPasteSettings::setFolderShareFolder(const QString &path) {
    folderShareFolder = path;
}

const QString &MPasteSettings::getFolderSharePublisherId() const {
    return folderSharePublisherId;
}

void MPasteSettings::setFolderSharePublisherId(const QString &id) {
    folderSharePublisherId = id;
}

bool MPasteSettings::isLocalWritingEnabled() const {
    return localWritingEnabled;
}

void MPasteSettings::setLocalWritingEnabled(bool enabled) {
    if (localWritingEnabled == enabled) return;
    localWritingEnabled = enabled;
    emit localWritingConfigurationChanged();
}

bool MPasteSettings::isLocalRelatedItemsEnabled() const {
    return localRelatedItemsEnabled;
}

void MPasteSettings::setLocalRelatedItemsEnabled(bool enabled) {
    if (localRelatedItemsEnabled == enabled) return;
    localRelatedItemsEnabled = enabled;
    emit localWritingConfigurationChanged();
}

bool MPasteSettings::configureLocalWriting(bool writingEnabled, bool relatedEnabled,
                                          const QString &enginePath, const QString &modelPath,
                                          QString *error) {
    if (error) error->clear();
    const auto backend = openSettings(profileSettingsFile);
    QSettings &settings = *backend;
    const QStringList keys{QStringLiteral("localWriting/enabled"),
        QStringLiteral("localWriting/relatedEnabled"), QStringLiteral("localWriting/enginePath"),
        QStringLiteral("localWriting/modelPath")};
    const QVariantList values{writingEnabled, relatedEnabled, enginePath, modelPath};
    QVariantList oldValues;
    QList<bool> existed;
    for (const QString &key : keys) {
        existed.append(settings.contains(key));
        oldValues.append(settings.value(key));
    }
    for (int index = 0; index < keys.size(); ++index)
        settings.setValue(keys.at(index), values.at(index));
    settings.sync();
    if (settings.status() != QSettings::NoError) {
        for (int index = 0; index < keys.size(); ++index) {
            if (existed.at(index)) settings.setValue(keys.at(index), oldValues.at(index));
            else settings.remove(keys.at(index));
        }
        settings.sync();
        if (error) *error = tr("Local model settings could not be saved. Check profile permissions and retry.");
        return false;
    }
    const bool changed = localWritingEnabled != writingEnabled
        || localRelatedItemsEnabled != relatedEnabled || localWritingEnginePath != enginePath
        || localWritingModelPath != modelPath;
    localWritingEnabled = writingEnabled;
    localRelatedItemsEnabled = relatedEnabled;
    localWritingEnginePath = enginePath;
    localWritingModelPath = modelPath;
    if (changed) emit localWritingConfigurationChanged();
    return true;
}

const QString &MPasteSettings::getLocalWritingEnginePath() const {
    return localWritingEnginePath;
}

void MPasteSettings::setLocalWritingEnginePath(const QString &path) {
    if (localWritingEnginePath == path) return;
    localWritingEnginePath = path;
    emit localWritingConfigurationChanged();
}

const QString &MPasteSettings::getLocalWritingModelPath() const {
    return localWritingModelPath;
}

void MPasteSettings::setLocalWritingModelPath(const QString &path) {
    if (localWritingModelPath == path) return;
    localWritingModelPath = path;
    emit localWritingConfigurationChanged();
}

bool MPasteSettings::isFetchLinkPreviews() const {
    return fetchLinkPreviews;
}

void MPasteSettings::setFetchLinkPreviews(bool enabled) {
    fetchLinkPreviews = enabled;
}

bool MPasteSettings::isExcludeFromCapture() const {
    return excludeFromCapture;
}

void MPasteSettings::setExcludeFromCapture(bool enabled) {
    if (excludeFromCapture == enabled) {
        return;
    }
    excludeFromCapture = enabled;
    emit excludeFromCaptureChanged(enabled);
}

bool MPasteSettings::isSkipSensitive() const {
    return skipSensitive;
}

void MPasteSettings::setSkipSensitive(bool enabled) {
    if (skipSensitive == enabled) return;
    skipSensitive = enabled;
    emit privacySettingsChanged();
}

const QStringList &MPasteSettings::getIgnoredApps() const {
    return ignoredApps;
}

void MPasteSettings::setIgnoredApps(const QStringList &apps) {
    QStringList cleaned;
    for (const QString &app : apps) {
        const QString name = app.trimmed();
        if (!name.isEmpty() && !cleaned.contains(name, Qt::CaseInsensitive)) {
            cleaned << name;
        }
    }
    if (ignoredApps == cleaned) return;
    ignoredApps = cleaned;
    emit privacySettingsChanged();
}

bool MPasteSettings::isIgnoredApp(const QString &appName) const {
    const QString name = appName.trimmed();
    return !name.isEmpty() && ignoredApps.contains(name, Qt::CaseInsensitive);
}

bool MPasteSettings::isAutoPaste() const {
    return autoPaste;
}

void MPasteSettings::setAutoPaste(bool autoPaste) {
    MPasteSettings::autoPaste = autoPaste;
}

MPasteSettings::ActivationLayout MPasteSettings::getActivationLayout() const {
    return activationLayout;
}

void MPasteSettings::setActivationLayout(MPasteSettings::ActivationLayout layout) {
    activationLayout = layout;
}

MPasteSettings::CardStyle MPasteSettings::getCardStyle() const {
    return cardStyle;
}

void MPasteSettings::setCardStyle(MPasteSettings::CardStyle style) {
    if (cardStyle == style) {
        return;
    }
    cardStyle = style;
    emit cardStyleChanged(cardStyle);
}

MPasteSettings::PasteShortcutMode MPasteSettings::getPasteShortcutMode() const {
    return pasteShortcutMode;
}

void MPasteSettings::setPasteShortcutMode(MPasteSettings::PasteShortcutMode mode) {
    pasteShortcutMode = mode;
}

QString MPasteSettings::pasteShortcutModeLabel(MPasteSettings::PasteShortcutMode mode) {
    switch (mode) {
        case CtrlVShortcut:
            return QStringLiteral("Ctrl+V");
        case ShiftInsertShortcut:
            return QStringLiteral("Shift+Insert");
        case CtrlShiftVShortcut:
            return QStringLiteral("Ctrl+Shift+V");
        case AltInsertShortcut:
            return QStringLiteral("Alt+Insert");
        case AutoPasteShortcut:
        default:
            return QStringLiteral("Auto");
    }
}

const QString &MPasteSettings::getShortcutStr() const {
    return shortcutStr;
}

void MPasteSettings::setShortcutStr(const QString &shortcutStr) {
    MPasteSettings::shortcutStr = shortcutStr;
}

void MPasteSettings::setMaxSize(int maxSize) {
    MPasteSettings::maxSize = maxSize;
}

void MPasteSettings::setHistoryRetentionValue(int value) {
    historyRetentionValue = value;
}

void MPasteSettings::setHistoryRetentionUnit(MPasteSettings::HistoryRetentionUnit unit) {
    historyRetentionUnit = unit;
}

int MPasteSettings::getItemScale() const {
    return itemScale;
}

void MPasteSettings::setItemScale(int itemScale) {
    MPasteSettings::itemScale = itemScale;
}

bool MPasteSettings::isPlaySound() const {
    return playSound;
}

void MPasteSettings::setPlaySound(bool playSound) {
    MPasteSettings::playSound = playSound;
}

MPasteSettings::ThemeMode MPasteSettings::getThemeMode() const {
    return themeMode;
}

void MPasteSettings::setThemeMode(MPasteSettings::ThemeMode mode) {
    if (themeMode == mode) {
        return;
    }
    themeMode = mode;
    emit themeModeChanged(themeMode);
}

MPasteSettings::HistoryViewMode MPasteSettings::getHistoryViewMode() const {
    return historyViewMode;
}

void MPasteSettings::setHistoryViewMode(HistoryViewMode mode) {
    if (historyViewMode == mode) {
        return;
    }
    historyViewMode = mode;
    saveSettings();
}

bool MPasteSettings::isDarkTheme() const {
    switch (themeMode) {
        case ThemeDark:
            return true;
        case ThemeLight:
            return false;
        case ThemeSystem:
        default:
            break;
    }

    if (auto *hints = QGuiApplication::styleHints()) {
        return hints->colorScheme() == Qt::ColorScheme::Dark;
    }

    const QColor windowColor = QGuiApplication::palette().color(QPalette::Window);
    return windowColor.lightness() < 128;
}

MPasteSettings::OcrBackend MPasteSettings::getOcrBackend() const { return ocrBackend; }
void MPasteSettings::setOcrBackend(OcrBackend backend) { ocrBackend = backend; }
const QString &MPasteSettings::getBaiduOcrApiKey() const { return baiduOcrApiKey; }
void MPasteSettings::setBaiduOcrApiKey(const QString &key) { baiduOcrApiKey = key; }
const QString &MPasteSettings::getBaiduOcrSecretKey() const { return baiduOcrSecretKey; }
void MPasteSettings::setBaiduOcrSecretKey(const QString &key) { baiduOcrSecretKey = key; }
bool MPasteSettings::isAutoOcr() const { return autoOcr; }
void MPasteSettings::setAutoOcr(bool enabled) { autoOcr = enabled; }
QString MPasteSettings::getOcrLocalModel() const { return ocrLocalModel; }
int MPasteSettings::getOnboardingVersion() const { return onboardingVersion; }
void MPasteSettings::setOnboardingVersion(int version) { onboardingVersion = version; }
void MPasteSettings::setOcrLocalModel(const QString &model) { ocrLocalModel = model; }

bool MPasteSettings::isTerminalTitle(const QString &title) {
    return this->terminalNames.contains(title);
}

int MPasteSettings::getCurrFocusWinId() const {
    return currFocusWinId;
}

void MPasteSettings::setCurrFocusWinId(int currFocusWinId) {
    MPasteSettings::currFocusWinId = currFocusWinId;
}
