// input: Complete MCP grants, RuntimeProfile and platform user protection.
// output: Bounded, atomic authorization records with private directory inheritance.
// pos: QtCore-only credential persistence shared by the app and console bridge.
// update: Keep utils/README.md and mcp/README.md in sync.
#include "LocalMcpCredentialStore.h"
#include "RuntimeProfile.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QSaveFile>
#include <QStandardPaths>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <aclapi.h>
#include <sddl.h>
#include <wincrypt.h>
#else
#include <cerrno>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace {
constexpr qint64 maximumRecordBytes = 1048576;
#ifdef Q_OS_WIN
const QByteArray recordHeader("MyPaste MCP DPAPI v1\n");
#else
const QByteArray recordHeader("MyPaste MCP private v1\n");
#endif

bool fail(QString *error, const QString &message) {
    if (error) *error = message;
    return false;
}

bool validDocument(const QJsonObject &document, QString *error) {
    if (document.size() != 3 || !document.value(QStringLiteral("version")).isDouble()
        || document.value(QStringLiteral("version")).toDouble() != 1
        || !document.value(QStringLiteral("enabled")).isBool()
        || !document.value(QStringLiteral("clients")).isArray()) {
        return fail(error, QStringLiteral("Invalid MCP credential record."));
    }
    return true;
}

bool credentialPathExists(const QString &path, bool *exists, QString *error) {
#ifdef Q_OS_WIN
    const QString nativePath = QDir::toNativeSeparators(path);
    const DWORD attributes = GetFileAttributesW(reinterpret_cast<LPCWSTR>(nativePath.utf16()));
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        const DWORD code = GetLastError();
        if (code != ERROR_FILE_NOT_FOUND && code != ERROR_PATH_NOT_FOUND) {
            return fail(error, QStringLiteral("Cannot inspect the MCP credential path."));
        }
        *exists = false;
        return true;
    }
    if (attributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) {
        return fail(error, QStringLiteral("Invalid MCP credential path."));
    }
#else
    const QByteArray encoded = QFile::encodeName(path);
    struct stat information{};
    if (::lstat(encoded.constData(), &information) != 0) {
        if (errno != ENOENT) {
            return fail(error, QStringLiteral("Cannot inspect the MCP credential path."));
        }
        *exists = false;
        return true;
    }
    if (!S_ISREG(information.st_mode)) {
        return fail(error, QStringLiteral("Invalid MCP credential path."));
    }
#endif
    *exists = true;
    return true;
}

#ifdef Q_OS_WIN
QByteArray privateSecurityDescriptor(QString *error) {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        fail(error, QStringLiteral("Cannot identify the MCP credential owner."));
        return {};
    }
    DWORD bytes = 0;
    GetTokenInformation(token, TokenUser, nullptr, 0, &bytes);
    QByteArray userInformation(static_cast<qsizetype>(bytes), '\0');
    const bool obtained = bytes > 0
        && GetTokenInformation(token, TokenUser, userInformation.data(), bytes, &bytes);
    CloseHandle(token);
    if (!obtained) {
        fail(error, QStringLiteral("Cannot identify the MCP credential owner."));
        return {};
    }
    const auto *user = reinterpret_cast<const TOKEN_USER *>(userInformation.constData());
    LPWSTR sidText = nullptr;
    if (!ConvertSidToStringSidW(user->User.Sid, &sidText)) {
        fail(error, QStringLiteral("Cannot prepare MCP credential protection."));
        return {};
    }
    const QString sid = QString::fromWCharArray(sidText);
    LocalFree(sidText);
    const QString sddl = QStringLiteral("O:%1D:P(A;OICI;FA;;;%1)").arg(sid);
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    DWORD descriptorBytes = 0;
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(
            reinterpret_cast<LPCWSTR>(sddl.utf16()), SDDL_REVISION_1,
            &descriptor, &descriptorBytes)) {
        fail(error, QStringLiteral("Cannot prepare MCP credential protection."));
        return {};
    }
    const QByteArray result(reinterpret_cast<const char *>(descriptor), descriptorBytes);
    LocalFree(descriptor);
    return result;
}

