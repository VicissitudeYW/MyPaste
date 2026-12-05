<!-- input: Isolated sharing entry points, synthetic MIME and Windows signing/recipient identities.
     output: Sharing contract scope, bounded public cards, protected-key faults and recorded runtime verification.
     update: Keep contract function names and owning verification reports in sync. -->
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

P18c 新增两组 Windows CNG 认证契约，可用 `MPASTE_SHARING_CONTRACTS_FILTER=authenticatedProfilesRoundtripAndRestart,authenticatedTamperTrustRevocationAndPending` 定向选择。每份认证包均通过正常身份创建、实际 P-256 密钥、签名和验证入口。其他平台跳过两组身份契约。

`authenticatedProfilesRoundtripAndRestart` 用独立隐藏 A/B profile 先生成各自持久化身份，检查不同完整指纹并在正常配对接口先拒绝错误指纹，再接受人工提供的正确指纹。同组隐藏对话框定向核对公开身份单行输入的 2048 字符上限、`setText` 与 `insert` 超限截断，以及真实生成的公开身份逐字保留。A 发布签名独立快照与关联根，B 导入完整原始 MIME、保留最新本地元信息后签署后继，A 应用到原 UUID。A/B 各自重启，继续核对稳定本地 ID、实际签名者、完整 MIME、图标和最新元信息，重放保留已保存磁盘字节。

`authenticatedTamperTrustRevocationAndPending` 覆盖未知信任、空指纹、相同 UUID 换公钥、修改载荷和声明后重算 SHA-256、错误公钥、畸形签名及认证关联的未签名后继。`MPASTE_SHARE_TEST_HOLD_RESULT=1` 仅在测试构建且非交互隔离 profile 中，将正常 worker 的真实准备结果停在 GUI 接受前，并写出 `artifacts/share-result-held` 标记。撤销信任触发请求代次变化和取消，契约随后核对尚无内容、原 pending 目标 UUID 仍在、撤销状态拒绝重试，显式同钥重配后恢复到原 UUID。另核对已完成关联与独立导入在撤销后均拒绝重放，原有副本字节仍保留。

同组以 `auth-pending-start` 写入正常签名根发布意图后结束 peer 进程，`auth-pending-recover` 使用原 profile 在新进程恢复，逐字节比较完整原 envelope，包含原版本 UUID 和原签名。其他身份 peer action 为 `auth-identity`、`auth-root`、`auth-import-publish`、`auth-apply`、`auth-restart`。配对额外参数为 `MPASTE_SHARE_PEER_PUBLIC_IDENTITY` 和 `MPASTE_SHARE_PEER_FINGERPRINT`，JSON 结果只含公开身份、指纹、签名清单和合成条目 ID。私钥留在对应隔离 profile 的 DPAPI 状态内。

保护存储负例使用私钥状态单独缺失、状态路径变为目录、受保护记录损坏三个条件，核对身份创建或配对拒绝且无 `identityChanged`。这些源码未注入 QSaveFile 实际 commit 失败，也未单独合成认证 `publishUpdate` 的 pending 重启。两组复用 offscreen、CREATE_NO_WINDOW 和内存发布边界。

2026-12-05 主任务在首轮修复前完成 Debug 构建与 lrelease。两个认证组及两个既有关联组均通过，QtTest 合计 6 passed、0 failed、0 skipped，包含 init/cleanup，用时 6518 ms。证据位于 `build/p18c-build.txt`、`build/p18c-lrelease.txt` 和 `build/p18c-contract-20261205-193053-515523/`。独立审查确认原生错误覆盖与公开身份输入上限两项 P2，首轮修复已补入源码，新增输入断言及修复后的运行结果待主任务复验。非 Windows 运行与真实桌面验收待独立执行。

P18d1 增加两个 Windows 接收身份契约组，通过 `MPASTE_SHARING_CONTRACTS_FILTER=recipientIdentityPairingAndRestart,recipientIdentityRejectsDamageAndPreservesCompatibility` 定向选择。实现代理仅做静态检查，实际构建、lrelease 与契约执行由主任务记录。

`recipientIdentityPairingAndRestart` 通过独立隐藏 A/B profile 检查显式创建的不同签名绑定和接收指纹。A 从无签名身份状态经真实共享对话框的创建按钮生成身份，B 在既有签名身份上创建接收密钥。两端经实际对话框输入并配对，错误完整指纹拒绝，相同卡片与备注重复配对保留记录字节。重启比较公开卡片与目录，同 UUID 的替换密钥同时对已知远端和本机身份拒绝，显式移除远端目录项后才接受替换卡。

`recipientIdentityRejectsDamageAndPreservesCompatibility` 先用无签名身份的损坏 profile 检查创建失败及 UUID 和签名文件保持原值，再用正常 service 创建本机身份并保留既有发布者信任，检查规范卡片、原生无效曲线点、有效签名但本机接收公钥失配、签名或绑定篡改、未知算法、版本溢出、畸形 Base64、重复 JSON 字段、尾随字节、输入超限、备注与指纹错误。卡片控件的 `setText` 和 `insert` 均检查 2048 字符截断。同组持有共用 `state.lock` 检查拒绝，并在合成 profile 内注入接收记录或标记缺失、目录路径、受保护记录损坏、标记失配和重新 DPAPI 保护的错误私钥标量，确认读取和显式创建失败且无接收身份成功信号。检查原 `state.dat`、`public.json` 和发布者信任字节，随后经既有序列化、stage、commit、read 检查 v1、v2 和签名 v3 的 MIME 与格式解释。

新增 peer action 为 `recipient-damaged-new-signing`、`recipient-create-new-signing`、`recipient-create`、`recipient-pair`、`recipient-reject-replacement`、`recipient-remove` 与 `recipient-restart`，复用已有 `--sharing-contract-peer` 和公开身份/指纹参数。结果 JSON 仅包含公开身份、公开接收卡和公开目录，合成证据位于 `artifacts/recipient-profiles-<UUID>/` 与 `artifacts/recipient-boundaries-<UUID>/`。所有进程复用 offscreen、CREATE_NO_WINDOW 和空内存发布边界。实际 QSaveFile commit 失败、非 Windows 执行、真实桌面视觉和人工跨设备指纹核对待独立验证。两个接收文件同时丢失的历史无法从剩余状态识别。
