# P14i 原图加载交互门禁

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施。

## 改动

`PanelImagePreview.qml` 以 `imageReady && !loading` 作为统一交互条件，适应窗口、100% 按钮、MouseArea、直接 `showOriginalSize` 和 `zoomAt` 函数均使用该条件。Ready 缩略图与原图读取等待共存时，缩放和平移保持当前视图。原图成功换入或读取失败并保留可用缩略图后恢复交互。拖动过程中进入等待时，位置回调也检查门禁。

`resetView` 继续无条件执行，用于等待期间主动复位，以及关闭、切换条目和资源变化时的生命周期复位。本片未新增视觉尺寸或配色参数。

## 构建与定向验证

两轮 Quick Debug 均执行 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，退出码均为 0。首轮证据在 `build/p14i/round1/`，第二轮结果在 `build/p14i/build-result.json` 与 `build.log`。构建保留既有 AutoMoc、WrapVulkanHeaders 未找到、QDateTime 弃用与相邻契约 narrowing 警告。

两轮精确筛选均为 `quickImagePreviewBlocksGesturesWhileOriginalLoads,quickOriginalImagePreviewLoadsPixelsAndReleasesClosedRequests,quickOriginalImagePreviewZoomsAndPans`。首轮含初始化和清理为 4 PASS / 1 FAIL / 0 SKIP，790 ms。失败在新契约的等待门禁控件状态读取，两项既有回归均通过。PID 41996 已退出。

首轮使用 `QQuickItem::isEnabled()` 读取 MouseArea 的基类状态。Qt 官方文档说明 `MouseArea.enabled` 为历史原因保留的独立鼠标事件属性，不能用该基类 getter 代表。解压本机构建生成的 qrc 内容后，12316 字节组件与当前源码逐字节一致。第二轮仅将 MouseArea 三处状态检查改为 `property("enabled")`，同时增加 `interactionEnabled=false` 断言，所有按钮与真实手势断言继续执行。诊断、官方网页摘录和失败输出保存在 `build/p14i/round1/diagnosis.md` 与 `official-mousearea-enabled.json`。Context7 使用 `/qt/qtdeclarative`，另读取 Qt 官方 `qml-qtquick-mousearea.html#enabled-prop` 核对。

第二轮三组含初始化清理共 5 PASS / 0 FAIL / 0 SKIP，QtTest 593 ms，进程观察耗时 1007 ms，退出码 0。新组件契约内部依次运行原图成功与失败回退两个结局，QtTest 将其计为一个测试组。完整记录见 `build/p14i/contracts-result.json` 及 `build/p14i/contracts-dbf6f15275904869a051fd32ea24d828/artifacts/application-contracts.txt`。

新契约直接创建真实组件、真实 provider、1400×800 合成原图和 140×80 缩略图。在 `imageLoading=true` 且缩略图 Ready 时检查加载提示、三个控件状态、直接函数、按钮点击、实际滚轮和左键拖动均不改变四项视图状态。等待期间调用 `resetView` 仍回到适应视图。两个结局分别核对实际 imageSource、提示可见性、恢复的原尺寸按钮、拖动、滚轮和适应窗口。另检查已开始的拖动进入等待后不再平移，关闭清空来源并复位。

四张实际 `grabWindow()` PNG 位于同一 artifacts 目录，名称为 `p14i-loading-{success,fallback}.png` 与 `p14i-restored-{success,fallback}.png`。实施者查看加载成功帧与恢复失败回退帧，契约 Verifier 与干净 Skeptic 各自查看全部四帧，画面与状态断言一致。

运行使用新 GUID profile、合成数据、Hidden/offscreen/software 和显式 Qt 平台插件路径，系统剪贴板与桌面集成保持隔离配置。第二轮所属 PID 40860 已正常退出，见 `process-check.json`。两轮五项保护路径 SHA256 均一致，包含既有 qml.qrc、P17c CSV、两篇 P07a 文档与 tools/__pycache__ 中既有文件。证据见 `protected-after.json`。

## 独立审查

按当前 provider 的 baseAPI=anthropic 配置，两组独立 HTTP `/v1/messages` 审查请求均返回 403 `This group does not allow /v1/messages dispatch`。错误保存在 `build/p14i/verifier-interaction-error.json` 与 `verifier-contract-error.json`，未计为审查通过。随后启用平台星驰 `gpt-6.1-sol` 路由的两名全新上下文 Verifier，分别审查交互逻辑与契约证据，再由另一干净上下文 Skeptic 复核。三份正式结论均为规格 PASS、质量 PASS，确认新增缺陷和未关闭确认缺陷均为 0 项。报告分别为 `build/p14i/verifier-interaction.md`、`build/p14i/verifier-contract.md` 与 `build/p14i/skeptic.md`。审查者基于实际构建、两轮测试、冻结源码、摘要和 PNG 做只读核证，各自应用执行 0 次。四份本片源码和差异已冻结在 `review-freeze.json` 与 `review.diff`。

## 边界

契约以组件输入注入 `imageLoading`、成功原图 URL 和失败错误，完整覆盖组件的等待门禁与恢复行为。真实后台磁盘读取的等待时序、原生鼠标事件、系统主题、DPI、多屏与真实桌面体验仍由对应开放总项验收。相邻两组覆盖宿主原图加载/关闭缓存与既有缩放平移，但没有把真实磁盘等待竞态计为本片动态结果。

新契约动态覆盖 Ready 缩略图与宿主等待并存、等待中主动复位和关闭，以及已开始拖动后进入等待并在等待中释放鼠标。独立 QML `Image.Loading` 长等待、没有缩略图、原图 URL 发布后解码失败、持续按住直至等待结束及切换 itemKey 的独立动态数据行仍待相应验收。失败回退的动态结果限定于原图 URL 为空且缩略图可用。

实际滚轮和拖动使用 QQuickWindow 内的合成 Qt 事件，截图为默认主题的 340×240 软件离屏窗口。触控板 pixelDelta、原生硬件与硬件渲染仍待相应验收。

运行存在工具链字体目录缺失警告。构建来源同时包含既有受保护 qml.qrc 的工作树内容。该路径摘要保持不变，其差异未列入本片提交。