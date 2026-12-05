<!--
input: 依赖 utils 目录的实际结构、工具职责与近期实现变化。
output: 提供 utils 目录说明，记录 checked 删除与过期清理、共享日历保留、签名与接收密钥保护及本地服务职责。
pos: 工具层目录说明文档。
update: 修改本目录文件时，同步更新本 README。
-->

# utils

P12d 的普通删除包装复用 P12c 的路径归属、原生不存在判定和主文件先于 OCR 侧车删除原语，并遵循相同保存与待应用读取门禁。`deleteItemByPath`、`deleteItemByPathQuiet` 和 `deletePendingItemByPath` 返回实际成功，`removeItemFile` 保留 void 兼容包装。仅成功删除已索引条目时提交索引、pending、计数及内部写入代次，重复或暂缓命令返回 false。quiet 由调用者维护模型并且不发持久化通知，其他包装在成功后各发一次持久化通知。侧车单独失败保留成功的主文件删除结果，并输出计数诊断。

P12c 的 `ClipboardBoardService::trimExpiredItemsChecked` 返回实际删除、失败、暂缓及侧车清理失败的路径。自动过期清理先校验本服务的已知条目路径，以原生文件检查区分确认缺失和检查失败，主 `.mpaste` 删除成功或确认缺失后才处理 OCR 侧车。主文件失败保留索引、pending、计数及内部写入代次，侧车清理失败则完成已删除主文件的逻辑移除并单独报告。旧 `trimExpiredItems` 接口返回实际删除路径。

`filteredItemIndex(name, type, keyword, matchedNames)` 按稳定名称返回当前筛选结果中的零基位置，缺失或不匹配时返回 -1。它与 `filteredItemCount`、`loadFilteredIndexedSlice` 复用同一匹配规则，线性遍历现有完整轻索引，不读取磁盘或物化 MIME。Widgets 在部分过期清理成功后用此坐标定位仍存在的选中项页面。

初始扫描的门禁从 worker 派发持续到整个 GUI 回调结束，raw 读取还覆盖排队回调、未解析缓冲及同步装载信号重入。保存队列或 in-flight 保存中的候选暂缓到下一次正常采集清理机会。仅成功批次更新一次计数和持久化通知，pending 数量变化时通知一次。测试构建的 `waitForHistoryReadWorkersForTest` 同时要求隔离测试 profile 和 offscreen，在 5 秒总预算内仅等待 worker 计算，保留尚未应用的 GUI 回调供契约检查。普通显式删除与取消收藏的删除失败一致性见上述 P12d 实施说明。

`LocalMcpCredentialStore.h/.cpp` 提供应用与独立 bridge 共用的凭据路径、IPC 名和原子存储。日常记录位于 GenericConfigLocation/MyPaste/mcp，隔离记录位于 profile/mcp，均独立于历史同步目录。Windows 使用当前用户 DPAPI 与私有可继承 DACL，两个目标链接 crypt32、advapi32。其他平台使用当前用户所有权及 0700/0600 权限。损坏、保护失败或超过 1 MiB 的记录返回错误。

P02 将首次剪贴板快照纳入共享 application 的单次启动生命周期；`ClipboardMonitor::primeCurrentClipboard` 与既有连接/断开方法一样可替换。默认平台采集、敏感过滤和 RuntimeProfile 系统许可检查不变，隔离回归以独占 monitor 替身提供合成初始内容。

Paste Stack 的连续收集使用 `clipboardCopyCaptured`。监控器在隐私、自粘贴回流与重复采集检查通过后，为实时复制发送此信号。Qt 启动时的剪贴板快照走历史初始化。

P13 通过 `setCapturePaused` 控制本次运行的采集状态。暂停会停止稳定等待、取消图片下载、作废已经排队的 MIME 补全和重入重试，并阻断采集活动与条目信号。首次暂停后，本次启动的延迟 prime 永久作废。恢复不会采集当前剪贴板，Windows 只接受恢复时序列号之后的新复制。GNOME Wayland 同时向扩展递增快照代次，暂停/恢复会取消扩展的延迟读取和 MIME 回调，Qt 桥接与 Monitor 两侧只接收当前代次。发布控制器的临时监听重连不会改变暂停状态，历史条目仍可发布。

