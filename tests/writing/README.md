# 本地写作与相关条目契约

测试构建支持 `MPaste --test-profile <独立绝对路径> --writing-contracts`。入口在日常宿主初始化前运行，拒绝系统剪贴板、交互桌面及其他 smoke 模式混用。运行时设 `QT_QPA_PLATFORM=offscreen`、Qt platforms 插件路径和 `QT_QUICK_BACKEND=software`。

`configurationAndDisabledEntry` 核对默认关闭、非法配置、禁用时错误、设置窗口结构及 Quick 结果入口。指定 `MPASTE_WRITING_CONTRACT_ENGINE` 与 `MPASTE_WRITING_CONTRACT_MODEL` 后，`realSelectedTextPreviewCopyAndCancellation` 通过真实本地运行时和 Quick 菜单执行中英文合成样本，检查预览、数字与 URL、失败重试、确认复制、取消恢复及来源删除后的拒绝。复制使用内存发布边界，原始历史保存在独立 profile，样本输出写入该 profile 的 `artifacts/writing-real-samples.json`。

没有提供运行资源时，真实模型项显式跳过。运行结果和资源测量见 `docs/verification/p17a-local-writing.md`。

`relatedItemsPrivacyMappingAndCancellation` 使用合成文件及独立 profile，覆盖独立默认关闭的推荐授权、兼容 configure、Quick 菜单的单选纯文本条件、打开后主动 Start、最多 8 条合格候选、最多 3 条本地编号结果和正常跳转。另覆盖相同指纹、来源未知/排除、text/plain 之后的 KDE/Windows 标记、去重标记值、目录异常、空结果、超长来源、非法/重复/非整数/未知编号、读取取消、晚到响应及来源/目标/隐私/配置变化失效。复制入口拒绝推荐输出。

该组通过 `MPASTE_BUILD_TESTS` 下的 `setRelatedInferenceBoundaryForTest` 注入响应，并再次要求 `RuntimeProfile::isTest()`。回调接收生产提示对象和异步完成函数，取消后的函数无法更新新请求。真实 source/candidate 读取、敏感预检、快照复核及严格 JSON 解析全部保留，实际模型启动、chat-template/tokenize 和语义排序均被跳过，合成结果不能证明真实模型质量或 token 性能。

可选 `MPASTE_WRITING_CONTRACTS_FILTER=relatedItemsPrivacyMappingAndCancellation` 将本入口限定到该组，多个函数名用逗号分隔。运行前仍按首段设置离屏平台及明确的 Qt platforms 路径。

`realRelatedItemsQuickNavigationAndCancellation` 在 Windows 与 Quick 测试构建中复用上述引擎和模型环境变量，路径未指定或文件缺失时显式跳过。它通过真实 Quick 菜单打开相关条目弹层并按 Start，调用生产本地 HTTP 推理路径。中英文各使用一个独立合成看板，每板仅有来源、相关项和无关项，来源应用均为 `SyntheticEditor`。中文无关项较新，英文相关项较新，每组要求两条候选、唯一相关稳定 ID，并通过 `showRelatedItem:<id>` 按钮核对实际看板和当前条目身份。

该方法使用暂停采集、`QuietMonitor` 和 `MemoryPublisher`，结果按钮跳转后检查弹层关闭。额外一次 Start 后在同一调用栈关闭弹层，核对关闭信号和即时 pending 清空，取消归因为来源读取排队阶段。退出时隐藏面板、清空并禁用服务，等待服务持有的进程退出。`artifacts/writing-real-related-samples.json` 由 scope guard 保存样本原文、预期 ID、实际状态、阶段、耗时、导航及取消观测，断言失败时同样写出。

定向运行这两项相关契约时使用 `MPASTE_WRITING_CONTRACTS_FILTER=relatedItemsPrivacyMappingAndCancellation,realRelatedItemsQuickNavigationAndCancellation`。P17d 的实际运行结果与边界见 `docs/verification/p17d-real-related-navigation.md`。
