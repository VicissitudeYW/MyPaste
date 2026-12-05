// input: ClipboardApplication sessions, sealed credentials and newline-delimited private IPC.
// output: Bounded modern MCP replies after per-request authorization and source checks.
// pos: GUI-thread application service; backend workers own history reads and cancellation.
// update: Keep app/README.md and the isolated MCP contracts in sync.
#include "LocalMcpService.h"

#include "ClipboardApplication.h"
#include "ClipboardBoardSession.h"
#include "utils/ClipboardBoardService.h"
#include "utils/LocalMcpCredentialStore.h"
#include "utils/RuntimeProfile.h"

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLocalServer>
#include <QLocalSocket>
#include <QMap>
#include <QPointer>
#include <QRandomGenerator>
#include <QSet>
#include <QStringDecoder>
#include <QTimer>
#include <QUuid>
#include <QVariantMap>
#include <cmath>
#include <optional>

namespace {
constexpr qsizetype MaxFrameBytes = 1048576;
constexpr int MaxClients = 128;
constexpr int MaxBoardsPerClient = 64;
constexpr int MaxLabelUnits = 128;
constexpr int MaxIdentityUnits = 256;
constexpr int MaxConnections = 16;
constexpr int MaxRequestsPerConnection = 8;
constexpr int MaxRequests = 32;
constexpr qint64 RequestTimeoutMs = 25000;
constexpr qint64 AuthenticationTimeoutMs = 10000;
constexpr qint64 PartialFrameTimeoutMs = 10000;
constexpr qint64 IdleTimeoutMs = 120000;
const QString ProtocolVersion = QStringLiteral("2026-07-28");
const QString ProtocolVersionKey = QStringLiteral("io.modelcontextprotocol/protocolVersion");
const QString ClientInfoKey = QStringLiteral("io.modelcontextprotocol/clientInfo");
const QString ClientCapabilitiesKey = QStringLiteral("io.modelcontextprotocol/clientCapabilities");
const QStringList ToolNames = {
    QStringLiteral("search_items"), QStringLiteral("get_item_text"), QStringLiteral("rename_item")
};
using AccessStatus = ClipboardBoardService::ExternalAccessStatus;

bool hasOnlyKeys(const QJsonObject &object, const QStringList &keys)
{
    for (auto it = object.constBegin(); it != object.constEnd(); ++it) {
        if (!keys.contains(it.key()))
            return false;
    }
    return true;
}

bool boundedIdentity(const QString &value)
{
    if (value.isEmpty() || value.size() > MaxIdentityUnits)
        return false;
    for (const QChar character : value) {
        if (character.unicode() < 0x20)
            return false;
    }
    return true;
}

bool validClientId(const QString &id)
{
    const QUuid uuid(id);
    return !uuid.isNull() && uuid.toString(QUuid::WithoutBraces) == id;
}

bool decodeSecret(const QString &encoded, QByteArray *secret)
{
    if (encoded.size() != 44)
        return false;
    const QByteArray bytes = encoded.toLatin1();
    const QByteArray decoded = QByteArray::fromBase64(bytes);
    if (decoded.size() != 32 || decoded.toBase64() != bytes)
        return false;
    *secret = decoded;
    return true;
}

bool constantTimeSecretEquals(const QByteArray &left, const QByteArray &right)
{
    if (left.size() != 32 || right.size() != 32)
        return false;
    volatile unsigned int difference = 0;
    for (int index = 0; index < 32; ++index)
        difference = difference | (static_cast<unsigned char>(left.at(index))
                                   ^ static_cast<unsigned char>(right.at(index)));
    return difference == 0;
}

QByteArray newSecret()
{
    QByteArray secret;
    secret.reserve(32);
    for (int word = 0; word < 8; ++word) {
        const quint32 random = QRandomGenerator::system()->generate();
        for (int byte = 0; byte < 4; ++byte)
            secret.append(static_cast<char>((random >> (byte * 8)) & 0xff));
    }
    return secret;
}

bool stringArray(const QJsonValue &value, QStringList *strings)
{
    if (!value.isArray())
        return false;
    for (const QJsonValue &entry : value.toArray()) {
        if (!entry.isString())
            return false;
        strings->append(entry.toString());
    }
    return true;
}

bool validRequestId(const QJsonValue &id)
{
    if (id.isString())
        return id.toString().size() <= MaxIdentityUnits;
    if (!id.isDouble())
        return false;
    const double number = id.toDouble();
    return std::isfinite(number) && std::floor(number) == number
        && std::abs(number) <= 9007199254740991.0;
}

QByteArray requestIdKey(const QJsonValue &id)
{
    return QJsonDocument(QJsonArray{id}).toJson(QJsonDocument::Compact);
}

QJsonObject rpcError(const QJsonValue &id, int code, const QString &message,
                     const QJsonObject &data = {})
{
    QJsonObject error{{QStringLiteral("code"), code}, {QStringLiteral("message"), message}};
    if (!data.isEmpty())
        error.insert(QStringLiteral("data"), data);
    return {{QStringLiteral("jsonrpc"), QStringLiteral("2.0")},
            {QStringLiteral("id"), id}, {QStringLiteral("error"), error}};
}

QJsonObject rpcResult(const QJsonValue &id, const QJsonObject &result)
{
    return {{QStringLiteral("jsonrpc"), QStringLiteral("2.0")},
            {QStringLiteral("id"), id}, {QStringLiteral("result"), result}};
}

QJsonObject toolFailureResult(const QString &message)
{
    return {{QStringLiteral("resultType"), QStringLiteral("complete")},
            {QStringLiteral("content"), QJsonArray{QJsonObject{
                {QStringLiteral("type"), QStringLiteral("text")},
                {QStringLiteral("text"), message}}}},
            {QStringLiteral("isError"), true}};
}

QJsonObject objectSchema(const QJsonObject &properties, const QStringList &required)
{
    return {{QStringLiteral("type"), QStringLiteral("object")},
            {QStringLiteral("properties"), properties},
            {QStringLiteral("required"), QJsonArray::fromStringList(required)},
            {QStringLiteral("additionalProperties"), false}};
}

QJsonObject stringSchema(int maximum = 0, bool nonempty = false)
{
    QJsonObject schema{{QStringLiteral("type"), QStringLiteral("string")}};
    if (maximum > 0)
        schema.insert(QStringLiteral("maxLength"), maximum);
    if (nonempty)
        schema.insert(QStringLiteral("minLength"), 1);
    return schema;
}

QJsonObject integerSchema(int minimum, int maximum, int defaultValue)
{
    return {{QStringLiteral("type"), QStringLiteral("integer")},
            {QStringLiteral("minimum"), minimum}, {QStringLiteral("maximum"), maximum},
            {QStringLiteral("default"), defaultValue}};
}

QJsonObject toolDefinition(const QString &name, const QStringList &boards)
{
    const QJsonObject identity = stringSchema(MaxIdentityUnits, true);
    QJsonObject boardIdentity = identity;
    boardIdentity.insert(QStringLiteral("enum"), QJsonArray::fromStringList(boards));
    const QJsonObject boolean{{QStringLiteral("type"), QStringLiteral("boolean")}};
    QJsonObject input;
    QJsonObject output;
    QString description;
    const bool readOnly = name != QStringLiteral("rename_item");
    if (name == QStringLiteral("search_items")) {
        input = objectSchema({{QStringLiteral("boardId"), boardIdentity},
                              {QStringLiteral("query"), stringSchema(1024)},
                              {QStringLiteral("limit"), integerSchema(1, 50, 20)}},
                             {QStringLiteral("boardId")});
        const QJsonObject item = objectSchema(
            {{QStringLiteral("itemId"), identity},
             {QStringLiteral("title"), stringSchema()},
             {QStringLiteral("alias"), stringSchema()},
             {QStringLiteral("type"), QJsonObject{{QStringLiteral("type"), QStringLiteral("integer")}}}},
            {QStringLiteral("itemId"), QStringLiteral("title"), QStringLiteral("alias"), QStringLiteral("type")});
        output = objectSchema(
            {{QStringLiteral("boardId"), identity},
             {QStringLiteral("items"), QJsonObject{{QStringLiteral("type"), QStringLiteral("array")},
                                                 {QStringLiteral("items"), item},
                                                 {QStringLiteral("maxItems"), 50}}},
             {QStringLiteral("hasMore"), boolean}},
            {QStringLiteral("boardId"), QStringLiteral("items"), QStringLiteral("hasMore")});
        description = QStringLiteral("Search stored metadata and full text in one authorized board.");
    } else if (name == QStringLiteral("get_item_text")) {
        input = objectSchema({{QStringLiteral("boardId"), boardIdentity},
                              {QStringLiteral("itemId"), identity},
                              {QStringLiteral("maxBytes"), integerSchema(1, 65536, 65536)}},
                             {QStringLiteral("boardId"), QStringLiteral("itemId")});
        output = objectSchema(
            {{QStringLiteral("boardId"), identity}, {QStringLiteral("itemId"), identity},
             {QStringLiteral("text"), stringSchema()}, {QStringLiteral("truncated"), boolean},
             {QStringLiteral("sourcePayloadBytes"), QJsonObject{{QStringLiteral("type"), QStringLiteral("integer")},
                                                              {QStringLiteral("minimum"), 0}}}},
            {QStringLiteral("boardId"), QStringLiteral("itemId"), QStringLiteral("text"),
             QStringLiteral("truncated"), QStringLiteral("sourcePayloadBytes")});
        description = QStringLiteral("Read a bounded UTF-8 plain-text snapshot of a stored item.");
    } else {
        input = objectSchema({{QStringLiteral("boardId"), boardIdentity},
                              {QStringLiteral("itemId"), identity},
                              {QStringLiteral("alias"), stringSchema(512)}},
                             {QStringLiteral("boardId"), QStringLiteral("itemId"), QStringLiteral("alias")});
        output = objectSchema({{QStringLiteral("boardId"), identity},
                               {QStringLiteral("itemId"), identity},
                               {QStringLiteral("alias"), stringSchema(512)}},
                              {QStringLiteral("boardId"), QStringLiteral("itemId"), QStringLiteral("alias")});
        description = QStringLiteral("Save an item's alias after rechecking its authorized board and source.");
    }
    QJsonObject annotations{{QStringLiteral("readOnlyHint"), readOnly},
                            {QStringLiteral("openWorldHint"), false}};
    if (!readOnly)
        annotations.insert(QStringLiteral("destructiveHint"), false);
    return {{QStringLiteral("name"), name}, {QStringLiteral("description"), description},
            {QStringLiteral("inputSchema"), input}, {QStringLiteral("outputSchema"), output},
            {QStringLiteral("annotations"), annotations}};
}

QString operationMessage(AccessStatus status)
{
    switch (status) {
    case AccessStatus::IndexNotReady:
        return QStringLiteral("The board index is still loading. Retry the request.");
    case AccessStatus::ItemNotFound:
        return QStringLiteral("The item is not present in the authorized board.");
    case AccessStatus::ItemSaving:
        return QStringLiteral("The item is still being saved. Retry the request.");
    case AccessStatus::SourceChanged:
        return QStringLiteral("The item source changed. Retry the request.");
    case AccessStatus::NoPlainText:
        return QStringLiteral("The item has no stored plain-text content.");
    case AccessStatus::UnsupportedEncoding:
        return QStringLiteral("The stored plain-text encoding is not supported.");
    case AccessStatus::Cancelled:
        return QStringLiteral("The local operation was cancelled.");
    case AccessStatus::InvalidArgument:
        return QStringLiteral("The local operation rejected its arguments.");
    case AccessStatus::ReadFailed:
    case AccessStatus::Ok:
        return QStringLiteral("The stored item could not be read. Retry the request.");
    }
    return QStringLiteral("The local operation failed. Retry the request.");
}

bool optionalInteger(const QJsonObject &arguments, const QString &key,
                     int defaultValue, int maximum, int *value)
{
    if (!arguments.contains(key)) {
        *value = defaultValue;
        return true;
    }
    const QJsonValue entry = arguments.value(key);
    if (!entry.isDouble())
        return false;
    const double number = entry.toDouble();
    if (!std::isfinite(number) || std::floor(number) != number || number < 1 || number > maximum)
        return false;
    *value = static_cast<int>(number);
    return true;
}
}

