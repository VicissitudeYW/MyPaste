# MCP 隔离契约

测试构建使用 `MPaste.exe --test-profile <独立绝对目录> --mcp-contracts`。仅允许关闭系统剪贴板与桌面集成的 profile，进入契约后提前返回普通启动路径。结果写入 profile 的 `artifacts/mcp-contracts.txt`。

`bridgeRoundtripGrantUiAndRestart` 通过共享管理界面的控件创建授权并启用服务，启动真实 `MPasteMcpBridge` 子进程，以 2026-07-28 逐请求元数据执行发现、列表、未分页全文搜索、有界 Unicode 正文读取和别名修改。工具调用从列表 schema 中取得获准看板 ID，并检查其他看板不在枚举中。无 BOM 的 UTF-16BE 样本在 64 KiB 块边界包含中文、代理对与查询词，核对搜索和正文读取一致。随后启动独立 MPaste 契约宿主进程，核对授权、别名和正文的跨进程恢复。Windows 检查封存记录不包含明文凭据及客户端名称。

`permissionsBoundsRevocationAndSourceChanges` 集中验证工具及看板范围、路径样式 ID、参数及帧上限、协议版本、缺少元数据、错误凭据、后台来源变化、取消及撤销关闭连接。后台来源与取消通过真实 board service 接口核对，撤销用尚未回送的 IPC 请求检查正文不外发。

`--mcp-contract-host` 仅用于上述重启检查，15 秒自动结束，父测试也会终止其自己启动的宿主。测试使用合成条目与私有凭据目录。第三方 MCP 客户端、Linux 权限与打包产物的运行状态由正式报告另行记录。
