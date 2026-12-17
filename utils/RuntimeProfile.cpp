// input: RuntimeProfile.h and explicit startup arguments.
// output: Validated profile paths, retired test mode rejection, desktop permissions and IPC identity.
// pos: QtCore startup boundary; no clipboard, registry or GUI access.
// update: Keep utils/README.md and profile regression coverage in sync.
#include "RuntimeProfile.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace {
const QByteArray markerContents("MyPaste test profile v1\n");
const QString markerName = QStringLiteral(".mypaste-test-profile");

struct Profile {
    QString root;
    bool clipboard = true;
    bool interactive = false;
};
Profile current;

bool fail(QString *error, const QString &message) {
    if (error) *error = message;
    return false;
}

QString pathIdentity(const QString &path) {
    const QString cleaned = QDir::cleanPath(QDir::fromNativeSeparators(path));
#ifdef Q_OS_WIN
    return cleaned.toCaseFolded();
#else
    return cleaned;
#endif
}

bool isLink(const QString &path) {
    const QFileInfo info(path);
    if (info.isSymbolicLink() || info.isJunction()) return true;
#ifdef Q_OS_WIN
    const DWORD attributes = GetFileAttributesW(reinterpret_cast<LPCWSTR>(QDir::toNativeSeparators(path).utf16()));
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_REPARSE_POINT);
#else
    return false;
#endif
}

bool validateAncestors(const QString &path, QString *error) {
    QString ancestor = path;
    while (true) {
        if (isLink(ancestor)) return fail(error, QStringLiteral("Test profile paths cannot contain links or reparse points: %1").arg(ancestor));
        const QFileInfo info(ancestor);
        if (info.exists() && !info.isDir()) return fail(error, QStringLiteral("Test profile path is not a directory: %1").arg(ancestor));
        const QString parent = info.absolutePath();
        if (pathIdentity(parent) == pathIdentity(ancestor)) break;
        ancestor = parent;
    }
    return true;
}

bool validateChild(const QString &path, bool directory, QString *error) {
    const QFileInfo info(path);
    if (isLink(path)) return fail(error, QStringLiteral("Test profile files cannot be links or reparse points: %1").arg(path));
    if (info.exists() && (directory ? !info.isDir() : !info.isFile())) {
        return fail(error, QStringLiteral("Unexpected test profile path type: %1").arg(path));
    }
    return true;
}

QString canonicalRoot(const QString &root) {
    QString ancestor = root;
    QStringList suffix;
    while (!QFileInfo::exists(ancestor)) {
        const QFileInfo info(ancestor);
        suffix.prepend(info.fileName());
        const QString parent = info.absolutePath();
        if (parent == ancestor) return {};
        ancestor = parent;
    }
    const QString canonical = QFileInfo(ancestor).canonicalFilePath();
    if (canonical.isEmpty()) return {};
    return suffix.isEmpty() ? canonical : QDir(canonical).filePath(suffix.join(QLatin1Char('/')));
}

bool validateTree(const QString &root, QString *error) {
    QStringList pending{root};
    while (!pending.isEmpty()) {
        const QDir directory(pending.takeLast());
        const QFileInfoList entries = directory.entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);
        for (const QFileInfo &entry : entries) {
            const QString path = entry.absoluteFilePath();
            if (isLink(path)) return fail(error, QStringLiteral("Test profile contents cannot contain links or reparse points: %1").arg(path));
            // Descend only after checking the entry itself. Never ask Qt to
            // recursively follow a directory whose link type is unverified.
            if (entry.isDir()) pending.append(path);
        }
    }
    return true;
}

bool prepareRoot(const QString &root, QString *error) {
    if (!validateAncestors(root, error)) return false;
    const QDir dir(root);
    const QString marker = dir.filePath(markerName);
    if (!validateChild(marker, false, error) ||
        !validateChild(dir.filePath(QStringLiteral("settings.ini")), false, error) ||
        !validateChild(dir.filePath(QStringLiteral("history")), true, error) ||
        !validateChild(dir.filePath(QStringLiteral("logs")), true, error)) return false;

    const bool marked = QFileInfo::exists(marker);
    if (marked) {
        QFile file(marker);
        if (!file.open(QIODevice::ReadOnly) || file.read(markerContents.size() + 1) != markerContents) {
            return fail(error, QStringLiteral("Invalid MyPaste test profile marker: %1").arg(marker));
        }
        if (!validateTree(root, error)) return false;
    } else if (dir.exists() && !dir.entryList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot).isEmpty()) {
        return fail(error, QStringLiteral("Refusing an unmarked nonempty test profile directory: %1").arg(root));
    }

    if (!QDir().mkpath(root)) return fail(error, QStringLiteral("Cannot create test profile directory: %1").arg(root));
    if (!marked) {
        QFile file(marker);
        if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly) ||
            file.write(markerContents) != markerContents.size() || !file.flush()) {
            return fail(error, QStringLiteral("Cannot create MyPaste test profile marker: %1").arg(marker));
        }
    }
    if (!dir.mkpath(QStringLiteral("history")) || !dir.mkpath(QStringLiteral("logs"))) {
        return fail(error, QStringLiteral("Cannot create test profile history/log directories: %1").arg(root));
    }
    return true;
}
}