bool makePrivate(const QString &path, bool directory, QByteArray &descriptor, QString *error) {
    const QString nativePath = QDir::toNativeSeparators(path);
    const DWORD flags = FILE_FLAG_OPEN_REPARSE_POINT
        | (directory ? FILE_FLAG_BACKUP_SEMANTICS : 0);
    HANDLE handle = CreateFileW(reinterpret_cast<LPCWSTR>(nativePath.utf16()),
        READ_CONTROL | WRITE_DAC | FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
        flags, nullptr);
    if (handle == INVALID_HANDLE_VALUE) {
        return fail(error, QStringLiteral("Cannot protect the MCP credential path."));
    }
    BY_HANDLE_FILE_INFORMATION information{};
    const bool validPath = GetFileInformationByHandle(handle, &information)
        && !(information.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
        && bool(information.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == directory;
    BOOL defaulted = FALSE;
    PACL dacl = nullptr;
    BOOL present = FALSE;
    const bool protectedPath = validPath
        && GetSecurityDescriptorDacl(descriptor.data(), &present, &dacl, &defaulted)
        && present && dacl
        && SetSecurityInfo(handle, SE_FILE_OBJECT,
            DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION,
            nullptr, nullptr, dacl, nullptr) == ERROR_SUCCESS;
    CloseHandle(handle);
    if (!protectedPath) {
        return fail(error, QStringLiteral("Cannot protect the MCP credential path."));
    }
    return true;
}

bool prepareDirectory(const QString &path, QByteArray &descriptor, QString *error) {
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        return fail(error, QStringLiteral("Cannot create the MCP credential directory."));
    }
    SECURITY_ATTRIBUTES attributes{};
    attributes.nLength = sizeof(attributes);
    attributes.lpSecurityDescriptor = descriptor.data();
    const QString nativePath = QDir::toNativeSeparators(path);
    if (!CreateDirectoryW(reinterpret_cast<LPCWSTR>(nativePath.utf16()), &attributes)
        && GetLastError() != ERROR_ALREADY_EXISTS) {
        return fail(error, QStringLiteral("Cannot create the MCP credential directory."));
    }
    return makePrivate(path, true, descriptor, error);
}

bool transformRecord(const QByteArray &input, QByteArray *output, bool protect, QString *error) {
    DATA_BLOB source{};
    source.cbData = static_cast<DWORD>(input.size());
    source.pbData = reinterpret_cast<BYTE *>(const_cast<char *>(input.constData()));
    DATA_BLOB result{};
    const bool success = protect
        ? CryptProtectData(&source, L"MyPaste MCP credentials", nullptr, nullptr, nullptr,
            CRYPTPROTECT_UI_FORBIDDEN, &result)
        : CryptUnprotectData(&source, nullptr, nullptr, nullptr, nullptr,
            CRYPTPROTECT_UI_FORBIDDEN, &result);
    if (!success) {
        return fail(error, QStringLiteral("MCP credential protection failed."));
    }
    if (result.cbData > maximumRecordBytes) {
        SecureZeroMemory(result.pbData, result.cbData);
        LocalFree(result.pbData);
        return fail(error, QStringLiteral("MCP credential record exceeds the size limit."));
    }
    *output = QByteArray(reinterpret_cast<const char *>(result.pbData), result.cbData);
    SecureZeroMemory(result.pbData, result.cbData);
    LocalFree(result.pbData);
    return true;
}
#else
bool makePrivate(const QString &path, bool directory, QString *error) {
    const QByteArray encoded = QFile::encodeName(path);
    struct stat information{};
    const mode_t permissions = directory ? S_IRWXU : (S_IRUSR | S_IWUSR);
    if (::lstat(encoded.constData(), &information) != 0
        || information.st_uid != ::geteuid()
        || (directory ? !S_ISDIR(information.st_mode) : !S_ISREG(information.st_mode))
        || ::chmod(encoded.constData(), permissions) != 0) {
        return fail(error, QStringLiteral("Cannot protect the MCP credential path."));
    }
    return true;
}

bool prepareDirectory(const QString &path, QString *error) {
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        return fail(error, QStringLiteral("Cannot create the MCP credential directory."));
    }
    const QByteArray encoded = QFile::encodeName(path);
    if (::mkdir(encoded.constData(), S_IRWXU) != 0 && errno != EEXIST) {
        return fail(error, QStringLiteral("Cannot create the MCP credential directory."));
    }
    return makePrivate(path, true, error);
}
#endif
}

