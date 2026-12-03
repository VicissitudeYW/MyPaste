// input: A fixed native window identity, paste mode, and optional pre-send check.
// output: A bounded asynchronous paste request with explicit completion/cancellation.
// pos: Windows platform session; no clipboard/history access.
// update: Keep utils/README.md and tests/windows/README.md in sync.
#ifndef MPASTE_WINDOWSPASTESESSION_H
#define MPASTE_WINDOWSPASTESESSION_H

#include <QObject>
#include <QTimer>
#include <QElapsedTimer>
#include <functional>
#include <memory>
#include <QList>
#include "MPasteSettings.h"

#ifdef Q_OS_WIN
class WindowsPasteSession : public QObject {
    Q_OBJECT
public:
    struct Target {
        quintptr window = 0;
        quint32 process = 0;
        quint32 thread = 0;
        bool operator==(const Target &other) const {
            return window == other.window && process == other.process && thread == other.thread;
        }
    };
    enum class Result { Sent, InvalidTarget, TargetChanged, FocusTimeout, ForegroundChanged,
                        ModifiersTimeout, InputFailed, Cancelled, ClipboardChanged };
    Q_ENUM(Result)
    struct Backend {
        virtual ~Backend() = default;
        virtual Target identify(quintptr window) = 0;
        virtual quintptr foreground() = 0;
        virtual bool keysReleased() = 0;
        virtual bool escapePressed() = 0;
        virtual void activate(const Target &target) = 0;
        virtual bool send(const Target &target, MPasteSettings::PasteShortcutMode mode) = 0;
    };
    explicit WindowsPasteSession(QObject *parent = nullptr);
    explicit WindowsPasteSession(std::unique_ptr<Backend> backend, QObject *parent = nullptr,
                                 int timeoutMs = 1500, int intervalMs = 15);
    void start(quintptr window, MPasteSettings::PasteShortcutMode mode);
    void start(const Target &target, MPasteSettings::PasteShortcutMode mode,
               std::function<bool()> beforeSend = {}, bool requireForeground = false);
    void cancel();
    bool active() const { return active_; }
    struct KeyStroke { quint16 key; bool up; };
    static QList<KeyStroke> keySequence(MPasteSettings::PasteShortcutMode mode, bool terminal);
    static bool sendToForeground(quintptr window, MPasteSettings::PasteShortcutMode mode);
signals:
    void completed(WindowsPasteSession::Result result);
private:
    void tick();
    void finish(Result result);
    std::unique_ptr<Backend> backend_;
    QTimer timer_;
    QElapsedTimer elapsed_;
    Target target_;
    MPasteSettings::PasteShortcutMode mode_ = MPasteSettings::AutoPasteShortcut;
    quintptr origin_ = 0;
    std::function<bool()> beforeSend_;
    quint64 generation_ = 0;
    bool active_ = false;
    bool requireForeground_ = false;
    bool targetSeen_ = false;
    int activationAttempts_ = 0;
    qint64 lastActivationMs_ = -200;
    int timeoutMs_;
};
Q_DECLARE_METATYPE(WindowsPasteSession::Result)
#endif
#endif