P13c 通过 `WindowCaptureExclusion` 监听 Qt 顶层窗口的显示与原生 surface 创建事件，并依据 `privacy/excludeFromCapture` 设置 Windows display affinity；偏好默认关闭，修改后同步更新现有窗口。该系统能力只适用于受支持的捕获路径，不能作为安全边界；Linux 暂无通用捕获排除实现。

P01e手动入口扩展 `RuntimeProfile`：只有Windows测试构建能接受 `--test-interactive`，同时要求绝对profile路径及 `--test-system-clipboard`，并拒绝与fixture/纯准备混用。`desktopIntegrationEnabled()`仅普通运行或显式手工模式为true；独立INI/history/logs/IPC、路径防逃逸、禁外部同步等隔离不变。

P01e使 `WindowsPasteSession::start(Target, mode)` 接受发布等待之前捕获的完整身份，避免在发布完成后重新接受重用的HWND。P09a 的批次发送可在最后一步校验剪贴板，并要求续项时原目标保持前台。既有 `start(window, mode)` 仍供单次契约和平台入口使用。

P01d 保持 `ClipboardMonitor` 的采集/隐私实现不变，将既有connect/disconnect及self-paste guard三个方法作为可替换的生命周期边界，用于默认fixture验证控制器在发布拒绝时立即恢复监听、清掉本次失败guard。真实失败清理复用 `setSelfPasteGuardFromMimeData(nullptr)`，不读取或恢复原剪贴板；没有新增平台采集分支。

P01b 增加 Windows 专用 `WindowsPasteSession`：固定目标 HWND/PID/TID，15ms 轮询且最多等待 1.5 秒，最多尝试 3 次正常前台恢复；目标失效、身份改变、转入其他前台、Esc、物理修饰键/V/Insert 持续按下或输入失败均终止，不向任意前台回退。发送前再次检查目标身份、原生前台及按键状态，一批发送完整选定快捷键，检查 `SendInput` 入队数量；部分入队只补释放本次未配对按键，不重试正文粘贴。保留五种模式和终端 Auto 模式映射，不再强制释放/重按物理 Alt。`PlatformRelated` 仅为控制器创建会话，旧即时 Windows 发送也必须有明确已追踪目标并通过相同原生发送检查。Linux 分支保持原路径。

`Backend` 为 QtTest 提供原生边界替身，测试拒绝路径不会注入系统按键。`Sent` 只表示输入完整入队；Windows 全局输入队列不能原子绑定 HWND，发送前检查也不能取代接收正文读回，不能将它解释成任意应用均已粘贴成功。

P01 增加 `RuntimeProfile`：应用初始化前解析 `--test-profile <绝对目录>`，使用带标记的独立 INI、history、logs 和 IPC 身份。普通启动保留原配置；测试设置固定历史路径，拒绝非空未标记目录、生产 `.MPaste`、盘符根及链接路径。默认测试模式不采集或写入系统剪贴板，只有同时传入 `--test-system-clipboard` 才允许实际采集/导出；采集和粘贴入口均检查该许可，敏感内容过滤规则保持原样。

> `utils` 目录承载跨模块复用的系统能力，包括剪贴板监听、热键、设置、平台适配和单实例控制。

## 目录职责

- 监听系统剪贴板并将原始事件整理成应用可消费的数据。
- 管理全局快捷键、应用设置以及平台相关行为。
- 提供链接元数据抓取、单实例控制等通用基础能力。

## 文件说明

