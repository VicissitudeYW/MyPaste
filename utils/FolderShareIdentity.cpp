// input: Explicit public-key pairing and profile-local identity operations.
// output: CNG signatures, protected identity/trust state and actionable native/platform errors.
// pos: Sharing-only Windows backend. Private bytes never leave this translation unit.
// update: Keep utils/README.md and tests/sharing/README.md in sync.
#include "FolderShareIdentity.h"
#include "FolderShareBundle.h"
#include "RuntimeProfile.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QSaveFile>
#include <QScopeGuard>
#include <QSet>
#include <cstring>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <bcrypt.h>
#include <aclapi.h>
#include <sddl.h>
#include <wincrypt.h>
#else
#include <cerrno>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace {
constexpr qint64 MaxStateBytes = 256 * 1024;
const QByteArray recordHeader("MyPaste sharing DPAPI v1\n");
bool fail(QString *error, const QString &text) {
    if (error) *error = QCoreApplication::translate("FolderShareIdentity", text.toUtf8().constData());
    return false;
}
bool keys(const QJsonObject &object, const QStringList &expected) {
    const auto actual = object.keys();
    return QSet<QString>(actual.begin(), actual.end()) == QSet<QString>(expected.begin(), expected.end());
}
bool base64(const QJsonValue &value, QByteArray *result, int size) {
    if (!value.isString() || value.toString().size() > size * 2) return false;
    const QByteArray encoded = value.toString().toLatin1();
    *result = QByteArray::fromBase64(encoded, QByteArray::AbortOnBase64DecodingErrors);
    return result->size() == size && result->toBase64() == encoded;
}
QString encoded(const QByteArray &bytes) { return QString::fromLatin1(bytes.toBase64()); }
bool unsupported(QString *error) {
    return fail(error, QStringLiteral("Publisher identity requires Windows CNG. Use unsigned sharing on this platform."));
}
QByteArray signedHash(const QByteArray &key, const QByteArray &statement) {
    QCryptographicHash hash(QCryptographicHash::Sha256);
    hash.addData(QByteArray("MyPaste folder-share signature v1\n"));
    hash.addData(key);
    hash.addData(statement);
    return hash.result();
}
bool credentialPathExists(const QString &path, bool *exists, QString *error) {
#ifdef Q_OS_WIN
    const QString nativePath = QDir::toNativeSeparators(path);
    const DWORD attributes = GetFileAttributesW(reinterpret_cast<LPCWSTR>(nativePath.utf16()));
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        const DWORD code = GetLastError();
        if (code != ERROR_FILE_NOT_FOUND && code != ERROR_PATH_NOT_FOUND) {
            return fail(error, QStringLiteral("Cannot inspect the sharing identity path."));
        }
        *exists = false;
        return true;
    }
    if (attributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) {
        return fail(error, QStringLiteral("Invalid sharing identity path."));
    }
#else
    const QByteArray encoded = QFile::encodeName(path);
    struct stat information{};
    if (::lstat(encoded.constData(), &information) != 0) {
        if (errno != ENOENT) {
            return fail(error, QStringLiteral("Cannot inspect the sharing identity path."));
        }
        *exists = false;
        return true;
    }
    if (!S_ISREG(information.st_mode)) {
        return fail(error, QStringLiteral("Invalid sharing identity path."));
    }
#endif
    *exists = true;
    return true;
}

#ifdef Q_OS_WIN
QByteArray privateSecurityDescriptor(QString *error) {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        fail(error, QStringLiteral("Cannot identify the sharing identity owner."));
        return {};
    }
    DWORD bytes = 0;
    GetTokenInformation(token, TokenUser, nullptr, 0, &bytes);
    QByteArray userInformation(static_cast<qsizetype>(bytes), '\0');
    const bool obtained = bytes > 0
        && GetTokenInformation(token, TokenUser, userInformation.data(), bytes, &bytes);
    CloseHandle(token);
    if (!obtained) {
        fail(error, QStringLiteral("Cannot identify the sharing identity owner."));
        return {};
    }
    const auto *user = reinterpret_cast<const TOKEN_USER *>(userInformation.constData());
    LPWSTR sidText = nullptr;
    if (!ConvertSidToStringSidW(user->User.Sid, &sidText)) {
        fail(error, QStringLiteral("Cannot prepare sharing identity protection."));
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
        fail(error, QStringLiteral("Cannot prepare sharing identity protection."));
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
        return fail(error, QStringLiteral("Cannot protect the sharing identity path."));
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
        return fail(error, QStringLiteral("Cannot protect the sharing identity path."));
    }
    return true;
}

