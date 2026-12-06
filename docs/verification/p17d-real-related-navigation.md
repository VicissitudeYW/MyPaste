# P17d 真实相关条目与结果导航

2026-12-07，在 `D:/Projects/Cpp/MyPaste` 的 `codex/p01-windows-isolation` 分支实施，初始 HEAD 为 `c48b136`。本片为既有 P17b 推荐入口补充有限真实模型证据，并处理前两轮暴露的无关候选误选。第三轮在原固定样本和预期保持的条件下通过，中英文各返回唯一相关项，实际结果按钮与稳定 ID 导航均通过。

## 范围与固定输入

Windows 11、Qt 6.11.2、MinGW GCC 13.1.0、CMake 3.31.6。使用既有 llama.cpp b12977 CUDA 13.5 x64 和 Qwen3-4B-Q4_K_M，不另行下载资源。模型为 2,497,280,256 bytes，SHA-256 为 `7485fe6f11af29433bc51cab58009521f205840f5b4ae3a32fa7f92e8534fdf5`。实际执行文件 `llama-server.exe` 为 10,240 bytes，SHA-256 为 `7398415776427543d9c123a8473f20890f310d72cf6cc7500cf54266c6558ff6`。固定资源来源及许可见 [P17a](p17a-local-writing.md)。

新增 `realRelatedItemsQuickNavigationAndCancellation` 仅在 Windows、Quick 测试构建和独立 test profile 中启用，显式提供 ENGINE/MODEL 路径后执行，缺失时 skip。沿实际 Quick 菜单、Start、生产来源与候选读取、本地 HTTP、结果按钮及稳定 ID 导航。新方法未使用推理响应注入。既有 `relatedItemsPrivacyMappingAndCancellation` 继续核对隐私与格式拒绝。

每个合成看板只有来源、相关项和无关项三条，来源应用均为 `SyntheticEditor`。中文无关项较新，英文相关项较新。契约要求两候选、零跳过、唯一相关稳定 ID、有效代次及当前目标。点击结果后核对一次 `itemLocated(int)`、返回行与当前看板/当前 ID 及弹层关闭。

| 语言 | 来源 | 相关项 | 无关项 |
| --- | --- | --- | --- |
| 中文 | 周六上午去图书馆还书，顺便借一本天文学入门书。 | 图书馆周末九点开门，归还借阅图书后可以在科学区挑选天文读物。 | 蛋糕烤箱预热到一百八十度，烘烤三十分钟后冷却。 |
| 英文 | The team meeting has moved to Tuesday at 10 a.m. Please send the updated invitation. | Update the calendar invite for our Tuesday morning team meeting and notify all attendees. | Water the tomato plants every morning and add compost to the soil. |

`QuietMonitor`、暂停采集和 `MemoryPublisher` 隔离系统采集与发布。六条原 `.mpaste` 字节由契约核对。scope guard 保存实际阶段、状态、样本、耗时和导航，失败同样写出 JSON。退出隐藏面板、清空并禁用服务，等待其持有的 QProcess。

## 首轮真实失败与定位

