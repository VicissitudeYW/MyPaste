// input: 依赖对应头文件及其所需 Qt/标准库/同层组件实现。
// output: Windows 高分辨率来源图标快照与固定目标粘贴会话入口、X11 操作和 GNOME Wayland 图标/焦点/粘贴桥接。
// pos: utils 层中的 PlatformRelated 实现文件。
// update: 修改本文件时，同步更新文件头注释与所属目录 README.md。
//
// Created by ragdoll on 2021/5/26.
//

#include <QApplication>
#include <QImage>
#include <QWidget>
#include "PlatformRelated.h"
#include <iostream>
#include <QDesktopServices>
#include <QFileInfo>
#include <QHash>
#include <QUrl>
#include <array>
#include <cstring>
#include <limits>

#if defined(__linux__)
#include "GnomeBridge.h"
#include <QImage>
#include <QPainter>
#include "MPasteSettings.h"

xdo_t *XUtils::m_xdo = nullptr;
Display *XUtils::m_display = nullptr;

void XUtils::openXdo() {
    if (m_xdo == nullptr) {
        m_xdo = xdo_new(nullptr);
    }
}

void XUtils::openDisplay() {
    if (m_display == nullptr) {
        m_display = XOpenDisplay(nullptr);
    }
}

void XUtils::activeWindowX11(Window winId) {
    openXdo();
    xdo_activate_window(m_xdo, winId);
}

void XUtils::triggerPasteShortcut(Window winId, MPasteSettings::PasteShortcutMode mode) {
    openXdo();

    // Get window class to identify terminals
    XClassHint hint;
    Status status = XGetClassHint(m_display, winId, &hint);
    bool isTerminal = false;

    if (status) {
        // Check common terminal class names
        if (strcmp(hint.res_class, "XTerm") == 0 ||
            strcmp(hint.res_class, "konsole") == 0 ||
            strcmp(hint.res_class, "gnome-terminal") == 0 ||
            strcmp(hint.res_class, "terminator") == 0) {
            isTerminal = true;
        }
        XFree(hint.res_name);
        XFree(hint.res_class);
    }

    const bool useTerminalPaste = (mode == MPasteSettings::CtrlShiftVShortcut)
        || (mode == MPasteSettings::AutoPasteShortcut && isTerminal);
    const bool useCtrlV = (mode == MPasteSettings::CtrlVShortcut)
        || (mode == MPasteSettings::AutoPasteShortcut && !isTerminal);

    xdo_send_keysequence_window_up(m_xdo, winId, "Alt", 0);
    if (useTerminalPaste) {
        xdo_send_keysequence_window(m_xdo, winId, "Control+Shift+v", 100);
    } else if (useCtrlV) {
        xdo_send_keysequence_window(m_xdo, winId, "Control+v", 100);
    } else if (mode == MPasteSettings::ShiftInsertShortcut) {
        xdo_send_keysequence_window(m_xdo, winId, "Shift+Insert", 100);
    } else {
        xdo_send_keysequence_window(m_xdo, winId, "Alt+Insert", 100);
    }
}

Window XUtils::currentWinId() {
    openXdo();
    Window window = 0;
    int ret = xdo_get_active_window(m_xdo, &window);

    if (ret != XDO_SUCCESS) {
        openDisplay();
        Window root, parent, *children;
        unsigned int nchildren;
        Window focused;
        int revert_to;

        XGetInputFocus(m_display, &focused, &revert_to);
        if (focused != None) {
            return focused;
        }

        // Fallback: try to find the topmost window
        root = DefaultRootWindow(m_display);
        XQueryTree(m_display, root, &root, &parent, &children, &nchildren);
        if (children) {
            window = children[nchildren - 1];
            XFree(children);
        }
    }

    return window;
}

Atom XUtils::getAtom(const char* atomName) {
    openDisplay();
    return XInternAtom(m_display, atomName, False);
}

QPixmap XUtils::getWindowIconX11(Window winId) {
    openDisplay();

    Atom net_wm_icon = getAtom("_NET_WM_ICON");
    Atom actual_type;
    int actual_format;
    unsigned long nitems, bytes_after;
    unsigned char *data = nullptr;

    int status = XGetWindowProperty(m_display, winId, net_wm_icon,
                                  0, 1048576, False, XA_CARDINAL,
                                  &actual_type, &actual_format,
                                  &nitems, &bytes_after, &data);

    if (status == Success && data) {
        long *long_data = (long*) data;
        int width = long_data[0];
        int height = long_data[1];

        // Skip width and height values
        long_data += 2;

        QPixmap icon = convertFromNative(long_data, width, height);
        XFree(data);
        return icon;
    }

    // Fallback to default icon
    return QPixmap(":/resources/resources/unknown.svg");
}