class LocalMcpService::Private {
public:
    struct Grant {
        QString id;
        QString label;
        QByteArray secret;
        QStringList tools;
        QStringList boards;
        quint64 generation = 0;
    };
    struct Connection {
        QPointer<QLocalSocket> socket;
        QByteArray input;
        QString clientId;
        QHash<QByteArray, quint64> outstanding;
        qint64 acceptedAt = 0;
        qint64 lastActivity = 0;
        qint64 frameStartedAt = -1;
        bool readScheduled = false;
    };
    struct Request {
        QPointer<QLocalSocket> socket;
        QString clientId;
        quint64 generation = 0;
        QJsonValue rpcId;
        QByteArray idKey;
        QString tool;
        QString boardId;
        QString itemId;
        QPointer<ClipboardBoardSession> session;
        QPointer<ClipboardBoardService> service;
        quint64 backendToken = 0;
        int resultLimit = 0;
        qint64 startedAt = 0;
        QList<QMetaObject::Connection> callbacks;
    };

    explicit Private(LocalMcpService *service, ClipboardApplication *app)
        : owner(service), application(app), server(new QLocalServer(service)),
          timer(new QTimer(service))
    {
        clock.start();
        server->setSocketOptions(QLocalServer::UserAccessOption);
        server->setMaxPendingConnections(MaxConnections);
        QObject::connect(server, &QLocalServer::newConnection, owner, [this] { acceptConnections(); });
        QObject::connect(timer, &QTimer::timeout, owner, [this] { expireRequests(); });
        timer->start(500);
        QJsonObject document;
        QString storageError;
        if (!LocalMcpCredentialStore::load(&document, &storageError) || !loadDocument(document)) {
            storageAvailable = false;
            errorText = LocalMcpService::tr("The local MCP credentials could not be loaded safely.");
            return;
        }
        if (enabled)
            startListening();
    }

