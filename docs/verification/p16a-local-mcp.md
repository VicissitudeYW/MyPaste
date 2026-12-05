# P16a 本地 MCP

2026-12-05。首片交付默认关闭的本地 MCP、逐客户端工具及精确看板授权、共享管理界面和独立 stdio bridge。协议版本固定为 `2026-07-28`。日常 profile 的服务与授权保持由用户管理，本轮运行使用合成 profile。

## 可用入口与行为

Widgets 设置的隐私页提供“管理本地 MCP 访问”，Quick 托盘提供“本地 MCP 设置”。管理窗口可启用服务、创建和更新客户端、勾选工具与看板、撤销授权，并显示不含凭据的 bridge 配置。新客户端默认未选择任何工具或看板，保存授权要求显式选择。客户端名称仅用于管理显示，身份使用独立 UUID 和随机凭据。

`MPasteMcpBridge` 使用生成配置中的 command 和 args，通过当前用户私有 IPC 连接已运行的应用。支持 `server/discover`、`ping`、`tools/list`、`tools/call`，每个请求携带协议版本和客户端元数据。工具输入 schema 枚举当前客户端获准的看板 ID，客户端可从列表直接取得调用参数。三个工具分别搜索完整历史、读取受限纯文本及修改别名，每次只操作一个精确授权的看板。

- `search_items` 默认返回 20 项，最多 50 项，查询最多 1024 个 UTF-16 单元。覆盖未分页条目与预览之后的完整已保存正文。
- `get_item_text` 默认及最大返回 65536 个 UTF-8 字节，在完整 Unicode 标量边界截断，同时返回截断状态和原正文载荷字节数。
- `rename_item` 将别名限制为 512 个 UTF-16 单元，排入 GUI 回合后重新检查授权及来源，沿 checked metadata 原子提交路径写入。未分页条目也可改名。

## 权限与资源边界

Windows 将整份凭据及授权记录使用当前用户 DPAPI 封存，目录采用当前用户私有可继承 DACL，记录由 `QSaveFile` 原子提交。其他平台使用当前用户所有权与目录 0700、文件 0600。凭据目录独立于历史同步目录，客户端配置、stdout 和日志均不携带凭据。

Bridge 在发送任何 IPC envelope 前核对服务端所属用户。Windows 根据已连接管道 HANDLE 取得服务进程，再比较双方 TokenUser SID。Linux 使用 `SO_PEERCRED`，Darwin 与 BSD 使用 `getpeereid`。用户不匹配、身份 API 失败或平台尚未支持均关闭连接，避免向其他用户预占的同名端点发送凭据。同用户进程属于当前信任边界。

每次工具执行及结果回送前检查客户端权限代次、精确看板映射、session/service 实例及来源快照。更新授权轮换凭据，更新、撤销或关闭服务会断开受影响连接并取消后台请求。自定义看板授权在加载封存记录时按结构验证，实际调用时要求对应会话存在，以支持 Quick 在 application 构造之后注册自定义看板。

IPC 单帧上限为 1 MiB，不含换行。应用限制 16 个连接、每连接 8 个异步工具请求、全局 32 个异步工具请求。工具超时 25 秒，bridge 请求超时 30 秒，认证及残帧超时 10 秒，空闲连接超时 120 秒。bridge 为一个活动请求及最多 8 个排队请求，取消通知即时转发，EOF 关闭连接。MIME 定向解析最多 4096 个格式，每个格式名最多 8192 个序列化字节。

## 实际验证

执行 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，退出码 0。审查修复后的完整输出保留于 `build/p16a-build-review-fixes.txt`，构建仍有已有 Qt 弃用及 AutoMoc 提示。

执行 `MPaste.exe --test-profile <新建独立绝对目录> --mcp-contracts`，明确设置 `QT_QPA_PLATFORM=offscreen`、平台插件路径及 software Quick backend。最终 profile 为 `build/p16a-reviewed-2c68f4a9ae9341bfbd2ae95f0d9f2bd9`，结果 `4 passed, 0 failed`，包含初始化、两项业务契约和清理，用时 2691 ms。

| 契约 | 实际覆盖 |
| --- | --- |
| `bridgeRoundtripGrantUiAndRestart` | 共享管理控件创建授权与启用，封存记录不含明文凭据及客户端名称，真实 bridge 通过 Windows 服务端用户校验，发现和工具列表，获准看板 ID 枚举及调用，未分页全文尾部命中，中文及 emoji 有界读取，无 BOM UTF-16BE 的中文/代理对跨 64 KiB 搜索与读取，别名持久化，独立 MPaste 子进程重启恢复授权、别名与正文 |
| `permissionsBoundsRevocationAndSourceChanges` | 工具及看板拒绝，路径样式 ID 拒绝，参数、帧和版本边界，缺少元数据与伪造凭据，接收请求后来源改名导致 SourceChanged，取消后无完成信号，撤销尚未回送的 IPC 请求后无正文、连接与已认证 bridge 关闭 |

首轮重启检查在索引就绪之前发出查询，导致该项失败。测试宿主现提供索引和监听就绪信号，父进程等待后再查询，并在失败时清理合成授权。业务请求仍对未完成索引返回可重试失败。最终通过记录位于该 profile 的 `artifacts/mcp-contracts.txt`。结束后未发现 MPaste 或 MPasteMcpBridge 进程。

## 审查与交付边界

构建和隔离契约通过后，按凭据及授权、数据与并发、协议及产品入口三组派星驰 Verifier，随后由干净上下文 Skeptic 复核。确认并修复三项 P2，分别为看板 ID 发现缺口、无 BOM UTF-16BE 全文漏项，以及 Bridge 首帧发送前的服务端用户核验。修复后重新构建和运行上述契约，独立定向复审关闭全部三项，新增实质 P1/P2 为 0。

本轮使用内置协议契约作为真实 stdio 客户端。第三方 MCP 客户端兼容性、跨用户假服务拒绝的运行验证、Linux/BSD 权限运行及正式打包产物尚未验收。Windows 同用户往返已验证 Qt 客户端 HANDLE 的 `GetNamedPipeServerProcessId` 路径，身份不匹配和 API 失败的拒绝分支经独立源码审查。Windows 和 Linux 的 bridge 构建/安装规则已接入，日常运行包未替换。

来源保护采用索引与文件 stat 的有界快照。绕过 service 且保持相同 stat 的外部改写存在竞态窗口。别名修改复用既有同步 checked metadata 重写，其中完整 MIME 校验及复制可能占用 GUI 回合。撤销契约覆盖尚未回送的请求，未声称确定在 worker 读取期间触发撤销。

原 P16 的更广工具范围、其他协议版本及第三方客户端实际接入按后续切片登记。