QString XUtils::getWindowAppNameX11(Window winId) {
    if (!winId) return QString();
    openDisplay();
    XClassHint hint{};
    if (!XGetClassHint(m_display, winId, &hint)) return QString();
    // WM_CLASS class is the application's name ("Firefox"), the instance its binary.
    const QString name = QString::fromLocal8Bit(hint.res_class ? hint.res_class : hint.res_name);
    if (hint.res_name) XFree(hint.res_name);
    if (hint.res_class) XFree(hint.res_class);
    return name;
}

QPixmap XUtils::convertFromNative(const void* data, int width, int height) {
    QImage image(width, height, QImage::Format_ARGB32);
    const long* long_data = static_cast<const long*>(data);

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            long pixel = long_data[y * width + x];
            image.setPixel(x, y, pixel);
        }
    }

    return QPixmap::fromImage(image);
}

void PlatformRelated::activateWindow(WId wId) {
    if (GnomeBridge::isWayland()) {
        if (wId & 0x40000000u) {
            GnomeBridge::instance()->call("Activate", {uint(wId) & ~0x40000000u});
            return;
        }
        for (auto *widget : QApplication::topLevelWidgets()) {
            if (widget->testAttribute(Qt::WA_WState_Created) && widget->winId() == wId) {
                GnomeBridge::instance()->call("ShowPanel");
                return;
            }
        }
        GnomeBridge::instance()->call("Activate", {uint(wId)});
        return;
    }
    XUtils::activeWindowX11((Window)wId);
}

QPixmap PlatformRelated::getWindowIcon(WId wId) {
    if (GnomeBridge::isWayland())
        return GnomeBridge::instance()->sourceIcon(uint(wId) & ~0x40000000u);
    return XUtils::getWindowIconX11((Window)wId);
}

QRect PlatformRelated::caretRect() {
    return QRect();
}

QString PlatformRelated::getWindowAppName(WId wId) {
    if (GnomeBridge::isWayland())
        return GnomeBridge::instance()->sourceName(uint(wId) & ~0x40000000u);
    return XUtils::getWindowAppNameX11((Window)wId);
}

WId PlatformRelated::currActiveWindow() {
    if (GnomeBridge::isWayland()) {
        if (QApplication::activeWindow()) return QApplication::activeWindow()->winId();
        const auto reply = GnomeBridge::instance()->call("CurrentWindow");
        return reply.arguments().isEmpty() || !reply.arguments().first().toUInt()
            ? 0 : (reply.arguments().first().toUInt() | 0x40000000u);
    }
    return (WId)XUtils::currentWinId();
}

void PlatformRelated::triggerPasteShortcut(MPasteSettings::PasteShortcutMode mode) {
    if (GnomeBridge::isWayland()) {
        GnomeBridge::instance()->call("Paste", {uint(mode)});
        return;
    }
    XUtils::triggerPasteShortcut(XUtils::currentWinId(), mode);
}

void PlatformRelated::startWindowTracking() {
    // Linux: not implemented yet
}

WId PlatformRelated::previousActiveWindow() {
    if (GnomeBridge::isWayland()) {
        const auto reply = GnomeBridge::instance()->call("PreviousWindow");
        return reply.arguments().isEmpty() || !reply.arguments().first().toUInt()
            ? 0 : (reply.arguments().first().toUInt() | 0x40000000u);
    }
    return PlatformRelated::currActiveWindow();
}

bool PlatformRelated::revealInFileManager(const QList<QUrl> &urls) {
    bool handled = false;
    for (const QUrl &url : urls) {
        if (!url.isLocalFile()) {
            continue;
        }

        const QString localPath = url.toLocalFile();
        const QFileInfo info(localPath);
        const QString targetPath = info.exists() ? info.absoluteFilePath() : localPath;
        const QString folderPath = QFileInfo(targetPath).absolutePath();
        if (folderPath.isEmpty()) {
            continue;
        }

        handled = QDesktopServices::openUrl(QUrl::fromLocalFile(folderPath)) || handled;
    }
    return handled;
}

#elif defined(_WIN32)
#include "WindowsPasteSession.h"

#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <objbase.h>
#include <QImage>
#include <QPixmap>
#include <QWindow>
#include <QGuiApplication>
#include <QScreen>