    void shutdown()
    {
        timer->stop();
        server->close();
        const auto sockets = connections.keys();
        for (QLocalSocket *socket : sockets)
            closeConnection(socket);
    }

    bool fail(const QString &message, QString *error)
    {
        if (error)
            *error = message;
        if (errorText != message) {
            errorText = message;
            emit owner->stateChanged();
        }
        return false;
    }

    void clearError()
    {
        if (!errorText.isEmpty() && (!enabled || server->isListening())) {
            errorText.clear();
            emit owner->stateChanged();
        }
    }

    bool validateGrant(const QString &label, const QStringList &tools,
                       const QStringList &boards, const QString &excludedId,
                       const QMap<QString, Grant> &current, QString *error,
                       bool requireExistingBoards = true) const
    {
        if (label.isEmpty() || label != label.trimmed() || label.size() > MaxLabelUnits
            || !boundedIdentity(label)) {
            *error = LocalMcpService::tr("Use a nonempty client label of at most 128 characters.");
            return false;
        }
        for (const Grant &grant : current) {
            if (grant.id != excludedId && grant.label == label) {
                *error = LocalMcpService::tr("A client with this label already exists.");
                return false;
            }
        }
        if (tools.isEmpty() || tools.size() > ToolNames.size()
            || QSet<QString>(tools.cbegin(), tools.cend()).size() != tools.size()) {
            *error = LocalMcpService::tr("Select at least one distinct supported tool.");
            return false;
        }
        for (const QString &tool : tools) {
            if (!ToolNames.contains(tool)) {
                *error = LocalMcpService::tr("Select at least one distinct supported tool.");
                return false;
            }
        }
        if (boards.isEmpty() || boards.size() > MaxBoardsPerClient
            || QSet<QString>(boards.cbegin(), boards.cend()).size() != boards.size()) {
            *error = LocalMcpService::tr("Select between 1 and 64 distinct existing boards.");
            return false;
        }
        for (const QString &board : boards) {
            if (!boundedIdentity(board)
                || (requireExistingBoards && (!application || !application->boardIds().contains(board)
                                              || !application->board(board)))) {
                *error = LocalMcpService::tr("Select between 1 and 64 distinct existing boards.");
                return false;
            }
        }
        return true;
    }

    bool loadDocument(const QJsonObject &document)
    {
        if (document.size() != 3
            || !hasOnlyKeys(document, {QStringLiteral("version"), QStringLiteral("enabled"), QStringLiteral("clients")})
            || !document.value(QStringLiteral("version")).isDouble()
            || document.value(QStringLiteral("version")).toDouble() != 1
            || !document.value(QStringLiteral("enabled")).isBool()
            || !document.value(QStringLiteral("clients")).isArray())
            return false;
        const QJsonArray entries = document.value(QStringLiteral("clients")).toArray();
        if (entries.size() > MaxClients)
            return false;
        QMap<QString, Grant> candidate;
        for (const QJsonValue &entry : entries) {
            if (!entry.isObject())
                return false;
            const QJsonObject object = entry.toObject();
            if (object.size() != 5
                || !hasOnlyKeys(object, {QStringLiteral("id"), QStringLiteral("label"), QStringLiteral("secret"),
                                         QStringLiteral("tools"), QStringLiteral("boards")})
                || !object.value(QStringLiteral("id")).isString()
                || !object.value(QStringLiteral("label")).isString()
                || !object.value(QStringLiteral("secret")).isString())
                return false;
            Grant grant;
            grant.id = object.value(QStringLiteral("id")).toString();
            grant.label = object.value(QStringLiteral("label")).toString();
            QString validationError;
            if (!validClientId(grant.id) || candidate.contains(grant.id)
                || !decodeSecret(object.value(QStringLiteral("secret")).toString(), &grant.secret)
                || !stringArray(object.value(QStringLiteral("tools")), &grant.tools)
                || !stringArray(object.value(QStringLiteral("boards")), &grant.boards)
                || !validateGrant(grant.label, grant.tools, grant.boards, {}, candidate, &validationError, false))
                return false;
            grant.generation = authorizationGeneration;
            candidate.insert(grant.id, grant);
        }
        grants = candidate;
        enabled = document.value(QStringLiteral("enabled")).toBool();
        return true;
    }

    QJsonObject documentFor(bool candidateEnabled, const QMap<QString, Grant> &candidate) const
    {
        QJsonArray clients;
        for (const Grant &grant : candidate) {
            clients.append(QJsonObject{{QStringLiteral("id"), grant.id},
                                       {QStringLiteral("label"), grant.label},
                                       {QStringLiteral("secret"), QString::fromLatin1(grant.secret.toBase64())},
                                       {QStringLiteral("tools"), QJsonArray::fromStringList(grant.tools)},
                                       {QStringLiteral("boards"), QJsonArray::fromStringList(grant.boards)}});
        }
        return {{QStringLiteral("version"), 1}, {QStringLiteral("enabled"), candidateEnabled},
                {QStringLiteral("clients"), clients}};
    }

