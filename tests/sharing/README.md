# 文件夹共享契约

测试构建通过 `MPaste --test-profile <独立绝对路径> --sharing-contracts` 运行。主 suite 与 peer 两个测试入口均要求隔离 profile、非交互模式、禁用系统剪贴板以及 `QT_QPA_PLATFORM=offscreen`。运行时配置 Qt platforms 插件路径和 `QT_QUICK_BACKEND=software`。

可通过 `MPASTE_SHARING_CONTRACTS_FILTER=linkedProfilesBidirectionalRoundtripAndRestart,linkedConflictsRecoveryAndCancellation` 定向运行 P18b 的两个组。环境变量按逗号分隔函数名，仅作用主 suite，peer 始终执行其 `profileOperation`。未设置过滤变量时运行全部既有和新增契约。

`linkedProfilesBidirectionalRoundtripAndRestart` 启动五个独立隐藏进程。A 发布关联根，B 导入并关联到预分配本地 UUID，编辑完整 MIME 后沿同一版本链发布后继。A 重启后将后继应用到原 UUID，两端随后各重启一次核对账本和已完成版本重放。样本包含 CF_HTML 头尾、自定义二进制 MIME、格式名、中文及空白，接收者最新别名、置顶、时间、来源应用、标题、URL、128×96 图标和 96×128 favicon 均须保留。两类图像通过完整读取检查尺寸与逐像素相等，跨重启继续核对。

`linkedConflictsRecoveryAndCancellation` 使用正常 service/session 入口检查 v1 快照与旧账本迁移、意图落盘而版本目录尚未创建、发布载荷已暂存而清单未提交、包已提交而账本待完成、同内容版本仅推进基线、提交通知内取消、精确 old/new 恢复和第三种内容冲突。通过定点将已完成意图降为 pending 并恢复旧基线来合成崩溃窗口。另覆盖完成重放保留后来编辑或删除、首次局部内容恰等于 incoming 时重复拒绝、错误父版本、分叉、缺失基线、错误版本链、严格 v2 字段、同 ID 清单或载荷篡改，以及发布来源变更和提交前取消重试。同组填充三数组总量至 10000，确认独立导入拒绝且原账本仍能刷新读取。Widgets 路径实例化真实 `MPasteWidget`，经 checked 保存后断言分页视图随持久化通知自动加载来源，并精确核对磁盘原始 MIME。随后点击设置页的 `openFolderSharing` 按钮，经实际信号打开窗口，选择来源看板与未关联条目，再点击发布关联根并核对实际 controller service 的关联和包。另检查四入口及纯文本关联状态。

`independentProfilesRoundtripAndRestart` 通过 `QProcess` 启动三个实际进程。A profile 发布富文本，B profile 导入并查询、经内存发布边界复制，随后 B 使用原 profile 重启读回。A 与 B 的历史、设置及实例标识独立，交换目录仅保存快照。完整 MIME 通过 `LocalSaver::loadMimeSection(..., false, true)` 精确比对，样本包含 CF_HTML 头尾、中文、换行以及含 NUL 的自定义 MIME。常规复制按既有规则清洗 HTML，并保留文本及自定义 MIME。重复导入核对本地 UUID、条目数量与磁盘字节。

`textCopyIdempotencyAndInvalidPackages` 覆盖纯文本的保存、复制和导入，接收者正文编辑后的重复导入保留本地内容。半包缺失 manifest、篡改 payload 及 `../` shareId 被拒绝，历史数量和已导入内容保持一致。同一项还发布、导入一张 2×3 的带透明度 PNG，精确核对 PNG 与自定义 MIME 字节，并在 Windows 普通复制后核对像素。同时检查默认关闭、交换目录与本地历史冲突，以及取消后的空闲状态。

`encodedHtmlLocalReferences` 经正常 `requestPublish` 和 `requestImport` 检查 UTF-16LE/BE BOM HTML 中的 `file:///`、UTF-8 HTML 中的 `file:relative.txt`、数值实体拼写的文件 scheme，以及无 BOM 且显式声明 UTF-16LE charset 的文本引用。导入夹具从正常发布的 manifest 克隆，替换 MIME 后重新计算连续 offset、length、payloadBytes 与 SHA256，精确断言本地文件引用错误。合法 UTF-16LE BOM HTML 包含 meta charset、中文和 Ω，完成正常发布/导入及外部克隆包导入，并精确比对完整原始 MIME。失败行检查目标数量，所有行检查源文件字节与内存剪贴板边界。

`offscreenDialogAndQuickMenuEntry` 检查窗口控件、现有目标看板和默认发布状态。Quick 构建还检查单个受支持条目的分享菜单、多选及文件类型边界，触发后打开共享窗口。菜单打开本身不发布快照。

子进程仅通过 `--sharing-contract-peer` 进入测试路径。父进程通过 `MPASTE_SHARE_PEER_ACTION`、`MPASTE_SHARE_PEER_EXCHANGE`、`MPASTE_SHARE_PEER_SHARE_ID`、`MPASTE_SHARE_PEER_LOCAL_ID`、`MPASTE_SHARE_PEER_SOURCE_ID` 以及 `MPASTE_SHARE_PEER_RESULT` 传参。P18b 的 action 为 `linked-root`、`linked-import-publish`、`linked-apply` 和 `linked-restart`。Windows 子进程使用 `CREATE_NO_WINDOW`，异常退出只清理本轮拥有的进程。意图边界通过 `MPASTE_SHARE_TEST_STOP_AFTER_INTENT=1` 在正常发布入口暂停，故障点仅编译于 `MPASTE_BUILD_TESTS` 且要求 `RuntimeProfile::isTest()`。该作用域保存并恢复原进程环境值。

报告写入所选 profile 的 `artifacts/sharing-contracts.txt`。跨进程合成证据保留在 `artifacts/sharing-profiles-<UUID>/` 和 `artifacts/linked-profiles-<UUID>/`，含 A、B profile、交换目录和各 peer 的 JSON 结果。复制契约在 Windows 使用注入的 `MemoryPublisher`。关联契约检查该边界从未发布系统剪贴板。关联根在意图已落盘且尚无交换目录时的恢复经过正常入口故障点，其余崩溃恢复采用磁盘状态合成。`importLink` 与 `publishUpdate` 的 pending 窗口尚未分别合成，实际构建和执行结果由主会话写入验证报告。真实系统剪贴板、原生文件选择器、文件夹访问权限、多机网络目录和桌面视觉验收继续由独立验收覆盖。
