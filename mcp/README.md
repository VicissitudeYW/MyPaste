# 本地 MCP bridge

`MPasteMcpBridge` 是独立 console stdio 传输进程，依赖 QtCore、QtNetwork、`RuntimeProfile` 和 `LocalMcpCredentialStore`。应用内 MCP 服务负责协议、工具和逐请求授权，bridge 负责将已批准客户端的 JSON-RPC 转交给同 profile 的本地服务。

客户端配置使用 `MPasteMcpBridge --client <uuid>`，隔离验证可追加 `--test-profile <绝对目录>`。UUID 采用无花括号的小写标准形式。参数解析仅接受这两个选项，隔离 profile 由 `RuntimeProfile::configure` 校验。

## 凭据记录

`LocalMcpCredentialStore` 仅公开 `storagePath()`、`serverName()`、`load()` 和 `save()` 四个 QtCore 接口。普通记录路径是 `QStandardPaths::GenericConfigLocation/MyPaste/mcp/credentials.dat`，隔离记录路径是 `RuntimeProfile::rootDir()/mcp/credentials.dat`。IPC 名称统一由 `RuntimeProfile::instanceId() + ".mcp"` 派生。保存目录独立于历史同步目录。

完整文档包含 `version=1`、布尔 `enabled` 和 `clients` 数组。每个客户端的 secret 是 32 个密码学随机字节的 base64，客户端结构与授权集合由应用内服务校验。缺失文件返回默认关闭且 clients 为空的 v1 文档，读取失败保留调用者原文档。

Windows 整份 JSON 使用当前用户 DPAPI 封存，禁止交互式保护提示。凭据目录在创建时指定仅当前用户完全控制、阻止父 ACL 继承并向子文件/目录继承的 DACL。已有路径校验目录/文件类型与重解析点，再应用同一私有 DACL。临时文件继承私有目录 ACL，整个封存记录通过关闭直接写入回退的 `QSaveFile` 原子提交。

其他系统使用当前用户所有的 0700 目录与 0600 文件，文件带独立格式头，记录通过同一原子提交路径保存。不同保护格式之间的读取会失败。JSON 与最终文件均受 1 MiB 限制，保护、读取或提交失败以安全错误返回。配置根路径为空、路径不可访问和文件不存在分别处理，只有确认文件不存在才返回默认关闭文档。

## 传输与生命周期

标准输入输出使用 UTF-8 单行 JSON-RPC，帧上限为 1,048,576 字节，不含分隔换行。stdout 只写 JSON-RPC，stderr 仅写固定诊断。凭据只从私有存储读取并放入本地 IPC envelope，客户端配置仅携带 UUID。

bridge 使用共享 `serverName()` 连接已有服务，IPC 为单行 compact JSON `{clientId,secret,rpc}`，服务回复为原始 JSON-RPC 对象。envelope 自身也受 1 MiB 上限约束。bridge 连接超时为 5 秒，请求超时为 30 秒，单活动请求与最多 8 个排队请求限制内存和服务并发。通知即时发送，无需等待回复，服务负责验证通知语义。

连接成功后，bridge 在发送第一帧凭据前核对服务端用户身份。Windows 从原生管道句柄查询服务进程，再读取进程 TokenUser 并与当前进程用户 SID 比较；Linux 通过 `SO_PEERCRED` 比较有效用户 UID；Darwin 与 FreeBSD、OpenBSD、NetBSD、DragonFly BSD 通过 `getpeereid` 比较有效用户 UID。查询失败、用户不同或平台没有受支持的身份查询实现时，立即关闭连接并返回固定诊断。此边界要求服务端与 bridge 属于同一操作系统用户。

`notifications/cancelled` 即时转发并移除本地队列中相同 ID 的请求。取消活动请求后释放活动位置，下一条排队请求继续执行。bridge 保存最近 64 个已取消活动 ID，以丢弃取消前已经发出的晚到响应，避免等待服务按协议不再发送的回复。

等待回复期间持续检查 stdin，Windows 通过管道可用字节轮询读取，POSIX 使用 poll。stdin EOF 立即关闭本地连接并退出，服务断开或请求超时同样结束进程。关闭连接使应用内服务取消该连接的未完成读取。实现没有后台读取线程。

回复校验 JSON-RPC 结构、活动请求 ID 和有界帧，再输出 compact JSON。标准输出使用同步写入，客户端按 stdio 协议持续读取回复。默认桌面 profile 的服务可用性和授权始终由应用内服务控制。

主目标和 bridge 都需编译 `utils/LocalMcpCredentialStore.cpp`。Windows 两者需链接 `crypt32` 与 `advapi32`，bridge 另链接 QtCore 和 QtNetwork。构建、隔离协议验证和打包由主任务集成。
