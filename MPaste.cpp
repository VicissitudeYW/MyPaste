// input: 依赖 Qt 应用入口、翻译加载、全局热键与主窗口初始化流程。
// output: Widgets/Quick宿主、隔离应用/MCP/润色契约与官方SDK宿主、单实例及平台初始化。
// pos: 项目入口层中的 MPaste 应用入口实现文件。
// update: 修改本文件时，同步更新文件头注释、根目录 README.md 与 tests/mcp/README.md。
#include <QApplication>
#include <iostream>
#include <QElapsedTimer>
#include <QFontDatabase>
#include <QScreen>
#include <qsurfaceformat.h>
#include <QTimer>
#include <QShowEvent>
#include <QFile>
#include <QDir>
#include <QDateTime>
#include <QMutex>
#include <QTextStream>
#include <QMessageBox>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <shellapi.h>
#endif
#ifdef __GLIBC__
#include <malloc.h>
#endif
#ifdef Q_OS_LINUX
#include "utils/GnomeBridge.h"
#endif

#include "utils/MPasteSettings.h"
#include "widget/MPasteWidget.h"
#include "app/UiHostSelection.h"
#ifdef MPASTE_ENABLE_QUICK_UI
#include "quick/QuickPanelHost.h"
#endif
#ifdef MPASTE_BUILD_TESTS
#include "tests/quick/ApplicationContracts.h"
#include "tests/mcp/LocalMcpContracts.h"
#include "tests/writing/LocalWritingContracts.h"
#endif
#include "utils/SingleApplication.h"
#include "utils/WindowCaptureExclusion.h"
#include "utils/PlatformRelated.h"
#include "utils/HotKeyManager.h"
#include "utils/ThemeManager.h"
#include "utils/RuntimeProfile.h"
#ifdef MPASTE_BUILD_TESTS
#include "tests/windows/FixtureSmoke.h"
#ifdef Q_OS_WIN
#include "tests/windows/ManualPasteProfile.h"
#include "tests/windows/NativeClipboardSmoke.h"
#endif
#endif