bool prepareDirectory(const QString &path, QByteArray &descriptor, QString *error) {
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        return fail(error, QStringLiteral("Cannot create the sharing identity directory."));
    }
    SECURITY_ATTRIBUTES attributes{};
    attributes.nLength = sizeof(attributes);
    attributes.lpSecurityDescriptor = descriptor.data();
    const QString nativePath = QDir::toNativeSeparators(path);
    if (!CreateDirectoryW(reinterpret_cast<LPCWSTR>(nativePath.utf16()), &attributes)
        && GetLastError() != ERROR_ALREADY_EXISTS) {
        return fail(error, QStringLiteral("Cannot create the sharing identity directory."));
    }
    return makePrivate(path, true, descriptor, error);
}

bool transformRecord(const QByteArray &input, QByteArray *output, bool protect, QString *error) {
    DATA_BLOB source{};
    source.cbData = static_cast<DWORD>(input.size());
    source.pbData = reinterpret_cast<BYTE *>(const_cast<char *>(input.constData()));
    DATA_BLOB result{};
    const bool success = protect
        ? CryptProtectData(&source, L"MyPaste sharing identity", nullptr, nullptr, nullptr,
            CRYPTPROTECT_UI_FORBIDDEN, &result)
        : CryptUnprotectData(&source, nullptr, nullptr, nullptr, nullptr,
            CRYPTPROTECT_UI_FORBIDDEN, &result);
    if (!success) {
        return fail(error, QStringLiteral("Sharing identity protection failed."));
    }
    if (result.cbData > MaxStateBytes) {
        SecureZeroMemory(result.pbData, result.cbData);
        LocalFree(result.pbData);
        return fail(error, QStringLiteral("The sharing identity record exceeds the size limit."));
    }
    *output = QByteArray(reinterpret_cast<const char *>(result.pbData), result.cbData);
    SecureZeroMemory(result.pbData, result.cbData);
    LocalFree(result.pbData);
    return true;
}
#endif
#ifdef Q_OS_WIN
struct CngKey {
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    BCRYPT_KEY_HANDLE key = nullptr;
    ~CngKey() {
        if (key) BCryptDestroyKey(key);
        if (algorithm) BCryptCloseAlgorithmProvider(algorithm, 0);
    }
    bool open(QString *error) {
        return BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_ECDSA_P256_ALGORITHM, nullptr, 0) >= 0
            || fail(error, QStringLiteral("Windows could not open the sharing signature provider."));
    }
    bool import(const QByteArray &blob, bool privatePart, QString *error) {
        BCRYPT_ECCKEY_BLOB header{};
        if (blob.size() != (privatePart ? 104 : FolderShareIdentity::PublicKeyBytes))
            return fail(error, QStringLiteral("The sharing key has an invalid size or algorithm."));
        std::memcpy(&header, blob.constData(), sizeof(header));
        if (header.cbKey != 32 || header.dwMagic != (privatePart
                ? BCRYPT_ECDSA_PRIVATE_P256_MAGIC : BCRYPT_ECDSA_PUBLIC_P256_MAGIC))
            return fail(error, QStringLiteral("The sharing key has an invalid size or algorithm."));
        return open(error) && (BCryptImportKeyPair(algorithm, nullptr,
            privatePart ? BCRYPT_ECCPRIVATE_BLOB : BCRYPT_ECCPUBLIC_BLOB, &key,
            reinterpret_cast<PUCHAR>(const_cast<char *>(blob.constData())), ULONG(blob.size()), 0) >= 0
            || fail(error, QStringLiteral("Windows rejected the sharing key.")));
    }
    bool exportBlob(bool privatePart, QByteArray *blob, QString *error) {
        ULONG size = 0;
        const LPCWSTR type = privatePart ? BCRYPT_ECCPRIVATE_BLOB : BCRYPT_ECCPUBLIC_BLOB;
        const ULONG expected = privatePart ? 104 : FolderShareIdentity::PublicKeyBytes;
        if (BCryptExportKey(key, nullptr, type, nullptr, 0, &size, 0) < 0 || size != expected)
            return fail(error, QStringLiteral("Windows could not export the sharing key."));
        blob->resize(size);
        if (BCryptExportKey(key, nullptr, type, reinterpret_cast<PUCHAR>(blob->data()), size, &size, 0) < 0
            || size != expected) {
            blob->fill('\0');
            return fail(error, QStringLiteral("Windows could not export the sharing key."));
        }
        return true;
    }
};
#endif