namespace LocalMcpCredentialStore {
QString storagePath() {
    const QString configurationRoot = RuntimeProfile::isTest()
        ? RuntimeProfile::rootDir()
        : QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    if (configurationRoot.isEmpty()) return {};
    const QString root = RuntimeProfile::isTest()
        ? configurationRoot : QDir(configurationRoot).filePath(QStringLiteral("MyPaste"));
    return QDir(root).filePath(QStringLiteral("mcp/credentials.dat"));
}

QString serverName() {
    return RuntimeProfile::instanceId() + QStringLiteral(".mcp");
}

bool load(QJsonObject *document, QString *error) {
    if (error) error->clear();
    if (!document) return fail(error, QStringLiteral("Missing MCP credential destination."));
    const QString path = storagePath();
    if (path.isEmpty()) return fail(error, QStringLiteral("MCP credential storage is unavailable."));
    const QFileInfo information(path);
    bool exists = false;
    if (!credentialPathExists(path, &exists, error)) return false;
    if (!exists) {
        *document = {{QStringLiteral("version"), 1}, {QStringLiteral("enabled"), false},
                     {QStringLiteral("clients"), QJsonArray{}}};
        return true;
    }
#ifdef Q_OS_WIN
    QByteArray descriptor = privateSecurityDescriptor(error);
    if (descriptor.isEmpty()
        || !makePrivate(information.absolutePath(), true, descriptor, error)
        || !makePrivate(path, false, descriptor, error)) return false;
#else
    if (!makePrivate(information.absolutePath(), true, error)
        || !makePrivate(path, false, error)) return false;
#endif
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return fail(error, QStringLiteral("Cannot read the MCP credential record."));
    }
    const QByteArray stored = file.read(maximumRecordBytes + 1);
    if (file.error() != QFileDevice::NoError || stored.size() > maximumRecordBytes
        || !stored.startsWith(recordHeader)) {
        return fail(error, QStringLiteral("Invalid MCP credential record."));
    }
    QByteArray plain;
#ifdef Q_OS_WIN
    if (!transformRecord(stored.mid(recordHeader.size()), &plain, false, error)) return false;
#else
    plain = stored.mid(recordHeader.size());
#endif
    QJsonParseError parseError{};
    const QJsonDocument parsed = QJsonDocument::fromJson(plain, &parseError);
    plain.fill('\0');
    if (parseError.error != QJsonParseError::NoError || !parsed.isObject()
        || !validDocument(parsed.object(), error)) {
        return fail(error, QStringLiteral("Invalid MCP credential record."));
    }
    *document = parsed.object();
    return true;
}

bool save(const QJsonObject &document, QString *error) {
    if (error) error->clear();
    if (!validDocument(document, error)) return false;
    QByteArray plain = QJsonDocument(document).toJson(QJsonDocument::Compact);
    if (plain.size() > maximumRecordBytes) {
        plain.fill('\0');
        return fail(error, QStringLiteral("MCP credential record exceeds the size limit."));
    }
    QByteArray stored = recordHeader;
#ifdef Q_OS_WIN
    QByteArray protectedRecord;
    const bool protectedSuccessfully = transformRecord(plain, &protectedRecord, true, error);
    plain.fill('\0');
    if (!protectedSuccessfully) return false;
    stored.append(protectedRecord);
#else
    stored.append(plain);
    plain.fill('\0');
#endif
    if (stored.size() > maximumRecordBytes) {
        return fail(error, QStringLiteral("MCP credential record exceeds the size limit."));
    }
    const QString path = storagePath();
    if (path.isEmpty()) return fail(error, QStringLiteral("MCP credential storage is unavailable."));
    const QFileInfo information(path);
    bool exists = false;
    if (!credentialPathExists(path, &exists, error)) return false;
#ifdef Q_OS_WIN
    QByteArray descriptor = privateSecurityDescriptor(error);
    if (descriptor.isEmpty() || !prepareDirectory(information.absolutePath(), descriptor, error)
        || (exists && !makePrivate(path, false, descriptor, error))) return false;
#else
    if (!prepareDirectory(information.absolutePath(), error)
        || (exists && !makePrivate(path, false, error))) return false;
#endif
    QSaveFile file(path);
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly)) {
        return fail(error, QStringLiteral("Cannot open an atomic MCP credential update."));
    }
#ifndef Q_OS_WIN
    if (::fchmod(file.handle(), S_IRUSR | S_IWUSR) != 0) {
        file.cancelWriting();
        return fail(error, QStringLiteral("Cannot protect the MCP credential update."));
    }
#endif
    if (file.write(stored) != stored.size() || !file.commit()) {
        return fail(error, QStringLiteral("Cannot commit the MCP credential update."));
    }
    return true;
}
}