    bool save(bool candidateEnabled, const QMap<QString, Grant> &candidate, QString *error)
    {
        if (!storageAvailable)
            return fail(LocalMcpService::tr("The local MCP credentials could not be loaded safely."), error);
        QString storageError;
        if (!LocalMcpCredentialStore::save(documentFor(candidateEnabled, candidate), &storageError))
            return fail(LocalMcpService::tr("The local MCP permissions could not be saved safely."), error);
        return true;
    }

    bool startListening()
    {
        if (server->isListening())
            return true;
        if (!server->listen(LocalMcpCredentialStore::serverName())) {
            fail(LocalMcpService::tr("The private local MCP listener could not be started."), nullptr);
            return false;
        }
        return true;
    }

    void closeClient(const QString &clientId)
    {
        const auto sockets = connections.keys();
        for (QLocalSocket *socket : sockets) {
            const auto state = connections.value(socket);
            if (state && state->clientId == clientId)
                closeConnection(socket);
        }
    }

    void closeConnection(QLocalSocket *socket)
    {
        const auto state = connections.take(socket);
        if (!state)
            return;
        const auto tokens = state->outstanding.values();
        for (quint64 token : tokens)
            takeRequest(token, true);
        QObject::disconnect(socket, nullptr, owner, nullptr);
        socket->abort();
        socket->deleteLater();
    }

    std::optional<Request> takeRequest(quint64 token, bool cancelBackend)
    {
        const auto it = requests.find(token);
        if (it == requests.end())
            return std::nullopt;
        const Request request = it.value();
        requests.erase(it);
        const auto state = connections.value(request.socket.data());
        if (state && state->outstanding.value(request.idKey) == token)
            state->outstanding.remove(request.idKey);
        for (const QMetaObject::Connection &callback : request.callbacks)
            QObject::disconnect(callback);
        if (cancelBackend && request.service && request.backendToken)
            request.service->cancelExternalRequest(request.backendToken);
        return request;
    }

    bool authorized(const Request &request) const
    {
        const auto grant = grants.constFind(request.clientId);
        const auto state = connections.value(request.socket.data());
        return enabled && server->isListening() && request.socket
            && request.socket->state() == QLocalSocket::ConnectedState && state
            && state->clientId == request.clientId && grant != grants.cend()
            && grant->generation == request.generation && grant->tools.contains(request.tool)
            && grant->boards.contains(request.boardId);
    }

    bool sourceMappingCurrent(const Request &request) const
    {
        return application && request.session && request.service
            && application->board(request.boardId) == request.session.data()
            && request.session->service() == request.service.data();
    }

    void send(QLocalSocket *socket, QJsonObject response)
    {
        if (!socket || !connections.contains(socket) || !enabled || !server->isListening()
            || socket->state() != QLocalSocket::ConnectedState)
            return;
        QByteArray bytes = QJsonDocument(response).toJson(QJsonDocument::Compact);
        if (bytes.size() > MaxFrameBytes) {
            const QString message = QStringLiteral("The response exceeds the local transport limit.");
            if (response.value(QStringLiteral("result")).toObject().contains(QStringLiteral("content")))
                response = rpcResult(response.value(QStringLiteral("id")), toolFailureResult(message));
            else
                response = rpcError(response.value(QStringLiteral("id")), -32000, message);
            bytes = QJsonDocument(response).toJson(QJsonDocument::Compact);
        }
        bytes.append('\n');
        if (socket->bytesToWrite() + bytes.size() > 2 * (MaxFrameBytes + 1)
            || socket->write(bytes) != bytes.size())
            closeConnection(socket);
    }

    void finishFailure(quint64 token, const QString &message)
    {
        const auto it = requests.constFind(token);
        if (it == requests.cend())
            return;
        if (!authorized(it.value())) {
            takeRequest(token, true);
            return;
        }
        const auto request = takeRequest(token, true);
        send(request->socket.data(), rpcResult(request->rpcId, toolFailureResult(message)));
    }

    void finishSuccess(quint64 token, const QJsonObject &data)
    {
        const auto it = requests.constFind(token);
        if (it == requests.cend())
            return;
        if (!authorized(it.value())) {
            takeRequest(token, true);
            return;
        }
        if (!sourceMappingCurrent(it.value())) {
            finishFailure(token, operationMessage(AccessStatus::SourceChanged));
            return;
        }
        const auto request = takeRequest(token, false);
        const QString text = QString::fromUtf8(QJsonDocument(data).toJson(QJsonDocument::Compact));
        const QJsonObject result{{QStringLiteral("resultType"), QStringLiteral("complete")},
                                 {QStringLiteral("content"), QJsonArray{QJsonObject{
                                     {QStringLiteral("type"), QStringLiteral("text")},
                                     {QStringLiteral("text"), text}}}},
                                 {QStringLiteral("structuredContent"), data},
                                 {QStringLiteral("isError"), false}};
        send(request->socket.data(), rpcResult(request->rpcId, result));
    }

    void searchFinished(quint64 token, quint64 backendToken,
                        const ClipboardBoardService::ExternalSearchResult &result)
    {
        const auto it = requests.constFind(token);
        if (it == requests.cend() || it->backendToken != backendToken)
            return;
        const Request request = it.value();
        if (!authorized(request)) {
            takeRequest(token, true);
            return;
        }
        if (!sourceMappingCurrent(request)) {
            finishFailure(token, operationMessage(AccessStatus::SourceChanged));
            return;
        }
        if (result.status != AccessStatus::Ok) {
            finishFailure(token, operationMessage(result.status));
            return;
        }
        if (result.items.size() > request.resultLimit) {
            finishFailure(token, operationMessage(AccessStatus::ReadFailed));
            return;
        }
        QJsonArray items;
        for (const auto &source : result.items) {
            if (!request.service->isIndexedSourceCurrent(source)) {
                finishFailure(token, operationMessage(AccessStatus::SourceChanged));
                return;
            }
            items.append(QJsonObject{{QStringLiteral("itemId"), source.meta.name},
                                     {QStringLiteral("title"), source.meta.title},
                                     {QStringLiteral("alias"), source.meta.alias},
                                     {QStringLiteral("type"), static_cast<int>(source.meta.contentType)}});
        }
        finishSuccess(token, {{QStringLiteral("boardId"), request.boardId},
                              {QStringLiteral("items"), items}, {QStringLiteral("hasMore"), result.hasMore}});
    }