bool validPublicKey(const QByteArray &key, QString *error) {
#ifdef Q_OS_WIN
    CngKey imported;
    return imported.import(key, false, error);
#else
    Q_UNUSED(key);
    return unsupported(error);
#endif
}

QJsonObject emptyState() {
    return {{"version", 1}, {"publisherId", ""}, {"publicKey", ""},
        {"privateKey", ""}, {"trusted", QJsonArray{}}};
}

bool validState(const QJsonObject &state, QString *error) {
    if (!keys(state, {"version", "publisherId", "publicKey", "privateKey", "trusted"})
        || !state.value("version").isDouble() || state.value("version").toDouble() != 1
        || !state.value("publisherId").isString() || !state.value("publicKey").isString()
        || !state.value("privateKey").isString() || !state.value("trusted").isArray()
        || state.value("trusted").toArray().size() > 256)
        return fail(error, QStringLiteral("The protected sharing identity record is invalid. Restore its original profile backup."));
    const QString publisher = state.value("publisherId").toString();
    if (publisher.isEmpty()) {
        if (!state.value("publicKey").toString().isEmpty() || !state.value("privateKey").toString().isEmpty())
            return fail(error, QStringLiteral("The protected sharing identity record is invalid. Restore its original profile backup."));
    } else {
        QByteArray publicKey;
        QByteArray privateKey;
        const auto clearPrivate = qScopeGuard([&] { privateKey.fill('\0'); });
        if (!FolderShareBundle::isUuid(publisher) || !base64(state.value("publicKey"), &publicKey, 72)
            || !base64(state.value("privateKey"), &privateKey, 104))
            return fail(error, QStringLiteral("The protected sharing identity record is invalid. Restore its original profile backup."));
#ifdef Q_OS_WIN
        CngKey imported;
        QByteArray exported;
        if (!imported.import(privateKey, true, error) || !imported.exportBlob(false, &exported, error)
            || exported != publicKey || !validPublicKey(publicKey, error))
            return fail(error, QStringLiteral("The local sharing key pair is inconsistent. Restore its original profile backup."));
#else
        return unsupported(error);
#endif
    }
    QSet<QString> publishers;
    for (const QJsonValue &value : state.value("trusted").toArray()) {
        const QJsonObject entry = value.toObject();
        QByteArray publicKey;
        const QString id = entry.value("publisherId").toString();
        if (!value.isObject() || !keys(entry, {"publisherId", "publicKey", "fingerprint", "label", "revoked"})
            || !FolderShareBundle::isUuid(id) || publishers.contains(id)
            || !base64(entry.value("publicKey"), &publicKey, 72) || !validPublicKey(publicKey, error)
            || !entry.value("fingerprint").isString()
            || entry.value("fingerprint").toString() != FolderShareIdentity::fingerprint(publicKey)
            || !entry.value("label").isString() || entry.value("label").toString().size() > 256
            || entry.value("label").toString().contains(QChar::Null) || !entry.value("revoked").isBool())
            return fail(error, QStringLiteral("The trusted publisher record is invalid. Restore its original profile backup."));
        publishers.insert(id);
    }
    return true;
}

