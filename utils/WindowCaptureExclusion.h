// input: Qt window events, app-owned native handles and the user's capture-visibility preference.
// output: Applies the platform's supported capture affinity to MPaste top-level windows.
// pos: utils 层中的窗口捕获可见性策略接口。
// update: 修改本文件时，同步更新文件头注释与所属目录 README.md。
#ifndef MPASTE_WINDOWCAPTUREEXCLUSION_H
#define MPASTE_WINDOWCAPTUREEXCLUSION_H

#include <QObject>
#include <QtGui/qwindowdefs.h>

class QEvent;

class WindowCaptureExclusion final : public QObject {
public:
    explicit WindowCaptureExclusion(QObject *parent = nullptr);
#ifdef Q_OS_WIN
    static bool applyToNativeWindow(WId window, bool excluded);
#endif

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void applyToOpenWindows();
    void applyToWindow(QObject *windowObject);
};

#endif // MPASTE_WINDOWCAPTUREEXCLUSION_H