    void textFinished(quint64 token, quint64 backendToken,
                      const ClipboardBoardService::ExternalPlainTextResult &result)
    {
        const auto it = requests.constFind(token);
        if (it == requests.cend() || it->backendToken != backendToken)
            return;
        const Request request = it.value();
        if (!authorized(request)) {
            takeRequest(token, true);
            return;
        }
        if (!sourceMappingCurrent(request)) {
            finishFailure(token, operationMessage(AccessStatus::SourceChanged));
            return;
        }
        if (result.status != AccessStatus::Ok) {
            finishFailure(token, operationMessage(result.status));
            return;
        }
        if (result.source.meta.name != request.itemId
            || !request.service->isIndexedSourceCurrent(result.source)) {
            finishFailure(token, operationMessage(AccessStatus::SourceChanged));
            return;
        }
        if (result.sourcePayloadBytes < 0 || result.text.toUtf8().size() > request.resultLimit) {
            finishFailure(token, operationMessage(AccessStatus::ReadFailed));
            return;
        }
        finishSuccess(token, {{QStringLiteral("boardId"), request.boardId},
                              {QStringLiteral("itemId"), request.itemId},
                              {QStringLiteral("text"), result.text},
                              {QStringLiteral("truncated"), result.truncated},
                              {QStringLiteral("sourcePayloadBytes"), result.sourcePayloadBytes}});
    }

    void renameQueued(quint64 token, const QString &alias)
    {
        const auto it = requests.constFind(token);
        if (it == requests.cend())
            return;
        const Request request = it.value();
        if (!authorized(request)) {
            takeRequest(token, true);
            return;
        }
        if (!sourceMappingCurrent(request)) {
            finishFailure(token, operationMessage(AccessStatus::SourceChanged));
            return;
        }
        ClipboardBoardService::IndexedSourceSnapshot source;
        const AccessStatus status = request.service->snapshotIndexedItem(request.itemId, &source);
        if (status != AccessStatus::Ok) {
            finishFailure(token, operationMessage(status));
            return;
        }
        if (!request.service->isIndexedSourceCurrent(source)) {
            finishFailure(token, operationMessage(AccessStatus::SourceChanged));
            return;
        }
        // No nested event loop occurs between this final grant check and the checked commit.
        if (!authorized(request) || !sourceMappingCurrent(request)) {
            takeRequest(token, true);
            return;
        }
        QString renameError;
        if (!request.session->renameItem(request.itemId, alias, &renameError)) {
            finishFailure(token, QStringLiteral("The item could not be renamed. Retry after its source is ready."));
            return;
        }
        // Session notifications can synchronously revoke a grant or destroy its source.
        if (!requests.contains(token))
            return;
        if (!authorized(request) || !sourceMappingCurrent(request)) {
            takeRequest(token, true);
            return;
        }
        ClipboardBoardService::IndexedSourceSnapshot committed;
        if (request.service->snapshotIndexedItem(request.itemId, &committed) != AccessStatus::Ok
            || !request.service->isIndexedSourceCurrent(committed) || committed.meta.alias != alias.trimmed()) {
            finishFailure(token, operationMessage(AccessStatus::SourceChanged));
            return;
        }
        finishSuccess(token, {{QStringLiteral("boardId"), request.boardId},
                              {QStringLiteral("itemId"), request.itemId},
                              {QStringLiteral("alias"), committed.meta.alias}});
    }

    void acceptConnections()
    {
        while (server->hasPendingConnections()) {
            QLocalSocket *socket = server->nextPendingConnection();
            if (!socket)
                continue;
            if (!enabled || connections.size() >= MaxConnections) {
                socket->abort();
                socket->deleteLater();
                continue;
            }
            socket->setParent(owner);
            socket->setReadBufferSize(MaxFrameBytes + 1);
            auto state = std::make_shared<Connection>();
            state->socket = socket;
            state->acceptedAt = state->lastActivity = clock.elapsed();
            connections.insert(socket, state);
            QObject::connect(socket, &QLocalSocket::readyRead, owner, [this, socket] { readSocket(socket); });
            QObject::connect(socket, &QLocalSocket::disconnected, owner, [this, socket] { closeConnection(socket); });
            QObject::connect(socket, &QLocalSocket::errorOccurred, owner,
                             [this, socket](QLocalSocket::LocalSocketError) { closeConnection(socket); });
            readSocket(socket);
        }
    }

    void readSocket(QLocalSocket *socket)
    {
        const auto state = connections.value(socket);
        if (!state)
            return;
        state->readScheduled = false;
        for (int handled = 0; handled < 16 && connections.contains(socket);) {
            const qsizetype newline = state->input.indexOf('\n');
            if (newline >= 0) {
                if (newline > MaxFrameBytes) {
                    closeConnection(socket);
                    return;
                }
                const QByteArray frame = state->input.left(newline);
                state->input.remove(0, newline + 1);
                state->frameStartedAt = state->input.isEmpty() ? -1 : clock.elapsed();
                state->lastActivity = clock.elapsed();
                handleFrame(socket, frame);
                ++handled;
                continue;
            }
            if (state->input.size() > MaxFrameBytes) {
                closeConnection(socket);
                return;
            }
            if (!socket->bytesAvailable())
                return;
            if (state->input.isEmpty())
                state->frameStartedAt = clock.elapsed();
            const qint64 capacity = MaxFrameBytes + 1 - state->input.size();
            const QByteArray bytes = socket->read(qMin(capacity, socket->bytesAvailable()));
            if (bytes.isEmpty())
                return;
            state->input.append(bytes);
        }
        if (connections.contains(socket) && (socket->bytesAvailable() || state->input.contains('\n'))
            && !state->readScheduled) {
            state->readScheduled = true;
            QTimer::singleShot(0, owner, [this, guarded = QPointer<QLocalSocket>(socket)] {
                if (guarded)
                    readSocket(guarded.data());
            });
        }
    }

