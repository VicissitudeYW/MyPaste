# 文件夹快照共享契约

测试构建通过 `MPaste --test-profile <独立绝对路径> --sharing-contracts` 运行。两个测试入口均要求隔离 profile、非交互模式、禁用系统剪贴板以及 `QT_QPA_PLATFORM=offscreen`。运行时配置 Qt platforms 插件路径和 `QT_QUICK_BACKEND=software`。

`independentProfilesRoundtripAndRestart` 通过 `QProcess` 启动三个实际进程。A profile 发布富文本，B profile 导入并查询、经内存发布边界复制，随后 B 使用原 profile 重启读回。A 与 B 的历史、设置及实例标识独立，交换目录仅保存快照。完整 MIME 通过 `LocalSaver::loadMimeSection(..., false, true)` 精确比对，样本包含 CF_HTML 头尾、中文、换行以及含 NUL 的自定义 MIME。常规复制按既有规则清洗 HTML，并保留文本及自定义 MIME。重复导入核对本地 UUID、条目数量与磁盘字节。

`textCopyIdempotencyAndInvalidPackages` 覆盖纯文本的保存、复制和导入，接收者正文编辑后的重复导入保留本地内容。半包缺失 manifest、篡改 payload 及 `../` shareId 被拒绝，历史数量和已导入内容保持一致。同一项还发布、导入一张 2×3 的带透明度 PNG，精确核对 PNG 与自定义 MIME 字节，并在 Windows 普通复制后核对像素。同时检查默认关闭、交换目录与本地历史冲突，以及取消后的空闲状态。

`encodedHtmlLocalReferences` 经正常 `requestPublish` 和 `requestImport` 检查 UTF-16LE/BE BOM HTML 中的 `file:///`、UTF-8 HTML 中的 `file:relative.txt`、数值实体拼写的文件 scheme，以及无 BOM 且显式声明 UTF-16LE charset 的文本引用。导入夹具从正常发布的 manifest 克隆，替换 MIME 后重新计算连续 offset、length、payloadBytes 与 SHA256，精确断言本地文件引用错误。合法 UTF-16LE BOM HTML 包含 meta charset、中文和 Ω，完成正常发布/导入及外部克隆包导入，并精确比对完整原始 MIME。失败行检查目标数量，所有行检查源文件字节与内存剪贴板边界。

`offscreenDialogAndQuickMenuEntry` 检查窗口控件、现有目标看板和默认发布状态。Quick 构建还检查单个受支持条目的分享菜单、多选及文件类型边界，触发后打开共享窗口。菜单打开本身不发布快照。

子进程仅通过 `--sharing-contract-peer` 进入测试路径。父进程通过 `MPASTE_SHARE_PEER_ACTION`、`MPASTE_SHARE_PEER_EXCHANGE`、`MPASTE_SHARE_PEER_SHARE_ID`、`MPASTE_SHARE_PEER_LOCAL_ID`、`MPASTE_SHARE_PEER_SOURCE_ID` 以及 `MPASTE_SHARE_PEER_RESULT` 传参。Windows 子进程使用 `CREATE_NO_WINDOW`，异常退出只清理本轮拥有的进程。没有修改进程级环境变量。

报告写入所选 profile 的 `artifacts/sharing-contracts.txt`。跨进程合成证据保留在 `artifacts/sharing-profiles-<UUID>/`，含 A、B profile、交换目录和各 peer 的 JSON 结果。复制契约在 Windows 使用注入的 `MemoryPublisher`。这些契约未覆盖真实系统剪贴板、原生文件选择器、文件夹访问权限、多机网络目录和桌面视觉验收。
