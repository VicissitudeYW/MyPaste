# P17a 选中纯文本的本地润色

2026-12-05，Windows 11、Qt 6.11.2、MinGW 13.1.0。该切片实现 Quick 纯文本卡片的主动润色、结果预览和确认复制。默认关闭，用户通过 Quick 托盘、结果页设置按钮或 Widgets 隐私页选择本地 llama-server 和 GGUF 模型后启用。

## 实现边界

`ClipboardApplication` 持有 `LocalWritingService`，退出时先释放服务再销毁发布器、监控器和看板。每次只读取选中条目的保存正文，背景读取沿用板服务，来源绑定 application 映射、session/service、稳定条目 ID、轻索引与有界文件快照。发送、返回及复制前复核来源，来源编辑、删除、切板、关闭弹层或隐藏面板使旧结果失效。

服务按需直接启动独立进程。Windows 使用 `CREATE_NO_WINDOW`，引擎固定绑定 `127.0.0.1`，HTTP 禁用代理和重定向。私有临时 key 文件在写入前设置当前用户 protected DACL，命令行只携带文件路径。每次 HTTP 前核对监听 PID 等于自启进程，随后附带 Bearer key。取消和超时只终止自有引擎，下次请求重新启动。

正文上限 24 KiB UTF-8，完整 chat template 通过 `/apply-template` 和 `/tokenize` 测得不超过 2560 tokens，超限直接显示错误。上下文 4096、并行 1、CPU 线程 6、输出最多 512 tokens。模型启动有独立 45 秒预算，正文读取、模板应用、分词和生成共用 60 秒预算，启动前保留读取消耗后的余量。HTTP 响应最多 1 MiB。固定提示要求保留语言、意义、事实、数字、金额、日期、专名、URL 和段落。模型思考模式关闭。生成达到输出上限时，预览显示完整性提示并允许用户明确复制。

结果以纯文本显示。复制通过既有 `requestClipboard` 的 target 0 路径，确认后保留预览，失败可重试。产品设置只保存开关及本地文件路径，运行资源由用户提供。

## 固定运行资源

本轮隔离验证选择 llama.cpp `b12977` Windows CUDA 13.5 x64 与官方 `Qwen/Qwen3-4B-GGUF` 的 `Qwen3-4B-Q4_K_M.gguf`。资源放在忽略目录 `build/p17-runtime/`，独立于日常运行包和配置。

模型固定 revision 为 `bc640142c66e1fdd12af0bd68f40445458f3869b`，完整文件为 2,497,280,256 字节。以下三个完整文件均已与官方 SHA-256 核对一致。

| 文件 | SHA-256 |
| --- | --- |
| `llama-b12977-bin-win-cuda-13.5-x64.zip` | `9498ee96fc0f1864422d0d9cc82edb0d5e604e3dc1b4dc80560d356a5d623a6e` |
| `cudart-llama-bin-win-cuda-13.5-x64.zip` | `c2bf4cc202bfbaaa7a0b75f5082457c3811326947bb216059b72839d844e9cba` |
| `Qwen3-4B-Q4_K_M.gguf` | `7485fe6f11af29433bc51cab58009521f205840f5b4ae3a32fa7f92e8534fdf5` |