namespace RuntimeProfile {
bool configure(const QStringList &arguments, QString *error) {
    if (error) error->clear();
    QString root;
    bool specified = false;
    bool clipboard = false;
    bool interactive = false;
    for (int i = 1; i < arguments.size(); ++i) {
        const QString &argument = arguments.at(i);
        if (argument == QStringLiteral("--test-profile")) {
            if (specified) return fail(error, QStringLiteral("--test-profile can only be specified once"));
            specified = true;
            if (i + 1 >= arguments.size() || arguments.at(i + 1).isEmpty() || arguments.at(i + 1).startsWith(QLatin1Char('-'))) {
                return fail(error, QStringLiteral("--test-profile requires an absolute directory"));
            }
            root = QDir::fromNativeSeparators(arguments.at(++i));
        } else if (argument == QStringLiteral("--test-system-clipboard")) {
            if (clipboard) return fail(error, QStringLiteral("--test-system-clipboard can only be specified once"));
            clipboard = true;
        } else if (argument == QStringLiteral("--test-interactive")) {
#if defined(MPASTE_BUILD_TESTS) && defined(Q_OS_WIN)
            if (interactive) return fail(error, QStringLiteral("--test-interactive can only be specified once"));
            interactive = true;
#else
            return fail(error, QStringLiteral("Interactive profiles require a Windows test build"));
#endif
        } else if (argument == QStringLiteral("--writing-contracts") || argument == QStringLiteral("--mcp-contracts")
                   || argument == QStringLiteral("--mcp-contract-host") || argument == QStringLiteral("--mcp-sdk-host")) {
            return fail(error, QStringLiteral("Retired test option: %1").arg(argument));
        } else if (argument.startsWith(QStringLiteral("--test-"))) {
            return fail(error, QStringLiteral("Unknown test option: %1; use --test-profile <absolute-directory>").arg(argument));
        }
    }
    if (interactive && (!specified || !clipboard || arguments.contains(QStringLiteral("--fixture-smoke"))
        || arguments.contains(QStringLiteral("--prepare-manual-profile")))) {
        return fail(error, QStringLiteral("--test-interactive requires --test-profile and --test-system-clipboard, without fixture/preparation mode"));
    }
    if (!specified) {
        if (clipboard) return fail(error, QStringLiteral("--test-system-clipboard requires --test-profile"));
        current = {};
        return true;
    }
    if (!QDir::isAbsolutePath(root)) return fail(error, QStringLiteral("Test profile directory must be absolute"));
#ifdef Q_OS_WIN
    // Drive-qualified local paths avoid per-drive working directories and device/UNC aliases.
    if (root.size() < 3 || !root.at(0).isLetter() || root.at(1) != QLatin1Char(':') ||
        root.at(2) != QLatin1Char('/') || root.mid(2).contains(QLatin1Char(':'))) {
        return fail(error, QStringLiteral("Test profile directory must be a local absolute drive path"));
    }
#endif
    root = QDir::cleanPath(root);
#ifdef Q_OS_WIN
    for (const QString &component : root.mid(3).split(QLatin1Char('/'), Qt::SkipEmptyParts)) {
        if (component.endsWith(QLatin1Char('.')) || component.endsWith(QLatin1Char(' '))) {
            return fail(error, QStringLiteral("Test profile path components cannot end in a dot or space"));
        }
    }
#endif
    // Check links before resolving existing ancestors, otherwise canonicalization
    // would hide the junction that made a seemingly isolated path escape.
    if (!validateAncestors(root, error)) return false;
    root = canonicalRoot(root);
    if (root.isEmpty()) return fail(error, QStringLiteral("Cannot resolve the test profile directory"));
    const QString identity = pathIdentity(root);
    const QString home = pathIdentity(QDir::homePath());
    const QString daily = pathIdentity(QDir::home().filePath(QStringLiteral(".MPaste")));
    if (QDir(root).isRoot() || identity == home || identity == daily || identity.startsWith(daily + QLatin1Char('/'))) {
        return fail(error, QStringLiteral("Refusing a filesystem root, home or daily MPaste data directory"));
    }
    if (!prepareRoot(root, error)) return false;
    current = {root, clipboard, interactive};
    return true;
}

bool isTest() { return !current.root.isEmpty(); }
bool isInteractive() { return current.interactive; }
bool desktopIntegrationEnabled() { return !isTest() || isInteractive(); }
bool systemClipboardEnabled() { return current.clipboard; }
QString rootDir() { return current.root; }
QString dataDir() { return isTest() ? QDir(current.root).filePath(QStringLiteral("history")) : QString(); }
QString logDir() { return isTest() ? QDir(current.root).filePath(QStringLiteral("logs")) : QString(); }
QString settingsFile() { return isTest() ? QDir(current.root).filePath(QStringLiteral("settings.ini")) : QString(); }
QString instanceId() {
    if (!isTest()) return QStringLiteral("com.mpaste.app");
    const QByteArray digest = QCryptographicHash::hash(pathIdentity(current.root).toUtf8(), QCryptographicHash::Sha256).toHex().left(24);
    return QStringLiteral("com.mpaste.test.") + QString::fromLatin1(digest);
}
}