static HWND s_previousWindow = nullptr;
static HWINEVENTHOOK s_winEventHook = nullptr;

namespace {
struct ExecutableIconResources {
    QImage largest;
    QVector<WinUtils::ExecutableIconVariant> variants;
    int groupRank = std::numeric_limits<int>::max();
};

struct IconResourceContext {
    ExecutableIconResources *resources = nullptr;
};

QImage iconImageFromResource(HMODULE module, WORD resourceId) {
    const HRSRC resource = FindResourceW(module, MAKEINTRESOURCEW(resourceId), RT_ICON);
    if (!resource) return {};
    const DWORD size = SizeofResource(module, resource);
    if (size == 0 || size > 32 * 1024 * 1024) return {};
    const HGLOBAL loaded = LoadResource(module, resource);
    const auto *bytes = loaded ? static_cast<const BYTE *>(LockResource(loaded)) : nullptr;
    if (!bytes) return {};
    HICON icon = CreateIconFromResourceEx(const_cast<BYTE *>(bytes), size, TRUE,
        0x00030000, 0, 0, LR_DEFAULTCOLOR);
    if (!icon) return {};
    const QImage image = QImage::fromHICON(icon).convertToFormat(QImage::Format_ARGB32_Premultiplied);
    DestroyIcon(icon);
    return image;
}

BOOL CALLBACK collectIconResourceGroup(HMODULE module, LPCWSTR, LPWSTR name, LONG_PTR parameter) {
    auto *context = reinterpret_cast<IconResourceContext *>(parameter);
    const HRSRC groupResource = FindResourceW(module, name, RT_GROUP_ICON);
    if (!context || !context->resources || !groupResource) return TRUE;
    const DWORD groupSize = SizeofResource(module, groupResource);
    const HGLOBAL loaded = LoadResource(module, groupResource);
    const auto *data = loaded ? static_cast<const BYTE *>(LockResource(loaded)) : nullptr;
    if (!data || groupSize < 6) return TRUE;

    WORD count = 0;
    std::memcpy(&count, data + 4, sizeof(count));
    count = static_cast<WORD>(qMin<DWORD>(count, (groupSize - 6) / 14));
    QVector<QImage> groupFrames;
    QImage groupLargest;
    for (WORD i = 0; i < count; ++i) {
        const BYTE *entry = data + 6 + i * 14;
        WORD resourceId = 0;
        std::memcpy(&resourceId, entry + 12, sizeof(resourceId));
        const QImage image = iconImageFromResource(module, resourceId);
        if (image.isNull() || image.width() > 4096 || image.height() > 4096) continue;
        groupFrames.append(image);
        if (qint64(image.width()) * image.height()
            > qint64(groupLargest.width()) * groupLargest.height()) {
            groupLargest = image;
        }
    }
    if (groupLargest.isNull()) return TRUE;
    int rank = 3;
    if (!IS_INTRESOURCE(name) && _wcsicmp(name, L"IDR_MAINFRAME") == 0) rank = 0;
    else if (IS_INTRESOURCE(name) && ULONG_PTR(name) == 1) rank = 1;
    else if (IS_INTRESOURCE(name) && ULONG_PTR(name) == 2) rank = 2;
    if (rank > context->resources->groupRank) return TRUE;
    if (rank < context->resources->groupRank) {
        context->resources->groupRank = rank;
        context->resources->largest = groupLargest;
        context->resources->variants.clear();
    } else if (!context->resources->largest.isNull()) {
        return TRUE;
    }
    for (const QImage &frame : groupFrames) {
        if (frame.width() <= 64 && frame.height() <= 64)
            context->resources->variants.append({frame, groupLargest});
    }
    return TRUE;
}

ExecutableIconResources executableIconResources(const QString &path) {
    ExecutableIconResources resources;
    const std::wstring nativePath = path.toStdWString();
    HMODULE module = LoadLibraryExW(nativePath.c_str(), nullptr,
        LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE);
    if (!module) return resources;
    IconResourceContext context{&resources};
    EnumResourceNamesW(module, RT_GROUP_ICON, collectIconResourceGroup,
        reinterpret_cast<LONG_PTR>(&context));
    FreeLibrary(module);
    return resources;
}

QString canonicalLocalPath(const QUrl &url) {
    if (!url.isLocalFile()) {
        return {};
    }

    const QString localPath = url.toLocalFile();
    if (localPath.isEmpty()) {
        return {};
    }

    const QFileInfo info(localPath);
    return info.exists() ? info.absoluteFilePath() : QFileInfo(localPath).absoluteFilePath();
}

bool openFolderFallback(const QString &folderPath) {
    return !folderPath.isEmpty() && QDesktopServices::openUrl(QUrl::fromLocalFile(folderPath));
}

bool revealGroupedPathsInExplorer(const QStringList &groupPaths) {
    if (groupPaths.isEmpty()) {
        return false;
    }

    const QString folderPath = QFileInfo(groupPaths.first()).absolutePath();
    if (folderPath.isEmpty()) {
        return false;
    }

    PIDLIST_ABSOLUTE folderPidl = nullptr;
    const HRESULT folderHr = SHParseDisplayName(reinterpret_cast<LPCWSTR>(folderPath.utf16()),
                                                nullptr, &folderPidl, 0, nullptr);
    if (FAILED(folderHr) || !folderPidl) {
        return openFolderFallback(folderPath);
    }

    QList<PIDLIST_ABSOLUTE> fullPidls;
    QVector<PCUITEMID_CHILD> childPidls;
    fullPidls.reserve(groupPaths.size());
    childPidls.reserve(groupPaths.size());

    for (const QString &path : groupPaths) {
        PIDLIST_ABSOLUTE itemPidl = nullptr;
        const HRESULT itemHr = SHParseDisplayName(reinterpret_cast<LPCWSTR>(path.utf16()),
                                                  nullptr, &itemPidl, 0, nullptr);
        if (FAILED(itemHr) || !itemPidl) {
            continue;
        }

        fullPidls.push_back(itemPidl);
        childPidls.push_back(ILFindLastID(itemPidl));
    }

    bool handled = false;
    if (!childPidls.isEmpty()) {
        handled = SUCCEEDED(SHOpenFolderAndSelectItems(folderPidl,
                                                       static_cast<UINT>(childPidls.size()),
                                                       childPidls.data(),
                                                       0));
    }

    if (!handled) {
        handled = openFolderFallback(folderPath);
    }

    for (PIDLIST_ABSOLUTE pidl : fullPidls) {
        CoTaskMemFree(pidl);
    }
    CoTaskMemFree(folderPidl);
    return handled;
}
}