引擎固定源码 commit 为 `1579b02545274244eb159d204218d8dfab37baf0`。引擎采用 MIT 许可，模型采用 Apache-2.0，CUDA DLL 适用 NVIDIA CUDA EULA。详细下载、许可、静态信息和官方来源存档位于 `build/p17-runtime-prepared.md` 与 `build/p17-runtime/metadata/`。Context7 提供通用及 v1.1.0 文档，本轮再以官方固定版本源码和网页检索核对 b12977 的接口差异。模型 GGUF 的 `general.name` 实际写作 `Qwen3 4B Instruct Awq`，身份按固定官方仓库、revision、文件名和完整 LFS 摘要记录。[引擎发布](https://github.com/ggml-org/llama.cpp/releases/tag/b12977) · [模型固定文件](https://huggingface.co/Qwen/Qwen3-4B-GGUF/blob/bc640142c66e1fdd12af0bd68f40445458f3869b/Qwen3-4B-Q4_K_M.gguf) · [CUDA 许可](https://docs.nvidia.com/cuda/eula/index.html)

## 验证

构建入口为 `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`。定向入口为 `MPaste --test-profile <独立绝对路径> --writing-contracts`，设置 `QT_QPA_PLATFORM=offscreen`、明确 platforms 插件路径和 `QT_QUICK_BACKEND=software`。真实模型通过测试专用环境变量指定引擎与模型，合成复制载荷由内存发布器读回。

最终构建成功，日志为 `build/p17a-build-deadline-fix.txt`。首次未指定真实资源的配置运行结果为 3 passed、0 failed、1 skipped。首轮真实模型契约为 4 passed、0 failed、0 skipped，14,584 ms。独立审查发现非启动阶段的 60 秒预算被重置，修复为保留读取消耗后的余量后，最终复跑结果为 **4 passed、0 failed、0 skipped，12,729 ms**，进程 exit code 为 0。

真实运行 profile 为 `build/p17a-real-profile-c925baf9a632497dbd685df64a83ac21/`，原始结果位于其 `artifacts/writing-contracts.txt` 和 `artifacts/writing-real-samples.json`。本轮完成以下定向检查。

- 默认关闭、非法配置拒绝、禁用错误、共享设置窗口结构与 Quick API 可达。
- 打开真实 QML 菜单，核对仅纯文本单选可见，通过菜单信号进入结果弹层，再通过弹层按钮复制。使用内存发布器确认载荷，发布失败后可重试，成功后保留预览及反馈，原 `.mpaste` 字节保持一致。
- 中英文真实推理、热请求重试、切板取消、模型就绪后准备请求时隐藏取消、随后真实请求恢复。该取消点在 `/apply-template` 前设置，未单独证明生成 token 期间的取消。
- 来源删除后拒绝复制，超过 24 KiB 的输入显式拒绝，关闭后清空状态。

继承的发布路径日志包含通用字符串 `setClipboard wrote system clipboard`，本契约实际注入 `MemoryPublisher` 并核对其纯文本载荷，未使用系统发布后端。末尾观察到 `QProcess: Destroyed while process ... is still running`，发生在异步 kill 后立即离开测试作用域的析构路径。运行正常退出，测试清理后检查无本轮 MPaste、llama-server 或 bridge 进程。该退出提示保留在原始日志中。

| 样本 | 实际结果 | 菜单请求至完成 |
| --- | --- | --- |
| 中文 | 将“预算是1280元”改为“预算为1280元”，保留 `2026年12月5日`、`3`、`1280`、周五及 `https://example.com/report` | 2,961 ms |
| 英文 | 将 `We has finished` 改为 `We have finished`，`The budget are` 改为 `The budget is`，保留日期、数量、金额、URL 和 Friday | 3,063 ms |
| 英文热重试 | 保持相同语义和上述修正 | 483 ms |

两条样本都保留原语言，输出未含 `<think>`。每个弹层关闭会释放模型，因此前两次是冷启动路径，热重试在同一弹层内执行。少量样本仅说明本轮具体输出质量。

资源测量在 RTX 5060 8151 MiB、驱动 621.24、i5-14490F、31.85 GiB RAM 上进行。测试器约每 0.5–0.8 秒采样自启引擎和应用工作集，同时读取 `nvidia-smi` 全卡显存。记录 18 个样本，完整数据为 `build/p17a-real-resources.csv` 和 `build/p17a-real-summary.json`。

| 项目 | 观测值 |
| --- | --- |
| 引擎最大工作集及系统报告峰值 | 3,058,040,832 bytes，约 2.85 GiB |
| 应用最大工作集 | 63,483,904 bytes，约 60.54 MiB |
| 测试前全卡显存 | 2,692 MiB |
| 全卡显存最大增量 | 3,157 MiB，约 3.08 GiB |
| 整个测试器用时 | 13,354 ms |

本次观测在 8 GiB RAM 和 5.5 GiB 增量显存目标内。全卡差值可能包含同机其他程序的波动，采样也可能错过短峰值。服务实际传入 `--fit on --fit-target 2560`、`--n-gpu-layers auto`，固定推理温度 0.2 和 top-p 0.9，完整参数以 `LocalWritingService.cpp` 为准。

传输/进程/隐私、来源/异步状态、UI/契约/配置三个星驰 Verifier 的独立静态审查均通过，实质发现为 0。报告位于 `build/p17a-verifier-transport.md`、`build/p17a-verifier-source.md` 与 `build/p17a-verifier-ui.md`。干净上下文 Skeptic 首轮发现读取与推理重复分配完整预算，修复后定向复审的规格与质量结论均为 PASS，当前阻断发现为 0，见 `build/p17a-skeptic.md`。接近 60 秒的耗尽边界本轮按源码核对，未做长时动态注入。

## 尚待验收

本轮采用少量中英文合成样本，日常长文本与更广泛语言质量仍需后续反馈。模型可能改变原意、遗漏内容或受正文中的指令影响，预览与用户确认继续保留。

第三方模型/引擎兼容、Linux `/proc` 监听归属分支、原生文件选择器及从置顶 Quick 窗口打开设置时的窗口层级未做桌面验收。其他平台目前因无法确认监听归属而显示失败。模型或引擎路径在验证后被外部替换、正文被外部以相同文件大小和修改时间替换，仍有通常文件竞态。跨用户 key 读取拒绝、端口抢占、恶意超大响应、2560-token 边界和真实超时未单独注入运行，相关拒绝路径以源码审查为证据。运行时中文显示与紧凑尺寸视觉效果仍待桌面验收。

P17 的相关历史推荐、屏幕上下文和完整智能能力继续保持未完成。日常服务设置和运行包尚未启用或替换。

P17d 后续新增 `realRelatedItemsQuickNavigationAndCancellation`，沿相同运行资源、独立 profile 和 Quick 菜单启动真实相关推荐请求。该方法只核对两个中英文合成看板的候选映射、实际结果导航和一次来源读取排队阶段取消。P17d 的实际运行结果与边界见该报告。[P17d 真实相关条目与导航](p17d-real-related-navigation.md)