QString statePath() { return QDir(FolderShareIdentity::storageDirectory()).filePath("state.dat"); }
QString markerPath() { return QDir(FolderShareIdentity::storageDirectory()).filePath("public.json"); }

bool readState(QJsonObject *state, QString *error) {
#ifdef Q_OS_WIN
    const QString path = statePath();
    bool exists = false;
    if (!FolderShareBundle::safePath(path, true, error) || !credentialPathExists(path, &exists, error)) return false;
    if (!exists) {
        if (QFileInfo::exists(markerPath()))
            return fail(error, QStringLiteral("The local sharing private identity is missing. Restore its original profile backup."));
        *state = emptyState();
        return true;
    }
    QByteArray descriptor = privateSecurityDescriptor(error);
    if (descriptor.isEmpty() || !makePrivate(QFileInfo(path).absolutePath(), true, descriptor, error)
        || !makePrivate(path, false, descriptor, error)) return false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() <= 0 || file.size() > MaxStateBytes)
        return fail(error, QStringLiteral("The protected sharing identity cannot be read safely."));
    const QByteArray stored = file.read(MaxStateBytes + 1);
    if (file.error() != QFileDevice::NoError || stored.size() > MaxStateBytes || !stored.startsWith(recordHeader))
        return fail(error, QStringLiteral("The protected sharing identity record is invalid. Restore its original profile backup."));
    QByteArray plain;
    if (!transformRecord(stored.mid(recordHeader.size()), &plain, false, error)) return false;
    const auto wipe = qScopeGuard([&] { plain.fill('\0'); });
    QJsonParseError parse;
    const QJsonDocument document = QJsonDocument::fromJson(plain, &parse);
    if (parse.error != QJsonParseError::NoError || !document.isObject() || !validState(document.object(), error)) return false;
    *state = document.object();
    if (QFileInfo::exists(markerPath())) {
        if (!FolderShareBundle::safePath(markerPath(), false, error)) return false;
        QFile marker(markerPath());
        if (!marker.open(QIODevice::ReadOnly) || marker.size() > FolderShareIdentity::MaxIdentityBytes
            || QString::fromUtf8(marker.readAll()) != FolderShareIdentity::publicText(
                state->value("publisherId").toString(), QByteArray::fromBase64(state->value("publicKey").toString().toLatin1())))
            return fail(error, QStringLiteral("The local sharing public identity changed. Restore its original profile backup."));
    }
    return true;
#else
    Q_UNUSED(state);
    return unsupported(error);
#endif
}

bool writeState(const QJsonObject &state, QString *error) {
#ifdef Q_OS_WIN
    if (!validState(state, error)) return false;
    QByteArray plain = QJsonDocument(state).toJson(QJsonDocument::Compact);
    const auto wipe = qScopeGuard([&] { plain.fill('\0'); });
    QByteArray protectedBytes;
    if (plain.size() > MaxStateBytes || !transformRecord(plain, &protectedBytes, true, error)) return false;
    const QByteArray stored = recordHeader + protectedBytes;
    if (stored.size() > MaxStateBytes) return fail(error, QStringLiteral("The sharing identity record exceeds its size limit."));
    QByteArray descriptor = privateSecurityDescriptor(error);
    bool exists = false;
    if (descriptor.isEmpty() || !FolderShareBundle::safePath(statePath(), true, error)
        || !prepareDirectory(FolderShareIdentity::storageDirectory(), descriptor, error)
        || !credentialPathExists(statePath(), &exists, error)
        || (exists && !makePrivate(statePath(), false, descriptor, error))) return false;
    QSaveFile file(statePath());
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly) || file.write(stored) != stored.size() || !file.commit())
        return fail(error, QStringLiteral("The protected sharing identity update could not be committed."));
    return true;
#else
    Q_UNUSED(state);
    return unsupported(error);
#endif
}