- `ClipboardMonitor.h` / `ClipboardMonitor.cpp`：系统剪贴板监听与采集逻辑。`isPrivateCopy` 在读取或记录日志之前拦下不该进历史的复制：密码管理器的“敏感”标记（`x-kde-passwordManagerHint=secret`；Windows 上还有 `ExcludeClipboardContentFromMonitorProcessing`、`Clipboard Viewer Ignore` 和值为 0 的 `CanIncludeInClipboardHistory`），以及忽略列表里的来源应用。
- `HotKeyManager.h` / `HotKeyManager.cpp`：全局快捷键注册与管理；Windows 将 Qt 键值映射为虚拟键码，F1–F24 和常见导航键显式映射，其他可打印字符按当前键盘布局解析，不支持的键拒绝注册。
- `MPasteSettings.h` / `MPasteSettings.cpp`：运行配置、持久化设置与默认值管理；Windows 新配置默认使用 `Ctrl+Win+Shift+V`，其他平台保留 `Alt+Q`。用户可在设置中修改。`privacy/skipSensitive`（默认开）与 `privacy/ignoredApps`（默认预填 Bitwarden、KeePassXC、KeePass、1Password，按来源应用名不区分大小写匹配）；`privacy/excludeFromCapture`（默认关）控制 Windows 窗口捕获排除。`localWriting/enabled` 默认关闭，`localWriting/enginePath` 与 `localWriting/modelPath` 保存用户选择的本地引擎和模型绝对路径，配置校验与应用由共享 `LocalWritingService` 处理。
- `WindowCaptureExclusion.h` / `WindowCaptureExclusion.cpp`：跟踪应用顶层 Qt 窗口并将屏幕捕获可见性偏好应用到 Windows 原生窗口。
- `ThemeManager.h` / `ThemeManager.cpp`：统一管理应用主题切换、调色板更新与 QSS token 替换。
- `IconResolver.h` / `IconResolver.cpp`：解析亮色 / 暗色图标资源并提供主题化图标。
- `UrlTidy.h` / `UrlTidy.cpp`：网址的参数列表与“干净链接”：标出只记录分享来源的参数（`utm_*`、`spm`、`vd_source`、`spm_id_from`、`share_source` 等、`fbclid`/`gclid` 等；`si` 只在 YouTube/Spotify、`s`/`t` 只在 X、`scene`/`srcid` 只在微信文章），去掉它们时其余参数保持原顺序和编码。`share_token`、`xsec_token` 这类有的网站要用的参数不算跟踪。
- `UrlTidy::markdown(url, title)` 供两个宿主共享，按反斜线、左/右方括号顺序转义标题，再将完整编码地址中剩余的括号转为 `%28`、`%29`。已有百分号编码保留，标题为空时返回完整编码地址。
- `OpenGraphFetcher.h` / `OpenGraphFetcher.cpp`：抓取网页 Open Graph 元数据，供链接卡片预览使用。
- `PlatformRelated.h` / `PlatformRelated.cpp`：平台相关辅助能力，例如粘贴注入、窗口行为和系统交互。
- `ClipboardExportService.h` / `ClipboardExportService.cpp`：剪贴板导出服务，提供 `buildMimeData()` 从条目构建导出载荷；`buildCombinedMimeData()` 接收展示顺序的多条快照，合并全部文本片段或本地文件URL。文件按首次出现顺序去重，混合类型与缺失载荷整体拒绝。
- 原生颜色导出从同一 QColor 生成颜色 MIME 和大写 HEX 文本，Alpha 不为 255 时采用 Qt `#AARRGGBB`，完全不透明时采用 `#RRGGBB`。
- `ClipboardImageTransform.h` / `ClipboardImageTransform.cpp` 接收完整编码字节或 detached 原生 QImage，自动应用来源方向后执行顺/逆时针 90°、水平或垂直翻转。worker 生成 PNG 与卡片缩略图，使用原图预览已有的 160 MiB 编码载荷和 64 MiB 单份解码边界，解码前后及变换后核验。64 MiB 限制针对一份像素图，原图、结果、编码、撤销快照和预览缓存会同时占用内存，总量可能超过该数值。
- `SingleApplication.h` / `SingleApplication.cpp`：单实例启动控制。

## 维护约定

- `ClipboardBoardService::saveItemChecked` 和 `updateMetadataChecked` 为显式编辑返回持久化结果，原子提交失败时保留旧文件。条目仍有后台或延迟保存时拒绝编辑并允许稍后重试。异步缩略图回补会核对条目编辑代次，避免在正文编辑后恢复旧预览。
- `ClipboardBoardService` 的 external search/plain 请求使用独立 token、共享原子取消标记和 tracked worker，覆盖未分页索引，完成最早在下一轮 GUI event loop 发出。结果回送前复核唯一 name、索引 path/fingerprint/MIME offset/元信息和文件 stat，原有 UI keyword worker 保持独立。此来源快照检测服务已观察的变更及可见 stat 变化，绕过服务且保留同 stat 的外部改写仍有竞态窗口。取消、析构及失效请求丢弃晚结果。
- 修改平台相关逻辑时，同时检查 Windows / Linux 的行为是否一致。
- 新增设置项时，同时补齐默认值、读写路径和界面联动。
- 若本目录结构或职责发生变化，请同步更新本 README。

