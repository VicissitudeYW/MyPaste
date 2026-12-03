// input: WindowsPasteSession declaration, a caller-provided pre-send check, and Win32.
// output: Windows-only bounded focus restoration and guarded input dispatch.
// pos: Platform helper owned by ClipboardPasteController.
// update: Keep utils/README.md and Windows paste regressions in sync.
#include "WindowsPasteSession.h"
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <QDebug>
#include <QVector>
#include <utility>

namespace {
class NativeBackend final : public WindowsPasteSession::Backend {
public:
    WindowsPasteSession::Target identify(quintptr window) override {
        auto hwnd = reinterpret_cast<HWND>(window);
        if (!IsWindow(hwnd) || !IsWindowVisible(hwnd) || !IsWindowEnabled(hwnd)
            || GetAncestor(hwnd, GA_ROOT) != hwnd) return {};
        DWORD process = 0;
        const DWORD thread = GetWindowThreadProcessId(hwnd, &process);
        if (!thread || !process || process == GetCurrentProcessId()) return {};
        wchar_t name[256] = {};
        GetClassNameW(hwnd, name, 256);
        const QString className = QString::fromWCharArray(name);
        if (className == QStringLiteral("Shell_TrayWnd") || className == QStringLiteral("Shell_SecondaryTrayWnd")
            || className == QStringLiteral("Progman") || className == QStringLiteral("WorkerW")) return {};
        return {window, process, thread};
    }
    quintptr foreground() override { return reinterpret_cast<quintptr>(GetForegroundWindow()); }
    bool keysReleased() override {
        // Wait instead of manufacturing releases of the user's physical keys.
        for (int key : {VK_CONTROL, VK_SHIFT, VK_MENU, VK_LWIN, VK_RWIN, int('V'), VK_INSERT})
            if (GetAsyncKeyState(key) & 0x8000) return false;
        return true;
    }
    bool escapePressed() override { return (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0; }
    void activate(const WindowsPasteSession::Target &target) override {
        auto hwnd = reinterpret_cast<HWND>(target.window);
        if (IsIconic(hwnd)) ShowWindowAsync(hwnd, SW_RESTORE);
        SetForegroundWindow(hwnd);
    }
    bool send(const WindowsPasteSession::Target &target, MPasteSettings::PasteShortcutMode mode) override {
        wchar_t className[256] = {};
        GetClassNameW(reinterpret_cast<HWND>(target.window), className, 256);
        const QString name = QString::fromWCharArray(className);
        const bool terminal = name == QStringLiteral("ConsoleWindowClass") || name.contains(QStringLiteral("WindowsTerminal"));
        const auto sequence = WindowsPasteSession::keySequence(mode, terminal);
        QVector<INPUT> inputs(sequence.size());
        for (qsizetype i = 0; i < sequence.size(); ++i) {
            inputs[i] = {};
            inputs[i].type = INPUT_KEYBOARD;
            inputs[i].ki.wVk = sequence[i].key;
            inputs[i].ki.dwFlags = (sequence[i].up ? KEYEVENTF_KEYUP : 0)
                | (sequence[i].key == VK_INSERT ? KEYEVENTF_EXTENDEDKEY : 0);
        }
        if (inputs.isEmpty() || !(identify(target.window) == target) || !keysReleased()
            || foreground() != target.window) return false;
        // SendInput has no HWND parameter. Keep this check adjacent to the
        // single batch; receiver readback, not this return, proves delivery.
        const UINT inserted = SendInput(UINT(inputs.size()), inputs.data(), sizeof(INPUT));
        if (inserted == UINT(inputs.size())) return true;
        const DWORD error = GetLastError();
        // A partial prefix can contain a synthetic key-down without its up.
        // Release only our unmatched keys; never retry the paste chord.
        QList<quint16> down;
        for (UINT i = 0; i < inserted; ++i) {
            if (sequence[i].up) down.removeAll(sequence[i].key);
            else down.append(sequence[i].key);
        }
        QVector<INPUT> releases;
        for (auto it = down.crbegin(); it != down.crend(); ++it) {
            INPUT up{}; up.type = INPUT_KEYBOARD; up.ki.wVk = *it;
            up.ki.dwFlags = KEYEVENTF_KEYUP | (*it == VK_INSERT ? KEYEVENTF_EXTENDEDKEY : 0);
            releases.append(up);
        }
        if (!releases.isEmpty()) SendInput(UINT(releases.size()), releases.data(), sizeof(INPUT));
        qWarning() << "[windows-paste] input batch incomplete" << inserted << inputs.size() << "error" << error;
        return false;
    }
};
}

QList<WindowsPasteSession::KeyStroke> WindowsPasteSession::keySequence(MPasteSettings::PasteShortcutMode mode, bool terminal) {
    QList<quint16> modifiers;
    quint16 key = 'V';
    switch (mode) {
    case MPasteSettings::AutoPasteShortcut: modifiers = terminal ? QList<quint16>{VK_CONTROL,VK_SHIFT} : QList<quint16>{VK_CONTROL}; break;
    case MPasteSettings::CtrlVShortcut: modifiers = {VK_CONTROL}; break;
    case MPasteSettings::ShiftInsertShortcut: modifiers = {VK_SHIFT}; key = VK_INSERT; break;
    case MPasteSettings::CtrlShiftVShortcut: modifiers = {VK_CONTROL,VK_SHIFT}; break;
    case MPasteSettings::AltInsertShortcut: modifiers = {VK_MENU}; key = VK_INSERT; break;
    default: return {};
    }
    QList<KeyStroke> sequence;
    for (quint16 modifier : modifiers) sequence.append({modifier,false});
    sequence.append({key,false}); sequence.append({key,true});
    for (auto it = modifiers.crbegin(); it != modifiers.crend(); ++it) sequence.append({*it,true});
    return sequence;
}
bool WindowsPasteSession::sendToForeground(quintptr window, MPasteSettings::PasteShortcutMode mode) {
    NativeBackend backend;
    const Target target = backend.identify(window);
    return target.window && backend.send(target, mode);
}
WindowsPasteSession::WindowsPasteSession(QObject *parent)
    : WindowsPasteSession(std::make_unique<NativeBackend>(), parent) {}
WindowsPasteSession::WindowsPasteSession(std::unique_ptr<Backend> backend, QObject *parent,
                                       int timeoutMs, int intervalMs)
    : QObject(parent), backend_(std::move(backend)), timeoutMs_(timeoutMs) {
    timer_.setInterval(intervalMs);
    connect(&timer_, &QTimer::timeout, this, &WindowsPasteSession::tick);
}
void WindowsPasteSession::start(quintptr window, MPasteSettings::PasteShortcutMode mode) {
    start(backend_ ? backend_->identify(window) : Target{}, mode);
}
void WindowsPasteSession::start(const Target &target, MPasteSettings::PasteShortcutMode mode,
                               std::function<bool()> beforeSend, bool requireForeground) {
    const quint64 generation = ++generation_;
    cancel();
    if (generation != generation_) return;
    target_ = target;
    mode_ = mode;
    beforeSend_ = std::move(beforeSend);
    requireForeground_ = requireForeground;
    origin_ = backend_ ? backend_->foreground() : 0;
    targetSeen_ = false;
    activationAttempts_ = 0;
    lastActivationMs_ = -200;
    active_ = true;
    elapsed_.start();
    timer_.start();
}
void WindowsPasteSession::cancel() { if (active_) finish(Result::Cancelled); }
void WindowsPasteSession::finish(Result result) {
    timer_.stop();
    active_ = false;
    beforeSend_ = {};
    emit completed(result);
}
void WindowsPasteSession::tick() {
    if (!active_) return;
    if (!target_.window) { finish(Result::InvalidTarget); return; }
    if (!(backend_->identify(target_.window) == target_)) { finish(Result::TargetChanged); return; }
    if (backend_->escapePressed()) { finish(Result::Cancelled); return; }
    const quintptr foreground = backend_->foreground();
    if (foreground != target_.window
        && (requireForeground_ || targetSeen_ || (foreground && foreground != origin_))) {
        finish(Result::ForegroundChanged); return;
    }
    const bool released = backend_->keysReleased();
    if (elapsed_.elapsed() >= timeoutMs_) {
        finish(released ? Result::FocusTimeout : Result::ModifiersTimeout); return;
    }
    if (!released) return;
    if (foreground != target_.window) {
        if (activationAttempts_ < 3 && elapsed_.elapsed() - lastActivationMs_ >= 200) {
            ++activationAttempts_; lastActivationMs_ = elapsed_.elapsed();
            backend_->activate(target_);
        }
        return;
    }
    // Observe one stable turn after activation before the final native check.
    if (!targetSeen_) { targetSeen_ = true; return; }
    if (!(backend_->identify(target_.window) == target_)) { finish(Result::TargetChanged); return; }
    if (backend_->foreground() != target_.window) { finish(Result::ForegroundChanged); return; }
    const quint64 generation = generation_;
    const auto beforeSend = beforeSend_;
    const bool payloadUnchanged = !beforeSend || beforeSend();
    if (!active_ || generation != generation_) return;
    if (!payloadUnchanged) { finish(Result::ClipboardChanged); return; }
    const bool sent = backend_->send(target_, mode_);
    if (active_ && generation == generation_) finish(sent ? Result::Sent : Result::InputFailed);
}
#endif
