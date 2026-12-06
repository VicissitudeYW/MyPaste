# P17b 本地相关条目

2026-12-05。Quick 提供选中纯文本后主动查找当前看板相关条目的入口，Debug 构建、定向离屏契约、三组星驰规则审查及独立 Skeptic 复核均已通过。

## 范围与实现选择

Quick 选中单个纯文本条目后，显式打开相关条目窗口并按开始。相关条目功能独立默认关闭，复用本地润色已配置的引擎及 GGUF 文件。润色与相关查找使用同一服务和互斥请求生命周期。

本片选择当前看板最近至多 8 条合格且不同内容的已保存纯文本作为候选，所选来源最多 2048 UTF-8 bytes，每条候选摘要最多 512 UTF-8 bytes，至多返回 3 项。数量和范围是本次实现决定。模型返回候选编号的 JSON 数组，本地服务将编号映射为已核验条目的稳定 ID。空数组表示本轮没有相关结果。

未知来源、排除应用、来源自身、同内容指纹和未完成保存的条目跳过。旧 v4–v6 条目缺少来源字段，覆盖率因此降低。历史入库时已经丢失的敏感标记无法恢复，本片仅检查仍可检验的标记和当前隐私设置。

## 实际验证

执行 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build` 成功，日志为 `build/p17b-p18b-retry-build.txt`。环境为 Qt 6.11.2、MinGW GCC 13.1.0。`git diff --check` 通过。

使用独立合成 profile、明确 offscreen 插件路径和隐藏进程，执行唯一新增的 `relatedItemsPrivacyMappingAndCancellation`。结果 3 passed、0 failed、0 skipped，含初始化及清理，用时 5209 ms，退出码 0，无超时。证据为 `build/p17b-retry-20261205-185506-501727/run-result.json` 和 `artifacts/writing-contracts.txt`。运行后未发现 MPaste 进程。

该组沿实际 Quick 菜单、Start、结果按钮和导航检查正常入口，并覆盖独立授权、8 条候选与 512 字节上限、未知及排除来源、后置敏感标记和 dedup 值、有界目录拒绝、空数组、未知/重复/非整数编号、取消与晚到响应、来源/目标及设置变更。首次执行因 QObject 查找未覆盖动态 Repeater 视觉节点失败，现沿已有 Quick 契约的视觉树遍历查找实际按钮，并保留点击和弹层关闭断言。

契约仅在测试编译和独立测试 profile 双门槛下，注入推理响应，保留真实来源读取、候选筛选、快照核验及结果解析。注入路径跳过真实模型启动、模板和 token 测量。合成响应无法证明真实语义质量和推理性能。

本片新增 37 条简体中文译文，六个上下文均完成源文案、非空译文、占位符和唯一性核对。原有 466 条消息及位置、状态保留。Qt `lrelease` 编译成功，输出在 `build/p17b-translation.qm`，日志为 `build/p17b-lrelease.txt`。

## 审查与验收边界

隐私与有界读取、请求生命周期、界面接线三组星驰 Verifier 及独立 Skeptic 均为 Spec PASS、Quality PASS，未确认新增缺陷。Skeptic 在审查开始及结束时复核全部 29 个冻结源码与目录文档的 SHA-256，均一致。四份报告位于 `build/p17b-{privacy,lifecycle,ui,skeptic}-review.md`。

单请求沿用 60 秒预算，模型启动另限 45 秒，真实模板/tokenize 仍按 2560 tokens 上限整项缩减候选。这些真实引擎分支尚未由本片合成响应契约执行。配置写入失败时保留内存旧值并尽力回退磁盘值，QSettings 多键回退非原子，未注入保存失败。

当前片不包含屏幕上下文，P17 父项继续开放。真实语义排序、候选范围的召回率、真实模型预算及缩减、真实超时与推理性能、原生设置窗口层级及桌面视觉仍待验收。

P17d 后续新增 Windows 与 Quick 显式 opt-in 方法 `realRelatedItemsQuickNavigationAndCancellation`，沿实际菜单打开、Start、本地 HTTP、结果按钮和稳定 ID 导航执行。它复用现存引擎与 GGUF，使用两个各含来源、相关项和无关项的中英文合成看板，交叉设置候选新旧顺序，并以 scope guard 保留 `writing-real-related-samples.json` 的实际状态与取消阶段。P17d 的实际运行结果与边界见该报告。[P17d 真实相关条目与导航](p17d-real-related-navigation.md)