    bool validateMetadata(QLocalSocket *socket, const QJsonValue &id, const QJsonObject &params)
    {
        const QJsonValue metadataValue = params.value(QStringLiteral("_meta"));
        if (!metadataValue.isObject()) {
            send(socket, rpcError(id, -32602, QStringLiteral("Required request metadata is missing.")));
            return false;
        }
        const QJsonObject metadata = metadataValue.toObject();
        const QJsonValue version = metadata.value(ProtocolVersionKey);
        if (!version.isString() || version.toString().isEmpty() || version.toString().size() > 64) {
            send(socket, rpcError(id, -32602, QStringLiteral("Invalid protocol version metadata.")));
            return false;
        }
        if (version.toString() != ProtocolVersion) {
            send(socket, rpcError(id, -32022, QStringLiteral("The requested protocol version is not supported."),
                                  {{QStringLiteral("supported"), QJsonArray{ProtocolVersion}},
                                   {QStringLiteral("requested"), version}}));
            return false;
        }
        const QJsonValue infoValue = metadata.value(ClientInfoKey);
        const QJsonObject info = infoValue.toObject();
        if (!infoValue.isObject() || !info.value(QStringLiteral("name")).isString()
            || !boundedIdentity(info.value(QStringLiteral("name")).toString())
            || !info.value(QStringLiteral("version")).isString()
            || !boundedIdentity(info.value(QStringLiteral("version")).toString())
            || !metadata.value(ClientCapabilitiesKey).isObject()) {
            send(socket, rpcError(id, -32602, QStringLiteral("Required client metadata is invalid.")));
            return false;
        }
        return true;
    }

    void handleFrame(QLocalSocket *socket, const QByteArray &frame)
    {
        QStringDecoder decoder(QStringDecoder::Utf8, QStringConverter::Flag::Stateless);
        const QString decodedFrame = decoder.decode(frame);
        Q_UNUSED(decodedFrame);
        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(frame, &parseError);
        const QJsonObject envelope = document.object();
        if (decoder.hasError() || parseError.error != QJsonParseError::NoError || !document.isObject()
            || envelope.size() != 3
            || !hasOnlyKeys(envelope, {QStringLiteral("clientId"), QStringLiteral("secret"), QStringLiteral("rpc")})
            || !envelope.value(QStringLiteral("clientId")).isString()
            || !envelope.value(QStringLiteral("secret")).isString()
            || !envelope.value(QStringLiteral("rpc")).isObject()) {
            closeConnection(socket);
            return;
        }
        const auto state = connections.value(socket);
        const QString clientId = envelope.value(QStringLiteral("clientId")).toString();
        const auto grant = grants.constFind(clientId);
        QByteArray secret;
        if (!state || !enabled || !server->isListening() || grant == grants.cend()
            || !decodeSecret(envelope.value(QStringLiteral("secret")).toString(), &secret)
            || !constantTimeSecretEquals(grant->secret, secret)
            || (!state->clientId.isEmpty() && state->clientId != clientId)) {
            closeConnection(socket);
            return;
        }
        state->clientId = clientId;
        const QJsonObject rpc = envelope.value(QStringLiteral("rpc")).toObject();
        const bool notification = !rpc.contains(QStringLiteral("id"));
        const QJsonValue id = rpc.value(QStringLiteral("id"));
        if (rpc.value(QStringLiteral("jsonrpc")) != QJsonValue(QStringLiteral("2.0"))
            || !rpc.value(QStringLiteral("method")).isString()
            || !boundedIdentity(rpc.value(QStringLiteral("method")).toString())
            || !hasOnlyKeys(rpc, {QStringLiteral("jsonrpc"), QStringLiteral("id"),
                                  QStringLiteral("method"), QStringLiteral("params")})
            || (!notification && !validRequestId(id))) {
            if (!notification)
                send(socket, rpcError(validRequestId(id) ? id : QJsonValue(QJsonValue::Null),
                                      -32600, QStringLiteral("Invalid JSON-RPC request.")));
            return;
        }
        const QString method = rpc.value(QStringLiteral("method")).toString();
        if (notification) {
            if (method == QStringLiteral("notifications/cancelled")
                && rpc.value(QStringLiteral("params")).isObject()) {
                const QJsonValue cancelledId = rpc.value(QStringLiteral("params")).toObject()
                                                  .value(QStringLiteral("requestId"));
                if (validRequestId(cancelledId)) {
                    const quint64 token = state->outstanding.value(requestIdKey(cancelledId));
                    if (token)
                        takeRequest(token, true);
                }
            }
            return;
        }
        const QByteArray idKey = requestIdKey(id);
        if (state->outstanding.contains(idKey)) {
            takeRequest(state->outstanding.value(idKey), true);
            send(socket, rpcError(id, -32600, QStringLiteral("Duplicate outstanding request ID.")));
            return;
        }
        if (!rpc.value(QStringLiteral("params")).isObject()) {
            send(socket, rpcError(id, -32602, QStringLiteral("Request parameters must be an object.")));
            return;
        }
        const QJsonObject params = rpc.value(QStringLiteral("params")).toObject();
        if (!validateMetadata(socket, id, params))
            return;
        if (method == QStringLiteral("server/discover") || method == QStringLiteral("ping")) {
            if (!hasOnlyKeys(params, {QStringLiteral("_meta")})) {
                send(socket, rpcError(id, -32602, QStringLiteral("Unexpected request parameters.")));
                return;
            }
            QJsonObject result{{QStringLiteral("resultType"), QStringLiteral("complete")}};
            if (method == QStringLiteral("server/discover")) {
                QString version = QCoreApplication::applicationVersion();
#ifdef MPASTE_VERSION
                if (version.isEmpty())
                    version = QStringLiteral(MPASTE_VERSION);
#endif
                if (version.isEmpty())
                    version = QStringLiteral("1");
                result.insert(QStringLiteral("supportedVersions"), QJsonArray{ProtocolVersion});
                result.insert(QStringLiteral("capabilities"), QJsonObject{{QStringLiteral("tools"), QJsonObject{}}});
                result.insert(QStringLiteral("_meta"), QJsonObject{
                    {QStringLiteral("io.modelcontextprotocol/serverInfo"), QJsonObject{
                        {QStringLiteral("name"), QStringLiteral("MyPaste")},
                        {QStringLiteral("version"), version}}}});
                result.insert(QStringLiteral("ttlMs"), 0);
                result.insert(QStringLiteral("cacheScope"), QStringLiteral("private"));
            }
            send(socket, rpcResult(id, result));
        } else if (method == QStringLiteral("tools/list")) {
            if (!hasOnlyKeys(params, {QStringLiteral("_meta")})) {
                send(socket, rpcError(id, -32602, QStringLiteral("Unexpected request parameters.")));
                return;
            }
            QJsonArray tools;
            for (const QString &name : ToolNames) {
                if (grant->tools.contains(name))
                    tools.append(toolDefinition(name, grant->boards));
            }
            send(socket, rpcResult(id, {{QStringLiteral("resultType"), QStringLiteral("complete")},
                                        {QStringLiteral("tools"), tools}, {QStringLiteral("ttlMs"), 0},
                                        {QStringLiteral("cacheScope"), QStringLiteral("private")}}));
        } else if (method == QStringLiteral("tools/call")) {
            callTool(socket, id, params, grant.value());
        } else {
            send(socket, rpcError(id, -32601, QStringLiteral("Method not found.")));
        }
    }