QScreen* getScreenForWindow(WId windowId) {
    if (windowId) {
#ifdef Q_OS_WIN
        HWND hwnd = (HWND)windowId;
        RECT rect;
        if (GetWindowRect(hwnd, &rect)) {
            QPoint windowCenter((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2);
            return QGuiApplication::screenAt(windowCenter);
        }
#endif
    }
    return QGuiApplication::primaryScreen();
}

QString chooseInstalledUiFontFamily(const QStringList &preferredFamilies, const QString &fallbackFamily) {
    const QFontDatabase database;
    const QStringList availableFamilies = database.families();
    for (const QString &family : preferredFamilies) {
        if (availableFamilies.contains(family, Qt::CaseInsensitive)) {
            return family;
        }
    }
    return fallbackFamily;
}

void configureApplicationFont(QApplication &app) {
#ifdef Q_OS_WIN
    QFont font = app.font();
    const QString chosenFamily = chooseInstalledUiFontFamily(
        {
            QStringLiteral("Microsoft YaHei UI"),
            QStringLiteral("Microsoft YaHei"),
            QStringLiteral("Segoe UI"),
            QStringLiteral("Noto Sans"),
            QStringLiteral("Arial")
        },
        font.family());
    font.setFamily(chosenFamily);
    font.setStyleHint(QFont::SansSerif, QFont::PreferDefault);
    app.setFont(font);
#else
    // Elsewhere the platform theme (qt6ct, GNOME) already supplies the
    // desktop UI font; forcing YaHei there loses its medium weights.
    Q_UNUSED(app);
#endif
}

#ifdef Q_OS_WIN
template <typename Func>
void runAfterAltReleased(QObject *context, Func &&func, int intervalMs = 10, int maxPollCount = 50) {
    auto *timer = new QTimer(context);
    auto *pollCount = new int(0);
    timer->setInterval(intervalMs);
    QObject::connect(timer, &QTimer::timeout, context, [timer, pollCount, fn = std::forward<Func>(func), maxPollCount]() mutable {
        const bool altReleased = (GetAsyncKeyState(VK_MENU) & 0x8000) == 0;
        const bool timedOut = *pollCount >= maxPollCount;
        if (altReleased || timedOut) {
            timer->stop();
            timer->deleteLater();
            delete pollCount;
            fn();
            return;
        }

        ++(*pollCount);
    });
    timer->start();
}
#endif

namespace {
QFile *g_logFile = nullptr;
QMutex g_logMutex;

void mpasteMessageHandler(QtMsgType type, const QMessageLogContext &context, const QString &msg) {
    Q_UNUSED(context);
    const char *level = "INFO";
    switch (type) {
        case QtDebugMsg:    level = "DEBUG"; break;
        case QtInfoMsg:     level = "INFO";  break;
        case QtWarningMsg:  level = "WARN";  break;
        case QtCriticalMsg: level = "ERROR"; break;
        case QtFatalMsg:    level = "FATAL"; break;
    }
    const QString line = QStringLiteral("%1 [%2] %3\n")
        .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")))
        .arg(QString::fromLatin1(level))
        .arg(msg);

    QMutexLocker locker(&g_logMutex);
    if (g_logFile && g_logFile->isOpen()) {
        g_logFile->write(line.toUtf8());
        g_logFile->flush();
    }
    // Also echo to stderr (visible when launched from a console).
    fputs(line.toUtf8().constData(), stderr);

    if (type == QtFatalMsg) {
        abort();
    }
}

void installFileLogger() {
    const QString dirPath = RuntimeProfile::isTest() ? RuntimeProfile::logDir()
        : qEnvironmentVariable("MPASTE_LOG_DIR",
            QDir::homePath() + QDir::separator() + QStringLiteral(".MPaste"));
    QDir().mkpath(dirPath);
    const QString logPath = dirPath + QDir::separator() + QStringLiteral("MPaste.log");

    // Rotate if larger than 5 MB to keep the file bounded.
    QFileInfo info(logPath);
    if (info.exists() && info.size() > 5 * 1024 * 1024) {
        const QString rotated = logPath + QStringLiteral(".1");
        QFile::remove(rotated);
        QFile::rename(logPath, rotated);
    }

    g_logFile = new QFile(logPath);
    if (!g_logFile->open(QIODevice::Append | QIODevice::Text)) {
        delete g_logFile;
        g_logFile = nullptr;
        return;
    }
    qInstallMessageHandler(mpasteMessageHandler);
    qInfo().noquote() << QStringLiteral("=== MPaste log opened at %1 ===")
        .arg(QDateTime::currentDateTime().toString(Qt::ISODate));
}
}  // namespace

void configureOpenGLBackend() {
    const QString backend = qEnvironmentVariable("MPASTE_OPENGL_BACKEND").trimmed().toLower();

    if (backend.isEmpty() || backend == "auto" || backend == "default") {
        return;
    }

    if (backend == "gles") {
        QCoreApplication::setAttribute(Qt::AA_UseOpenGLES);
        return;
    }

    if (backend == "software") {
        QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
        return;
    }

    if (backend == "software-gles" || backend == "gles-software" || backend == "compat") {
        QCoreApplication::setAttribute(Qt::AA_UseOpenGLES);
        QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
        return;
    }

    qWarning() << "Unknown MPASTE_OPENGL_BACKEND value:" << backend
               << "expected one of: auto, gles, software, software-gles";
}

int main(int argc, char* argv[]) {
    // Validate before the logger, QApplication, settings singleton or IPC can
    // touch daily state. Test arguments deliberately require an explicit root.
    QStringList startupArguments;
#ifdef Q_OS_WIN
    int wideArgc = 0;
    LPWSTR *wideArgv = CommandLineToArgvW(GetCommandLineW(), &wideArgc);
    if (!wideArgv) return 2;
    for (int i = 0; i < wideArgc; ++i) startupArguments << QString::fromWCharArray(wideArgv[i]);
    LocalFree(wideArgv);
#else
    for (int i = 0; i < argc; ++i) startupArguments << QString::fromLocal8Bit(argv[i]);
#endif
    QString profileError;
    if (!RuntimeProfile::configure(startupArguments, &profileError)) {
        std::cerr << profileError.toStdString() << std::endl;
        return 2;
    }
    QString hostError;
#ifdef MPASTE_ENABLE_QUICK_UI
    constexpr bool quickAvailable=true;
#else
    constexpr bool quickAvailable=false;
#endif
    const QString uiHost=selectUiHost(startupArguments,quickAvailable,&hostError);
    if(uiHost.isEmpty()) { std::cerr << hostError.toStdString() << std::endl; return 2; }
    const bool applicationContracts=startupArguments.contains(QStringLiteral("--application-contracts"));
    const bool writingContracts=startupArguments.contains(QStringLiteral("--writing-contracts"));
    const bool mcpContracts=startupArguments.contains(QStringLiteral("--mcp-contracts"));
    const bool mcpContractHost=startupArguments.contains(QStringLiteral("--mcp-contract-host"));
    const bool mcpSdkHost=startupArguments.contains(QStringLiteral("--mcp-sdk-host"));
    const bool quickSmoke=startupArguments.contains(QStringLiteral("--quick-host-smoke"));
    const bool nativeClipboardSmoke=startupArguments.contains(QStringLiteral("--p02-native-clipboard-smoke"));
    const bool nativeClipboardReadback=startupArguments.contains(QStringLiteral("--p02-native-clipboard-readback"));
#if defined(MPASTE_BUILD_TESTS) && defined(Q_OS_WIN)
    QString historyMarker;
    QString historyMarkerError;
    if(!parseP02f5HistoryMarkerArguments(startupArguments,nativeClipboardSmoke,&historyMarker,
                                         &historyMarkerError)) {
        std::cerr<<historyMarkerError.toStdString()<<std::endl;
        return 2;
    }
    if(!historyMarker.isEmpty() && uiHost!="quick") {
        std::cerr<<"--p02f5-history-marker requires --ui=quick"<<std::endl;
        return 2;
    }
#else
    if(startupArguments.contains(QStringLiteral("--p02f5-history-marker"))) {
        std::cerr<<"--p02f5-history-marker requires a Windows test build"<<std::endl;
        return 2;
    }
#endif
    if (writingContracts) {
#ifndef MPASTE_BUILD_TESTS
        std::cerr << "Writing contracts require a test build" << std::endl; return 2;
#else
        if (!RuntimeProfile::isTest() || RuntimeProfile::systemClipboardEnabled()
            || RuntimeProfile::isInteractive() || applicationContracts || quickSmoke
            || nativeClipboardSmoke || nativeClipboardReadback || mcpContracts || mcpContractHost || mcpSdkHost
            || startupArguments.contains("--fixture-smoke") || startupArguments.contains("--prepare-manual-profile")) {
            std::cerr << "Writing contracts require only an isolated profile" << std::endl; return 2;
        }
#endif
    }
    if (mcpContracts || mcpContractHost || mcpSdkHost) {
#ifndef MPASTE_BUILD_TESTS
        std::cerr << "MCP contracts require a test build" << std::endl; return 2;
#else
        if (!RuntimeProfile::isTest() || RuntimeProfile::systemClipboardEnabled()
            || RuntimeProfile::isInteractive() || applicationContracts || quickSmoke
            || nativeClipboardSmoke || nativeClipboardReadback || writingContracts
            || (int(mcpContracts) + int(mcpContractHost) + int(mcpSdkHost) > 1)
            || startupArguments.contains("--fixture-smoke") || startupArguments.contains("--prepare-manual-profile")) {
            std::cerr << "MCP contracts require only an isolated profile" << std::endl; return 2;
        }
        if (mcpSdkHost) {
            const QDir profileDirectory(RuntimeProfile::rootDir());
            const QDir::Filters entries = QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot;
            if (QFileInfo::exists(RuntimeProfile::settingsFile())
                || profileDirectory.entryList(entries).size() != 3
                || !QDir(RuntimeProfile::dataDir()).entryList(entries).isEmpty()
                || !QDir(RuntimeProfile::logDir()).entryList(entries).isEmpty()) {
                std::cerr << "MCP SDK host requires a new empty test profile" << std::endl;
                return 2;
            }
            // NewOnly makes the freshness check exclusive before any logger,
            // settings, history seed or credential store can write this profile.
            QFile claim(profileDirectory.filePath(QStringLiteral(".mypaste-mcp-sdk-host")));
            if (!claim.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
                std::cerr << "MCP SDK host could not claim its new test profile" << std::endl;
                return 2;
            }
        }
#endif
    }
    if(nativeClipboardSmoke || nativeClipboardReadback) {
#if defined(MPASTE_BUILD_TESTS) && defined(Q_OS_WIN)
        if(!RuntimeProfile::isTest() || !RuntimeProfile::systemClipboardEnabled() || RuntimeProfile::isInteractive()
            || applicationContracts || quickSmoke || (nativeClipboardSmoke && nativeClipboardReadback)
            || startupArguments.contains("--fixture-smoke") || startupArguments.contains("--prepare-manual-profile")) {
            std::cerr<<"Native clipboard checks require only an isolated profile and explicit system clipboard permission"<<std::endl;
            return 2;
        }
#else
        std::cerr<<"Native clipboard checks require a Windows test build"<<std::endl; return 2;
#endif
    }
    if(quickSmoke) {
#if defined(MPASTE_BUILD_TESTS) && defined(MPASTE_ENABLE_QUICK_UI)
        if(!RuntimeProfile::isTest() || RuntimeProfile::systemClipboardEnabled() || uiHost!="quick" || applicationContracts
            || startupArguments.contains("--fixture-smoke") || startupArguments.contains("--prepare-manual-profile")) {
            std::cerr<<"Quick smoke requires --ui=quick and only an isolated profile"<<std::endl; return 2;
        }
#else
        std::cerr<<"Quick smoke requires a Quick-enabled test build"<<std::endl; return 2;
#endif
    }
    if(applicationContracts) {
#ifndef MPASTE_BUILD_TESTS
        std::cerr << "Application contracts require a test build" << std::endl; return 2;
#else
        if(!RuntimeProfile::isTest() || RuntimeProfile::systemClipboardEnabled()) {
            std::cerr << "Application contracts require an isolated profile without system clipboard" << std::endl; return 2;
        }
#endif
    }
    const bool fixtureSmoke = startupArguments.contains(QStringLiteral("--fixture-smoke"));
    const bool prepareManual = startupArguments.contains(QStringLiteral("--prepare-manual-profile"));
    if (prepareManual) {
#if defined(MPASTE_BUILD_TESTS) && defined(Q_OS_WIN)
        if (!RuntimeProfile::isTest() || RuntimeProfile::systemClipboardEnabled() || fixtureSmoke) {
            std::cerr << "Preparation requires only --test-profile, without clipboard/fixture mode" << std::endl;
            return 2;
        }
#else
        std::cerr << "Manual profile preparation requires a Windows test build" << std::endl;
        return 2;
#endif
    }
    if (fixtureSmoke) {
#ifndef MPASTE_BUILD_TESTS
        std::cerr << "Fixture runner requires MPASTE_BUILD_TESTS=ON" << std::endl;
        return 2;
#else
        if (!RuntimeProfile::isTest()) {
            std::cerr << "--fixture-smoke requires --test-profile" << std::endl;
            return 2;
        }
#endif
    }
#ifdef __GLIBC__
    // glibc serves a big block (a decoded screenshot, a card picture) from the
    // heap once one of that size has been freed, and that heap then stays
    // grown long after. A fixed threshold keeps big blocks separately mapped,
    // so they go back to the system when freed.
    mallopt(M_MMAP_THRESHOLD, 256 * 1024);
#endif
    installFileLogger();
    configureOpenGLBackend();

    QSurfaceFormat format;
    format.setSwapInterval(1);
    format.setSwapBehavior(QSurfaceFormat::DoubleBuffer);
    QSurfaceFormat::setDefaultFormat(format);

    qputenv("QT_AUTO_SCREEN_SCALE_FACTOR", "1");
#ifdef Q_OS_LINUX
    // In a Wayland session MPaste runs as a Wayland client (the GNOME companion
    // works with its windows there), however it was started; a platform the
    // user chose still wins.
    if (qgetenv("XDG_SESSION_TYPE") == "wayland" && qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", "wayland");
    }
#endif

    QApplication app(argc, argv);
    // MPaste lives in the tray: closing a parentless window (the save dialog)
    // while the panel is hidden must not quit it.
    app.setQuitOnLastWindowClosed(false);
#ifdef MPASTE_BUILD_TESTS
    prepareApplicationContractFonts();
#endif
    configureApplicationFont(app);
#ifdef MPASTE_BUILD_TESTS
    if(writingContracts) return runLocalWritingContracts();
    if(mcpContracts) return runLocalMcpContracts();
    if(mcpContractHost) return runLocalMcpContractHost(app);
    if(mcpSdkHost) return runLocalMcpSdkHost(app);
    if(applicationContracts) return runApplicationContracts();
#ifdef Q_OS_WIN
    if(nativeClipboardReadback) return runNativeClipboardReadback();
    if(nativeClipboardSmoke) {
        return runNativeClipboardSmoke(uiHost,historyMarker);
    }
#endif
#endif
    SingleApplication singleApp(RuntimeProfile::instanceId());

    if (singleApp.isPrimaryInstance()) {
        WindowCaptureExclusion windowCaptureExclusion;
        app.setApplicationName("MPaste");
        app.setWindowIcon(QIcon(":/resources/resources/mpaste.svg"));
        QNetworkProxyFactory::setUseSystemConfiguration(true);

        // Load translations
        QString locale = QLocale::system().name();
        QTranslator translator;
        QString appDir = QCoreApplication::applicationDirPath();
        QStringList searchPaths = {
            appDir + "/translations/MPaste_" + locale + ".qm",
            appDir + "/../translations/MPaste_" + locale + ".qm",
            appDir + "/../share/MPaste/translations/MPaste_" + locale + ".qm", // the .deb layout
            QStringLiteral(":/translations/MPaste_") + locale + ".qm"
        };


        bool loaded = false;
        for (const QString &path : searchPaths) {
            if (translator.load(path)) {
                loaded = true;
                break;
            }
        }

        if (loaded) {
            app.installTranslator(&translator);
        } else {
            qWarning() << "Failed to load translation for" << locale;
        }

#if defined(MPASTE_BUILD_TESTS) && defined(Q_OS_WIN)
        // Prepare before ThemeManager creates settings.ini, so a fresh profile
        // is distinguishable from an existing profile that must not be seeded.
        if (prepareManual || RuntimeProfile::isInteractive()) {
            QString error;
            if (!ManualPasteProfile::prepare(&error)) { qCritical().noquote() << error; return 2; }
            if (prepareManual) return 0;
            if (!ManualPasteProfile::publishStartupSeed(&error)) { qCritical().noquote() << error; return 2; }
        }
#endif

        ThemeManager::instance()->initialize();
#ifdef MPASTE_BUILD_TESTS
        if (fixtureSmoke) return runFixtureSmoke(app);
#endif

#ifdef MPASTE_ENABLE_QUICK_UI
        if(uiHost==QStringLiteral("quick")) {
            ClipboardBoardSession history(MPasteSettings::CLIPBOARD_CATEGORY_NAME);
            ClipboardBoardSession favorites(MPasteSettings::STAR_CATEGORY_NAME);
            ClipboardApplication application({{history.getCategory(),&history},{favorites.getCategory(),&favorites}},&history,&favorites);
            QuickPanelHost host(&application);
            QString error;
            if(!host.initialize(&error)) { qCritical().noquote()<<error; return 2; }
#ifdef MPASTE_BUILD_TESTS
            if(quickSmoke) { startQuickHostSmoke(app,application,host); return app.exec(); }
#endif
            application.loadFromSaveDir();
            if(RuntimeProfile::desktopIntegrationEnabled()) PlatformRelated::startWindowTracking();
            HotkeyManager hotkey;
            if(RuntimeProfile::desktopIntegrationEnabled() && !hotkey.registerHotkey(QKeySequence(MPasteSettings::getInst()->getShortcutStr()))) {
                qCritical()<<"Quick host hotkey registration failed; choose a free shortcut in Widgets preferences";
                return 3;
            }
            QObject::connect(&hotkey,&HotkeyManager::hotkeyPressed,&host,[&host] {
#ifdef Q_OS_WIN
                runAfterAltReleased(&host,[&host] { host.togglePanel(); });
#else
                host.togglePanel();
#endif
            });
            QObject::connect(&singleApp,&SingleApplication::messageReceived,&host,[&host](const QString &message) {
                if(message==QStringLiteral("toggle")) host.togglePanel(); else host.showPanel();
            });
            if(app.arguments().contains(QStringLiteral("--show")) || app.arguments().contains(QStringLiteral("--toggle")))
                QTimer::singleShot(0,&host,&QuickPanelHost::showPanel);
            return app.exec();
        }
#endif

        MPasteWidget widget;
        widget.setWindowTitle(RuntimeProfile::isInteractive() ? QStringLiteral("MyPaste 手动验收") : QStringLiteral("MPaste"));
        widget.setFixedWidth(QApplication::primaryScreen()->geometry().width());

        if (RuntimeProfile::desktopIntegrationEnabled()) PlatformRelated::startWindowTracking();

        HotkeyManager hotkeyManager;
        QString shortcutStr = MPasteSettings::getInst()->getShortcutStr();
        if (RuntimeProfile::desktopIntegrationEnabled() && !hotkeyManager.registerHotkey(QKeySequence(shortcutStr))) {
            qWarning() << "Failed to register global hotkey" << shortcutStr;
            if (RuntimeProfile::isInteractive()) return 3;
        }
        qInfo() << "[startup] interactive" << RuntimeProfile::isInteractive()
                << "desktopIntegration" << RuntimeProfile::desktopIntegrationEnabled();

        bool isShowingWidget = false;

        auto shortcutUsesAlt = []() {
            const QKeySequence shortcut(MPasteSettings::getInst()->getShortcutStr());
            if (shortcut.isEmpty()) {
                return false;
            }
            const auto modifiers = Qt::KeyboardModifiers(shortcut[0] & Qt::KeyboardModifierMask);
            return modifiers.testFlag(Qt::AltModifier);
        };

        auto showWidget = [&widget, &isShowingWidget](bool immediateForAltHotkey = false) {
            QElapsedTimer wakeTimer;
            wakeTimer.start();

            WId focusWinId = PlatformRelated::previousActiveWindow();
            if (!focusWinId) {
                focusWinId = PlatformRelated::currActiveWindow();
            }
            MPasteSettings::getInst()->setCurrFocusWinId(focusWinId);

            QScreen* currentScreen = QGuiApplication::screenAt(QCursor::pos());
            if (!currentScreen) {
                currentScreen = getScreenForWindow(focusWinId);
            }
            if (!currentScreen) {
                currentScreen = QGuiApplication::primaryScreen();
            }

            // GNOME places the panel on the pointer's monitor before
            // painting. A primary-screen fixed width prevents Mutter from
            // resizing it when the next invocation targets another monitor.
#ifdef Q_OS_LINUX
            if (GnomeBridge::isWayland()) {
                widget.setMinimumWidth(0);
                widget.setMaximumWidth(QWIDGETSIZE_MAX);
                widget.resize(currentScreen->availableSize().width(), widget.height());
            } else
#endif
            {
                widget.setFixedWidth(currentScreen->availableSize().width());
            }

            isShowingWidget = true;

            qInfo().noquote() << QStringLiteral("[wake] showWidget prep done: %1 ms").arg(wakeTimer.elapsed());

            const int showDelayMs = immediateForAltHotkey ? 0 : 50;
            QTimer::singleShot(showDelayMs, [&widget, currentScreen, wakeTimer]() {
                qInfo().noquote() << QStringLiteral("[wake] timer fired: %1 ms").arg(wakeTimer.elapsed());
                widget.setVisibleWithAnnimation(true);
                qInfo().noquote() << QStringLiteral("[wake] setVisibleWithAnnimation done: %1 ms").arg(wakeTimer.elapsed());
                widget.raise();
                widget.activateWindow();
                widget.move(currentScreen->geometry().x(),
                          currentScreen->geometry().y() +
                          currentScreen->geometry().height() -
                          widget.height());

                PlatformRelated::activateWindow(widget.winId());
                qInfo().noquote() << QStringLiteral("[wake] showWidget complete: %1 ms").arg(wakeTimer.elapsed());
            });
        };

        QObject::connect(qApp, &QGuiApplication::applicationStateChanged,
            [&widget, &isShowingWidget](Qt::ApplicationState state) {
                if (state == Qt::ApplicationInactive) {
                    QTimer::singleShot(100, [&widget, &isShowingWidget]() {
                        // A file dialog of ours (or the desktop portal's, which is
                        // another process) takes focus; the panel it hangs on stays.
                        if (qApp->property("mpasteFileDialogOpen").toBool()) {
                            return;
                        }
                        if (QGuiApplication::applicationState() != Qt::ApplicationActive)
                            widget.hideQuickStack();
                        if (isShowingWidget) {
                            widget.setVisibleWithAnnimation(false);
                            isShowingWidget = false;
                        }
                    });
                }
            });


        auto toggleWidget = [&widget, &isShowingWidget, showWidget, shortcutUsesAlt]() {
            qInfo().noquote() << QStringLiteral("[wake] toggleWidget entered");
            if (widget.consumeHotkeyForOnboarding()) {
                return;
            }
            const bool altHotkey = shortcutUsesAlt();
            if (widget.isVisible() || isShowingWidget) {
                auto hideWidget = [&widget, &isShowingWidget]() {
                    widget.setVisibleWithAnnimation(false);
                    isShowingWidget = false;
                };
#ifdef Q_OS_WIN
                if (altHotkey) {
                    runAfterAltReleased(&widget, hideWidget);
                } else {
                    hideWidget();
                }
#else
                hideWidget();
#endif
                return;
            }
            if (MPasteSettings::getInst()->getActivationLayout() == MPasteSettings::LayoutStack) {
                if (widget.isQuickStackVisible()) widget.hideQuickStack();
                else widget.showQuickStack();
                return;
            }
            showWidget(altHotkey);
        };
        // Tab in the stack opens the full panel for the same paste target.
        QObject::connect(&widget, &MPasteWidget::expandToPanelRequested,
                         [showWidget]() { showWidget(false); });
        QObject::connect(&widget, &MPasteWidget::shortcutChanged,
            [&hotkeyManager, &widget, &shortcutStr](const QString &newShortcut) {
                if (!RuntimeProfile::desktopIntegrationEnabled()) { shortcutStr = newShortcut; return; }
                hotkeyManager.unregisterHotkey();
                if (!hotkeyManager.registerHotkey(QKeySequence(newShortcut))) {
                    hotkeyManager.registerHotkey(QKeySequence(shortcutStr));
                    MPasteSettings::getInst()->setShortcutStr(shortcutStr);
                    QMessageBox::warning(&widget, QStringLiteral("MPaste"),
                        QStringLiteral("快捷键注册失败。请检查 GNOME 设置 → 键盘 → 自定义快捷键，"
                                       "确认没有其他程序占用该组合键。已保留原快捷键。"));
                } else {
                    shortcutStr = newShortcut;
                }
            });

        QObject::connect(&hotkeyManager, &HotkeyManager::hotkeyPressed, toggleWidget);
        QObject::connect(&singleApp, &SingleApplication::messageReceived,
            [showWidget, toggleWidget](const QString &message) {
                if (message == QStringLiteral("toggle")) toggleWidget();
                else showWidget();
            });

        if (app.arguments().contains(QStringLiteral("--show")) ||
            app.arguments().contains(QStringLiteral("--toggle"))) {
            QTimer::singleShot(0, &widget, [showWidget]() { showWidget(); });
        }
        // First run: the guide, which also sets up the GNOME extension; the
        // warning below is for later runs without it.
        bool needsExtension = false;
#ifdef Q_OS_LINUX
        if (GnomeBridge::isWayland()) {
            needsExtension = !GnomeBridge::companionRunning();
        }
#endif
        const bool firstRun = MPasteSettings::getInst()->getOnboardingVersion() < 1;
        if (firstRun && !RuntimeProfile::isTest()) {
            QTimer::singleShot(600, &widget, [&widget, needsExtension]() { widget.showOnboarding(needsExtension); });
        }
#ifdef Q_OS_LINUX
        if (GnomeBridge::isWayland() && !firstRun) {
            // Only when the extension is not running at all: a failed or late
            // registration (a restart, the extension loading after MPaste at
            // login) is retried by GnomeBridge and needs nothing from the user.
            QTimer::singleShot(3000, &widget, [&widget]() {
                if (!GnomeBridge::companionRunning()) {
                    QMessageBox::warning(&widget, QStringLiteral("MPaste — GNOME Wayland"),
                        QStringLiteral("Enable the MPaste Wayland Integration GNOME extension, "
                                       "then log out and log back in.\n\n"
                                       "Setup: python3 tools/install_gnome_wayland.py\n\n"
                                       "Background clipboard capture, the global shortcut and automatic "
                                       "paste require this extension on GNOME Wayland."));
                }
            });
        }
#endif
        return app.exec();
    } else {
        if (prepareManual) {
            std::cerr << "Manual profile is already in use; preparation did not run" << std::endl;
            return 2;
        }
        singleApp.sendMessage(app.arguments().contains(QStringLiteral("--toggle")) ? "toggle" : "show");
        return 0;
    }
}