void CALLBACK WinUtils::winEventProc(HWINEVENTHOOK hook, DWORD event, HWND hwnd,
                                     LONG idObject, LONG idChild, DWORD eventThread, DWORD eventTime) {
    Q_UNUSED(hook); Q_UNUSED(event); Q_UNUSED(idObject); Q_UNUSED(idChild);
    Q_UNUSED(eventThread); Q_UNUSED(eventTime);

    if (!hwnd || !IsWindow(hwnd)) return;

    // 忽略不可见窗口
    if (!IsWindowVisible(hwnd)) return;

    // 获取窗口标题，排除 MPaste 自身
    wchar_t title[256];
    GetWindowTextW(hwnd, title, 256);
    QString windowTitle = QString::fromWCharArray(title);
    if (windowTitle == "MPaste") return;

    s_previousWindow = hwnd;
}

void WinUtils::startWindowTracking() {
    if (s_winEventHook) return;

    s_winEventHook = SetWinEventHook(
        EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND,
        nullptr, winEventProc,
        0, 0,
        WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS
    );
}

HWND WinUtils::getPreviousWindow() {
    return s_previousWindow;
}

bool WinUtils::revealInExplorer(const QList<QUrl> &urls) {
    QStringList orderedFolders;
    QHash<QString, QStringList> groupedPaths;

    for (const QUrl &url : urls) {
        const QString path = canonicalLocalPath(url);
        if (path.isEmpty()) {
            continue;
        }

        const QString folderPath = QFileInfo(path).absolutePath();
        if (folderPath.isEmpty()) {
            continue;
        }

        QStringList &paths = groupedPaths[folderPath];
        if (paths.isEmpty()) {
            orderedFolders.push_back(folderPath);
        }
        if (!paths.contains(path, Qt::CaseInsensitive)) {
            paths.push_back(path);
        }
    }

    if (groupedPaths.isEmpty()) {
        return false;
    }

    const HRESULT initHr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    const bool shouldUninitialize = SUCCEEDED(initHr);

    bool handled = false;
    for (const QString &folderPath : orderedFolders) {
        handled = revealGroupedPathsInExplorer(groupedPaths.value(folderPath)) || handled;
    }

    if (shouldUninitialize) {
        CoUninitialize();
    }
    return handled;
}