## Recent Notes
- ThemeManager now centralizes app-wide theme switching, palette updates, and QSS token resolution.
- ThemeManager now emits integer-alpha `rgba(...)` tokens for QSS instead of float-alpha forms, reducing Qt stylesheet parse failures on Windows.
- ThemeManager leaves menus to a desktop Qt style that draws them (ubuntu-tools' Yaru): no MPaste menu rules or palette, and the stylesheet qt5ct/qt6ct prepend is kept across theme changes.

- `OpenGraphFetcher` now tracks whether a fetched image is a preview or favicon to preserve link preview thumbnails.
- `ClipboardMonitor` currently prints detailed clipboard capture diagnostics (`dataChanged`, settle retries, MIME snapshot, duplicate suppression, and app-event emission) to help trace repeated copy handling.
- `PlatformRelated` now also exposes file-manager reveal helpers; on Windows it opens Explorer and selects one or more local files when the item context menu requests "Open Containing Folder".
- `MPasteSettings` 现在提供按“数值 + 单位（天 / 周 / 月）”定义的历史保留策略，供列表层按时间自动清理过期条目。
- `ClipboardMonitor` now reconnects `QClipboard::dataChanged` with `Qt::UniqueConnection`, and suppresses short-window duplicate captures with the same normalized content so one logical copy does not fan out into repeated app-level updates.
- `ClipboardMonitor` now retries short image-settle windows when the clipboard advertises image formats but the payload bytes are not ready yet.
- `ClipboardMonitor` 现在会在需要时额外等待 WPS / 金山的分阶段剪贴板写入，减少一次复制产生两条记录的问题。
- `ClipboardMonitor` 现在能在捕获阶段下载并落地 WPS 单图 HTML 载荷，方便后续统一保存为标准图片数据。
- `ClipboardMonitor` 现在会在观察到有效剪贴板变化时立刻发出早期活动信号，供界面先播提示音，再静默完成后续 settle / 抓图。
- `ClipboardMonitor` 现在会优先发出跳过立即图片解码的轻量条目，配合界面层的后台完善流程，减少复制大图时卡死主线程。
- `ClipboardMonitor` 现在会记录启动时的 prime capture 和后续捕获阶段日志，便于和界面层的 show/deferred-load 日志对照排查卡顿。
- `PlatformRelated` 现在支持可配置的自动粘贴快捷键模式，可在多种粘贴方案之间切换。

- ClipboardBoardService now owns board persistence I/O, deferred loading, and background item processing for widgets.
- ClipboardBoardService thumbnail generation now falls back to Qt serialized image payloads when PNG/JPEG bytes are unavailable.
- ClipboardBoardService now reuses ContentClassifier helpers for HTML image discovery and Qt-serialized image decoding.
- ClipboardBoardService thumbnail sizing now follows CardPreviewMetrics for consistent preview dimensions.
- Rich text thumbnails now render without extra padding to maximize preview fill.
- Rich text thumbnail generation now trims transparent margins before scaling to reduce empty borders.
- Rich text thumbnail rendering now injects wrap-safe CSS so text, tables, and inline blocks are laid out within the card width before capture.
- ClipboardBoardService now supports async thumbnail reads for visible-only UI loading.
- ClipboardBoardService now runs thumbnail generation and on-demand thumbnail reloads through a bounded worker pool instead of spawning one thread per request.
- ClipboardBoardService now treats no-progress / failed full-thumbnail rebuilds as terminal misses, so broken persisted `.mpaste` files do not trigger endless on-demand thumbnail retry loops.
- ClipboardBoardService now keeps an in-process blacklist for `.mpaste` files that already failed full reload, so visible-range thumbnail work does not keep retrying the same broken history entry.
- ClipboardBoardService now regenerates and persists visible rich-text thumbnails during on-demand thumbnail fetches, and backfills missing image thumbnails, so filtered/search results do not get stuck on loading placeholders and old single-line rich-text captures can self-heal.
- Text-only rich-text thumbnails now keep their natural layout instead of trimming-and-cover-scaling a tiny text fragment to fill the whole card.
- ClipboardBoardService now trusts `ClipboardItem::PreviewKind` when deciding whether rich text needs visual thumbnail work, reducing duplicated preview policy in the service layer.
- Text-preview rich-text items now discard persisted thumbnails during light-load/prepare paths so unused snapshots do not accumulate in memory.
- ClipboardBoardService now exposes current-category preview cache maintenance actions to repair broken previews, rebuild managed previews, or clear persisted preview thumbnails.
- ClipboardBoardService now centralizes worker-thread startup/cleanup through shared helpers instead of repeating `QThread::create` bookkeeping in each task path.
- ClipboardBoardService now supports async index scan + first-batch startup loading, so boards can show sooner before history enumeration finishes.
- Thumbnail prefetch count is now configurable via settings.

- MPasteSettings now persists a configurable save directory for external sync tools.
- `ClipboardBoardService` now exposes `containsFingerprint()` for fast duplicate lookup and `indexedItemsMeta()` for accessing the light-item index; `searchableText` in `IndexedItemMeta` is truncated to 512 characters.
- `MPasteSettings` now provides a `HistoryViewMode` enum (`ViewModePaged` / `ViewModeContinuous`) with getter, setter, and persistence support.
- New `ClipboardExportService` namespace (`ClipboardExportService.h/.cpp`) provides `buildMimeData()` for constructing clipboard export payloads from items.

## GNOME 51 Wayland integration

- `GnomeBridge.h/.cpp` provides the Qt DBus client for the bundled Shell companion, directed MIME snapshots, shortcut signals and automatic reconnect (retrying `Register` while the extension still holds a previous MPaste's connection); `companionRunning()` tells whether the extension is on the bus at all.
- `ClipboardMonitor` consumes complete bridge snapshots on Wayland instead of reading the unfocused Qt clipboard; self-paste and duplicate guards remain active.
- `HotKeyManager` delegates Wayland accelerators to GNOME. XCB members are initialized even when the X11 backend is skipped.
- `PlatformRelated` routes focus, panel activation and paste injection through GNOME; compositor IDs use a separate numeric namespace from Qt window IDs.
- This backend requires the companion in `extensions/`; it is specific to GNOME 51. Source application icons are resolved through GNOME and cached by compositor window ID.

- 在 GNOME Wayland 会话内使用 XWayland 预览时，热键仍由 GNOME 管理。`GnomeBridge` 在扩展未加载时创建独立的 MPaste 系统自定义快捷键（保留其他条目），通过 `--toggle` 唤起已有实例；扩展接管时释放该临时绑定。

- `GnomeBridge` receives directed `SourceIcon` metadata, resolves theme/file icons to a 64px pixmap, and bounds the cache to 64 entries. `PlatformRelated::getWindowIcon` uses that cache for captured Wayland items; the normal `.mpaste` writer persists the icon. Missing metadata from older extensions safely falls back to the default.
- `PlatformRelated::getWindowAppName` 返回来源窗口的应用名（Wayland：扩展的 `SourceApp` 信号经 `GnomeBridge` 缓存；X11：WM_CLASS；Windows：exe 的 FileDescription），`ClipboardMonitor::sourcedItem` 在采集时写入条目。
- `PlatformRelated::caretRect` 在 Windows 上通过 `GetGUIThreadInfo` 读取前台窗口的文本光标并换算为 Qt 逻辑坐标；Linux 返回空（Wayland 由扩展摆放，X11 退回鼠标位置）。
- `MPasteSettings` 新增 `activationLayout`（`main/activationLayout`：0 面板，1 光标旁堆栈）。
- `OcrService`：文字识别。Windows 用系统自带的 Windows.Media.Ocr；Linux 先找 `mpaste-ocr`（PaddleOCR，见 `ocr/README.md`）与其模型（MPaste 旁的 `ocr-models/`，或 `share/mpaste/ocr`），没装 ONNX Runtime（`mpaste-ocr` 退出码 5）或失败时退回 `tesseract`；`localState()` 供设置页检查本机识别缺什么，`runtimeInstallCommand()` 给出安装命令（按已装语言包传 `-l chi_sim+…+eng`），都没有时给出要安装什么的提示；也可选百度 OCR API。
- `OcrService::requestOcr` 原样返回应用提供的不透明请求 ID。Windows 每次工作使用独立 `QTemporaryDir`，将图片路径独立编码后传入 PowerShell，超过引擎 `MaxImageDimension` 的图片等比缩小。缺少识别语言或无法创建引擎时返回错误，超时终止并等待进程结束后再清理临时文件。侧车通过 `QSaveFile` 原子写入，可携带 `contentFingerprint` 十六进制字段，旧侧车继续读回为空指纹。
- P11d 的 Windows 后端保留最佳语言完整结果并输出单个 JSON。跨平台 `parseWindowsResult` 将行词按原始 UTF-16 顺序定位，复现 trim 与 CJK 空格删除，通过边界映射关联最终正文。矩形先绕实际 bitmap 中心旋转 TextAngle，再分别按宽高比例还原输入像素四边形。坏几何保留可读正文，Linux 与百度后端继续提供正文。
- `imageDigest` 对尺寸头与 RGBA8888 有效行像素计算 SHA-256，排除 padding。新写侧车为 v3，可携带 `geometry` 的输入尺寸、摘要和词框。读取兼容旧正文侧车，未知坐标系或坏头部清空几何，单个坏词仅移除对应词框。完整来源指纹与重建图片摘要的展示绑定由 application 再核验。
- `OcrModelDownloader`：Linux 设置里“识别模型”选“精确”时，把 PP-OCRv6 small（检测 9.9 MB + 识别 21.2 MB，modelscope.cn）下载到 `~/.local/share/MPaste/ocr-models/`：逐个文件写到 `.part`，边下边算 SHA-256，校验通过才改名；取消或失败不留半截文件，已下完的文件下次跳过。`OcrService::modelFiles()` 记录文件名、地址、哈希与大小，`isModelDownloaded()` 按大小判断是否齐全；没下齐时识别仍用内置的 tiny。

`FolderShareBundle` 定义独立于 `.mpaste` 的有界快照包。固定 manifest 与载荷文件按 UUID 目录发布，读取时检查 schema、字段、路径、大小及 SHA-256，拒绝不完整包和链接路径。v1 表示独立快照，v2 增加 `originPublisherId`、`lineageId` 和 `parentVersionId`，根版本父 ID 为空。两个 schema 分支严格检查全部字段，v1 混入关联字段也会被拒绝。每个 UUID 均要求规范的无花括号写法。未签名版本的 UUID 表达目录内的逻辑身份。

`serialize` 计算固定清单及摘要，不创建交换目录或载荷。关联服务持久化 pending 意图后调用 `stage`，后者可创建缺失目录和载荷，已有载荷必须逐字节匹配。`restorePrepared` 用账本中的原始清单和精确来源 MIME，复用磁盘读包的严格 decoder 恢复原版本身份。原 `prepare` 继续要求全新目录并完成载荷暂存。

`mimeRevision` 沿既有条目编辑规则，将按名称排序的完整 MIME 格式名列表及每份原始字节通过 `QDataStream::Qt_6_0` 长度前缀编码后计算 SHA-256。共享关联的内容基线同时覆盖格式名、空白、CF_HTML 头尾与自定义载荷。包的载荷上限继续为 16 MiB，原始清单上限为 64 KiB，认证 envelope 上限为 128 KiB，最多 64 个 MIME 格式，文本编码、本地文件引用与图片尺寸沿用有界校验。`MPasteSettings` 保存交换目录及本 profile 的发布 UUID，关联的本地 board/item 身份由 application 账本维护。

P18c 的 `FolderShareIdentity.h/.cpp` 使用 Windows CNG ECDSA P-256，公钥 blob 固定 72 字节、私钥 blob 104 字节、原始签名 64 字节。签名摘要为 `SHA256("MyPaste folder-share signature v1\n" || publicKeyBlob || exactStatement)`。v3 envelope 严格限定 `schema/version/id/publicKey/statement/signature`，其中后三项为规范填充 Base64，statement 为完整 compact v1/v2 JSON 字节。校验先验证签名，再沿原始包 decoder 核对全部元数据、版本关系、MIME 描述和载荷摘要，拒绝嵌套认证与错误认证回退。

共享身份位于当前配置或隔离 profile 的 `folder-sharing/identity/`，专用 `state.dat` 通过当前用户 DPAPI、私有 DACL、独立锁和原子提交保存密钥及最多 256 个本地信任记录，总记录上限 256 KiB。公开身份文本为有界 2 KiB 的严格 v1 JSON，包含 publisher UUID 与公钥，完整指纹为公钥 blob 的 64 位小写 SHA-256 十六进制。`public.json` 恢复标记用于识别私钥文件单独缺失。状态损坏、保护失败和 UUID 换钥均拒绝使用，创建失败后的显式重试复用已保存密钥。整个身份目录及恢复标记同时丢失时无法识别先前身份。私钥只用于本地签名，包、公开身份、MIME 和测试结果仅携带公钥信息。公开身份解析及 v3 envelope 解码保留原生密钥校验与验签返回的明确错误。其他平台的身份 API 返回明确的 Windows CNG 依赖错误，原有 v1/v2 共享继续可用。

P18d1 由 `FolderShareIdentity` 显式创建独立的 Windows CNG ECDH P-256 接收密钥。公开接收卡为严格 compact JSON，绑定 profile UUID、签名公钥、`ECDH-P256` 与接收公钥，现有 ECDSA 身份签署带域前缀的规范绑定。key ID 和完整指纹分别通过独立域前缀计算 SHA-256，指纹须逐字确认。解析核对精确字段、规范 Base64、72 字节原生公钥、64 字节签名与完整绑定，输入上限为 2048 UTF-8 字节。

独立 `recipient-state.dat` 使用当前用户 DPAPI、私有 DACL、256 KiB 上限与原子提交，保存本地接收私钥和最多 256 个接收者目录项。`recipient-public.json` 是本地公开接收卡恢复标记，全部读写共用已有 `state.lock`，创建签名身份前释放并重新取得锁。加载私钥时核对原生导出的公钥，并用临时双向 ECDH 与显式 SHA-256 KDF 校验私钥和绑定公钥一致，临时结果只在内部比较后清零并销毁句柄。标记或记录单独缺失、损坏、路径异常和绑定失配均返回错误，显式创建也拒绝重新生成。两份接收文件同时丢失时无法识别既有接收身份。

配对目录按 UUID 绑定完整 key ID，同一 UUID 换钥需先显式移除目录项再重新配对。本机已绑定的签名或接收密钥冲突同样拒绝。相同绑定和备注的重复配对保持记录字节，更新备注保留原签名接收卡。公开接口返回卡片、公钥、指纹和目录信息，接收私钥及临时派生结果留在后端。接收目录操作仅更新独立记录，原签名身份和本地信任记录使用原格式。内容加密交付与发布端撤权由后续切片实现。

P17b 由 `MPasteSettings` 独立保存 `localWriting/relatedEnabled`，默认关闭。`configureLocalWriting` 同时 sync 写作开关、相关查找开关、引擎与模型路径，保存失败返回错误并保持旧内存值，对已写设置执行尽力回退。`privacySettingsChanged` 和 `localWritingConfigurationChanged` 在 setter 变化时立即通知，调用方据此取消待处理推理。原 `LocalWritingService::configure` API 保留当前相关查找授权。

`ClipboardBoardService::IndexedItemMeta` 携带已有 v7 `sourceApp`，所有索引均通过同一 builder 生成，完整来源快照判等包含来源应用。v4–v6 缺省为空，磁盘格式未变。`requestRelatedPlainText` 复用现有受跟踪 worker、取消 token 及 `externalPlainTextFinished`，调用相关查找专用完整 MIME 隐私 reader，普通文本接口保留原行为。主线程拥有索引与模型，worker 持有值快照及取消标志。

## P13d1 历史保留设置

`MPasteSettings` 保留旧日/周/月编码，追加日历年和永久。仅新建且没有保留键的 profile 缺省 1 日历月，完整合法旧策略原样读取。v2 与旧版四键严格校验并核对有限投影，异常组合在内存回退永久并提供修正提示。专用 `configureHistoryRetention()` 经新 backend、sync/status 和尽力回滚成功后才更新运行值与发出一次通知，通用保存不写保留键。日/周/月/年共用合法性与 cutoff，永久给现有清理入口无效 cutoff。保留策略仅在下次正常新增 capture 沿原路径应用。
