# P14l 纯展示更新避免重建全量选择快照

2026-12-06 在 `D:/Projects/Cpp/MyPaste` 实施，基线 `a650d4a`。用户已批准持续完成当前切片。当前外部客户端没有可调用的 update_plan 路由，根目录专属 CSV 维护唯一 IN_PROGRESS。

## 范围与实现

原 Main.qml 对每次 dataChanged 都调度安全选择快照，单次快照遍历全部展示行。Quick adapter 原先还会把源模型的角色列表统一转换为空列表。

QuickPanelHost 新增只读 selectionChangeNeedsPrune。只有角色列表明确非空，且每一项均属于 ImageUrlRole、IconUrlRole、FaviconUrlRole、PreviewStateRole 时返回 false。Main.qml 仅在此条件下跳过 scheduleSelectionPrune，角色枚举数字全部留在 C++。旧合成调用者缺少该方法时仍走原修剪。

ClipboardQuickModel 仅把底层精确单个 PreviewStateRole 映射为公开预览状态和三种图像 URL。此路径仍调用 refreshImages，因此通知包含可能刷新的全部图像角色。空、未知、混合角色和带通用 ItemRole 的 updateItem 均继续发出空角色列表，保持全角色更新语义。插入、删除、移动、reset、layout 连接保持原修剪路径。

Context7 索引 `/websites/doc_qt_io_qt-6` 和 Qt 官方 QAbstractItemModel 文档均确认空 roles 代表全部角色变化。客户端没有独立网页搜索入口，网页复核使用官方页面直读，HTTP 200、时间和摘录保存在 `build/p14l/official-web-crosscheck.json`。在线默认文档用于语义交叉核对，运行结论绑定本机 Qt 6.11.2。

## 真实红绿验证

新增 quickPresentationChangesAvoidSelectionSnapshots 共 50 个数据行。本板和全局搜索各 25 行，真实使用 ClipboardBoardSession、QuickPanelHost、展示代理、ClipboardQuickModel 与 Main.qml。QML 合成宿主仅包装并计数真实 selectionEntries 的调用与返回行数，角色判定转发实际 C++ 宿主。全局数据含两个来源的同 ID 独立条目。

修复前为 39 PASS / 13 FAIL / 0 SKIP，15898 ms，PID 67544 exit13。其中 12 个展示数据行按预期失败，直接展示角色的真实快照调用为一次，源预览状态被抹为空列表。37 个保守回退行通过。另一个失败来自夹具把全局 concat 移动后的绝对行号写成 0，实际行号为 1。夹具已改为按最新快照的完整来源身份计算预期，原记录及修复前生产源/测试快照保留于 `build/p14l/red/`。

首次绿色为 52 PASS / 0 FAIL / 0 SKIP，17202 ms，PID 56224 exit0。该轮包装夹具在销毁时先删除 panel，导致 QML 根解绑警告触发 QtTest 日志上限，且缺少 motionDuration 字段。随后仅修正新夹具的根对象销毁顺序并补 motionDuration 为 0。原绿结果和对应测试源保存在 `build/p14l/green-first/`。最终夹具与首红的差异含上述行号预期、计数日志及生命周期修正，未声称整份夹具逐字相同。

最终绿色为 52 PASS / 0 FAIL / 0 SKIP，21099 ms，PID 42308 exit0。50 行实际计数日志完整，QtTest 的 QWARN 为零。最终 green/stderr.txt 和 adjacent/stderr.txt 各保留一条启动期 QFontDatabase 提示，内容为工具链 Qt 的 lib/fonts 目录不存在，该提示位于 QtTest 日志之外。12 个展示行的 snapshotReadCount、snapshotRowCount 和调度状态变化均为零，通知继续交付，选中集、anchor、lead 与 current 保持一致。其余 38 行都观察到正常调度和真实快照调用。正常 setPreviewState 验证角色映射，源缩略图 updateItem 的 ItemRole、源空/未知/混合通知继续公开空角色，身份/类型退出、删除、reset 和移动均检查实际选择修剪结果。

