// input: A granted client UUID and newline-delimited JSON-RPC on standard input.
// output: JSON-RPC replies on stdout through a bounded authenticated local socket.
// pos: Standalone console transport, independent of GUI and clipboard services.
// update: Keep mcp/README.md in sync.
#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include "utils/LocalMcpCredentialStore.h"
#include "utils/RuntimeProfile.h"

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLocalSocket>
#include <QQueue>
#include <QUuid>
#include <cmath>
#include <cstdio>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#else
#include <cerrno>
#include <csignal>
#include <poll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#endif

namespace {
constexpr qsizetype maximumFrameBytes = 1048576;
constexpr qsizetype maximumQueuedRequests = 8;
constexpr qsizetype maximumCancelledRequests = 64;
constexpr int connectionTimeoutMs = 5000;
constexpr int requestTimeoutMs = 30000;
constexpr int pollingIntervalMs = 20;

int diagnostic(const char *message) {
    std::fputs(message, stderr);
    std::fputc('\n', stderr);
    return 1;
}

#ifdef Q_OS_WIN
QByteArray processUserSid(HANDLE process) {
    HANDLE token = nullptr;
    if (!OpenProcessToken(process, TOKEN_QUERY, &token)) return {};
    DWORD requiredBytes = 0;
    GetTokenInformation(token, TokenUser, nullptr, 0, &requiredBytes);
    QByteArray information(static_cast<qsizetype>(requiredBytes), '\0');
    const bool obtained = requiredBytes > 0
        && GetTokenInformation(token, TokenUser, information.data(), requiredBytes, &requiredBytes);
    CloseHandle(token);
    if (!obtained) return {};
    const auto *user = reinterpret_cast<const TOKEN_USER *>(information.constData());
    if (!IsValidSid(user->User.Sid)) return {};
    const DWORD sidBytes = GetLengthSid(user->User.Sid);
    QByteArray sid(static_cast<qsizetype>(sidBytes), '\0');
    if (!CopySid(sidBytes, sid.data(), user->User.Sid)) return {};
    return sid;
}
#endif

bool peerIsCurrentUser(const QLocalSocket &socket) {
    const qintptr descriptor = socket.socketDescriptor();
    if (descriptor == -1) return false;
#ifdef Q_OS_WIN
    ULONG serverProcessId = 0;
    if (!GetNamedPipeServerProcessId(reinterpret_cast<HANDLE>(descriptor), &serverProcessId)
        || serverProcessId == 0) return false;
    HANDLE serverProcess = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, serverProcessId);
    if (!serverProcess) return false;
    QByteArray peerSid = processUserSid(serverProcess);
    CloseHandle(serverProcess);
    QByteArray currentSid = processUserSid(GetCurrentProcess());
    return !peerSid.isEmpty() && !currentSid.isEmpty()
        && EqualSid(peerSid.data(), currentSid.data());
#elif defined(Q_OS_LINUX)
    struct ucred credentials{};
    socklen_t length = sizeof(credentials);
    return ::getsockopt(static_cast<int>(descriptor), SOL_SOCKET, SO_PEERCRED,
               &credentials, &length) == 0
        && length == sizeof(credentials) && credentials.uid == ::geteuid();
#elif defined(Q_OS_DARWIN) || defined(Q_OS_FREEBSD) || defined(Q_OS_OPENBSD) \
    || defined(Q_OS_NETBSD) || defined(Q_OS_DRAGONFLY)
    uid_t user = 0;
    gid_t group = 0;
    return ::getpeereid(static_cast<int>(descriptor), &user, &group) == 0
        && user == ::geteuid();
#else
    return false;
#endif
}