void WinUtils::activeWindowWin32(HWND hwnd) {
    if (IsIconic(hwnd)) {
        ShowWindow(hwnd, SW_RESTORE);
    }
    const BOOL sfg = SetForegroundWindow(hwnd);
    const HWND afterFg = GetForegroundWindow();
    char afterClass[256] = {0};
    if (afterFg) GetClassNameA(afterFg, afterClass, sizeof(afterClass));
    qInfo().noquote() << QStringLiteral("[platform-win] activeWindow target=%1 SetForegroundWindow=%2 currentFg=%3 fgClass=%4")
        .arg(reinterpret_cast<quintptr>(hwnd))
        .arg(sfg)
        .arg(reinterpret_cast<quintptr>(afterFg))
        .arg(QString::fromLatin1(afterClass));
    SetActiveWindow(hwnd);
}

void WinUtils::triggerPasteShortcut(HWND hwnd, MPasteSettings::PasteShortcutMode mode) {
    if (!WindowsPasteSession::sendToForeground(reinterpret_cast<quintptr>(hwnd), mode))
        qWarning() << "[platform-win] refused unchecked paste shortcut";
}
HWND WinUtils::currentWinId() {
    return GetForegroundWindow();
}

QString WinUtils::getWindowAppNameWin32(HWND hwnd) {
    if (!hwnd) return QString();
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (!pid) return QString();
    HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!hProc) return QString();
    WCHAR exePath[MAX_PATH] = {};
    DWORD pathLen = MAX_PATH;
    const bool havePath = QueryFullProcessImageNameW(hProc, 0, exePath, &pathLen) && pathLen > 0;
    CloseHandle(hProc);
    if (!havePath) return QString();

    // The executable's FileDescription ("Microsoft Edge", "微信"), else its file name.
    const QString path = QString::fromWCharArray(exePath, int(pathLen));
    DWORD handle = 0;
    const DWORD size = GetFileVersionInfoSizeW(exePath, &handle);
    if (size > 0) {
        QByteArray info(int(size), Qt::Uninitialized);
        if (GetFileVersionInfoW(exePath, 0, size, info.data())) {
            struct Translation { WORD language; WORD codePage; } *translations = nullptr;
            UINT length = 0;
            if (VerQueryValueW(info.data(), L"\\VarFileInfo\\Translation",
                               reinterpret_cast<LPVOID *>(&translations), &length)
                && translations && length >= sizeof(Translation)) {
                const QString key = QStringLiteral("\\StringFileInfo\\%1%2\\FileDescription")
                    .arg(translations[0].language, 4, 16, QLatin1Char('0'))
                    .arg(translations[0].codePage, 4, 16, QLatin1Char('0'));
                LPWSTR value = nullptr;
                UINT valueLength = 0;
                if (VerQueryValueW(info.data(), reinterpret_cast<LPCWSTR>(key.utf16()),
                                   reinterpret_cast<LPVOID *>(&value), &valueLength)
                    && value && valueLength > 1) {
                    const QString description = QString::fromWCharArray(value).trimmed();
                    if (!description.isEmpty()) return description;
                }
            }
        }
    }
    return QFileInfo(path).completeBaseName();
}

QPixmap WinUtils::getWindowIconWin32(HWND hwnd) {
    if (!hwnd) return {};

    QImage bestImage;
    const auto considerIcon = [&bestImage](HICON icon) {
        if (!icon) return;
        const QImage candidate = QImage::fromHICON(icon);
        if (candidate.isNull()) return;
        const qint64 candidateArea = qint64(candidate.width()) * candidate.height();
        const qint64 bestArea = qint64(bestImage.width()) * bestImage.height();
        if (candidateArea > bestArea) bestImage = candidate;
    };

    // Window messages and class handles are borrowed. Snapshot each one and keep
    // the candidate with the most source pixels rather than the first small icon.
    for (const WPARAM size : {ICON_BIG, ICON_SMALL}) {
        DWORD_PTR result = 0;
        if (SendMessageTimeoutW(hwnd, WM_GETICON, size, 0, SMTO_ABORTIFHUNG, 1000, &result) && result) {
            considerIcon(reinterpret_cast<HICON>(result));
        }
    }
    for (const int index : {GCLP_HICON, GCLP_HICONSM}) {
        considerIcon(reinterpret_cast<HICON>(GetClassLongPtrW(hwnd, index)));
    }

    const auto bestPixmap = [&bestImage] {
        return bestImage.isNull() ? QPixmap() : QPixmap::fromImage(bestImage);
    };
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (!pid) return bestPixmap();
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!process) return bestPixmap();
    std::array<WCHAR, 32768> path{};
    DWORD length = DWORD(path.size());
    const bool havePath = QueryFullProcessImageNameW(process, 0, path.data(), &length) && length > 0;
    CloseHandle(process);
    if (!havePath) return bestPixmap();

    const QPixmap executableIcon = getExecutableIconWin32(
        QString::fromWCharArray(path.data(), int(length)));
    if (!executableIcon.isNull()) {
        const QImage image = executableIcon.toImage();
        if (qint64(image.width()) * image.height()
            > qint64(bestImage.width()) * bestImage.height()) {
            bestImage = image;
        }
    }
    return bestPixmap();
}

