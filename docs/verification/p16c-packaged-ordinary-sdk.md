# P16c 正式包普通入口与官方 SDK 读取

2026-12-07，在 `D:/Projects/Cpp/MyPaste` 使用 P15o 已交付的 Quick Release，完成一次普通入口启动、持久授权恢复和官方 Python SDK 读取。客户端一次 exit0，内部 2813 ms，外层 3125 ms。普通产品宿主执行一次，产品构建和 Debug 契约执行均为零。

## 来源与入口

运行二进制来自 `build/p15o-release-20261207-r1/package/MPaste/`。其 Release、Quick ON、tests OFF 身份和源码绑定沿 P15o 交付记录，本片在执行前后核对了固定二进制及交付摘要。

| 文件 | SHA-256 |
| --- | --- |
| MPaste.exe | `f149e3ec34ca7ee7547b6ba84c8a8817cbdb30d7b913ea78d5ffd0b49fcbf7e5` |
| MPasteMcpBridge.exe | `1541277ea4430663ac9c929b99d0168e9670d368a20845b1c0ec3621b651c4d9` |
| ordinary_release_client.py | `090481c61bb76b8c706514f6952be55ef2cbd6ff0a581afa58896b9a4e729932` |

普通宿主命令如下。SDK 调用同目录内的实际 bridge，参数为 `--client <新UUID> --test-profile <同profile>`。

```text
MPaste.exe --ui=quick --test-profile D:/Projects/Cpp/MyPaste/build/p16c/profile-8e4466cb4150437a8c171adbcdd4cda6
```

宿主通过 CREATE_NO_WINDOW、offscreen 和 software backend 启动。Qt 插件、平台插件和 QML 目录均指向该包，PATH 仅包含包目录和 Windows 系统目录。记录核对环境和关键文件摘要，实际加载模块清单未单独采集。普通宿主参数及包的 tests OFF 身份均有证据。

## 合成 profile 与授权

build 内准备器直接链接现有 `RuntimeProfile.cpp` 与 `LocalMcpCredentialStore.cpp`，以 QtCore 创建全新 profile、保存本机 DPAPI 授权并同进程回读比较。四份生产源文件与 P15o 固定源码快照逐字节一致。准备器直接编译一次 exit0，10696 ms，`-Wall -Wextra` 无诊断。准备执行 PID59688，exit0，219 ms，已退出。

准备器将旧 P16b 的固定合成条目原字节复制至新 profile 的 `history/Clipboard/sdk-unicode-item.mpaste`。文件大小 1,054,464 字节，SHA-256 为 `5bcc318bccf089ae72cc910b35177881bfb7abf47bea5daaeb20bc6737ed5e6c`。类别由存储目录决定，该复制保留已有条目格式。

新 client 只获准 `Clipboard` 上的 `search_items` 和 `get_item_text`，准备器设置 enabled=true。凭据由现有 store 封存并保护，输出和日志只含客户端身份与文件摘要。普通产品启动后自动恢复该授权并监听，说明持久授权已被独立产品进程读取。授权管理 GUI 的创建流程沿 P16a 证据，本片准备过程采用现有存储 API。

## 唯一正式会话

客户端复用 `tests/mcp/official_sdk_client.py` 的 `sdk_evidence`、`file_record` 与 `exercise`，SDK 依赖沿 P16b 的固定本地安装，版本为 `mcp==2.3.0` 与 `mcp-types==2.3.0`。本片未安装或升级依赖。合成正文预期来自 P16b 已存的 `host_ready`，本片在普通应用中从实际 `.mpaste` 文件读回后逐字比较。

| 检查 | 实际结果 |
| --- | --- |
| 普通应用 IPC | WaitNamedPipe 观察到本 profile 的 MCP 管道，110 ms，观察未创建业务连接 |
| 自动发现 | `mode=auto`，协议 `2026-07-28`，MyPaste `0.8.9`，modern discover_result 存在 |
| 工具列表 | 精确返回两个读取工具，schema 只枚举 Clipboard |
| 中文尾部搜索 | 固定中文查询命中精确 `sdk-unicode-item` |
| 完整正文 | 1868 字节 UTF-8、含中文和 emoji，文本逐字相同，sourcePayloadBytes=1868，truncated=false |
| 未授权看板 | 实际注册的 Stared 调用被拒绝，官方 MCPError 为 -32001、Permission denied. |
| 数据文件 | 会话前后 `.mpaste` 长度及 SHA-256 相同 |

正文 UTF-8 SHA-256 为 `4b3bd1388f470e63c20b9dc596cf99c59dfefda9681d7f0837d87723571ed9f0`。实际会话及准备证据位于 `build/p16c/session-8e4466cb4150437a8c171adbcdd4cda6/`，主要文件为 `result.json`、`release-process.json`、`prepared.json`、`prepare-process.json` 和 `process-cleanup.json`。总核对见 `build/p16c/session-verification.json`。

## 清理、诊断与保护

客户端 PID67888，普通宿主 PID67640，bridge PID25472。SDK 自行结束 bridge，exit0、fallback_termination=false、Job Object 注册已释放。客户端 finally 终止所属普通宿主，实际 exit1、client_terminated=true、forced_kill=false。二次查询确认四个登记 PID 全部退出。进程关系由已创建 Process 对象和固定 SDK 的只读 `_process_jobs` 观察记录，额外系统子进程清单未单独采集。

host stdout、host stderr、bridge stderr 均为零字节。profile 的 `logs/MPaste.log` 第2行有一条字体目录 WARN，第3行保留解释，Qt offscreen 未找到包内 `lib/fonts`。本片覆盖数据读取，实际字体与外观验收仍开放。22 项保护和交付文件在执行前后长度与摘要保持，见 `build/p16c/protected-before.json` 与 `protected-after.json`。

## 验证边界与审查

本片关闭正式发布包在本机 Windows 同用户下的普通入口读取联验余项。覆盖一次官方 SDK 现代 stdio 会话、两个读取工具、普通历史看板和固定 Unicode 样本。rename_item、其他第三方产品、跨用户端点、Unix 权限、真实桌面、正常退出、跨版本写入及日常安装切换继续开放。P16 总项保持未完成，P15 应用级升级保数据仍按其原边界处理。

独立 profile Verifier、会话 Verifier 和干净上下文 Skeptic 均为规格 PASS、质量 PASS，确认新增缺陷 0 项，最终未关闭问题 0 项。三份审查记录为 `build/p16c/verifier-profile.md`、`verifier-session.md` 与 `skeptic.md`。审查只读取现有证据，产品、准备器、SDK、网络和构建执行均为零。