bool readInput(QByteArray *chunk, bool *ended) {
    char buffer[8192];
#ifdef Q_OS_WIN
    const HANDLE input = GetStdHandle(STD_INPUT_HANDLE);
    const DWORD type = GetFileType(input);
    DWORD available = sizeof(buffer);
    if (type == FILE_TYPE_PIPE) {
        if (!PeekNamedPipe(input, nullptr, 0, nullptr, &available, nullptr)) {
            *ended = GetLastError() == ERROR_BROKEN_PIPE;
            return *ended;
        }
        if (available == 0) return true;
    } else if (type != FILE_TYPE_DISK) {
        return false;
    }
    DWORD received = 0;
    const DWORD wanted = qMin(available, DWORD(sizeof(buffer)));
    if (!ReadFile(input, buffer, wanted, &received, nullptr)) {
        *ended = GetLastError() == ERROR_BROKEN_PIPE;
        return *ended;
    }
    if (received == 0) *ended = true;
    else chunk->append(buffer, static_cast<qsizetype>(received));
#else
    pollfd input{STDIN_FILENO, POLLIN, 0};
    const int ready = ::poll(&input, 1, 0);
    if (ready < 0) return errno == EINTR;
    if (ready == 0) return true;
    if (input.revents & POLLNVAL) return false;
    const ssize_t received = ::read(STDIN_FILENO, buffer, sizeof(buffer));
    if (received < 0) return errno == EINTR || errno == EAGAIN;
    if (received == 0) *ended = true;
    else chunk->append(buffer, static_cast<qsizetype>(received));
#endif
    return true;
}

bool writeOutput(const QJsonObject &message) {
    QByteArray frame = QJsonDocument(message).toJson(QJsonDocument::Compact);
    if (frame.size() > maximumFrameBytes) return false;
    frame.append('\n');
    qsizetype written = 0;
    while (written < frame.size()) {
#ifdef Q_OS_WIN
        DWORD count = 0;
        if (!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), frame.constData() + written,
                static_cast<DWORD>(frame.size() - written), &count, nullptr) || count == 0) {
            return false;
        }
#else
        const ssize_t count = ::write(STDOUT_FILENO, frame.constData() + written,
            static_cast<size_t>(frame.size() - written));
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) return false;
#endif
        written += static_cast<qsizetype>(count);
    }
    return true;
}

bool rpcError(const QJsonValue &id, int code, const QString &message) {
    return writeOutput({{QStringLiteral("jsonrpc"), QStringLiteral("2.0")},
        {QStringLiteral("id"), id.isUndefined() ? QJsonValue(QJsonValue::Null) : id},
        {QStringLiteral("error"), QJsonObject{{QStringLiteral("code"), code},
                                            {QStringLiteral("message"), message}}}});
}

bool validId(const QJsonValue &id) {
    if (id.isString()) return true;
    if (!id.isDouble()) return false;
    const double number = id.toDouble();
    return std::isfinite(number) && std::floor(number) == number
        && std::abs(number) <= 9007199254740991.0;
}

bool requestObject(const QJsonObject &request) {
    return request.value(QStringLiteral("jsonrpc")).toString() == QStringLiteral("2.0")
        && request.value(QStringLiteral("method")).isString()
        && !request.value(QStringLiteral("method")).toString().isEmpty()
        && !request.contains(QStringLiteral("result")) && !request.contains(QStringLiteral("error"))
        && (!request.contains(QStringLiteral("id")) || validId(request.value(QStringLiteral("id"))))
        && (!request.contains(QStringLiteral("params"))
            || request.value(QStringLiteral("params")).isObject()
            || request.value(QStringLiteral("params")).isArray());
}

bool sendEnvelope(QLocalSocket &socket, const QString &clientId, const QString &secret,
                  const QJsonObject &rpc) {
    const QJsonObject envelope{{QStringLiteral("clientId"), clientId},
                              {QStringLiteral("secret"), secret}, {QStringLiteral("rpc"), rpc}};
    QByteArray frame = QJsonDocument(envelope).toJson(QJsonDocument::Compact);
    if (frame.size() > maximumFrameBytes) return false;
    frame.append('\n');
    if (socket.write(frame) != frame.size()) return false;
    QElapsedTimer elapsed;
    elapsed.start();
    while (socket.bytesToWrite() > 0) {
        if (elapsed.elapsed() >= connectionTimeoutMs
            || socket.state() != QLocalSocket::ConnectedState) return false;
        socket.waitForBytesWritten(pollingIntervalMs);
    }
    return true;
}

bool selectCredential(const QString &clientId, const QJsonObject &document, QString *secret) {
    if (!document.value(QStringLiteral("enabled")).toBool()) return false;
    bool found = false;
    for (const auto &value : document.value(QStringLiteral("clients")).toArray()) {
        if (!value.isObject()) return false;
        const auto client = value.toObject();
        if (client.value(QStringLiteral("id")).toString() != clientId) continue;
        if (found || !client.value(QStringLiteral("secret")).isString()
            || !client.value(QStringLiteral("tools")).isArray()
            || client.value(QStringLiteral("tools")).toArray().isEmpty()
            || !client.value(QStringLiteral("boards")).isArray()
            || client.value(QStringLiteral("boards")).toArray().isEmpty()) return false;
        const QString candidate = client.value(QStringLiteral("secret")).toString();
        const QByteArray bytes = candidate.toLatin1();
        const QByteArray decoded = QByteArray::fromBase64(bytes);
        if (bytes.size() != 44 || decoded.size() != 32 || decoded.toBase64() != bytes
            || QString::fromLatin1(bytes) != candidate) return false;
        *secret = candidate;
        found = true;
    }
    return found;
}