    void callTool(QLocalSocket *socket, const QJsonValue &id,
                  const QJsonObject &params, const Grant &grant)
    {
        if (!hasOnlyKeys(params, {QStringLiteral("_meta"), QStringLiteral("name"), QStringLiteral("arguments")})
            || !params.value(QStringLiteral("name")).isString()
            || !params.value(QStringLiteral("arguments")).isObject()) {
            send(socket, rpcError(id, -32602, QStringLiteral("Invalid tool call parameters.")));
            return;
        }
        const QString tool = params.value(QStringLiteral("name")).toString();
        if (!ToolNames.contains(tool)) {
            send(socket, rpcError(id, -32602, QStringLiteral("Unknown tool.")));
            return;
        }
        const QJsonObject arguments = params.value(QStringLiteral("arguments")).toObject();
        const QString boardId = arguments.value(QStringLiteral("boardId")).toString();
        const QString itemId = arguments.value(QStringLiteral("itemId")).toString();
        QStringList allowedKeys{QStringLiteral("boardId")};
        int resultLimit = 0;
        bool validArguments = arguments.value(QStringLiteral("boardId")).isString() && boundedIdentity(boardId);
        if (tool == QStringLiteral("search_items")) {
            allowedKeys << QStringLiteral("query") << QStringLiteral("limit");
            validArguments = validArguments
                && (!arguments.contains(QStringLiteral("query"))
                    || (arguments.value(QStringLiteral("query")).isString()
                        && arguments.value(QStringLiteral("query")).toString().size() <= 1024))
                && optionalInteger(arguments, QStringLiteral("limit"), 20, 50, &resultLimit);
        } else {
            allowedKeys << QStringLiteral("itemId");
            validArguments = validArguments && arguments.value(QStringLiteral("itemId")).isString()
                && boundedIdentity(itemId);
            if (tool == QStringLiteral("get_item_text")) {
                allowedKeys << QStringLiteral("maxBytes");
                validArguments = validArguments
                    && optionalInteger(arguments, QStringLiteral("maxBytes"), 65536, 65536, &resultLimit);
            } else {
                allowedKeys << QStringLiteral("alias");
                validArguments = validArguments && arguments.value(QStringLiteral("alias")).isString()
                    && arguments.value(QStringLiteral("alias")).toString().size() <= 512;
            }
        }
        if (!validArguments || !hasOnlyKeys(arguments, allowedKeys)) {
            send(socket, rpcError(id, -32602, QStringLiteral("Tool arguments do not match the input schema.")));
            return;
        }
        if (!grant.tools.contains(tool) || !grant.boards.contains(boardId)) {
            send(socket, rpcError(id, -32001, QStringLiteral("Permission denied.")));
            return;
        }
        const auto state = connections.value(socket);
        if (!state || requests.size() >= MaxRequests || state->outstanding.size() >= MaxRequestsPerConnection) {
            send(socket, rpcError(id, -32000, QStringLiteral("The local request limit has been reached.")));
            return;
        }
        Request request;
        request.socket = socket;
        request.clientId = grant.id;
        request.generation = grant.generation;
        request.rpcId = id;
        request.idKey = requestIdKey(id);
        request.tool = tool;
        request.boardId = boardId;
        request.itemId = itemId;
        request.resultLimit = resultLimit;
        request.startedAt = clock.elapsed();
        request.session = application ? application->board(boardId) : nullptr;
        request.service = request.session ? request.session->service() : nullptr;
        const quint64 token = ++nextRequestToken;
        requests.insert(token, request);
        state->outstanding.insert(request.idKey, token);
        if (!sourceMappingCurrent(request)) {
            finishFailure(token, operationMessage(AccessStatus::SourceChanged));
            return;
        }
        requests[token].callbacks.append(QObject::connect(request.session, &QObject::destroyed, owner,
            [this, token] { finishFailure(token, operationMessage(AccessStatus::SourceChanged)); }));
        requests[token].callbacks.append(QObject::connect(request.service, &QObject::destroyed, owner,
            [this, token] { finishFailure(token, operationMessage(AccessStatus::SourceChanged)); }));
        if (tool == QStringLiteral("search_items")) {
            requests[token].callbacks.append(QObject::connect(
                request.service, &ClipboardBoardService::externalSearchFinished, owner,
                [this, token](quint64 backendToken, const ClipboardBoardService::ExternalSearchResult &result) {
                    searchFinished(token, backendToken, result);
                }));
            requests[token].backendToken = request.service->requestExternalSearch(
                arguments.value(QStringLiteral("query")).toString(), resultLimit);
        } else if (tool == QStringLiteral("get_item_text")) {
            requests[token].callbacks.append(QObject::connect(
                request.service, &ClipboardBoardService::externalPlainTextFinished, owner,
                [this, token](quint64 backendToken, const ClipboardBoardService::ExternalPlainTextResult &result) {
                    textFinished(token, backendToken, result);
                }));
            requests[token].backendToken = request.service->requestExternalPlainText(itemId, resultLimit);
        } else {
            const QString alias = arguments.value(QStringLiteral("alias")).toString();
            QTimer::singleShot(0, owner, [this, token, alias] { renameQueued(token, alias); });
        }
        if (tool != QStringLiteral("rename_item") && !requests[token].backendToken)
            finishFailure(token, operationMessage(AccessStatus::ReadFailed));
    }