## 构建与相邻回归

所有构建使用 `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build/p14l/app`。首次全新 Quick Debug 为 443855 ms，第二次为 317972 ms，最终夹具增量构建为 362783 ms，三次均 exit0。日志保留于 build-red、build-green-first 和 build。原有 WrapVulkanHeaders、MPasteWidget AutoMoc、窄化转换和 QDateTime 弃用提示保留在各轮 stdout/stderr，未计作通过的运行时功能证据。

最终同一二进制运行 P05f 的范围及键盘组、P05h 空结果恢复组、P06f 的 18 行延后定位组，连同初始化清理为 23 PASS / 0 FAIL / 0 SKIP，9970 ms，PID 19208 exit0。完整方法名、独立合成 profile、命令行及运行参数见 `build/p14l/adjacent/run.json`。 本次相邻回归另有 70 条 QWARN，全部归属于 quickSelectionRangesFollowStableDisplayedIdentities。两条 undefined-to-int 对应旧合成 probe 缺少 motionDuration，67 条是 null 宿主属性/方法/转换警告，另有一条 engine 销毁时对象仍在创建的提示。该旧夹具本片未改，原始警告完整保留，此处仅报告本轮类别，不声称每一条均已有历史同样记录。

应用测试均使用 Hidden、offscreen 平台、software 后端、显式平台插件目录和 QML_DISABLE_DISK_CACHE=1。独立 --test-profile 关闭真实系统剪贴板和桌面整合。运行器有超时和 finally 清理，只处理本片启动的进程，实际脚本原字节归档于 `build/p14l/run.ps1`。最终二进制 SHA256 为 `A11B74255C18FB28BA211A9382B44FB81F6AC5A7E22F6E9021AC61BAACC06CBF`，最终业务源与测试摘要、各轮统计和保护核对见 `build/p14l/validation.json`。

## 保护与验收边界

片前冻结 qml.qrc、P17c CSV、两篇 P07a 文档、tools/__pycache__ 中已有文件，以及 P03h/P04p 的业务组件、独立夹具和报告。三个 README 仅末尾追加 P14l，原文逐字前缀核对通过。MEMORY 仅插入 P14l 的当前记录与收尾 L1。保护摘要与原文副本在 `build/p14l/`。构建使用当前受保护的 qml.qrc 工作树版本。

本片证明通知分流与选择正确性，未测量一万条历史的滚动帧率、耗时或资源收益。URL 行通过真实展示代理发出合成角色通知，源预览状态与元数据/结构变化使用真实模型入口。未使用真实磁盘缩略图下载、网络 favicon、大图异步加载、原生剪贴板或真实桌面交互作为本片验收。PreviewStateRole 白名单和精确单角色源映射属于本片保守分流选择，其他可展示字段继续修剪。

## 独立审查

完成真实运行验证后，两组干净上下文只读 Verifier 分别核对 C++/Qt/QML 语义和测试证据/保护范围，再由干净上下文 Skeptic 结合完整业务路径复核。三份审查均为规格 PASS、质量 PASS，确认新增业务缺陷及未关闭阻断项均为零。证据组指出初稿遗漏相邻警告并把两条 undefined-to-int 过宽归入解绑，报告已补齐 2/67/1 分类并保留历史归因边界。Skeptic 补充发现 QtTest 以外的两次启动字体提示，已在最终绿色段披露。审查结论归档在 `build/p14l/review-semantics.json`、`review-evidence.json` 和 `review-skeptic.json`。

独立审查核对现有运行记录与源码，没有另行重跑构建或测试。收尾再次核对五份已验证源/测试与同一二进制摘要、12 个冻结路径、三个 README 原始字节前缀和七个所属 PID，结果均符合冻结状态。MEMORY 仅新增本片完成记录与 L1，提交范围限定本片十个路径。
