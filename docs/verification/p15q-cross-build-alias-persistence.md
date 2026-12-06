# P15q 两个正式构建间的别名持久化读回

2026-12-07，在 `D:/Projects/Cpp/MyPaste` 使用一个新建的隔离合成 profile，完成 A1→B→A2 三次普通 Release 启动及官方 SDK 会话。唯一客户端 exit0，内部 5359 ms，外层 5839 ms。两次别名写入及五次 1868 字节 Unicode 全文读取均通过，产品构建和 Debug 契约执行均为零。

两份包的名义版本均为 `0.8.9`，本片验证范围为固定实际构建之间的合成别名持久化与正文读回。不同语义版本迁移、正文编辑、真实历史、正常宿主退出和日常安装切换继续待验。

| 构建 | 固定普通入口 | MPaste.exe SHA-256 |
| --- | --- | --- |
| A / P15m | `build/p15m-release-20261207/package/MPaste/MPaste.exe` | `13890ec73113183226205b0fbd48da90b6453daa3ff6d82d0e93277e0b336484` |
| B / P15o | `build/p15o-release-20261207-r1/package/MPaste/MPaste.exe` | `f149e3ec34ca7ee7547b6ba84c8a8817cbdb30d7b913ea78d5ffd0b49fcbf7e5` |

宿主均使用 `--ui=quick --test-profile <同一新profile>`，经 CREATE_NO_WINDOW、offscreen/software 和包内插件运行。三个阶段分别创建一个宿主及同包 bridge，每阶段上限 90 秒。运行环境的 PATH 限定包目录和 Windows 系统目录，各阶段临时目录独立。八份相关持久化、授权及 bridge 源文件在 A/B 固定源码快照中的摘要全部一致，入口审计保存于 `build/p15q/core-entry-audit-before.md`。

合成 profile 为 `build/p15q/profile-b1dad5e9ee5f4254844379b36fcf9405/`，准备证据和三阶段结果位于 `build/p15q/session-b1dad5e9ee5f4254844379b36fcf9405/`。系统剪贴板及桌面集成均关闭。准备器经生产 RuntimeProfile 与 DPAPI 凭据存储 API 直接保存并同进程回读授权，仅开放 Clipboard 的 `search_items`、`get_item_text` 和 `rename_item`。GUI 授权创建流程沿 P16a 记录。

准备器唯一编译 exit0，8342 ms，无编译诊断，11 个记录输入前后保持。准备执行 PID5244，exit0，116 ms，已退出。复制的固定合成 `.mpaste` 大小 1,054,464 字节，初始 SHA-256 为 `5bcc318bccf089ae72cc910b35177881bfb7abf47bea5daaeb20bc6737ed5e6c`。准备器及冻结记录位于 `build/p15q/profile-preparer/`。

客户端复用既有 P16c 的 profile 摘要与管道就绪观察，并通过 P16b 的本地官方 `mcp==2.3.0`、`mcp-types==2.3.0` 启动 bridge。客户端 `build/p15q/ordinary_release_alias_client.py` 为 31,528 字节，SHA-256 为 `3606e1669f83ba42895661b911d83d3763d9bedfd12eaf77b43e182d234721a3`。三次自动发现均协商协议 `2026-07-28`，精确列出三个授权工具，三个 schema 的看板枚举均仅含 Clipboard。

| 阶段 | 实际操作及读回 | 阶段耗时，包含宿主、SDK 及清理 | .mpaste 结果 |
| --- | --- | --- | --- |
| A1 | 中文正文查询读到原别名 `Original Alias`，写入唯一 aliasA，再用 aliasA 搜索并读取全文 | 1671 ms | 摘要变为 `177d82b19ef61ff44599785262c58d7234a12dc6bc0e5984ac4a90b5d3676aca` |
| B | 重开后用 aliasA 读回同一条目及全文，写入唯一 aliasB，再用 aliasB 搜索并读取全文 | 1438 ms | 摘要变为 `48cec7f29131120e0ce64f8d3ae0f2c5dec537bb46239fa949febd9b21808000` |
| A2 | 重开后用 aliasB 读回同一条目及全文，rename 调用零次 | 437 ms | 摘要及全部 .mpaste 记录保持 |

aliasA 和 aliasB 分别为 `P15q合成别名A-9ee039c32c7d493199020a61229f5c81`、`P15q合成别名B-9ee039c32c7d493199020a61229f5c81`。每次 rename 成功回复包含精确 boardId、itemId 和别名，随后读回与文件摘要核对。写入沿生产 `LocalMcpService::renameQueued` → session → checked metadata → `LocalSaver::updateMetadata`，实际 QSaveFile commit 成功后才回复。

五次读取均逐字等于固定原正文，`sourcePayloadBytes=1868`、`truncated=false`。正文 UTF-8 SHA-256 为 `4b3bd1388f470e63c20b9dc596cf99c59dfefda9681d7f0837d87723571ed9f0`，包含中文与 emoji。客户端为明确索引加载中错误设置 30 次、0.2 秒的有界搜索重试，本轮五次搜索均首次成功，加载中重试分支未触发。

三个 bridge PID73588、49892、59672 均由官方 SDK 关闭 stdin 和 Job 清理后 exit0，fallback_termination=false，注册释放。三个普通宿主 PID78500、78752、31016 均在写入成功和 SDK 完成后由所属客户端受控终止，实际 exit1、forced_kill=false。准备器、客户端 PID55632 及六个阶段进程共八个登记 PID 的二次查询均已退出。进程关系由创建的 Process 对象、Windows GetProcessTimes 和固定 SDK 的只读 `_process_jobs` 观察记录，额外系统子进程清单未单独采集。

九份宿主 stdout/stderr 和 bridge stderr 均为空，profile 应用日志记录三条字体目录 WARN，分别对应三个普通宿主。包内 offscreen 字体目录及实际模块清单的边界沿 P16c 记录。运行前后 36 个冻结输入、五项既有工作文件和准备器八个冻结文件摘要全部保持。证据为 `build/p15q/frozen-before.json`、`protected-before.json`、`session-verification.json`、准备器 `freeze.json` 以及 session 内 `prepared.json`、`prepare-process.json`、`client-process.json` 和 `result.json`。

本片收敛 P15 已登记的合成别名跨构建读回余项。P15、P16 总项及其余平台、原生桌面和第三方产品边界继续开放。两组独立 Verifier 与干净上下文 Skeptic 均规格 PASS、质量 PASS，确认新增问题与未关闭问题均为 0。审查记录分别为 `build/p15q/verifier-profile.md`、`verifier-sessions.md` 和 `skeptic.md`，均只读复核既有材料，新增产品运行、构建、测试与 SDK 调用均为零。