    void expireRequests()
    {
        const qint64 now = clock.elapsed();
        const auto tokens = requests.keys();
        for (quint64 token : tokens) {
            const auto it = requests.constFind(token);
            if (it != requests.cend() && now - it->startedAt >= RequestTimeoutMs)
                finishFailure(token, QStringLiteral("The local operation timed out. Retry the request."));
        }
        const auto sockets = connections.keys();
        for (QLocalSocket *socket : sockets) {
            const auto state = connections.value(socket);
            if (state && ((state->clientId.isEmpty() && now - state->acceptedAt >= AuthenticationTimeoutMs)
                          || (state->frameStartedAt >= 0 && now - state->frameStartedAt >= PartialFrameTimeoutMs)
                          || now - state->lastActivity >= IdleTimeoutMs))
                closeConnection(socket);
        }
    }

    LocalMcpService *owner;
    QPointer<ClipboardApplication> application;
    QLocalServer *server;
    QTimer *timer;
    QElapsedTimer clock;
    bool enabled = false;
    bool storageAvailable = true;
    QString errorText;
    quint64 authorizationGeneration = 1;
    quint64 nextRequestToken = 0;
    QMap<QString, Grant> grants;
    QHash<QLocalSocket *, std::shared_ptr<Connection>> connections;
    QHash<quint64, Request> requests;
};

LocalMcpService::LocalMcpService(ClipboardApplication *application, QObject *parent)
    : QObject(parent), d_(std::make_unique<Private>(this, application))
{
}

LocalMcpService::~LocalMcpService()
{
    d_->shutdown();
}

bool LocalMcpService::isEnabled() const
{
    return d_->enabled;
}

bool LocalMcpService::isListening() const
{
    return d_->server->isListening();
}

QString LocalMcpService::lastError() const
{
    return d_->errorText;
}

QVariantList LocalMcpService::clients() const
{
    QVariantList result;
    for (const auto &grant : d_->grants) {
        result.append(QVariantMap{{QStringLiteral("id"), grant.id},
                                  {QStringLiteral("label"), grant.label},
                                  {QStringLiteral("tools"), grant.tools},
                                  {QStringLiteral("boards"), grant.boards}});
    }
    return result;
}

bool LocalMcpService::setEnabled(bool enabled, QString *error)
{
    if (error)
        error->clear();
    if (!d_->storageAvailable)
        return d_->fail(tr("The local MCP credentials could not be loaded safely."), error);
    if (enabled == d_->enabled && (!enabled || d_->server->isListening())) {
        d_->clearError();
        return true;
    }
    if (!d_->save(enabled, d_->grants, error))
        return false;
    d_->enabled = enabled;
    ++d_->authorizationGeneration;
    for (auto &grant : d_->grants)
        grant.generation = d_->authorizationGeneration;
    const auto sockets = d_->connections.keys();
    for (QLocalSocket *socket : sockets)
        d_->closeConnection(socket);
    if (enabled && !d_->startListening()) {
        if (error)
            *error = d_->errorText;
        emit stateChanged();
        return false;
    }
    if (!enabled)
        d_->server->close();
    d_->clearError();
    emit stateChanged();
    return true;
}

QString LocalMcpService::addClient(const QString &label, const QStringList &tools,
                                  const QStringList &boards, QString *error)
{
    if (error)
        error->clear();
    QString validationError;
    if (d_->grants.size() >= MaxClients) {
        d_->fail(tr("The local MCP client limit of 128 has been reached."), error);
        return {};
    }
    const QString normalizedLabel = label.trimmed();
    if (!d_->validateGrant(normalizedLabel, tools, boards, {}, d_->grants, &validationError)) {
        d_->fail(validationError, error);
        return {};
    }
    Private::Grant grant;
    grant.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    grant.label = normalizedLabel;
    grant.secret = newSecret();
    grant.tools = tools;
    grant.boards = boards;
    grant.tools.sort();
    grant.boards.sort();
    grant.generation = d_->authorizationGeneration + 1;
    auto candidate = d_->grants;
    candidate.insert(grant.id, grant);
    if (!d_->save(d_->enabled, candidate, error))
        return {};
    ++d_->authorizationGeneration;
    d_->grants = candidate;
    d_->clearError();
    emit clientsChanged();
    return grant.id;
}

bool LocalMcpService::updateClient(const QString &id, const QString &label,
                                  const QStringList &tools, const QStringList &boards,
                                  QString *error)
{
    if (error)
        error->clear();
    if (!d_->grants.contains(id))
        return d_->fail(tr("The selected local MCP client no longer exists."), error);
    QString validationError;
    const QString normalizedLabel = label.trimmed();
    if (!d_->validateGrant(normalizedLabel, tools, boards, id, d_->grants, &validationError))
        return d_->fail(validationError, error);
    auto candidate = d_->grants;
    auto &grant = candidate[id];
    grant.label = normalizedLabel;
    grant.tools = tools;
    grant.boards = boards;
    grant.tools.sort();
    grant.boards.sort();
    grant.secret = newSecret();
    grant.generation = d_->authorizationGeneration + 1;
    if (!d_->save(d_->enabled, candidate, error))
        return false;
    ++d_->authorizationGeneration;
    d_->grants = candidate;
    d_->closeClient(id);
    d_->clearError();
    emit clientsChanged();
    return true;
}

bool LocalMcpService::revokeClient(const QString &id, QString *error)
{
    if (error)
        error->clear();
    if (!d_->grants.contains(id))
        return d_->fail(tr("The selected local MCP client no longer exists."), error);
    auto candidate = d_->grants;
    candidate.remove(id);
    if (!d_->save(d_->enabled, candidate, error))
        return false;
    ++d_->authorizationGeneration;
    d_->grants = candidate;
    d_->closeClient(id);
    d_->clearError();
    emit clientsChanged();
    return true;
}

QJsonObject LocalMcpService::bridgeConfiguration(const QString &id) const
{
    if (!d_->grants.contains(id))
        return {};
    QString executable = QStringLiteral("MPasteMcpBridge");
#ifdef Q_OS_WIN
    executable.append(QStringLiteral(".exe"));
#endif
    const QString command = QDir(QCoreApplication::applicationDirPath()).absoluteFilePath(executable);
    QJsonArray arguments{QStringLiteral("--client"), id};
    if (RuntimeProfile::isTest()) {
        arguments.append(QStringLiteral("--test-profile"));
        arguments.append(QDir(RuntimeProfile::rootDir()).absolutePath());
    }
    return {{QStringLiteral("command"), command}, {QStringLiteral("args"), arguments}};
}