构建执行 `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，exit 0、148,728 ms。仅运行两个相关 filter，应用 PID 69868，exit 1、12,115 ms，无超时。QtTest 为 3 PASS / 1 FAIL / 0 SKIP、10,439 ms，包含初始化和清理。旧 related 契约通过，新方法在 `LocalWritingContracts.cpp:689` 的结果数量断言失败，实际 2、预期 1。

中文请求 4,800 ms，`candidateCount=2`、`skippedCount=0`、`error` 为空。实际状态同时包含 `related-real-zh-related` 和 `related-real-zh-unrelated`。该轮仅到中文 `response-checks`，英文、导航及取消均未执行。原始 HTTP 响应正文未保存，不能由本地状态推导更多模型输出细节。

源码追踪显示 `relatedRequest()` 以专用 system 消息替换润色提示，`completeRelated()` 对返回的合法编号逐项映射，未额外添加候选。现有提示仅泛称语义相关并允许最多三项。提示缺少具体逐项资格标准，是本次最小修复的可检验假设。单轮首红不能确定模型内部判断原因或重复发生率。

第一轮契约源码为 R1b，SHA-256 `1edbcadbc94ab0ab21daecdb930826ed9f5dde07c149614153aa4e4724cc9971`。主程序 SHA-256 为 `662e33568b0e8e0551c3134b314ee8ae8f1f9f2e4a80d7d8a4ae95e257acca2a`。九个定向源路径、CMake Cache、运行前后二进制及五保护摘要保持。登记15个构建及4个应用/引擎所属进程均已退出，runner强停0项。

原始证据保存在 `build/p17d/runner-writing-contracts.txt`、`runner-writing-real-related-samples.json`、`runner-app-summary.json`、`runner-build-process-result.json`、`runner-final-process-check.json` 和 `runner-first-attempt-artifacts.json`。

## 第二轮最小修正与验证

第二轮只收紧 `relatedRequest()` 的 system 提示，要求逐项满足同一具体主题、任务、事件或实体以及直接上下文，排除泛化联系，允许返回少于三项或空数组。三生产路径修前与修后快照存于 `build/p17d/author-r2-*`。中英文原文、候选顺序、唯一相关预期和四份 R1b 契约及说明文件保持。七份冻结文件已逐项核对。

独立证据目录为 `build/p17d/attempt-2/`。唯一 Quick Debug 构建 exit 0、144,739 ms，唯一真实 Run exit 1、9,689 ms，无超时。QtTest 为 3 PASS / 1 FAIL / 0 SKIP、8,223 ms，旧契约继续通过。新方法仍在第689行的中文结果数量断言失败，实际2、预期1。中文请求2,418 ms，候选2、跳过0、error为空，返回顺序为 `related-real-zh-unrelated`、`related-real-zh-related`。英文、导航和取消仍未执行。该结果没有支持仅靠此次资格提示收紧即可修复质量问题的假设。

11项定向文件、CMake Cache、二进制及五保护摘要保持。运行二进制 SHA-256 为 `b05920628619837c2b7aeb17f8947ab4ffde155b36a6c76da545e60268937065`。构建宿主PID38208，应用PID41852，引擎PID61964。本轮15个已观测构建进程与4个应用所属进程退出，强停0。最终重新核对两轮38个登记进程身份，匹配身份存活数0，首轮11份核心证据摘要全部匹配。

第二轮构建stdout含两项Vulkan headers提示和一项既有AutoMoc warning，stderr为空。应用stdout为空，stderr361 bytes，含日志开启及Qt字体目录警告。真实状态、原始QtTest、命令、退出码及摘要分列在 `runner-writing-real-related-samples.json`、`runner-writing-contracts.txt`、`runner-app-summary.json`、`runner-build-process-result.json`、`runner-final-process-check.json` 及 `runner-attempt-artifacts.json`。

## 第三轮修正与验证

`chatRequest()` 以布尔值关闭 `enable_thinking`，自建引擎使用 `--reasoning off`。Context7不能提供b12977版本索引，改查其可用文档，并只读获取b12977官方 `common/arg.cpp` 与 `tools/server/README.md` 交叉核对。该版本server默认启用Jinja，`--reasoning off`设置模板enable_thinking=false，与当前请求相符。可用工具没有网页搜索入口，使用上述固定官方文本补足核对。

第三轮仅在专用system末尾补两条短示例，分别为护照续期只匹配候选2、自行车维修对两个其他主题候选返回空数组。末句明确先排除不合格项再排序。两示例没有采用固定中文或英文样本的主题、文字、ID或答案。请求继续为system及user两条消息，实际user JSON、编号映射、temperature/top_p、输出512-token、总提示2560-token和候选裁剪路径保持。额外示例占用提示预算，较大输入可能比原先保留更少候选。

在改动前保存三生产路径的原字节，再保存修后原字节及七路径摘要，记录为 `build/p17d/author-r3-before-*`、`author-r3-after-*`、`author-r3-final-files.json`。四份R1b路径逐项匹配。生产服务SHA-256为 `2e5dca2b94ff3cbc058e5f4286fd9cd9dedb1ef5c87fa663452121cd4dc5f815`。第三轮在独立目录仅执行一次相同构建与两个原 filter。Quick Debug 构建 exit 0、141,896 ms，构建宿主 PID 72840。应用 exit 0、11,686 ms，PID 35816，无超时。QtTest 连同初始化和清理为 4 PASS / 0 FAIL / 0 SKIP、10,454 ms，两个方法均通过。未另跑其他契约。

| 样本 | 请求耗时 | 候选 / 跳过 | 实际返回 | 导航 |
| --- | --- | --- | --- | --- |
| 中文 | 2,415 ms | 2 / 0 | 仅 `related-real-zh-related` | Clipboard、row 2、一次定位信号、弹层关闭 |
| 英文 | 2,424 ms | 2 / 0 | 仅 `related-real-en-related` | Stared、row 1、一次定位信号、弹层关闭 |

取消发生在同调用栈 Start 后关闭的 `source-read-queued` 阶段，关闭即时及排队事件交付后的状态均清空。服务清理时所属 QProcess 已停止，六条合成 `.mpaste` 原字节核对通过。原始样本 JSON 的最终 `stage` 为 `complete`。

运行后二进制为 163,350,466 bytes，SHA-256 为 `98f11feac2e528874dab56089cbd36f21dad7454f1726f4d9fc5b3b9836d8c92`。七冻结文件、五保护路径、11 项定向文件、CMake Cache、固定引擎和模型、runner 与构建后二进制摘要均匹配。前两轮 79 份证据的长度和摘要保持。三轮六份登记共 60 个进程身份最终匹配存活数为 0，runner 与最终核查强停数均为 0。第三轮观测 17 个构建及 5 个应用所属进程全部退出，两次引擎 PID 14428、54740 均退出。短命且未采样到的进程不在此登记范围内。

第三轮构建 stderr 为空，stdout 仍有两条 WrapVulkanHeaders 配置提示及一项既有 AutoMoc warning。应用 stdout 为空，stderr 361 bytes，仅日志开启和 Qt 字体目录提示。汇总为 `build/p17d/attempt-3/runner-final-summary.json`，原始 QtTest、样本、过程退出码、最终进程核查、前两轮保全与 30 项产物摘要分别保存在同目录的 `runner-writing-contracts.txt`、`runner-writing-real-related-samples.json`、`runner-build-process-result.json`、`runner-app-process-result.json`、`runner-final-process-check.json`、`runner-prior-attempt-preservation.json`、`runner-attempt-artifacts.json`。

本轮为 Debug 验证二进制。P15m 的现有 Release 包绑定先前工作树，未包含本轮相关推荐提示修正。

## 隐藏宿主与记录修正

宿主使用 `UseShellExecute=false`、`CreateNoWindow=true`、offscreen、明确 platforms 插件路径、software Quick 及新建独立 profile。构建上限900秒、应用上限420秒。进程归属由 PID、创建时间、可执行文件路径与活父进程关系共同确认，短命后代可能漏采。记录只支持已观测进程的退出结论。

首轮 runner 的两个 `VoidTaskResult` 透出，使 `runner-build-summary.json.process` 成为 `[{}, {}, {实际结果}]`。正确单对象已另存 `runner-build-process-result.json`。后续仅增加 `[void]` 并调整 Run 门禁读取实际单对象，无重构建。修前脚本在收到保存要求时已经修改，随后通过逆向恢复精确改动取回原字节，其 SHA-256 与构建启动记录一致。恢复时序见 `runner-parser-final.json`。初始构建汇总与实际进程结果均保留。

首轮构建 stderr 为空，stdout 有两条 Vulkan headers 缺失配置提示及既有 `MPasteWidget.moc` AutoMoc warning。应用 stdout 为空，stderr 有日志开启信息和 Qt 字体目录警告。首轮断言由原始 QtTest 与样本 JSON 共同记录。

## 审查及验收边界

第三轮真实验证后，两组独立 Verifier 分别核对生产契约/隐私/生命周期及证据/文档，再由干净上下文 Skeptic 复核。三份结论均为规格 PASS、质量 PASS，确认新增及未关闭问题均为 0。审查只读既有代码与证据，记录归档于 `build/p17d/verifier-source.md`、`verifier-evidence.md` 与 `skeptic.md`。两个固定样本仅覆盖本机固定模型的具体输出。更广泛召回、跨主题误选率、所有语言与模型质量保持未验。生成 token 期间取消、真实超时、2560-token 缩减及资源峰值均未新增测量。一次同调用栈 Start 后关闭只用于核对来源读取排队阶段取消。

真实桌面视觉、物理快捷键和 EmEditor 焦点仍按原暂停要求执行。P17c 窄窗焦点/可见性问题已达三轮，源码留在独立交接树，本片不构成该项收敛证据。