QPixmap WinUtils::getExecutableIconWin32(const QString &path) {
    QImage image = executableIconResources(path).largest;
    if (image.isNull()) {
        HICON extracted = nullptr;
        const std::wstring nativePath = path.toStdWString();
        if (ExtractIconExW(nativePath.c_str(), 0, &extracted, nullptr, 1) == 1 && extracted) {
            image = QImage::fromHICON(extracted).convertToFormat(QImage::Format_ARGB32_Premultiplied);
            DestroyIcon(extracted);
        }
    }
    return image.isNull() ? QPixmap() : QPixmap::fromImage(image);
}

QVector<WinUtils::ExecutableIconVariant> WinUtils::getExecutableIconVariantsWin32(const QString &path) {
    return executableIconResources(path).variants;
}

// Implementation of PlatformRelated for Windows
void PlatformRelated::activateWindow(WId wId) {
    WinUtils::activeWindowWin32((HWND)wId);
}

QPixmap PlatformRelated::getWindowIcon(WId wId) {
    return WinUtils::getWindowIconWin32((HWND)wId);
}

QString PlatformRelated::getWindowAppName(WId wId) {
    return WinUtils::getWindowAppNameWin32((HWND)wId);
}

QRect PlatformRelated::caretRect() {
    HWND target = GetForegroundWindow();
    if (!target) return QRect();
    GUITHREADINFO info{};
    info.cbSize = sizeof(info);
    if (!GetGUIThreadInfo(GetWindowThreadProcessId(target, nullptr), &info) || !info.hwndCaret)
        return QRect();
    POINT topLeft{info.rcCaret.left, info.rcCaret.top};
    POINT bottomRight{info.rcCaret.right, info.rcCaret.bottom};
    ClientToScreen(info.hwndCaret, &topLeft);
    ClientToScreen(info.hwndCaret, &bottomRight);
    // Physical pixels to Qt's logical ones: screens keep their native origin.
    for (QScreen *screen : QGuiApplication::screens()) {
        const QRect geometry = screen->geometry();
        const qreal dpr = screen->devicePixelRatio();
        const QRect native(geometry.topLeft(), geometry.size() * dpr);
        if (!native.contains(topLeft.x, topLeft.y)) continue;
        const QPoint origin = geometry.topLeft()
            + QPoint(qRound((topLeft.x - geometry.x()) / dpr), qRound((topLeft.y - geometry.y()) / dpr));
        return QRect(origin, QSize(qMax(1, qRound((bottomRight.x - topLeft.x) / dpr)),
                                   qMax(1, qRound((bottomRight.y - topLeft.y) / dpr))));
    }
    return QRect();
}

WId PlatformRelated::currActiveWindow() {
    return (WId)WinUtils::currentWinId();  // 使用 WId 类型转换
}

void PlatformRelated::triggerPasteShortcut(MPasteSettings::PasteShortcutMode mode) {
    HWND target = WinUtils::getPreviousWindow();
    // Legacy immediate callers must also have an explicit tracked target.
    // ClipboardPasteController uses its owned asynchronous session instead.
    if (!target) return;
    WinUtils::triggerPasteShortcut(target, mode);
}

WindowsPasteSession *PlatformRelated::createWindowsPasteSession(QObject *parent) {
    return new WindowsPasteSession(parent);
}

void PlatformRelated::startWindowTracking() {
    WinUtils::startWindowTracking();
}

WId PlatformRelated::previousActiveWindow() {
    return (WId)WinUtils::getPreviousWindow();
}

bool PlatformRelated::revealInFileManager(const QList<QUrl> &urls) {
    return WinUtils::revealInExplorer(urls);
}

#endif
