# P16b 官方 Python MCP SDK 联验

2026-12-07，在 `D:/Projects/Cpp/MyPaste` 完成官方 Python MCP SDK 到真实 stdio bridge 的单次隔离会话。客户端采用 `mcp==2.3.0`、`mcp-types==2.3.0` 和 `Client(mode="auto")`，实际发现 `2026-07-28` 与 `MyPaste 0.8.9`。

## 实现与依赖

测试构建提供 `--mcp-sdk-host`，在普通启动前使用独立 profile。进入日志和 QApplication 初始化前检查 profile 新鲜性并原子创建占用标记，拒绝既有设置、历史、凭据和其他材料。入口与系统剪贴板许可、交互模式及其他契约模式互斥。

宿主复用两个真实 board session，在索引就绪后通过 checked 异步保存创建一条合成 Unicode 长文，后台完整读回核对文本及载荷字节数。随后使用公共授权 API 仅授予 `mcp-visible-board` 的 `search_items`、`get_item_text`。`other` 是实际注册的未授权看板。就绪 JSON 包含 bridge 配置、合成来源与 PID，bridge 自行读取隔离封存凭据。

`tests/mcp/official_sdk_client.py` 通过官方 stdio 传输完成协商和工具调用，逐请求元数据由官方 SDK 生成。Windows x64 / CPython 3.12 的 29 个 wheel 共 15,727,491 字节，完整版本及摘要固定于 `tests/mcp/requirements-sdk-win-py312.lock`。依赖安装于 `build/p16b/sdk_packages`，下载、安装均由独立隐藏子进程执行。正式依赖解析、下载和带 `--require-hashes --no-index` 的本地安装均 exit0，安装 stderr 0 字节。lock SHA-256 为 `a02eeb10647c5a9751853ca21c4f0bc79d11d4cd223d3220284818e6700e3927`。

版本、发布状态与 API 的官方来源保存在 `build/p15l/p16-sdk-dependency-scope.md` 及 `.responses.json`，采用 Context7、PyPI、GitHub release 和固定标签源码核对。Bing 搜索已执行但返回泛 Python 结果，其版本交叉印证覆盖有限。当前安装后模块来源与 pywin32 bootstrap 探针通过，见 `build/p16b/probe.process.json` 和 `sdk-import-probe.json`。作者曾报告初次来源采样取到了 asynccontextmanager 包装器，现用 inspect.unwrap；现存 probe 文件记录修正后的成功执行，首轮原始输出没有单独保存在本目录。

## 实际验证

唯一一次 Quick Debug 构建执行 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，exit0，开始于 `01:36:37.409+08:00`，结束于 `01:39:03.064+08:00`，约 145.7 秒。命令及完整合并日志位于 `build/p16b/build-result.json` 和 `build.log`。日志包含既有 AutoMoc 提示和 MPaste.cpp 的 QKeyCombination 隐式 int 弃用警告。

唯一一次正式客户端会话由 `build/p16b/run-sdk.ps1` 使用 Hidden、CreateNoWindow、offscreen、明确 Qt 插件路径和 software backend 启动。外层计时 3575 ms、exit0，客户端内部计时 1562 ms。profile 和结果目录分别为以下两项。

```text
build/p16b/profile-fc545c6b10964011b2a5e5aaad07f78d
build/p16b/session-fc545c6b10964011b2a5e5aaad07f78d/result.json
```

| 会话检查 | 实际结果 |
| --- | --- |
| 自动发现 | `mode=auto`，实际 `protocol_version=2026-07-28`，modern discover_result 存在，initialize_result 为空，server_info 为 MyPaste 0.8.9 |
| 工具列表 | 精确返回 search_items、get_item_text，两个 schema 仅枚举获准看板，分页游标为空 |
| 中文全文搜索 | 正文尾部 `官方SDK中文联验😀` 返回精确 `sdk-unicode-item` |
| 完整正文读取 | 精确匹配含中文、emoji 和完整尾部的 1868 字节 UTF-8 源文，truncated=false |
| 未授权看板 | 对实际注册 other 看板的正文调用产生官方 MCPError，code=-32001，message=Permission denied. |
| SDK 退出 | bridge exit0，fallback_termination=false，Job Object 注册释放 |

宿主 stderr 和 bridge stderr 均为 0 字节，客户端 stderr 没有错误内容。就绪 stdout 只有合成正文和不含 secret 的配置。322 项构建输入在构建后和会话后逐项摘要保持，五项既有保护差异摘要保持，记录位于 `inputs-before.json`、`inputs-after.json`、`inputs-after-session.json` 和 `protected-before/after.json`。

运行二进制 SHA-256 为 `fe2a29edb360e0bd103c4cc3ae4812c729d29801a2048295dfbee43685d66bab`，bridge 为 `083344ce39c14029248c6dc9be78096339175de723774827d7a36dc6146cf6a6`。构建来源 HEAD 为 `23ee4ddb2019214bbb42e2a089b1237e002d162c`，sourceDirty=true，构建使用本片未提交工作树。客户端脚本摘要为 `b0dfe2c1637a9ff7be391d9e8c763ed235cda10d2900c9c35a6866971c929ec1`。

## 进程与审查

客户端 PID72004、宿主 PID19664、bridge PID42824，以及观测到的 console host PID74160 均已退出，外层 remainingObservedChildren 为空。宿主在会话完成后由所属客户端终止，记录 exit1、client_terminated=true。bridge 由官方 SDK 正常结束，记录 exit0。窗口显示约束由 offscreen 和隐藏创建参数实现，本轮没有进行原生桌面观察。

PID 与 Job Object 分配的额外观测读取固定 SDK 的私有 `_process_jobs`，升级后需要重新核对。SDK 公共传输保持负责创建和清理，代码没有改写 SDK 或构造 JSON-RPC 请求。会话和进程证据位于 `build/p16b/session-process.json`、`session-start.json` 及上述 session 目录。

真实构建及会话之后，两组独立 Verifier 和干净上下文 Skeptic 均为规格 PASS、质量 PASS，确认新增问题及未关闭问题均为 0 项。报告分别位于 `build/p16b/verifier-host.md`、`verifier-sdk.md` 和 `skeptic.md`。审查没有重跑构建或应用。模式混用、新鲜 profile 拒绝、旧宿主恢复及异常清理分支采用定向源码核对。

## 验证边界

本片覆盖固定版本官方 Python SDK 的一次现代 stdio 会话。rename_item 已有 P16a 自写客户端契约，当前官方 SDK 会话只授予两项读取工具。其他第三方产品、协议版本、跨用户假端点、Unix 权限、正式发布包与真实桌面仍待验收。Windows 同用户桥接在本片成功完成。

依赖 lock 对应 Windows x64 与 Python 3.12，私有进程观察接口也绑定当前 SDK。完整历史中的来源变化、取消与撤销边界沿 P16a 报告。日常用户配置及剪贴板未作为本片测试输入。P16 总项继续开放。