int runBridge(const QString &clientId, const QString &secret) {
    QLocalSocket socket;
    socket.setReadBufferSize(maximumFrameBytes + 1);
    socket.connectToServer(LocalMcpCredentialStore::serverName());
    if (!socket.waitForConnected(connectionTimeoutMs)) {
        return diagnostic("MCP local service is unavailable.");
    }
    if (!peerIsCurrentUser(socket)) {
        socket.abort();
        return diagnostic("MCP local service identity could not be verified.");
    }
    QByteArray inputBuffer;
    QByteArray replyBuffer;
    QQueue<QJsonObject> queuedRequests;
    QQueue<QJsonValue> cancelledRequests;
    bool active = false;
    QJsonValue activeId;
    QElapsedTimer activeTimer;
    for (;;) {
        QByteArray chunk;
        bool ended = false;
        if (!readInput(&chunk, &ended)) return diagnostic("MCP standard input failed.");
        if (ended) {
            socket.abort();
            return 0;
        }
        inputBuffer.append(chunk);
        qsizetype newline = -1;
        while ((newline = inputBuffer.indexOf('\n')) >= 0) {
            if (newline > maximumFrameBytes) return diagnostic("MCP input frame is too large.");
            QByteArray line = inputBuffer.left(newline);
            inputBuffer.remove(0, newline + 1);
            if (line.endsWith('\r')) line.chop(1);
            QJsonParseError parseError{};
            const QJsonDocument parsed = QJsonDocument::fromJson(line, &parseError);
            if (parseError.error != QJsonParseError::NoError) {
                if (!rpcError({}, -32700, QStringLiteral("Parse error"))) return 1;
                continue;
            }
            if (!parsed.isObject() || !requestObject(parsed.object())) {
                if (!rpcError({}, -32600, QStringLiteral("Invalid Request"))) return 1;
                continue;
            }
            const QJsonObject request = parsed.object();
            const QJsonObject envelope{{QStringLiteral("clientId"), clientId},
                {QStringLiteral("secret"), secret}, {QStringLiteral("rpc"), request}};
            if (QJsonDocument(envelope).toJson(QJsonDocument::Compact).size() > maximumFrameBytes) {
                if (request.contains(QStringLiteral("id"))
                    && !rpcError(request.value(QStringLiteral("id")), -32600,
                        QStringLiteral("Request exceeds the local frame limit"))) return 1;
                continue;
            }
            if (!request.contains(QStringLiteral("id"))) {
                if (!sendEnvelope(socket, clientId, secret, request)) {
                    return diagnostic("MCP local notification failed.");
                }
                if (request.value(QStringLiteral("method")).toString()
                        == QStringLiteral("notifications/cancelled")) {
                    const QJsonValue cancelledId = request.value(QStringLiteral("params"))
                                                      .toObject().value(QStringLiteral("requestId"));
                    if (validId(cancelledId)) {
                        for (qsizetype index = queuedRequests.size(); index > 0; --index) {
                            if (queuedRequests.at(index - 1).value(QStringLiteral("id")) == cancelledId) {
                                queuedRequests.removeAt(index - 1);
                            }
                        }
                        if (active && activeId == cancelledId) {
                            if (cancelledRequests.size() == maximumCancelledRequests) {
                                cancelledRequests.dequeue();
                            }
                            cancelledRequests.enqueue(activeId);
                            active = false;
                        }
                    }
                }
            } else if (queuedRequests.size() < maximumQueuedRequests) {
                queuedRequests.enqueue(request);
            } else if (!rpcError(request.value(QStringLiteral("id")), -32000,
                           QStringLiteral("Local request queue is full"))) {
                return 1;
            }
        }
        if (inputBuffer.size() > maximumFrameBytes) return diagnostic("MCP input frame is too large.");

        if (!active && !queuedRequests.isEmpty()) {
            const auto request = queuedRequests.dequeue();
            if (!sendEnvelope(socket, clientId, secret, request)) {
                return diagnostic("MCP local request failed.");
            }
            activeId = request.value(QStringLiteral("id"));
            active = true;
            activeTimer.start();
        }
        replyBuffer.append(socket.read(maximumFrameBytes + 1 - replyBuffer.size()));
        while ((newline = replyBuffer.indexOf('\n')) >= 0) {
            if (newline > maximumFrameBytes) return diagnostic("MCP local reply is too large.");
            const QByteArray line = replyBuffer.left(newline);
            replyBuffer.remove(0, newline + 1);
            QJsonParseError parseError{};
            const QJsonDocument parsed = QJsonDocument::fromJson(line, &parseError);
            if (parseError.error != QJsonParseError::NoError || !parsed.isObject()) {
                return diagnostic("MCP local reply is invalid.");
            }
            const QJsonObject reply = parsed.object();
            if (reply.value(QStringLiteral("jsonrpc")).toString() != QStringLiteral("2.0")) {
                return diagnostic("MCP local reply is invalid.");
            }
            const bool notification = !reply.contains(QStringLiteral("id"))
                && reply.value(QStringLiteral("method")).isString()
                && !reply.contains(QStringLiteral("result")) && !reply.contains(QStringLiteral("error"));
            if (!notification) {
                const QJsonValue replyId = reply.value(QStringLiteral("id"));
                if (!validId(replyId)
                    || reply.contains(QStringLiteral("result")) == reply.contains(QStringLiteral("error"))) {
                    return diagnostic("MCP local reply is invalid.");
                }
                if (!active || replyId != activeId) {
                    const qsizetype cancelledIndex = cancelledRequests.indexOf(replyId);
                    if (cancelledIndex >= 0) {
                        cancelledRequests.removeAt(cancelledIndex);
                        continue;
                    }
                    return diagnostic("MCP local response does not match its request.");
                }
                active = false;
            }
            if (!writeOutput(reply)) return diagnostic("MCP standard output failed.");
        }
        if (replyBuffer.size() > maximumFrameBytes) return diagnostic("MCP local reply is too large.");
        if (socket.state() != QLocalSocket::ConnectedState) {
            return diagnostic("MCP local service disconnected.");
        }
        if (active && activeTimer.elapsed() >= requestTimeoutMs) {
            socket.abort();
            return diagnostic("MCP local request timed out.");
        }
        socket.waitForReadyRead(pollingIntervalMs);
    }
}
}

