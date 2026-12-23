#include "QuickPanelHost.h"
#include "utils/HotKeyManager.h"
#include "utils/MPasteSettings.h"
#include "utils/RuntimeProfile.h"

QVariantMap QuickPanelHost::clipboardPreferences() const {
    const auto *settings = MPasteSettings::getInst();
    return {{QStringLiteral("plain"), settings->plainTextByDefault()},
            {QStringLiteral("control"), settings->useControlForNumbers()},
            {QStringLiteral("automaticOcr"), settings->isAutoOcr()},
#ifdef Q_OS_WIN
            {QStringLiteral("shortcutSupport"), true},
#endif
            {QStringLiteral("shortcuts"), RuntimeProfile::desktopIntegrationEnabled()
                ? collectHotkey_ != nullptr : settings->stackShortcuts()}};
}

bool QuickPanelHost::configureStackShortcuts(bool enabled) {
    if (!RuntimeProfile::desktopIntegrationEnabled()) return true;
    if (enabled == bool(collectHotkey_)) return true;
    if (!enabled) {
        delete collectHotkey_;
        delete nextHotkey_;
        collectHotkey_ = nextHotkey_ = nullptr;
        return true;
    }
#ifdef Q_OS_WIN
    const QKeySequence collectKeys(QStringLiteral("Ctrl+Alt+Shift+C"));
    const QKeySequence nextKeys(QStringLiteral("Ctrl+Alt+Shift+V"));
    const QKeySequence panelKeys(MPasteSettings::getInst()->getShortcutStr());
    if (panelKeys == collectKeys || panelKeys == nextKeys) return false;
    auto collect = std::make_unique<HotkeyManager>(this);
    auto next = std::make_unique<HotkeyManager>(this);
    if (!collect->registerHotkey(collectKeys) || !next->registerHotkey(nextKeys)) return false;
    collectHotkey_ = collect.release();
    nextHotkey_ = next.release();
    connect(collectHotkey_, &HotkeyManager::hotkeyPressed, this, [this] {
        if (!setPasteStackCollecting(!isPasteStackCollecting())) setStatus(tr("采集已暂停或队列正在粘贴"));
        else setStatus({});
        emit floatingStackRequested();
    });
    connect(nextHotkey_, &HotkeyManager::hotkeyPressed, this, [this] {
        if (!pasteStackCount()) setStatus(tr("粘贴队列为空"));
        else if (!pasteNextFromStack() && status().isEmpty()) setStatus(tr("当前窗口无法粘贴，请重试"));
        emit floatingStackRequested();
    });
    return true;
#else
    return false;
#endif
}

bool QuickPanelHost::setClipboardPreferences(bool plain, bool control, bool automaticOcr, bool shortcuts) {
    auto *settings = MPasteSettings::getInst();
    const bool previous = collectHotkey_ != nullptr;
    if (!configureStackShortcuts(shortcuts)) return false;
    if (!settings->setClipboardPreferences(plain, control, automaticOcr, shortcuts)) {
        configureStackShortcuts(previous);
        return false;
    }
    emit clipboardPreferencesChanged();
    return true;
}

void QuickPanelHost::setStackTextMode(int mode) {
    if (mode < 0 || mode > 2 || stackTextMode_ == mode) return;
    stackTextMode_ = mode;
    emit stackTextModeChanged();
}

QString QuickPanelHost::captureStatus() const {
    if (!capturePaused()) return tr("正在采集");
    const int seconds = application_->captureSecondsRemaining();
    if (seconds < 0) return tr("已暂停，等待手动恢复");
    return tr("已暂停，还剩 %1:%2").arg(seconds / 60).arg(seconds % 60, 2, 10, QLatin1Char('0'));
}

bool QuickPanelHost::capturePaused() const { return application_ && application_->isCapturePaused(); }
bool QuickPanelHost::pauseCaptureFor(int seconds) { return application_ && application_->pauseCaptureFor(seconds); }
bool QuickPanelHost::historyOcrRunning() const { return application_ && application_->historyOcrRunning(); }
QString QuickPanelHost::historyOcrStatus() const { return application_ ? application_->historyOcrStatus() : QString(); }

bool QuickPanelHost::toggleHistoryOcr() {
    if (!application_) return false;
    if (!historyOcrRunning()) return application_->startHistoryOcr();
    application_->stopHistoryOcr();
    return true;
}
