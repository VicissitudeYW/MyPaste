// input: A Qt key value from the first stroke of a QKeySequence.
// output: A Windows virtual-key code when the key has a supported mapping.
// pos: Small platform-neutral mapping used by Windows global-hotkey registration.
// update: Keep the HotKeyManager behavior notes in utils/README.md in sync.
#ifndef MPASTE_WINDOWSHOTKEYKEY_H
#define MPASTE_WINDOWSHOTKEYKEY_H

#include <QKeySequence>
#include <optional>

namespace WindowsHotkeyKey {
inline std::optional<unsigned int> virtualKeyFromQtKey(int qtKey) {
    if (qtKey >= Qt::Key_F1 && qtKey <= Qt::Key_F24) {
        return 0x70U + static_cast<unsigned int>(qtKey - Qt::Key_F1);
    }
    if ((qtKey >= Qt::Key_A && qtKey <= Qt::Key_Z) ||
        (qtKey >= Qt::Key_0 && qtKey <= Qt::Key_9)) {
        return static_cast<unsigned int>(qtKey);
    }

    switch (qtKey) {
    case Qt::Key_Backspace: return 0x08;
    case Qt::Key_Tab:
    case Qt::Key_Backtab: return 0x09;
    case Qt::Key_Clear: return 0x0C;
    case Qt::Key_Return:
    case Qt::Key_Enter: return 0x0D;
    case Qt::Key_Pause: return 0x13;
    case Qt::Key_CapsLock: return 0x14;
    case Qt::Key_Escape: return 0x1B;
    case Qt::Key_Space: return 0x20;
    case Qt::Key_PageUp: return 0x21;
    case Qt::Key_PageDown: return 0x22;
    case Qt::Key_End: return 0x23;
    case Qt::Key_Home: return 0x24;
    case Qt::Key_Left: return 0x25;
    case Qt::Key_Up: return 0x26;
    case Qt::Key_Right: return 0x27;
    case Qt::Key_Down: return 0x28;
    case Qt::Key_Print: return 0x2C;
    case Qt::Key_Insert: return 0x2D;
    case Qt::Key_Delete: return 0x2E;
    case Qt::Key_Menu: return 0x5D;
    case Qt::Key_NumLock: return 0x90;
    case Qt::Key_ScrollLock: return 0x91;
    default: return std::nullopt;
    }
}
}

#endif // MPASTE_WINDOWSHOTKEYKEY_H