bool lockState(QLockFile &lock, QString *error) {
#ifdef Q_OS_WIN
    QByteArray descriptor = privateSecurityDescriptor(error);
    if (descriptor.isEmpty() || !FolderShareBundle::safePath(FolderShareIdentity::storageDirectory(), true, error)
        || !prepareDirectory(FolderShareIdentity::storageDirectory(), descriptor, error)) return false;
    const QString path = QDir(FolderShareIdentity::storageDirectory()).filePath("state.lock");
    if (!FolderShareBundle::safePath(path, true, error) || !lock.tryLock(0))
        return fail(error, QStringLiteral("Another sharing identity update is in progress. Retry shortly."));
    return FolderShareBundle::safePath(path, false, error);
#else
    Q_UNUSED(lock);
    return unsupported(error);
#endif
}
}

namespace FolderShareIdentity {
QString storageDirectory() {
    const QString settings = RuntimeProfile::settingsFile();
    const QString base = settings.isEmpty() ? QDir::home().filePath(".MPaste") : QFileInfo(settings).absolutePath();
    return QDir(base).filePath("folder-sharing/identity");
}
QString fingerprint(const QByteArray &key) {
    return QString::fromLatin1(QCryptographicHash::hash(key, QCryptographicHash::Sha256).toHex());
}
QString publicText(const QString &publisher, const QByteArray &key) {
    if (publisher.isEmpty()) return {};
    return QString::fromUtf8(QJsonDocument(QJsonObject{{"schema", "mpaste.folder-share.identity"},
        {"version", 1}, {"publisherId", publisher}, {"publicKey", encoded(key)}}).toJson(QJsonDocument::Compact));
}
bool parsePublicText(const QString &text, QString *publisher, QByteArray *publicKey, QString *error) {
    const QByteArray bytes = text.toUtf8();
    if (bytes.isEmpty() || bytes.size() > MaxIdentityBytes)
        return fail(error, QStringLiteral("The public sharing identity exceeds its size limit or is empty."));
    QJsonParseError parse;
    const QJsonDocument document = QJsonDocument::fromJson(bytes, &parse);
    const QJsonObject object = document.object();
    if (parse.error != QJsonParseError::NoError || !document.isObject()
        || document.toJson(QJsonDocument::Compact) != bytes
        || !keys(object, {"schema", "version", "publisherId", "publicKey"})
        || object.value("schema").toString() != "mpaste.folder-share.identity"
        || !object.value("version").isDouble() || object.value("version").toDouble() != 1
        || !object.value("publisherId").isString()
        || !FolderShareBundle::isUuid(object.value("publisherId").toString())
        || !base64(object.value("publicKey"), publicKey, PublicKeyBytes))
        return fail(error, QStringLiteral("The public sharing identity is invalid."));
    if (!validPublicKey(*publicKey, error)) return false;
    *publisher = object.value("publisherId").toString();
    return true;
}
bool localIdentity(QVariantMap *identity, QString *error) {
    *identity = {};
    QJsonObject state;
    if (!readState(&state, error)) return false;
    const QString publisher = state.value("publisherId").toString();
    if (publisher.isEmpty()) return true;
    const QByteArray key = QByteArray::fromBase64(state.value("publicKey").toString().toLatin1());
    *identity = {{"publisherId", publisher}, {"publicKey", key}, {"fingerprint", fingerprint(key)},
        {"publicIdentity", publicText(publisher, key)}};
    return true;
}
bool createLocalIdentity(const QString &publisher, QString *error) {
#ifdef Q_OS_WIN
    if (!FolderShareBundle::isUuid(publisher)) return fail(error, QStringLiteral("The local publisher UUID is invalid."));
    QLockFile lock(QDir(storageDirectory()).filePath("state.lock"));
    if (!lockState(lock, error)) return false;
    QJsonObject state;
    if (!readState(&state, error)) return false;
    if (!state.value("publisherId").toString().isEmpty()) {
        if (state.value("publisherId").toString() != publisher)
            return fail(error, QStringLiteral("The local publisher UUID changed. Restore its original profile identity."));
        const QByteArray text = publicText(publisher,
            QByteArray::fromBase64(state.value("publicKey").toString().toLatin1())).toUtf8();
        QSaveFile marker(markerPath());
        marker.setDirectWriteFallback(false);
        if (!FolderShareBundle::safePath(markerPath(), true, error) || !marker.open(QIODevice::WriteOnly)
            || marker.write(text) != text.size() || !marker.commit())
            return fail(error, QStringLiteral("The local sharing public recovery marker could not be committed. Retry creating the identity."));
        return true;
    }
    for (const QJsonValue &value : state.value("trusted").toArray()) {
        if (value.toObject().value("publisherId").toString() == publisher)
            return fail(error, QStringLiteral("The local publisher UUID is already paired to another identity. Restore the original profile settings."));
    }
    CngKey generated;
    if (!generated.open(error) || BCryptGenerateKeyPair(generated.algorithm, &generated.key, 256, 0) < 0
        || BCryptFinalizeKeyPair(generated.key, 0) < 0)
        return fail(error, QStringLiteral("Windows could not generate the sharing identity."));
    QByteArray publicKey;
    QByteArray privateKey;
    const auto wipe = qScopeGuard([&] { privateKey.fill('\0'); });
    if (!generated.exportBlob(false, &publicKey, error) || !generated.exportBlob(true, &privateKey, error)) return false;
    state.insert("publisherId", publisher);
    state.insert("publicKey", encoded(publicKey));
    state.insert("privateKey", encoded(privateKey));
    if (!writeState(state, error)) return false;
    QSaveFile marker(markerPath());
    marker.setDirectWriteFallback(false);
    const QByteArray text = publicText(publisher, publicKey).toUtf8();
    if (!FolderShareBundle::safePath(markerPath(), true, error) || !marker.open(QIODevice::WriteOnly)
        || marker.write(text) != text.size() || !marker.commit())
        return fail(error, QStringLiteral("The private identity was saved, but its public recovery marker could not be committed. Retry creating the identity."));
    return true;
#else
    Q_UNUSED(publisher);
    return unsupported(error);
#endif
}
bool pairPublisher(const QString &text, const QString &confirmed, const QString &label, QString *error) {
    QString publisher;
    QByteArray key;
    if (!parsePublicText(text, &publisher, &key, error)) return false;
    if (confirmed != fingerprint(key))
        return fail(error, QStringLiteral("Enter the complete matching fingerprint confirmed through a separately trusted channel."));
    if (label.size() > 256 || label.contains(QChar::Null))
        return fail(error, QStringLiteral("The local publisher label exceeds 256 characters or contains invalid text."));
    QLockFile lock(QDir(storageDirectory()).filePath("state.lock"));
    if (!lockState(lock, error)) return false;
    QJsonObject state;
    if (!readState(&state, error)) return false;
    if (publisher == state.value("publisherId").toString()
        && encoded(key) != state.value("publicKey").toString())
        return fail(error, QStringLiteral("This publisher UUID is already pinned to a different key. Its existing identity was kept."));
    QJsonArray trusted = state.value("trusted").toArray();
    int existing = -1;
    for (int index = 0; index < trusted.size(); ++index) {
        const QJsonObject entry = trusted.at(index).toObject();
        if (entry.value("publisherId").toString() != publisher) continue;
        if (entry.value("publicKey").toString() != encoded(key))
            return fail(error, QStringLiteral("This publisher UUID is already pinned to a different key. Its existing identity was kept."));
        existing = index;
    }
    const QJsonObject entry{{"publisherId", publisher}, {"publicKey", encoded(key)},
        {"fingerprint", fingerprint(key)}, {"label", label}, {"revoked", false}};
    if (existing < 0) trusted.append(entry);
    else trusted.replace(existing, entry);
    state.insert("trusted", trusted);
    return writeState(state, error);
}
bool revokePublisher(const QString &publisher, QString *error) {
    QLockFile lock(QDir(storageDirectory()).filePath("state.lock"));
    if (!lockState(lock, error)) return false;
    QJsonObject state;
    if (!readState(&state, error)) return false;
    QJsonArray trusted = state.value("trusted").toArray();
    for (int index = 0; index < trusted.size(); ++index) {
        QJsonObject entry = trusted.at(index).toObject();
        if (entry.value("publisherId").toString() != publisher) continue;
        entry.insert("revoked", true);
        trusted.replace(index, entry);
        state.insert("trusted", trusted);
        return writeState(state, error);
    }
    return fail(error, QStringLiteral("Select a paired publisher to revoke locally."));
}
bool trustedPublishers(QVariantList *publishers, QString *error) {
    QJsonObject state;
    if (!readState(&state, error)) return false;
    *publishers = state.value("trusted").toArray().toVariantList();
    return true;
}
bool accepts(const QString &publisher, const QByteArray &key, QString *error) {
    QJsonObject state;
    if (!readState(&state, error)) return false;
    // A recorded revocation takes precedence over self-identity acceptance.
    for (const QJsonValue &value : state.value("trusted").toArray()) {
        const QJsonObject entry = value.toObject();
        if (entry.value("publisherId").toString() != publisher) continue;
        if (entry.value("publicKey").toString() != encoded(key))
            return fail(error, QStringLiteral("The signed publisher UUID has a different pinned key."));
        if (entry.value("revoked").toBool())
            return fail(error, QStringLiteral("This publisher is revoked on this receiving profile."));
        return true;
    }
    if (!publisher.isEmpty() && publisher == state.value("publisherId").toString()
        && state.value("publicKey").toString() == encoded(key)) return true;
    return fail(error, QStringLiteral("Pair this publisher using its public identity and complete trusted fingerprint before importing."));
}
bool sign(const QString &publisher, const QByteArray &statement, QByteArray *key, QByteArray *signature, QString *error) {
#ifdef Q_OS_WIN
    QJsonObject state;
    if (!readState(&state, error)) return false;
    if (publisher.isEmpty() || state.value("publisherId").toString() != publisher)
        return fail(error, QStringLiteral("Create this profile's local sharing identity before authenticated publication."));
    if (!QFileInfo::exists(markerPath()))
        return fail(error, QStringLiteral("Complete local sharing identity creation before signing. Retry creating the identity."));
    if (statement.isEmpty() || statement.size() > 64 * 1024)
        return fail(error, QStringLiteral("The signed sharing statement exceeds its size limit."));
    QByteArray privateKey = QByteArray::fromBase64(state.value("privateKey").toString().toLatin1());
    const auto wipe = qScopeGuard([&] { privateKey.fill('\0'); });
    *key = QByteArray::fromBase64(state.value("publicKey").toString().toLatin1());
    CngKey imported;
    if (!imported.import(privateKey, true, error)) return false;
    QByteArray hash = signedHash(*key, statement);
    signature->resize(SignatureBytes);
    ULONG written = 0;
    if (BCryptSignHash(imported.key, nullptr, reinterpret_cast<PUCHAR>(hash.data()), ULONG(hash.size()),
            reinterpret_cast<PUCHAR>(signature->data()), SignatureBytes, &written, 0) < 0 || written != SignatureBytes)
        return fail(error, QStringLiteral("Windows could not sign the sharing statement."));
    return verify(*key, statement, *signature, error);
#else
    Q_UNUSED(publisher); Q_UNUSED(statement); Q_UNUSED(key); Q_UNUSED(signature);
    return unsupported(error);
#endif
}
bool verify(const QByteArray &key, const QByteArray &statement, const QByteArray &signature, QString *error) {
#ifdef Q_OS_WIN
    if (statement.isEmpty() || statement.size() > 64 * 1024 || signature.size() != SignatureBytes)
        return fail(error, QStringLiteral("The sharing signature or statement has an invalid size."));
    CngKey imported;
    if (!imported.import(key, false, error)) return false;
    QByteArray hash = signedHash(key, statement);
    if (BCryptVerifySignature(imported.key, nullptr, reinterpret_cast<PUCHAR>(hash.data()), ULONG(hash.size()),
            reinterpret_cast<PUCHAR>(const_cast<char *>(signature.constData())), ULONG(signature.size()), 0) < 0)
        return fail(error, QStringLiteral("The sharing signature does not match the complete original statement."));
    return true;
#else
    Q_UNUSED(key); Q_UNUSED(statement); Q_UNUSED(signature);
    return unsupported(error);
#endif
}
}