int main(int argc, char *argv[]) {
    QCoreApplication application(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("MyPaste"));
    QCoreApplication::setApplicationName(QStringLiteral("MPasteMcpBridge"));
#ifndef Q_OS_WIN
    std::signal(SIGPIPE, SIG_IGN);
#endif
    const auto arguments = application.arguments();
    QString clientId;
    QString profile;
    bool clientSpecified = false;
    bool profileSpecified = false;
    for (qsizetype index = 1; index < arguments.size(); ++index) {
        const QString argument = arguments.at(index);
        if (argument == QStringLiteral("--client") && !clientSpecified && index + 1 < arguments.size()) {
            clientId = arguments.at(++index);
            clientSpecified = true;
        } else if (argument == QStringLiteral("--test-profile") && !profileSpecified
                   && index + 1 < arguments.size()) {
            profile = arguments.at(++index);
            profileSpecified = true;
        } else {
            return diagnostic("Use --client <uuid> and optional --test-profile <absolute-directory>.");
        }
    }
    const QUuid uuid(clientId);
    if (!clientSpecified || uuid.isNull() || uuid.toString(QUuid::WithoutBraces) != clientId
        || (profileSpecified && !QDir::isAbsolutePath(profile))) {
        return diagnostic("Invalid MCP bridge arguments.");
    }
    QStringList profileArguments{arguments.first()};
    if (profileSpecified) profileArguments << QStringLiteral("--test-profile") << profile;
    QString error;
    if (!RuntimeProfile::configure(profileArguments, &error)) {
        return diagnostic("Invalid isolated MCP bridge profile.");
    }
    QJsonObject document;
    QString secret;
    if (!LocalMcpCredentialStore::load(&document, &error)
        || !selectCredential(clientId, document, &secret)) {
        return diagnostic("MCP client is disabled, unavailable, or not approved.");
    }
    document = {};
    return runBridge(clientId, secret);
}
