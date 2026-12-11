# MCP 隔离契约

测试构建使用 `MPaste.exe --test-profile <独立绝对目录> --mcp-contracts`。仅允许关闭系统剪贴板与桌面集成的 profile，进入契约后提前返回普通启动路径，不执行手动预览的样例准备或窗口捕获策略初始化。结果写入 profile 的 `artifacts/mcp-contracts.txt`。

`bridgeRoundtripGrantUiAndRestart` 通过共享管理界面的控件创建授权并启用服务，启动真实 `MPasteMcpBridge` 子进程，以 2026-07-28 逐请求元数据执行发现、列表、未分页全文搜索、有界 Unicode 正文读取和别名修改。工具调用从列表 schema 中取得获准看板 ID，并检查其他看板不在枚举中。无 BOM 的 UTF-16BE 样本在 64 KiB 块边界包含中文、代理对与查询词，核对搜索和正文读取一致。随后启动独立 MPaste 契约宿主进程，核对授权、别名和正文的跨进程恢复。Windows 检查封存记录不包含明文凭据及客户端名称。

`permissionsBoundsRevocationAndSourceChanges` 集中验证工具及看板范围、路径样式 ID、参数及帧上限、协议版本、缺少元数据、错误凭据、后台来源变化、取消及撤销关闭连接。后台来源与取消通过真实 board service 接口核对，撤销用尚未回送的 IPC 请求检查正文不外发。

`--mcp-contract-host` 仅用于上述重启检查，15 秒自动结束，父测试也会终止其自己启动的宿主。测试使用合成条目与私有凭据目录。第三方 MCP 客户端、Linux 权限与打包产物的运行状态由正式报告另行记录。

测试构建另有 `MPaste.exe --test-profile <全新独立绝对目录> --mcp-sdk-host`，供官方 Python MCP SDK 经真实 stdio bridge 联验。此模式在日志和 QApplication 启动前要求 profile 仅含 RuntimeProfile 创建的标记及空 history/logs，拒绝已有设置、凭据、历史或其他材料，并用 `.mypaste-mcp-sdk-host` 原子占用标记阻止并发复用。宿主模式与其他契约、native、fixture、prepare、交互模式及系统剪贴板许可互斥，stdout/stderr 证据保存到 profile 之外。

SDK 宿主复用 `Host` 的真实 `mcp-visible-board` 和 `other` 看板，等待两个索引就绪后，通过既有异步 checked 保存创建一条中文与 emoji 长文，再由后台原文读取核对完整正文及载荷字节数。授权经 `LocalMcpService::addClient` 和 `setEnabled` 创建，仅放行 `mcp-visible-board` 的 `search_items` 与 `get_item_text`。`other` 是实际存在的未授权看板。

保存读回、两个索引和监听全部就绪后，stdout 仅输出一行 JSON，`event` 为 `mcp-sdk-host-ready`，并提供 `bridge`、`clientId`、`boardId`、`deniedBoardId`、`itemId`、`text`、`query` 和 `hostPid`。`bridge` 直接来自 `bridgeConfiguration(clientId)`，内容含命令与参数，凭据由真实 bridge 从隔离存储读取。查询词位于超过卡片摘要长度的正文尾部，便于客户端核对全文检索与完整 Unicode 读取。错误输出到 stderr，90 秒总存活上限以退出码 2 结束。客户端在 finally 中负责终止本轮启动的宿主，受控终止状态由联验报告记录。
## 官方 Python SDK 联验

`official_sdk_client.py` 使用官方 `mcp==2.3.0` 和 `mcp-types==2.3.0`。`requirements-sdk-win-py312.lock` 固定 Windows x64、CPython 3.12 的 29 个依赖及 wheel SHA-256。依赖安装在仓库 build 目录，仅用于此项开发检查。

从仓库根在 PowerShell 中准备局部依赖，`$pythonExe` 指向 Python 3.12 的真实可执行文件。

```powershell
$pythonExe = '<Python 3.12.exe 绝对路径>'
& $pythonExe -I -m pip --isolated --disable-pip-version-check install --only-binary=:all: --require-hashes --index-url https://pypi.org/simple --target build/p16b/sdk_packages --requirement tests/mcp/requirements-sdk-win-py312.lock
```

使用 `tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build` 构建后，在同一仓库根配置 Qt 环境并运行一次。每次使用新的 profile 与结果路径。

```powershell
$repoPath = (Get-Location).Path
$toolchain = Get-Content -LiteralPath "$env:LOCALAPPDATA/MyPasteDev/toolchains/mypaste-toolchain.json" -Raw | ConvertFrom-Json
$env:PATH = "$($toolchain.qtRoot)/bin;$($toolchain.mingwBin);$env:PATH"
$env:QT_QPA_PLATFORM_PLUGIN_PATH = Join-Path $toolchain.qtRoot 'plugins/platforms'
$env:QT_PLUGIN_PATH = Join-Path $toolchain.qtRoot 'plugins'
$runId = [Guid]::NewGuid().ToString('N')
& $pythonExe -I tests/mcp/official_sdk_client.py --binary (Join-Path $repoPath 'build/MPaste.exe') --profile (Join-Path $repoPath "build/p16b/profile-$runId") --output (Join-Path $repoPath "build/p16b/session-$runId/result.json")
```

客户端强制宿主使用 offscreen/software，宿主通过 `CREATE_NO_WINDOW` 启动，bridge 沿用官方 SDK 的隐藏进程及 Job Object 清理。`Client(mode="auto")` 自动执行现代发现，再检查实际协议、服务身份、获准工具列表、全文尾部中文搜索、完整 Unicode 正文和未授权看板的 `-32001` 拒绝。逐请求元数据由 SDK 生成。结果包含依赖和关键源码摘要、日志以及本次宿主、客户端和 bridge PID。

bridge PID 与 Job Object 状态的观测使用固定 SDK 2.3.0 的私有 `_process_jobs` 注册表。SDK 退出 context 后应自行关闭 bridge，客户端随后终止自己的合成宿主。结果中的宿主受控终止码单独记录。SDK 版本升级时需重新核对该观察接口。一次真实会话的结果与验证边界见 [P16b 报告](../../docs/verification/p16b-official-python-sdk.md)。
