# Active Tasks

- [x] FOLDER-21-RECEIPT-1｜更正 FOLDER-21 中缺少逐项前后比对证据的 821 项基线表述，以及已删除清单仍被写成继续使用的记录；归档三文件、当前/回滚 EXE、安装状态和快捷方式摘要单独复核，无产品、安装入口或用户数据改动。详见 `docs/verification/project-folder-cleanup-2026-12-16.md:FOLDER-21`。

- [x] FOLDER-20｜已删除 FOLDER-19 后唯一确认为空的 `build/goal-verify-20261216/startup/__pycache__/` 目录；其它验证夹具、失败现场、交付包、源码与用户数据保持不变。详见 `docs/verification/project-folder-cleanup-2026-12-16.md:FOLDER-20`。


- [x] FOLDER-18｜按用户本轮优先整理文件夹：已归档并删除根 `.codex-efficient-workflow/`（2 个文件、2,681 字节，逐项 SHA-256 一致）；历史 EXE/桥接器/Qt DLL、P02f3 重部署副本及未提交产品改动均因引用或角色不明保留。详见 `docs/verification/project-folder-cleanup-2026-12-16.md:FOLDER-18` 与 `build/cleanup-20261216/folder-18/`。

- [2026-12-16] 根状态归档与生成物复核 -> `docs/verification/project-folder-cleanup-2026-12-16.md:FOLDER-18`；没有把“哈希相同”直接当成可删除依据，保留交付/恢复/失败证据。

- [x] P15AF-VERIFY-1｜复核既有三项界面契约失败的屏幕/工作目录条件，以及当前安装版私有桌面启动与图标；独立 profile，不改业务代码、标准 CTest 或日常数据。字体目录单变量复核后，三项仍失败：两个设置契约水平滚动最大值 94，高对比末卡可见宽度 0；安装版用精确标题/尺寸规则识别同一面板 HWND，显示→隐藏→重显、两个 `--toggle` 进程和主进程均通过，四项安装摘要匹配。原失败、离屏与私有桌面边界保留。详见 `docs/verification/p15af-quick-desktop-2026-12-16.md`、`build/goal-verify-20261216/contracts/fontdir-rerun-summary-20261216.md`、`build/goal-verify-20261216/startup-native-window-identity/result.json`。

- [x] FOLDER-17｜从 79 个历史合成验证目录中只移除 6,130 个空 history/logs/Stared 目录，258 个其它/仍含保留子目录的候选与 4 个重解析点保留；清理前后 27,731 个文件路径/长度/SHA-256 不变。源码、失败证据、P02 手测 profile、当前与回滚交付、桌面入口未变；补齐导航，见 `docs/verification/project-folder-cleanup-2026-12-16.md` 的 FOLDER-17 与 `build/cleanup-20261216/folder-17/`。

[2026-12-16] 历史合成测试空目录整理 -> `docs/verification/project-folder-cleanup-2026-12-16.md:FOLDER-17`；路径校验首次在删除前拒绝，修正原生分隔后仅清理三种自动目录，保留故障夹具，不将“空”直接等同于“垃圾”。

- [x] FOLDER-15｜清理 10 个旧 Release 源码快照中逐项匹配外层交付 ZIP 的重复包和 ZIP，并去重两份无路径引用的 JSON 索引。共删 3,059 个文件（1,042,404,872 字节）与 1,353 个空目录；3,774 个受保护文件哈希不变，桌面 P15ae/回滚 P15ad 与快捷方式未变。材料和范围见 `docs/verification/project-folder-cleanup-2026-12-15.md`、`build/cleanup-20261215/folder-15/`。

- [x] FOLDER-16｜按逐项 SHA-256 归档 workflow 状态并清理 P15af 源快照内与外层完全重复的 308 文件包和 ZIP，共 309 项/136,510,264 字节。保留 520 项/650,738,148 字节实际构建/部署树及失败现场：包内 EXE 和 3 个 MinGW DLL 经 strip 后与树内版本不同，不逐项强删；根 IDE 配置与 Qt DLL 角色不确定，保留。补齐 P15af 交付/整理报告；静态核对桌面入口指向 P15af，真实桌面接受未运行；开发 CTest 4/5，其中 ApplicationContracts 288/3/7，失败归因未完成。详见两份 2026-12-16 整理/交付报告和 `build/cleanup-20261216/folder-16/`。

- [x] FOLDER-13｜只归档仓库根临时工作流状态与未完成滚动补丁；保留未提交产品改动、未完成清单、失败现场及 P15ae/P15ad 安装/回滚。不动业务源码、stash 或桌面入口。821 项基线中 819 项路径/大小/SHA-256 不变；另 2 项为本轮移出的补丁和更新位置备注的未完成清单。未启动应用、运行测试或读取日常数据。清单 `build/cleanup-20261215/folder-13/`，补丁 `build/motion-boundaries-20261215/quick-locate-motion.patch`。

- [x] FOLDER-14｜删除上轮留下且确认为空的 `build/motion-boundaries-20261215/highlight-scroll-probe/`。根目录未发现临时文件，源码目录未发现工具缓存；其余历史构建/验证材料没有充分逐项去重与引用证据，按现有边界保留。复核 FOLDER-13 保护基线无额外差异；未改源码、安装入口或用户数据，未运行构建、测试或应用。详见 `docs/verification/project-folder-cleanup-2026-12-15.md`。

- [x] FOLDER-22｜从两个 P15k 基线快照删除已确认为空的 `tools/__pycache__/` 目录；将本轮工作流状态逐项哈希归档并移除根临时目录；未删除快照文件，未修改产品、交付、失败证据或用户数据。详见 `docs/verification/project-folder-cleanup-2026-12-17.md:FOLDER-22` 与 `build/cleanup-20261217/folder-22/manifest.json`。

- [x] QUICK-LOCATE-MOTION-1｜稳定双键程序化定位过渡已进入 Quick：ListView 实测 Contain 位置，仅动画 contentX；Ctrl+G、搜索回车和 Shift 范围选择覆盖完整远跳，插删移动/reset 保持或取消身份，用户滚动/键盘/拖动可接管，关闭动效同步落终态。QML 40/0/0、宿主定位契约 24/0/0、基础 CTest 4/4；已随 P15ag Release/Quick 更新桌面版，真实视觉验收待后续收口。详见 `docs/verification/quick-locate-motion-2026-12-17.md`、`build/quick-locate-motion-20261217/final-verified/results.txt` 与 `docs/verification/p15ag-quick-desktop-2026-12-17.md`。

- [x] CLIPBOARD-SCOPE-VERIFY-1｜当前工作区移除 MCP/本地写作入口已进入 Release/Quick 打包闭环；运行时界面、构建接线和测试源无旧入口，包与 ZIP 均不含 `MPasteMcpBridge.exe`，旧配置/凭据/历史兼容边界保留，旧参数拒绝防护仍在。源码与交付记录保留 dirty 状态，未触碰用户数据。详见 `docs/verification/p15ag-quick-desktop-2026-12-17.md` 与 `build/p15ag-release-20261217-quick/package-result.json`。

定位动效历史只读复核（2026-12-16；由 QUICK-LOCATE-MOTION-1 于 2026-12-17 收口）｜当时的即时定位和空 `selectionEntries()` 夹具已替换为稳定双键身份与真实 ListView contentX 过渡；`main-locate-matrix-final-07.txt` 仍只是历史探针，不再作为实现验收。由于当前环境未提供 Context7 查询工具，没有新增 Qt API 文档结论；实现依赖实际 ListView 布局测量，不用固定 stride。
QUICK-LOCATE-MOTION-1 收口交接（2026-12-17）｜`qml/Main.qml:requestProgrammaticLocation` 与 `selectRangeItem` 处理双向远跳及鼠标 Shift 点击；复合身份模拟包含跨板重复 itemId。最终 Hidden/offscreen/software QML 为 40/0/0（保留一个异步委托创建生命周期警告），Quick 宿主定位契约 24/0/0，基础 CTest 4/4；P15ag Release/Quick 已安装，EXE `858F8FB1851BD5B2E1C1368775815F6ABB289C9D042FCE008329F7910DE8BC6D`。真实 DWM/物理 DPI 目视留给后续验收。
功能减法审计（2026-12-16；由 CLIPBOARD-SCOPE-VERIFY-1 于 2026-12-17 收口）｜当前工作区移除了 MCP/本地写作服务、设置/结果页面、构建接线、测试源和资源入口；`rg` 在运行时 UI、Quick/Widgets 及当前说明中未发现残留。旧参数被明确拒绝、打包拒带旧桥接、安装验证检查旧产物、未知 QSettings 键和旧凭据/历史均保留。P15ag Release/Quick `package-result.json` 与 `release-delivery.json` 均通过，安装 EXE 与包内 EXE 逐文件 308/308 一致；源码仍为 dirty 快照，真实桌面验收未运行。
现有显隐/卡片转场基线（2026-12-16）｜使用 Qt 6.11.2 的 `qmltestrunner.exe -input tests/quick/tst_mainMotion.qml`，Hidden/offscreen/software，实际执行 26 个测试用例（含初始化/清理共 28 项），26 通过、0 失败、0 跳过。`build/motion-boundaries-20261215/main-motion-baseline-20261216.txt` 有一条 `DelegateModel::cancel: index out range 3 0` 非失败警告，发生在 `test_closeMotionDuringDismissalCompletesHide`；须另评估，不扩写为无警告。该基线未覆盖生产定位过渡。

- [x] QUICK-FONT-1｜原生调用栈定位到初次挂入滚动内容时，下拉框的 Windows 样式用像素字体的无效 pointSize 测量。将已有样式应用提前一行后，定向 3/0/0、原生整组 34/0/0、离屏全套 291/0/7、短屏 5/0/0，字号警告均为零，七张截图与修前摘要一致，基础 CTest 4/4。此修复仅在开发版，P15ae 安装版未变。

字号核查交接（2026-12-15）｜GDB 下单次 Space 开窗超时的现场保留，独立审查未发现稳定复现的焦点竞争，不据此修改按键或增加延时。诊断启动器已恢复，栈、红测和最终摘要见 `build/cleanup-20261215/p15ae/font-closeout-verified.json`；日常键盘与桌面体验仍待验收。

- [x] FOLDER-10｜将构建顶层另 44 份工作稿按阶段归档，原件与补充索引逐份核对，顶层文件从 472 份减至 428 份。788 条受保护路径和本机导航的 7 个链接均通过校验，三份含相对链接的评审包留在原位，见 `docs/verification/project-folder-cleanup-2026-12-14.md`。

- [x] QUICK-RETENTION-1｜历史保留设置与托盘复用独立圆角窗口，支持主题、焦点、短屏滚动和原有缩短确认。`build/contracts-20261215/retention-window/entry-keyboard/` 组件 11/0/0，常规与短屏定向各 5/0/0，全套离屏 291/0/7，私有桌面 34/0/0，基础 CTest 4/4。

保留期复核（2026-12-15）｜初始红测、测量及一次无效的 Caption 修复曾被误计为三轮修复。`geometry-check/` 证实 OCR 长按钮使 184 DIP 的选项列最小宽达到 215，窄窗分行后入口与 OCR 按钮都能完整显示。`viewport-before/` 另复现保存区少 3～6 DIP，已按样式生效后的内容高度适配，并在 84 DIP 视口测试 Tab 滚动。保留原失败记录，未改变历史清理策略。

- [x] P15ae｜桌面 `MyPaste.lnk` 已更新至包含保留期窗口的 Release/Quick，EXE SHA-256 `D21E8C8B8DDE2AF205F26A8F52BEBF5717E46DEA837307330624EA3F778C9A02`。候选包和安装版私有桌面显隐通过，九档图标、当前与 P15ad 回滚各 307 个文件已核对。清理 1,585 个过程文件后复核 315 个交付文件和 748 个源码输入。详见 `docs/verification/p15ae-quick-desktop-2026-12-15.md`。日常桌面与跨应用接收仍待验收。
桌面入口复核（2026-12-16）｜只读解析 `C:\Users\ADMIN\Desktop\MyPaste.lnk`：目标为 `C:\Users\ADMIN\AppData\Local\Programs\MyPaste\versions\20261215-093111-d21e8c8b8dde-04040611642a49bbb99e1b302e7702fb\MPaste.exe`，参数 `--ui=quick --show`，图标索引 0；目标文件 SHA-256 `D21E8C8B8DDE2AF205F26A8F52BEBF5717E46DEA837307330624EA3F778C9A02`，与 `build/p15ae-release-20261215-retention/package/MPaste/MPaste.exe` 完全一致。快捷方式和应用均未启动或改写；当前已是 Apple 风格图标的 P15ae，不需重复安装，后续代码收口后再统一发布新包。

- [x] FOLDER-9｜把 `build/` 顶层 37 份旧工作稿分阶段归档，保留路径和 SHA-256 索引。归档与其它 472 份顶层文件均已核对，随后更新本机导航。反查 `.diff` 才发现 P04 两份稿件仍被引用，继续保留。详见 `docs/verification/project-folder-cleanup-2026-12-14.md`。

- [x] FOLDER-8｜清理 P15t 历史源码快照中被根交付件逐字节覆盖的 305 文件 Windows 包和一份便携 ZIP，共 306 项、104,175,260 字节；将活动提示验证目录的 5 个工作流状态文件摘要核对后归档。Qt 源码材料与摘要不同的同名 ZIP 保留；测试证据、未完成源码、当前 Release 与回滚均未动。

- [x] QUICK-PROBE-1｜调整模拟宿主与 QML 引擎的销毁顺序，提供完整配色。`hints-20261215/probe-fixed` 两项选择和编辑契约含初始化、清理共 4/0/0，QML 错误归零。完整日志在 P15ad 全量复核。
- [x] QUICK-HINTS-1｜统一看板、队列、拖柄、来源和富文本提示。以实际透明度断言复现了中途禁用时部分透明的问题，共用 `Amount` 后支持反转和即时停用。四组组件合计 104/0/0，窄窗换行、延时取消、焦点和草稿均通过，原始失败现场保留。
- [x] QUICK-PREVIEW-1｜短文本与富文本预览按换行后的正文高度收缩，纯图片和链接保留原尺寸策略。独立窗口切换长文时会取首选高度，首选尺寸和实际尺寸均受工作区约束后，主面板 28/0/0、宿主定向 8/0/0，含滚至末尾与 Esc 回焦。
- [x] QUICK-READY-1｜原生组合复现多选探针窗口未激活，等待原窗口收起并显式激活探针后，真实按键检查两项和三项的选择与粘贴顺序。重排看板后等待按钮重建再开菜单，原生组合 21/0/0，离屏全套 287/0/7，四行 OCR 均已单独通过。
- [x] QUICK-LOCATE-1｜补齐面板内 Ctrl+G 回跳，覆盖当前看板、跨看板、重名条目、菜单及搜索框焦点。保留多选、输入法和编辑保护，沿用现有双键定位。最终开发版离屏全套 291/0/7、原生 32/0/0、组件定向 117/0/0、基础 CTest 4/4，QML 错误为零；不新增全局快捷键。
- [x] P15ad｜Release/Quick 已安装为当前桌面入口，EXE SHA-256 `7AA337CC5D71FDC503C3F89318C438E5765A99848FCCF6BA02258A77781410AC`；P15ac 回滚保留，当前/回滚各 307 个文件逐项核对。私有桌面同一 HWND 显示、隐藏、重显均通过；九档图标帧与包/安装 EXE 匹配。交付与交互复核：`docs/verification/p15ad-quick-desktop-2026-12-15.md`；随后完成隔离 profile 清理但保留 5 份启动回执和日志，详见 `docs/verification/project-folder-cleanup-2026-12-14.md`。日常实例未启动，桌面视觉验收和完整许可状态仍未完成。

- [x] P15ac｜桌面 `MyPaste.lnk` 指向 Release Quick 第二个候选，SHA-256 `46B16510CB8A227E5B0D621B19CCD33DAFB721D52FBA136035C7F952EF3A97D0`。已核对九帧图标、当前/P15ab 回滚各 307 个文件。实际安装版在私有桌面以同一 HWND 显示、收起、重开，三个测试进程正常退出。清理 6,191 个过程文件，保留归档和失败现场，见 `docs/verification/p15ac-quick-desktop-2026-12-15.md`。日常桌面验收继续保留。

- [x] QUICK-TOOLTIPS-1｜P15ab 与 P15ac 首包启动时共享提示的动态导入失败。队列入口、拖柄及富文本格式改用独立 Basic 提示，r2 离屏和安装版原生启动告警均从六条降至零。主面板两轮各 27/0/0，编辑器 19/0/0，浮窗 8/0/0，私有桌面 14/0/0，全量离屏 287/0/7，基础 CTest 4/4。卡片测试要等显示变换和布局坐标一起到达终点。

- [x] SETTINGS-VISUAL-1｜五处窗口共用矢量关闭键，清除确认采用圆角和按压反馈，保留取消焦点与清除规则。显式声明设置首选宽度，消除绑定循环。离屏全量 287/0/7，私有桌面 12/0/0，窄窗四种配色及短屏各 6/0/0，基础测试 4/4。离屏要实际加载中文字体并等布局完成，详见 `docs/verification/motion-desktop-release-2026-12-13.md`。

- [x] STACK-VERIFY-1｜私有桌面和软件离屏各 7/0/0，全套离屏 287/0/7，基础 CTest 4/4。已验证 Stack 原生不激活样式、同线程输入焦点和内存发布的成功、拒绝、目标变化与发送受阻。截图须等 Overlay 布局就绪。真实跨应用接收仍待验，详见 `docs/verification/paste-stack-focus-2026-12-14.md`。

- [x] P15ab｜已更新 `MyPaste.lnk`，Quick EXE SHA-256 为 `C505A72F618F62048BC57E39A155CE2F60D179F06C0845C62CC7C69ACD69B446`。307 个文件、九帧图标、P15aa 回滚和隔离启动已验证。清理 737,720,994 字节打包中间文件后复核 315 个保留文件。未启动日常应用，桌面目视待验。见 `docs/verification/p15ab-quick-desktop-2026-12-15.md`。

- [x] FOLDER-7｜完成目录整理收尾：复核 Python 缓存清理凭据与保留边界；归档并移除本轮技能状态四个临时文件，补全 build/README.md 的 Quick 交互清单导航。784 个受保护项目路径核对零差异；本轮随后的 Quick 交互与 Overlay 字体清单已完成并移除，P02 桌面验收继续保留；没有更新桌面版。记录：`docs/verification/project-folder-cleanup-2026-12-14.md`。

- [x] FOLDER-6｜删除历史隔离环境中 1,189 个有对应源码的 Python 字节码缓存（14,988,398 字节）及 180 个空缓存目录。1,778 个保留文件的大小与 SHA-256 均一致。四个无源码测试夹具、未完成清单、交付与失败证据保持原位。见 `docs/verification/project-folder-cleanup-2026-12-14.md`。

- [x] CONTRACT-FOCUS-1｜按现有独立窗口和菜单交互验证 Space、搜索结果定位和跨看板多选。四项定向原生契约合计 6/0/0（含初始化和清理），保留真实按键、目标身份和消费结果断言；不代表真实目标应用的焦点交接已验收。
- [x] CONTRACT-VISUAL-1｜修正窄窗内建看板标题被图标挤压的布局，并核对工具栏焦点、隐藏手柄与无标题链接的可见性断言；组件 46/0/0、基础 CTest 4/4。独立弹层桌面验证已分类，不将专项通过扩写成全局通过。详情见 `docs/verification/motion-desktop-release-2026-12-13.md`。
- [x] CONTRACT-MENU-1｜两次鼠标都命中同一编辑项，第二次出现取消信号。当时首次表单尚未完成显示就已提交。等首次表单完全显示后再填写，保留两次真实触发及持久化断言。D3D11/basic、关闭垂直同步的单方法复核 3/0/0，见 `build/contracts-20261215/native-focus-15604c8b596c4adcbd22029dc368973a/`。
- [x] CONTRACT-RENDER-1｜D3D11 组合卡片截图的 4198 个区外变化像素都来自首尾卡片的描边。等待五张卡片描边宽度与颜色达到目标状态后，两组均为区外 0、区内 4172。原生 basic/no-vsync 37/0/0 和 8/0/0。默认渲染私有桌面的两项动画超时另记，不改变应用设置。
- [x] CONTRACT-OFFSCREEN-1｜离屏插件会把焦点留给刚关闭的子菜单。仅在该条件下请求激活其可见父窗，待父菜单取得焦点后发送一次 Space。两个搜索回跳均检查卡片活动焦点。1200×1000 全套 286/0/7，私有桌面原顺序两组 37/0/0 和 8/0/0，四项基础 CTest 通过。四个 OCR 跳过行已另按要求独立跑通。详见 `docs/verification/motion-desktop-release-2026-12-13.md`。

当前切片的核查结果与实施范围（2026-12-15）

- 原生 240×200 DIP 空搜索、筛选可用时，内建看板“剪贴板”需要 42 DIP，实际仅 34 DIP，已经复现真实截断。允许修改 `qml/PanelToolbar.qml` 和现有工具栏、卡片及面板测试，同步两层 README 和验证记录。
- 窄窗内建按钮在容纳不下图标和文字时保留文字与点击区。自定义看板色点、普通宽度、搜索输入空间、数据和设置保持原样。
- 手柄校验透明度终态及实际像素，筛选按钮参与 Tab。无标题链接首匹配隐藏 `cardImage` 说明已获运行实证，改为检查可见链接和域名。
- 私有桌面默认渲染循环曾出现焦点描边、手柄和横滚动画停在起点。基础循环并关闭垂直同步时三项通过。保留真实滚轮、停止、完整揭示和点击断言，不改日常程序渲染设置。
- 使用独立 profile、合成数据、开发构建与组件测试复验，保留默认渲染路径差异。已保存九份修改前校验副本于 `build/contracts-20261215/source-snapshots/visual-preserved/`，不重置或批量暂存现有改动。

交接：文件夹整理已完成；2026-12-15 收尾再次按既有摘要核对 784 个受保护路径，零差异。未完成清单、已有源码改动和红测证据保留，不继续扩大清理范围。
- 原始独立弹层与菜单基线 5/8/0 保留在 `build/contracts-20261215/focus-baseline-09dddabd2c4b4a76b5a1e400dbcb2c10/`。四项菜单/搜索定位/跨看板多选定向原生契约 6/0/0，见 `build/contracts-20261215/native-focus-716897ac9e0b45319ee7cce3de6bcc5e/`；同筛选沙箱内曾因创建看板拒绝访问而失败，不能据此把其余失败都归为环境问题。
- 工具栏焦点、搜索宽度、链接预览三组 QML 最初分别为 30/0/0、42/0/0、4/0/0；最新四主题搜索宽度为 46/0/0，日志在 `build/contracts-20261215/visual-contracts-20261215/` 和最新原生契约目录。
- 最新 240×200 DIP 窄窗修复使内建看板隐藏挤压标题的图标/标记；自定义看板色点保持显示。离屏定向菜单/清理/字体/卡片组合 6/0/0；边界脚本与四项基础 CTest 均通过。更新证据见 `docs/verification/motion-desktop-release-2026-12-13.md`。
- 原始 36/1/0 的卡片用例在另一组六项中位于首位时通过，该组为 7/1/0。复核后两组区内变化依次为 4172、4170，区外均为 0。原始日志 `build/contracts-20261215/native-focus-62251c13ce5047f0b46c1743fc59730d/`、`native-focus-df8b5b14d96a4d0382f3ec8dbcb1e7a6/` 与复核证据均保留。
- 早期工具栏和链接失败记录保留在 `build/contracts-20261215/native-focus-265bdcb1c37e4e8593237a827198142b/` 和 `native-focus-5d92bc0f180243829777b811674bfd84/`。工具栏、手柄和可见链接已纳入新的原生组合。私有桌面默认 D3D11 与垂直同步下的动画超时、动画未完成立即提交重开和日常桌面体验均不能由上述结果推断。
- 前序诊断发现窄窗内建中文标题的真实宿主截断，已由 `qml/PanelToolbar.qml` 和工具栏测试中的条件标记隐藏行为收敛。最新 `tst_toolbarSearchWidth.qml` 在浅/深/高对比主题合计 46/0/0；不更改过滤逻辑、搜索空间、焦点或自定义看板色点。桌面版未更新。

- [x] FOLDER-5｜清理三份历史 Release 源码副本中的 627 个编译对象/依赖文件（1,298,110,856 字节），保留源码快照、发行包、回滚和其余材料；核对 5,244 个非候选文件元数据无变化，详见 `docs/verification/project-folder-cleanup-2026-12-14.md` 与 `build/cleanup-20261215/`。根层没有新的明确安全删除项；未改功能或更新桌面版。

- [x] CONTRACT-GEOMETRY-1｜收敛五项卡片/主题契约到当前有意布局。保留卡片方形、独立滚动条预留、选中边框不遮挡、主题角色和高对比完整可见性；不放宽视觉断言，不改 QML。五项定向宿主契约 7/0/0，边界检查及四项短 CTest 全过。证据 `build/contracts-20261215/geometry-verified-0e0b20d38b0a4040ab654b8812beea28/`。

- [x] CONTRACT-ISOLATION-1｜修复清空历史与编辑保存契约的跨轮 profile 残留。清空测试仅清理其专属内建看板目录，编辑测试使用唯一类别后缀；保留真实产品门禁与删除失败断言。新 profile 连续两轮均为 4/0/0，证据 `build/contracts-20261215/isolation-ecac69cf175b4fd4934119840dcd805e/`。

- [x] FOLDER-4｜清理 `build/p04ad`、`build/p04ak/repair-build`、`build/p04aa-editor-header` 中 765 个旧编译中间文件，共 1,840,162,935 字节。三处保留的 1,253 个文件大小和摘要均未改变，历史 EXE、诊断入口、配置、测试证据、当前开发构建和交付材料均保留。02:02 复算 `build/` 约 22.71 GiB，跳过 5 个重解析点。详见 `docs/verification/project-folder-cleanup-2026-12-14.md`。

## 退役构建残留清理（2026-12-15）

- [x] FOLDER-3｜精确删除 `build/dev` 内已退役 MCP/写作目标的桥接 EXE、专属生成目录与过期对象，共 31 个目标、69 个文件、38,792,032 字节；当前生成配置引用为 0，删除前保存逐文件摘要，删除后 10 个受保护构建/测试路径摘要无变化。当前 MPaste、共享 autogen、失败证据、历史发布包和未完成清单均保留，未提交或更新桌面版。

## 动效边界收敛（2026-12-15）

- [x] MOTION-BOUND-1｜卡片布局与显示过渡分离，保留滚动原点。离屏缓存卡片在二次插入后透明度卡在约 0.21 的问题已复现并修复。主面板源 QML 26/0/0，独立复核通过，开发版已重建。
- [x] MOTION-BOUND-2｜浮动 Stack 在进退场中关闭动效时立即归终态，反转、隐藏保留、关闭清空及清空后淡出中关闭动效均通过隔离组件验证 8/0/0；保留不可激活窗口标志，真实 Windows opacity 合成与焦点仍待桌面验收。

方案：
1. 允许修改 `qml/Main.qml`、`qml/FloatingPasteStack.qml` 与对应 Quick 测试；同步两层 README 和验证记录。
2. 允许新建浮动 Stack 动效测试及本轮 CSV；不触碰数据、配置格式、安装器、真实历史和日常进程。
3. 卡片真实布局坐标由 ListView 管理，过渡只作用于私有显示变换；默认保持 18 DIP 与现有时长。
4. 浮窗关闭动效时停止 opacity 动画，显示态归 1，退场态归 0 并隐藏；不延迟队列清空。
5. 保留淡入反转、独立窗口和不抢焦点标志；不增加设置项或改变消费逻辑。
6. 当前文件已有未提交改动；本轮定点补丁前保存逐文件快照到 `build/motion-boundaries-20261215/`，保留原暂存状态。
7. 先运行真实组件红契约，再修实现并运行相邻 QML/宿主契约、边界检查与独立复核。
8. 真实桌面合成、物理 DPI 和目标应用焦点仍单列；未通过新版本门禁前不替换桌面安装版。

交接：项目文件夹整理后完成了离屏缓存卡片回归，主面板、浮动 Stack 和卡片反馈分别通过 26、8、22 项。重建开发版后两项宿主契约含初始化和清理 4/0/0，四项短 CTest 通过。测试日志需写在新建空 profile 外层。全量应用契约未重跑，桌面版未替换，见 `docs/verification/motion-desktop-release-2026-12-13.md`。

## 项目文件夹整理收尾（2026-12-15）

- [x] FOLDER-8｜已盘点新增过程残留并清理 P15t 历史源码快照中 305 个重复包文件及一份等同便携 ZIP，共 306 项、104,175,260 字节。将活动提示验证目录的 5 个工作流状态文件摘要核对后归档；更新本机 build 导航和整理记录；失败现场与未完成前端改动保留，没有继续改动前端或打包。

- [x] FOLDER-2｜删除根层 5 个旧 Qt 插件目录（9 文件、2,798,248 字节）、全 DONE 动效清单与临时技能状态；修正旧生成树数量和统计。779 个受保护路径核对无变化，当前开发构建、失败测试日志、交付/回滚、Qt 供应链和未完成任务均保留；桌面入口/摘要核对一致，未启动日常应用。

交接：根层插件与包内同名插件目录用途不同；`screenshot/` 属受 Git 跟踪项目材料，根 Qt DLL 属供应链输入，均保留。文件摘要和只读审计凭据见 `build/cleanup-20261215/`，正式清理范围见 `docs/verification/project-folder-cleanup-2026-12-14.md`；保留工作区现有未提交工作，未提交或推送。

## 项目文件夹整理与纯剪贴板交付（2026-12-14）

- [x] FOLDER-1｜完成 P15aa 纯剪贴板 Release/Quick 的桌面入口核验与交付目录瘦身；删除已核对的源码快照和嵌套编译树，保留归档、清单、许可证/Qt 材料、包目录和可回滚安装状态。未启动或关闭日常实例、未动真实剪贴板/历史/配置。报告：`docs/verification/project-folder-cleanup-2026-12-14.md`、`docs/verification/p15aa-pure-clipboard-release-2026-12-14.md`。

交接：桌面快捷方式当前目标 SHA-256 `7F55488849EA347C4C0BC184F02B991A13B10A9A2B362D8CA439F687B105641D`，参数 `--ui=quick --show`；包与安装树 307/307 项一致，9 档 ICO 与 EXE 内资源匹配。桌面目视验收仍未运行，许可材料状态仍为 `partial`。

## Paste 面板视觉断层（2026-12-14）

- [x] VISUAL-1｜统一 transient 表面语义与 Stack 双宿主外壳。将设置/表单/Stack 的背景、边线、圆角和字体通过 `PanelTokens` 表达；主 Stack 与浮动 Stack 共用表面/圆角/内边距，保留各自内容密度；预览与富文本编辑继续使用独立的大气泡层级。

方案：
1. 范围限于 `PanelTokens.qml`、Quick 主面板/浮动 Stack、颜色/OCR 表单和 `qml/README.md`。
2. 添加 form surface/radius/padding 与 Stack surface/radius/padding token，避免复制魔数。
3. 主 Stack、浮动 Stack 共用暖色/主题卡片表面、边线和 18 DIP 圆角。
4. 表单弹层迁移到统一的 form surface，保留紧凑尺寸和当前内容布局。
5. Stack 行高按两种宿主的信息密度保留差异，统一行圆角、字体族与标题字重。
6. 不改变预览/富文本专属暖色气泡、不改变交互焦点、队列消费或模态策略。
7. 验证 QML 相关定向契约、`git diff --check`，并报告未执行的桌面目视验收。

交接：独立复核 PASS；剪贴板设置、清理确认、动效设置、颜色/OCR/归档看板和主/浮动 Stack 均使用角色化表面与圆角。剪贴板、动效和颜色弹层的根/说明/选项字体显式绑定 `uiFontFamily` 与字号 token，避免 Popup 默认字体传播差异。表面边线颜色和真实桌面材质仍需用户重开后目视确认。

## Paste Stack 焦点与历史清理（2026-12-14）

- [x] STACK-1｜按用户决定不实现“清空历史撤销”；保留清空前保护与 Stack 最近消费撤销。隔离契约验证浮窗不接收焦点、连续收集与消费撤销；真实 Windows 前台/焦点交接仍只能由用户桌面重开后验收，不能把 Qt activeFocus 当作 Win32 结论。
- [x] CLEAN-1｜只删除已核对的空临时目录、失败打包结果和过期过程输出；保留所有源码改动、报告引用的构建证据、回滚包、工具链与用户数据。

交接：Paste 官方清空历史不可撤销；Stack 的撤销只针对最近消费，二者不混同。`quickClipboardPreferencesAndFloatingQueue` 隔离运行 3/0/0，三个 Stack session 契约合计 5/0/0（offscreen，合成条目，未访问日常剪贴板）；`build/dev` 增量构建成功，清空保护契约 3/0/0；详细证据见 `docs/verification/paste-stack-focus-2026-12-14.md`。已删除两个空 `build/p04au` 临时目录、两个仅含受限环境失败 JSON 的旧打包目录、根目录 8 张未引用截图、已完成 `P02f4 Alt V TO DO list.csv`，以及 7 个旧 `dec04` 隔离构建目录和 9 个日志。设置页入口已修正为“图片与 Office 图像”；本轮未重新打包或改桌面快捷方式。

## Paste 三项体验收敛（2026-12-13）

- [x] PASTE-CLEAR｜剪贴板设置提供二次确认清理；历史/收藏未就绪、条目仍加载或保存、收藏指纹不确定时拒绝执行。固定项、收藏与自定义看板保留，反馈逐项删除结果。
- [x] PASTE-SEARCH｜搜索即时筛选，筛选建议只应用现有类型/来源/日期/看板条件；`Ctrl+F` 聚焦，Escape 先清词保留条件、再收起。未加入设备筛选。
- [x] PASTE-OCR｜说明本机自动识别新图片与 Office 项图像、历史补识别、全文搜索及定位关系；单张手动识别仍沿用原后端设置。

三项定向验证通过：三组 QML 81 项、宿主契约 9 项、清理契约 3 项、CTest 4 项。Release/Quick 已安装并核对 307 个文件、快捷方式参数与哈希；没有启动、关闭或重启日常实例。多屏按用户决定暂缓，桌面目视验收未执行。报告：`docs/verification/triad-experience-convergence-2026-12-14.md` 与 `docs/verification/paste-mac-parity-2026-12-13.md`。

## 本地剪贴板八项增强（2026-12-13）

- [x] CLIP-1｜定时暂停采集及倒计时、默认纯文本与临时反转、数字快捷键修饰键及按住提示。恢复后重启仍跳过旧剪贴板。
- [x] CLIP-2｜指定看板和自定义日期组合筛选，提供常用时段，接入现有搜索标签与清空操作。日期按本地日历处理。
- [x] CLIP-3｜截图拖出为 PNG 文件，取消时回收。链接使用已有元数据增强预览和复制操作，不内置浏览器。
- [x] CLIP-4｜本地自动 OCR 与可选历史补识别、查找和命中高亮，保持已有远端选项的隐私边界。跨进程缓存契约通过。
- [x] CLIP-5｜独立浮动队列、连续收集及逐项快捷键、消费反馈和队列纯文本，保留排序撤销和拖放。
- [x] CLIP-6｜八项增强通过隔离回归与独立复核，Release Quick 已安装并逐文件对比；桌面入口/哈希核验通过，保留旧版回滚并清理本轮临时目录。日常旧实例未触碰，桌面目视验收仍待用户重开确认。详见 `docs/verification/clipboard-enhancements-2026-12-13.md`。

## 面板动效、品牌与功能对照（2026-12-13）

- [x] MOTION-1｜显隐使用同一条可反转的透明度曲线，轻滑只移动内容，缩放以底边为轴。首轮组件 13/0、宿主 11/0，实机焦点仍需验收。
- [x] MOTION-2｜面板支持关闭、淡入淡出、轻滑和缩放，三档时长、模拟预览与控件反馈开关随改随存。弹层只淡入，关闭与焦点交接同步。九组 QML 182 项及四项 CTest 通过，Space 菜单激活依赖原生窗口环境，独立 Win32/D3D11 契约通过。
- [x] BRAND-2｜暖橙夹板图标已进入 Release Quick，桌面 EXE 摘要前缀 `978BEA569015`。九档图标与 ICO 逐帧一致，安装与回滚各 307 个文件已核对，旧进程未重启。
- [x] PARITY｜按官方帮助与当前源码区分已具备、部分具备、建议补齐、范围外和待验收。优先考虑定时暂停、看板和日期范围筛选、默认纯文本。见 `docs/verification/paste-mac-parity-2026-12-13.md`。

交接见 `docs/verification/motion-desktop-release-2026-12-13.md`。Space 激活须在原生菜单窗口验证，重复编辑测试要等窗口重新激活。已清除本轮临时文件，按用户要求保留工作区改动，未提交或推送。

## Paste 产品收缩与前端继续收敛（2026-12-13）

- [x] PASTE-REDUCE｜移除本地写作、相关查找与 MCP 入口、服务、bridge、专用测试及打包依赖。旧功能配置和凭据不读取、不删除；普通搜索、历史和编辑撤销保留。
- [x] PASTE-ICON｜采用原创蓝紫叠页剪贴板图标，同步 SVG、PNG、ICO。打包及安装 EXE 的九档图标资源与 ICO 逐帧一致。
- [x] PASTE-FRONTEND｜P04ax/ay 收敛普通浅色编辑区底色、边框、选区和光标；编辑器 18 项、动效 9 项通过。整屏差异与实机验收仍开放。
- [x] PASTE-DELIVERY｜Release/Quick 已安装，桌面快捷方式、图标、摘要与包内 307 个文件核对通过。保留 P15z 和旧 r4，已清理 4,817 个过程文件。

交接：退役参数须在单实例转发前拒绝，打包时拒绝残留 bridge；这不影响保留旧安装回滚。安装与进程切换是两件事，详见 `docs/verification/paste-clipboard-desktop-release-2026-12-13.md`。

## Paste 前端剩余差异（2026-12-12）

- [x] P04av｜接续 P04aa，定向核对大预览的整屏余差，先固定浅色、深色及短工作区合成截图，再收敛有证据的头栏/正文布局差异；保留原图懒加载、只读选择、焦点恢复与工作区夹限。普通浅色、非 Compact 预览已复用编辑气泡暖色外壳/暖白正文语义 token；Debug/Quick/Tests 构建与预览相关契约 6/0/0，见 `docs/verification/p04av-expanded-preview-surface.md`；L1 `7a977cb`。P14n 动效及 P04ap 非 DWM 材质继续后排。
- [x] P04aw｜普通浅色、非 Compact 富文本编辑气泡关闭 Popup 遮暗，保留 modal/focus 与深色、Compact、普通文本、重命名、高对比回退；Debug/Quick/Tests 构建、浮层契约 3/0/0、编辑器焦点 11/0/0，见 `docs/verification/p04aw-editor-dim.md`；L1 `329d017`（amend 前）。真实桌面与物理 DPI 未验收，P14n 动效及 P04ap 非 DWM 材质继续后排。
- [x] P04at｜Quick 默认停用 Acrylic，保留圆角表面与显隐生命周期；Debug 定向契约通过，未更新 Release。详见 `docs/verification/p04at-default-no-acrylic.md`；L1 `29c77b6`。
- [x] P04aq｜编辑气泡头栏固定为常规/Compact 32/28 DIP，正文区取得剩余高度；编辑器 11/0/0、宿主 3/0/0。详见 `docs/verification/p04aq-rich-text-editor-header.md`；L1 `fbcaf2d`。
- [x] P04ar｜卡片菜单补齐图标与操作名列，保留动作身份和顺序；定向契约 4/0/0。详见 `docs/verification/p04ar-card-menu-columns.md`；L1 `8102172`。
- [x] P04as｜菜单快捷键作用于捕获条目，Space 激活当前菜单项；定向契约 4/0/0。详见 `docs/verification/p04as-menu-shortcuts-handoff.md`；L1 `5aa350f`。
- [x] P04au｜搜索胶囊整合类型、来源和时间筛选，窄窗 Tab 可完整揭示标签；宿主 3/0/0、组件 9/0/0。详见 `docs/verification/p04au-search-filters.md`；L1 `6be69de`。
- [x] P15z｜将当前源码打包并安装为日常 Quick Release，清理本轮测试/构建/打包过程文件；桌面快捷方式与 `current.json`、安装 EXE、包内 EXE 摘要一致，旧 r4 保留。桌面视觉验收未运行，详见 `docs/verification/p15z-desktop-release-2026-12-13.md`；L1 `c2ca3a7`。

当前前端优先队列：之后复核 P04aa 其余可拆分页面差异及 P14n 动效。背景磨砂效果遵循用户决定，后续只评估非 DWM Acrylic 方案，不继续当前 Acrylic 路线。

### P04au 经验与交接（2026-12-13）

- 窄窗真实 Tab 暴露来源标签宽于固定视口的问题；现按焦点标签扩宽搜索胶囊并保留查询空间。宿主 3/0/0、组件 9/0/0；Debug 已验证，未生成 Release 或更新桌面入口。详见 `docs/verification/p04au-search-filters.md`。

### P04as 经验与交接（2026-12-13）

- Debug/Quick Tests 构建 exit 0；私有桌面定向契约最终 4/0/0，8277 ms，日志 `build/p04ak/run-768de87bfa624c7092c2be2bb0975fae/profile/artifacts/application-contracts.txt`。F2、Ctrl+E、Ctrl+Z 均激活唯一 Shortcut、关闭菜单，并验证目标身份和焦点恢复；Space 在浅深主题均触发当前菜单项并打开富文本编辑器。
- 前序快捷键失败是契约错误：`int` 键值让 `QTest::keyClick` 命中字符重载，诊断日志键值为 49（字符“1”）；类型改为 `Qt::Key` 后发送真实 F2。Space 夹具已先 `saveItem()` 再检查可重读的 `canEditRichText`。不再据旧错误更换 Shortcut 所属位置；未更新日常 Release 或桌面入口。

## Paste 面板圆角材质原型（2026-12-12）

- [x] P04ak–P04ao｜验证独立圆角背景 HWND、扩展帧移除、HRGN 重提交、System Backdrop 与 NoBackdrop 对照。原生契约通过，但用户目视确认 Accent 和 System Acrylic 仍出现直角块，决定停止当前 DWM Acrylic 路线。`-WithoutAcrylic` 会隐藏背景 HWND；`-NoBackdrop` 预览未形成目视结论。日常 Release/桌面入口未更新。完整诊断见 `docs/verification/p04ak-rounded-material-diagnosis.md`。

后续若继续磨砂效果，仅评估非 DWM Acrylic 的自绘/合成路线，不重开当前 DWM 试错，除非用户重新要求。

- [ ] P04ap｜后续评估非 DWM Acrylic 的圆角磨砂实现方案，先比较应用自绘/合成的可行性、性能和桌面采样边界，再决定是否制作原型；当前仅登记，不在本轮实施。

> 更新于 2026-12-15（项目文件夹过程文件复核与清理）。长期架构见 `.agent/patterns.md`；历史切片总表见 `docs/superpowers/plans/2026-12-06-paste-remaining-slices.md`。本文件仅放当前交接与 L1 索引，历史切片细节回正式报告、提交和原始日志核对。

## 当前工作区与用户决定

- 实施根 `D:/Projects/Cpp/MyPaste`，分支 `codex/p01-windows-isolation`；旧 C 盘 P05g 隔离树按原状态保留，以 D 盘主工作区为准。
- 2026-12-14 过程清理追加删除 `build/` 内 92 个已核对无引用的合成/可重建条目（3,708 文件、149,031,482 字节）：`p01-run-*`/`p01-manual-*` profile、旧测试 EXE、旧日志和 Qt 文档 HTML。`build/dev`、发布/回滚、Qt 供应链、`p03m`、`p17-runtime`、`*before*`/`*merge-resolved*`/冲突快照均保留；详见 `docs/verification/project-folder-cleanup-2026-12-14.md`。
- 2026-12-14 过程清理再删除 `build/` 根目录 61 个未引用的 `*build*.txt`/`*.diff` 文件（2,483,836 字节）。严格排除了 `before`、`merge-resolved`、`conflict`、`premerge` 快照和文档/源码引用；`p17-runtime`、`p03m`、`p04ad`、`p04ak` 等大目录仍待逐项证据审计，未盲删。详见 `docs/verification/project-folder-cleanup-2026-12-14.md`。
- 2026-12-14 过程清理再删除 `build/` 根目录旧 CMake/Qt 生成树 10 个目录（811,109,386 字节）：`CMakeFiles`、已失效目标的 `*_autogen`、`Testing`、`.qt`、生成的 `translations`。当前 `build/dev`、发布/回滚包和报告引用的历史二进制均保留；删除后 10 个路径核对不存在，未运行 `MPaste`、CTest 或构建进程。

- 2026-12-14–15 动效切片：`qml/Main.qml` 主卡片 `ListView` 新增受 `tokens.motionEnabled` 与 `panel.motionDuration` 控制的 add/remove/displaced 过渡；`qml/FloatingPasteStack.qml` 新增可反转淡入/淡出，区分隐藏保留队列与关闭清空队列。私有工具链实际存在于 `%LOCALAPPDATA%/MyPasteDev/toolchains`，Qt 6.11.2 / MinGW 13.1 / CMake 3.31.6 的 `build/dev` Quick+Tests 构建通过；QML 动效 15/0/0，浮动队列与工作区几何宿主各 3/0/0。offscreen 不执行真实窗口 opacity 合成，不能据此认定桌面动画曲线已验收；新卡片位移及运行中减少动画的边界仍随 P14n 追踪，未重新打包安装。详见 `docs/verification/motion-desktop-release-2026-12-13.md`。
- 2026-12-15 较早完整 CTest 曾有三项失败，随后同一工具链复跑为 4/5 通过，仅全量应用契约失败（269 通过、17 失败、7 跳过）。其中两个设置方法在既定短屏配置下定向复跑 4/0/0，不能据此改写全量结果。较早的全量日志见 `build/motion-boundaries-20261215/ctest-all.log` 和 `application-contracts-full.txt`。最新开发版的四项短测试均通过。
- 2026-12-15 卡片几何、主题与高对比五项宿主契约收敛。横向滚动条使用固定 8 DIP、上方 gap 4 DIP 和 bottom margin 12 DIP，测试现在验证 viewport/list 差值与 selectionOutset 联动、surface/list 底距包括滚动条保留区、卡片方形和紧凑尺寸按实际列表高度；表面比较主面板 token，恢复角色包含主面板表面系列。高对比恢复前等待异步 fallback icon Ready，保持卡片标题色完整恢复断言。五项合计 7/0/0；四项短 CTest 与边界检查通过，未改 QML。
- 2026-12-15 清空历史与编辑保存契约的第二轮失败已证实为固定 test profile 残留。清空测试现在只清理 `RuntimeProfile::dataDir()` 下的 `Clipboard`、`Stared` 目录，编辑测试使用唯一类别后缀；同一新 profile 连跑两轮均 4/0/0。增量构建、边界检查和四项短 CTest 均通过。产品清空/编辑逻辑未改。
- 用户要求尽快收尾并已授权 de-entropy 全局重构；DE01–DE05 已完成，旧前端切片保持暂停。当前切片在 `codex/p01-windows-isolation` 主工作区独立提交；下列旧项只作交接，不自动续做。
- 最近前端收尾：P03l/P03o/P03p/P03m 已完成各自批准范围，P03j/P03k/P04z 为前序基线；这些完成状态不代表官方逐像素等价或整体验收。
- P04ac 非 Compact 普通浅色富文本编辑气泡已完成定向原型并部署到日常 Quick Release：当次版本 `20261210-160004-e4a322e00b80-a5eebd12498e405e9ec8ba17a198495f`，SHA-256 `E4A322E00B80FBB228DBD91312573907742256F3FD1A8FB60729DBC792EB7E34`，当次桌面快捷方式已核对指向此版本并传入 `--ui=quick --show`。上一版本保留；隔离 Release 启动 19 个 Qt 模块均来自包内。原型截图和部署记录见 `docs/verification/p04ac-rich-text-editor-bubble.md`；日常实例未启动，DWM Acrylic、GPU 阴影及物理 DPI 仍未验收。
- 历史 Quick Debug 基线 P03m r5：exit0、252768ms、有效 x64 MZ/PE；组件 37/0、6/0、22/0，宿主视觉 11/0、输入 9/0，普通浅色同前序截图 0 变化像素。696 源码冻结与六项保护保持，登记进程退出，独立审查 PASS；证据 `build/p03m/approved-20261208/`。当前主面板 Debug 见下方 P03s，未发 Release。
- 本地 Windows Quick Release 当前安装为纯剪贴板精简版 `20261214-121254-7f55488849ea-1c71b8cf78ce4ab2ba7df4c61ea8ad49`，SHA-256 `7F55488849EA347C4C0BC184F02B991A13B10A9A2B362D8CA439F687B105641D`，桌面参数 `--ui=quick --show`。安装切换已读回核验；不主动切换或关闭运行中的日常实例，桌面视觉与 DPI 待验，许可材料 `partial`。上一版 `303B1D...` 及更早版本由安装器状态链保留回滚。详见 `docs/verification/p15aa-pure-clipboard-release-2026-12-14.md`。
- P15x/P04aj/P03aa/P03ab 最终已安装 Release r4：版本 `20261211-130255-fd7c4060ea3c-a356a67605eb469d91d288a6a93aaab1`，SHA-256 `FD7C4060EA3C7BFBF766A2652DDA9EB74D8E487001C16A7000F868B8E0EAED7C`；当前入口 `--ui=quick --show` 已逐字节读回对齐。版本链保留已安装 r2、P15w 与 P15v 回滚。r2 项目源码 ZIP 有一行旧字体策略文案，r4 从提交快照重打包后已更正。私有桌面 8 秒 smoke 中 19 个 Qt 模块全来自包内，测试结束仅终止本轮 PID 15276；日常实例未运行或操作。许可材料仍 partial，DWM 桌面目视仍 not_run，详见 `docs/verification/p04aj-p03aa-p03ab-feedback.md`。
- P18 同步、共享、配对及后续加密/撤权范围已于 2026-12-06 取消，专用源码/入口/设置/契约已移除；旧报告只供历史追溯。

### P15z 经验与交接（2026-12-13）

- 安装器切换 `current.json` 与桌面快捷方式时不会热更新运行中的实例；`RequiresRestart=true` 只能交给用户下次正常退出后生效，核对时应同时记录新入口和旧 PID 路径。
- 过程清理按报告引用保留两组 P04av 关键截图、契约日志和 `run-contracts.ps1`，删除完整构建树、旧基线、临时 profile、Release staging 与技能状态目录；未触碰安装当前/回滚版本、用户数据或日常进程。

## Paste 面板第三轮实机反馈（2026-12-11）

- [x] P04aj｜修复圆角外直角残影：Quick 自绘窗口关闭原生非客户区阴影，Windows 入退场取消 QML 表面整体位移，避免原生 region 错位；私有桌面圆角/DWM/窄窗契约 5/0/0，DWM 最终桌面像素仍须用户重开后观察。
- [x] P03aa｜卡片正文沿用宿主实际解析的苹方字体与 Medium 字重，移除单独的 Segoe UI 覆盖；QML 卡片 41/0/0、宿主字体契约通过。
- [x] P03ab｜参考 MyDockFinder 的 Shell 256px 缓存证据，为旧历史补足正在运行 DeepSeek Harness 的真实 EXE 高清帧升级；仅精确像素匹配、仅显示缓存，不改历史文件。
- [x] P15x｜最终 Release r4 及源码 ZIP 均包含已修订字体说明；桌面入口、安装记录和包内 EXE 摘要一致，保留 r2/P15w/P15v 回滚。定向测试与隔离 smoke 通过；日常实例未运行或操作。最终 DWM 目视、物理 DPI 和许可完整度仍未验收，详见 `docs/verification/p04aj-p03aa-p03ab-feedback.md`。

## 过程文件与旧版本清理（2026-12-11）

- [x] C02｜移除 4 个无状态链引用的旧版本、3 个完成的隔离 profile 和 191 个可再生成构建目录；归档并校验 225 份诊断材料，共净释放约 14.1 GiB。保留 5 个受管版本及安装状态链、当前/回滚 EXE、桌面入口、关键构建和未完成任务证据；54 个原工作区文件按原字节恢复。未启动日常应用或运行构建/测试；后续复用清理过的构建目录需重新配置。详见 `docs/verification/c02-artifact-cleanup-2026-12-11.md`。

## Paste 面板三项视觉反馈（2026-12-11）

- [x] P04ai｜Windows 唯一圆角 panelSurface 铺满 HWND，移除原生窗口内外围留边；Qt mask 与 GetWindowRgn 边界及圆角探针通过。非 Windows 保留留边；契约不等同 DWM 最终像素验收，详见 `docs/verification/p03y-p03z-p04ai-visual-feedback.md`。
- [x] P03y｜移除真实来源/记事本回退图标的额外白色底衬，透明中心像素契约通过；原图自身的白色像素保持原样，不改历史与来源数据。
- [x] P03z｜卡头直接使用实际就绪图标主色，记事本 URL/取色共用一份缓存并完整透传。组件定向 5/0/0、两个 Windows 宿主方法 4/0/0；旧 baseline 字体预期修正后通过，已随 P15w Release 交付。
- [x] P15w｜三项视觉反馈已打包并安装到日常 Quick 版本目录，安装入口与 EXE 哈希读回一致，保留前版回滚；隔离启动与独立交付核对通过。此前隔离的无关文件按原样恢复，保留 stash 作为安全副本；日常桌面材质和物理 DPI 待用户目视。

## 当前用户指定切片（2026-12-10）

- [x] P03t｜卡片右上角应用图标不中断：保留真实来源图标；文本/富文本缺图时显示本机记事本图标，其余状态用随包类型图形兜底。隔离 Debug/Quick、宿主 5/0/0、QML 3/0/0 与启动 smoke 均通过；来源名称、历史文件及 MIME 保持原值，见 `docs/verification/p03t-source-icons.md`。

- [x] P03n 材质前景｜普通浅色面板的投影只画在外侧；实机 D3D11 两处内侧 RGBA 从 (225,213,199,195) 到 (242,230,214,180)，明暗合成对照及可见桌面观察入口见[材质记录](../docs/verification/p03n-panel-material.md)。L1 `abc2a45`（回填 amend 前）。

- [x] P03r｜主面板真实来源图标：Windows 只复制借用图标的像素；普通浅色非短卡、非色值卡的就绪图标使用沿外圆角收口的卡身色底衬。Debug/Quick 和一个定向宿主用例通过，普通浅色变化限五个图标槽；见 `docs/verification/p03r-source-icons.md`；L1 `bd11ecc`（回填 amend 前）。
- [x] P03s｜普通浅色图片卡一体化：缩略图从卡头铺到下圆角，叠加已知原图尺寸，展开仍读原分辨率。四模式像素对照仅普通浅色照片正文变化；[截图与验证](../docs/verification/p03s-photo-card.md)，L1 `eba270c`（回填 amend 前）。原生 Acrylic、投影与真实 DPI 仍归 P03n。

- [x] P03q｜Paste 主面板一体化视觉原型：暖色透明面板与卡片统一暖白卡体只限普通浅色主界面；使用 Windows 系统来源图标和固定原创照片夹具，并断言真实来源图标显示、通用回退隐藏。Debug/Quick 构建与四模式隔离契约通过；真实 Windows Acrylic 模糊、硬件投影和物理 DPI 未验收，见 `docs/verification/p03q-paste-panel-prototype.md`；L1 `b049452`。

## Paste 面板复刻完善切片（2026-12-11）

- [x] P04ad｜Quick Acrylic 保留材质调用并关闭整窗 DWM 扩展帧，避免与 QML 外沿叠成双框；横向滚动条外置到卡片下方，固定预留 12 DIP，窄窗契约同时检查不相交及处于卡片下方。Debug/Quick 构建和 `quickPanelCapturesFixedLightDarkAndNarrowLayouts` 3/0/0，无 QML 警告；原生 DWM 外观仍待实机目视，见 `docs/verification/p04ad-panel-outline-scrollbar.md`。
- [x] P04ae｜移除工具栏“新建文本”和“Paste Stack”按钮，保留看板加号、看板菜单新建文本与 Paste Stack 管理，以及卡片菜单入队行为；同步搜索宽度、焦点顺序和定向契约。Debug/Quick 构建通过；宿主契约 6/0/0、工具栏焦点 28/0/0、搜索宽度 38/0/0；独立 Verifier 与 Skeptic 均 PASS。详见 `docs/verification/p04ae-toolbar-actions.md`；L1 `e0f53ea`。
- [x] P04af｜降低普通浅色主面板前景色层的不透明度，保留暖色 RGB 与既有主题门控；Debug/Quick 构建通过，定向宿主契约的新颜色断言通过，但方法随后在无关的列表底部几何断言失败；独立审查确认失败与 alpha 无关。真实 Acrylic 观感留待本机目视，见 `docs/verification/p04af-acrylic-surface-opacity.md`。
- [x] P03u｜提高卡片真实来源应用图标清晰度，窗口消息、窗口类及 EXE 候选统一选择像素面积最大的图；Quick 按显示器 DPR 请求像素，历史载入上限为 128×128。Debug/Quick 构建通过，隔离来源图与卡片契约 4/0/0；普通模式既有底部几何断言失配后使用项目基线模式验证本片断言。缺图回退、来源名称及 MIME 保持不变，报告 `docs/verification/p03u-source-icon-resolution.md`。
- [x] P03v｜卡片头颜色轻度参考真实应用图标强调色，保留文本对比、无图标旧配色、色值卡及高对比路径；C++ 模型/通知定向契约 55 PASS，QML 卡头混色/前景定向契约 40/0/0。宿主契约命中本片断言后在既有 `cardBottomInset` 几何断言失败，不计作整项通过。详见 `docs/verification/p03v-icon-accent-card-headers.md`。
- [x] P03w｜Quick 面板主窗口字体字重改为 Medium，沿用本机苹方优先及系统回退，不分发字体；定向字体契约 3/0/0，Widgets 全局字体未变。
- [x] P04ag｜Windows 全局快捷键改为 Win+Alt+V；仅迁移旧默认 Ctrl+Win+Shift+V，自定义快捷键保持不变。隔离 profile 覆盖默认、迁移和自定义保存，命令退出码 0。
- [x] P15u｜隔离 Release/Quick 包 `passed=true`，安装版本 `20261210-220156-5169153743ff-d45107125f894f4a8c4fc7f5b4fc1bba`；桌面快捷方式 `--ui=quick --show` 与 `current.json` 指向一致，SHA-256 `5169153743FF3ED838267DB7D89675353261A4B2BF182E91E2777DB3950693A2`。旧版本 `20261210-160004-e4a322e00b80-a5eebd12498e405e9ec8ba17a198495f` 保留回滚，安装器 `RequiresRestart=true`；未启动或关闭日常实例。详见 `docs/verification/p15u-paste-panel-refresh.md`。

## Paste 面板实机反馈（2026-12-11）

- [x] P03x｜EXE 主图标组原生最大帧与历史 64px 内精确匹配升级，仅作用于 Quick 内存显示缓存；历史负载 256px，名称、MIME 与文件不变。三组定向契约内图标方法通过；细节见 `docs/verification/p03x-p04ah-panel-secondary-feedback.md`。
- [x] P04ah｜Quick Windows HWND region 随 `panelSurface` 圆角更新，关闭 Quick 的 DWM 重复圆角/边线。Windows 定向契约含原生 `GetWindowRgn` 验证；Release/Quick 已部署，入口与 SHA-256 对齐。DWM 合成与物理 DPI 待日常重开目视；入退场 Translate 期间遮罩短暂不随动。

## 架构降熵任务池（2026-12-09）

- [x] DE01｜共享层单向依赖：模型、checked 看板操作和发布控制器归 app，声音/目录监听归 utils；迁完 Widgets/Quick/测试调用方并删除旧路径，构建时守卫 app 不依赖宿主目录。
- [x] DE02｜Quick 检索状态所有权：内嵌搜索类提为独立模块，缓存/计时器/取消代次归同一对象；26个方法保持原逻辑，删除旧实现，宿主保留接口别名。
- [x] DE03｜Quick application contracts 按七个责任域拆分实现，保留单个 QTest 类、172 个槽顺序、17 个 `_data` 配对、筛选和单一报告输出；移除不再需要的 MinGW big-obj 设置。Debug/Quick/tests 构建与七分区契约通过，单项 offscreen 设置几何断言仍有环境差异；见 `docs/verification/de-entropy.md`，L1 `9f2ee3d`。
- [x] DE04｜以 `ClipboardBoardSession::service()` 迁移 `ClipboardApplication` 的 6 处调用并删除会话层未使用别名；保留 `ScrollItemsWidget` 的同名适配接口。全库搜索剩余引用均为 Widgets 适配接口；Debug/Quick/tests 构建通过。详见 `docs/verification/de-entropy.md`；L1 `34ec518`（amend 前）。
- [x] DE05｜移除 `QuickPanelHost` 对 `QuickBoardSearchFilter::SearchPeriod` 的类型别名和三个周期常量转发；宿主及四个契约文件改用搜索模型枚举，QML 的 `int` 接口和值 `0/1/2` 保持不变。当前 Quick、测试和应用代码无旧宿主别名引用，Windows Debug/Quick/tests 构建通过；见 `docs/verification/de-entropy.md`，L1 `f94ac70`（amend 前）。

### DE04 经验与交接（2026-12-13）

- `ClipboardBoardSession` 的 service 唯一访问器为 `service()`；同名 `ScrollItemsWidget::boardServiceRef()` 是仍在使用的 Widgets 适配接口，不能按字符串名称一并删除。六处应用层调用已迁移，行为与服务所有权不变；构建通过。详见 `docs/verification/de-entropy.md`。

### DE05 经验与交接（2026-12-13）

- 搜索周期由 `QuickBoardSearchFilter::SearchPeriod` 唯一定义；`QuickPanelHost` 只在 QML 边界转换为既有整数接口。迁移 C++ 契约常量时应引用模型枚举，不改变 `0/1/2` 数值或 QML 元对象签名；Debug/Quick/tests 编译通过，未运行行为测试。详见 `docs/verification/de-entropy.md`。

### [待人工确认]

- Paste Stack 目前只把十六进制文本识别为颜色，普通卡片还识别 `rgb()/rgba()`。若希望 Stack 与普通卡片对文本颜色语法保持一致，复用 `ColorCardBody` 解析器会改变 Stack 当前展示行为；先确认期望范围再实施。`ContentClassifier` 的持久化和类型分类语义不同，保持独立。

## 前端复刻原型切片（2026-12-09）

- [x] P04ab｜隐私设置页浅色视觉原型：以 `build/p03j/references/official-privacy.png` 为布局参考，调整 Privacy 页留白、暖色分组面板、说明层级与忽略应用输入框；复用现有设置行为，不重做全局设置壳。原图是营销合成图，Windows 原生材质、真实 DPI 与像素级验收留待后续。
- [x] P04ac｜富文本编辑气泡整体样式：非 Compact 普通浅色富文本编辑采用 Paste 参考的暖色半透明外壳、暖白正文区与无常驻灰底格式图标；深色、Compact、高对比及编辑/保存行为保持原样。焦点 10/0/0、浮层宿主 3/0/0；已部署本地日常 Quick Release，旧版本保留回退。DWM Acrylic、GPU 阴影和物理 DPI 仍待实机验收，见 `docs/verification/p04ac-rich-text-editor-bubble.md`。实现 L1 `8a101e0`（本次 amend 前）。
## 暂停、阻塞与未验收

- [ ] P03n｜活动桌面上 Windows Acrylic 的背景模糊仍待目视：私有桌面无法还原校准色，不以 GPU 前景代替 DWM 结果。真实多显示器/DPI、唤起与焦点恢复继续暂停。
- [ ] P04aa｜预览、编辑、菜单与设置的整屏样式剩余差异；P04z 已完成其批准范围，总项 P04 仍开放。
- [ ] P14n｜整体显隐、选择、滚动动效视觉收敛；P14 总项的固定机器综合性能矩阵与真实交互仍待验收。
- [ ] P02｜EmEditor 焦点跳至菜单栏、关闭后不恢复，用户要求暂不复测；原生等待取消短锁诊断三轮未收敛。当前配置快捷键 `Ctrl+Win+Shift+V`，物理按键未确认；见 `docs/verification/p02-qml-adapter.md`。
- P17c｜随本地写作移除退出产品范围，不重试。原窄窗焦点/可见性三轮未收敛，UI-01 未通过；未提交源码、24 路径快照及证据保留在 `C:/Users/ADMIN/.codex/worktrees/p17c-handoff/MyPaste`，见 `docs/verification/p17c-current-application-context.md`。
- [ ] P15p｜Actions 工作流登记阻塞：已非强制推送 `03ff112455f2b6cc2405812707961c039ec7b724` 至 origin 同名开发分支并读回；dispatch 404、单工作流 enable 404、仓库 enabled=true 重设 204 后仍零工作流/零运行，三种有限恢复已停止。
  - master 有合法 `workflow_dispatch` 文件；owner 已登录页面的首次启用门禁待核。根目录 `P15p 实际Actions联验 TO DO list.csv` 第二步保持 IN_PROGRESS；恢复登记后才可派发及核验真实 run、Windows/Ubuntu job 与下载产物，独立审查 PASS 只覆盖阻塞交接。见 `docs/verification/p15p-github-actions-registration.md`。
- P15 总项：P15ae 日常安装切换已完成。真实 Actions、完整许可/资源出处/对应源码义务与用户桌面体验仍开放，材料状态 `partial`。本地打包与隔离私有桌面验证不能升级为日常视觉验收或完整公开发行结论。
- P05/P07/P09：系统拖放接收、取消后重拖及 Paste Stack 接收顺序待桌面验收；P06/P08/P10：真实搜索交互、目标程序接收、编辑格式与资源边界仍按各报告保留。
- P11：英文单图、固定清晰中文/混合图片与倾斜词框保存恢复已有定向通过；其他语言、复杂图片、原生选择器、焦点恢复及真实桌面质量待验。
- P13：GNOME Shell 51、Windows 捕获排除与屏幕共享程序联验待验。P16 MCP 和 P17 写作相关验证已随功能移除转为历史记录，不再作为当前版本验收项。

## 经验与交接边界

- P04ak 可见样例（2026-12-11）：后台启动上下文没有可用的前台 HWND，候选筛选阶段也未找到可用遮挡窗口；改为使用屏幕几何后，Qt 能创建样例 HWND，但 CUA 仍不枚举该 HWND。只编译/运行探针不足以验证 DWM 合成像素；需要下一轮从真实交互桌面启动，且只截合成绿色校准区。日志 `stillCovered` 在 null 前台时不可作视觉证据。

- P03n：完整黑色投影会透过半透明面板内部；同一块空白的 GPU RGBA 比仅查 QML 底色更有用。观察 DWM 先核对背景标记，不能用独立窗口前景代替合成像素。

- P03s：软件渲染要等缩略图实际画完再隐藏 Fit 预览；仅断言组件 Ready 或布局坐标不能证明照片可见。尺寸标签独立于完整图片查询缓存，轻载和加载后都不拿缩略图尺寸填充。

- P03r：截图夹具现在经不可见 HWND 两次调用生产取图，不把直接从 EXE 读取图案当成整个采集路径的验证。未改旧历史；真实第三方窗口、Acrylic、投影和物理 DPI 未验收。

- P03q（2026-12-10）：暖色必须留在 `mainPanel*` token，避免编辑器/预览共享表面变色；离屏软件截图不能证明 Windows Acrylic 模糊和硬件投影。固定原创海岸照片与真实来源图标经隔离契约验证，真实桌面材质、投影及 DPI 仍待单独验收，详见 `docs/verification/p03q-paste-panel-prototype.md`。
- P04ac（2026-12-10）：浮层外观门控同时检查主面板主题布局与编辑器自身 Compact 几何；仅看主面板布局会让短编辑窗口误用普通浅色样式。更新后的常规浅色、深色及短窗帧见 `build/p04ac/profile-review-r2/artifacts/`，原生 Acrylic、投影和 DPI 仍待验收。
- P03t（2026-12-10）：系统记事本图通过根属性注入卡片，加载失败/类型图形持续兜底；审查中“未接通 URL”属误报，QuickPanelHost→Main.qml→卡片链已复核。沙箱内宿主契约的 Qt 临时目录无写权限，须走获准隔离执行路径复跑（5/0/0）；离屏截图只证明图标呈现，不证明桌面材质或 DPI。
- DE01（2026-12-09）：共享模型/checked 操作/发布状态机归 app，声音/目录监听归 utils；构建时直接 include 守卫与14条正反探针防回流。Debug+Quick+tests、CTest3/3、35方法59/0通过，完整36方法与基线同75/2（两条菜单空焦点）；独立审查PASS，详见 `docs/verification/de-entropy.md`。
- DE02（2026-12-09）：QuickBoardSearchFilter 独占检索条件、缓存、单在途取消状态和 SearchPeriod；宿主类型/常量别名不增加第二套状态。Debug0、35方法59/0、36方法与原基线逐条同75/2、CTest3/3及两组Verifier+干净Skeptic通过；Focused排除完整定位方法，原菜单焦点和DE03未解决，详见同一报告。
- DE03（2026-12-13）：Quick application contracts 保持单一元对象和运行入口，172 个槽实现分成七个 TU；Debug/Quick/tests 构建通过且不需 big-obj，七分区 9/0/0，定向注册顺序与基线一致。当前 Qt 6.11.2 offscreen 下设置快捷键几何单项仍失败，未证明为拆分回归，详见 `docs/verification/de-entropy.md`；L1 `9f2ee3d`。
- P04ab（2026-12-09）：Privacy 卡片使用页面专属暖色样式，应用排除仍用原逗号分隔读写和 editingFinished 保存；Quick Debug r2 exit0，两个既有设置契约 4/0/0。浅深原型图在 `build/p04ab/run-a00baa2c0ef54a7b8d7e6da8f5ec51a9/profile/artifacts/p04z-light-settings-page-3.png` 与对应 `p04z-dark-settings-page-3.png`；offscreen/software 只核对布局可见性，不代表真实 DPI 或逐像素验收。

- 测试使用合成数据、独立 profile/TEMP、Hidden/offscreen/software 路径，结束只关闭本轮登记进程。禁止占屏、物理输入、触碰真实剪贴板、清空真实历史/配置，以及启动、退出或覆盖日常应用/根目录已有 `MPaste.exe`。
- 原有 `qml.qrc` 改动、P15p/P17c 根 CSV、P07a 未跟踪方案及缓存不属于本次范围；不批量暂存、清理或重置。未完成切片的源码、夹具、日志与冻结副本保留在各交接树，清理授权以 C01 及原报告为准。
- 保持 `.mpaste` 兼容、原始 MIME、懒加载、稳定 ID 和敏感过滤；UI 留在主线程，磁盘 I/O 遵循服务分层。按完整来源身份操作，不用跨板裸 ID 恢复；模型/磁盘版本按精确字节核对，成功通知后重新定位可能已重建的模型。
- Windows offscreen 同时指定平台插件路径，构建走既有脚本注入匹配 Qt/MinGW PATH；QSaveFile 替换前关闭源读句柄，失败保留原数据。
- P03p 最小编译探针确认过沙箱管道拒绝，获准路径构建通过，但未证明 PATH 是旧阻塞的唯一根因。P03m 构建中断可留下坏 EXE，随后增量 exit0 仍不足以验收；必须核对真实链接、有效 PE 与实际宿主。观察器“内存不足”的根因未证实，不能归为 CIM 唯一原因。
- 构建、组件、宿主、截图与真实桌面是不同证据；分轮通过不得写成同一最终二进制全量通过。字体告警单独披露；P03p 的 133 条生命周期/null QWARN 未逐条证明存量，不能统称旧警告。
- 官方全深色整屏参考不足；普通深色 15/19、Compact 16/20 等字阶属工程选择。P03o 换行/字宽等残差仍在报告，P03m 短图片标题遗漏已修复，不再列作待办。原生材质、实际 DPI、物理输入与日常 Release 视觉验收仍未完成。

## 历史决策与踩坑索引（L1）

> 近期条目使用最近 15 次日志中的最终提交；更早细节统一锚定已提交的完整记忆 `b384730:.agent/MEMORY.md`，其中旧 amend 前哈希只作历史线索。按需回 L2，不复制整段日志。

- [2026-12-16] FOLDER-20 收尾唯一遗留的空 `__pycache__` 目录；验证夹具、失败证据、交付包和源码不变 → `docs/verification/project-folder-cleanup-2026-12-16.md:FOLDER-20`。
- [2026-12-16] P15AF-VERIFY-1 字体目录单变量与安装版私有桌面复核收口：三项原契约失败仍保留；精确面板身份下同一 HWND 显隐重显通过，四项安装摘要匹配 → `docs/verification/p15af-quick-desktop-2026-12-16.md`、`build/goal-verify-20261216/`。
- [2026-12-16] FOLDER-15 旧 Release 快照去重：外层交付及当前/回滚安装均保持原样 → `docs/verification/project-folder-cleanup-2026-12-15.md`、`build/cleanup-20261215/folder-15/`（当前工作区未提交）。
- [2026-12-15] FOLDER-14 项目文件夹收尾：仅移除一个经确认的空探针目录，其余历史构建与验证材料缺乏充分删除证据而保留 → `.agent/MEMORY.md:5`、`docs/verification/project-folder-cleanup-2026-12-15.md:33`。
- [2026-12-11] C02 过程文件及旧版本清理：移除无引用版本、完成的 smoke profile 和旧构建中间产物，归档 225 份诊断记录 → L1 `67f4f48`（回填 amend 前） | `docs/verification/c02-artifact-cleanup-2026-12-11.md`；净减少约 14.1 GiB，保留 5 个受管版本及回滚版。
- [2026-12-11] P03y/P03z/P04ai/P15w 透明来源图标、实际就绪图标主题色与 Windows 单一圆角外沿，已安装日常 Quick Release → L1 `a8d3282`（交付记录回填 amend 前） | `docs/verification/p03y-p03z-p04ai-visual-feedback.md`；组件5/0/0、私有桌面宿主4/0/0、两组Verifier与干净Skeptic通过；安装哈希 `023CB1C3ED47B59674E6C42F664772EF379C05FC381DB6FD4B2A8BF8BAF2CB10`，独立入口核对通过；DWM最终观感仍待目视。
- [2026-12-11] P04ac 本地 Quick Release 安装到日常版本目录、切换桌面快捷方式并清理临时测试构建 → commit `3887a34`（本次 amend 前） | `docs/verification/p04ac-rich-text-editor-bubble.md`；SHA-256 `E4A322E00B80FBB228DBD91312573907742256F3FD1A8FB60729DBC792EB7E34`，旧版本仍保留，日常实例未启动。
- [2026-12-11] P04ad Quick 单一外沿和外置横向滚动条 → commit `ac63931` | `docs/verification/p04ad-panel-outline-scrollbar.md`；窄窗布局契约 3/0/0，DWM 实机验收未执行。
- [2026-12-12] P04ar 卡片菜单线图标与操作名列 → L1 `8102172` | `docs/verification/p04ar-card-menu-columns.md`；保留动作身份和顺序，定向契约 4/0/0。
- [2026-12-13] P04au Paste 搜索筛选栏整合与窄窗焦点揭示 → L1 `6be69de` | `docs/verification/p04au-search-filters.md`；宿主 3/0/0、组件 9/0/0；已随 P15z 安装桌面 Release，目视验收待进行。
- [2026-12-13] P04av 展开预览普通浅色表面与编辑气泡暖色一致 → L1 `7a977cb` | `docs/verification/p04av-expanded-preview-surface.md`；预览相关契约 6/0/0，深色/Compact 回退保持，真实桌面与物理 DPI 未验收。
- [2026-12-13] P04aw 浅色富文本编辑气泡关闭 Popup 遮暗 → L1 `329d017`（amend 前） | `docs/verification/p04aw-editor-dim.md`；浮层契约 3/0/0、编辑器焦点 11/0/0，截图确认主面板由压暗灰恢复暖色，真实桌面与物理 DPI 未验收。
- [2026-12-12] P04at Windows Quick 常规路径停用 Acrylic → L1 `29c77b6` | `docs/verification/p04at-default-no-acrylic.md`；已随 P15z 安装桌面 Release，原生桌面观感待目视确认。
- [2026-12-13] P15z 当前源码 Release/Quick 安装与过程文件清理 → L1 `c2ca3a7` | `docs/verification/p15z-desktop-release-2026-12-13.md`；安装哈希 `97E9FCB6DD6F1440A72F17728E90FDFE7D3DF305BA4985AFD44CA0144569C00C`，快捷方式参数 `--ui=quick --show`，旧 r4 保留，PID `29556` 未被操作，桌面视觉验收待用户重开。
- [2026-12-11] P04af 普通浅色常规面板 alpha 由约 72% 降到约 62%，保留暖色 RGB 与主题门控 → L1 `c6cc602`（amend 前） | `docs/verification/p04af-acrylic-surface-opacity.md`；构建通过、契约目标断言通过，后续独立几何断言失败且与颜色无关；DWM Acrylic 未实机目视。
- [2026-12-11] P03u Windows 来源图标从窗口消息/类及 EXE 资源统一取最大像素候选，历史轻载上限 128×128、Quick 按屏幕 DPR 请求 → L1 `cb063cd`（amend 前） | `docs/verification/p03u-source-icon-resolution.md`；最终隔离契约 4/0/0，离屏测试不等同物理 DPI 目视。
- [2026-12-11] P15u Paste 面板七项样式收敛、Release/Quick 安装并切换桌面入口 → L1 `db82253`（amend 前） | `docs/verification/p15u-paste-panel-refresh.md`；安装 SHA-256 `5169153743FF3ED838267DB7D89675353261A4B2BF182E91E2777DB3950693A2`，旧版保留；DWM、物理 DPI 与真实热键未验收。
- [2026-12-11] P03x/P04ah 二次反馈：提高来源图标实际分辨率、消除 Acrylic 双外沿；验证并部署 Release/Quick → L1 `0e69684` | `docs/verification/p03x-p04ah-panel-secondary-feedback.md`；SHA-256 `65403D2FB351F8D9F002E2907D3671DA3EE3141A0B364FE80CA6E2E3BA10B433`；P15u 回滚保留，桌面 DWM 目视待重开。
- [2026-12-11] P04aj/P03aa/P03ab 关闭直角残影、恢复苹方优先卡片正文并补足 DeepSeek Harness 高清候选；r4 Release 与源码说明一起安装 → L1 `ace5e02`（本次指针回填 amend 前） | `docs/verification/p04aj-p03aa-p03ab-feedback.md`；EXE SHA-256 `FD7C4060EA3C7BFBF766A2652DDA9EB74D8E487001C16A7000F868B8E0EAED7C`；r2/P15w/P15v 回滚保留，DWM 最终观感仍待用户重开目视。
- [2026-12-10] P04ac 非 Compact 普通浅色富文本编辑气泡整体表面与工具栏收敛，深色/Compact/高对比回退原样 → commit `8a101e0`（本次 amend 前） | `docs/verification/p04ac-rich-text-editor-bubble.md`；离屏结果不代表 DWM Acrylic、硬件阴影或物理 DPI 验收。
- [2026-12-10] P03t 卡片真实来源图标、记事本显示替代和类型图形兜底 → commit `14d4ffe`（回填 amend 前） | `docs/verification/p03t-source-icons.md`；系统图标只影响展示，隔离 TEMP 写入失败须走获准执行路径。
- [2026-12-09] P04ab Privacy 页浅色原型与双主题预览 → commit `54c3c2b` | `widget/README.md`、`build/p04ab/run-a00baa2c0ef54a7b8d7e6da8f5ec51a9/profile/artifacts/`。
- [2026-12-09] P03m Compact/深色收尾、坏 PE 与恢复记录 → commit `b384730` | `docs/verification/p03m-compact-dark-style.md`。
- [2026-12-08] P03p 普通浅色外描边/裁剪所有权、精确构建与宿主契约命令 → commit `f965dc0` | `docs/verification/p03p-light-selection-outline.md`。
- [2026-12-07] P03o 普通浅色正文 inset、排版残差 → commit `a800ef4` | `docs/verification/p03o-light-card-polish.md`。
- [2026-12-07] P03l 官方参考固定、统一尺度与普通浅色基线 → commit `d93569e` | `docs/verification/p03l-light-reference-alignment.md`、`docs/verification/p03l-pixel-reference-baseline.md`。
- [2026-12-07] P03k 普通约 256/Compact 约 196 DIP 卡片、Fit 与类型布局 → commit `7e95c60` | `docs/verification/p03k-card-layout-and-scale.md`。
- [2026-12-07] P04z 浮动编辑/预览、菜单与设置 → commit `3f63ea4` | `docs/verification/p04z-floating-surfaces-and-settings.md`；r3 夹具失败与相邻分轮记录保留。
- [2026-12-07] P03j 面板比例、导航与双行卡头 → commit `654c6f9` | `docs/verification/p03j-paste-panel-and-cards.md`。
- [2026-12-07] P15t 普通打包入口/Actions 接入 Qt 源码、三 ZIP/七工件 → commit `3cf59c0` | `docs/verification/p15t-ordinary-qt-source-delivery.md`；实际 Actions 及许可 partial 仍开放。
- [2026-12-07] P15s 四项界面修正统一 Release → commit `3196861` | `docs/verification/p15s-current-ui-release.md`。
- [2026-12-07] P07k 看板颜色重复激活保持单选 → commit `0647e15` | `docs/verification/p07k-board-color-exclusive-selection.md`；关闭 P04y 登记的单选候选。
- [2026-12-07] P04y 已选看板颜色键盘焦点 → commit `b017922` | `docs/verification/p04y-board-color-keyboard-focus.md`。
- [2026-12-07] P04x Widgets 详情来源标题 PlainText → commit `589e5c7` | `docs/verification/p04x-details-literal-source-title.md`。
- [2026-12-07] P04w 正文 Tab 保留草稿与焦点导航 → commit `2b5251f` | `docs/verification/p04w-item-editor-tab.md`。
- [2026-12-07] P15r 设置修正 Release → commit `0fb31a0` | `docs/verification/p15r-current-settings-release.md`。
- [2026-12-07] P04v 快捷键实际 NativeText/字体测宽 → commit `e7f3bd2` | `docs/verification/p04v-settings-shortcut-text.md`；首轮完整契约副本缺失仍保留。

- [2026-12-09] DE01 共享层所有权与构建依赖守卫 → commit `6479c68` | `docs/verification/de-entropy.md`。
- [2026-12-09] DE02 检索状态独立所有权、宿主接口保持与同基线结果 → commit `e86fc17`（本次L1回填 amend 前） | `docs/verification/de-entropy.md`。

### 更早的实现与验收入口

- P15p 阻塞、P17c 未提交源码位置与三轮熔断 → commit `b384730` | `.agent/MEMORY.md:68`、`.agent/MEMORY.md:123`；以顶部当前交接为准。
- P12 采集/去重/迁移/懒加载及 checked 删除 → commit `b384730` | `docs/verification/p12-history-capture-integrity.md`；完成里程碑映射在旧记忆 `:269`。
- P07h/i/j 来源隔离与保存结果、P05h 空结果恢复、P06f 延后定位 → commit `b384730` | `.agent/MEMORY.md:356`、`.agent/MEMORY.md:384`；对应报告标题可在原索引定位，禁止跨板裸 ID 回退。
- P10h 完整 MIME 草稿版本、P08c 原来源发布 → commit `b384730` | `docs/verification/p10h-plain-text-draft-revision.md`、`docs/verification/p08c-original-publication-source.md`；跨进程提交窗口及二级降级边界保留。
- P11e/f/g 本地 OCR、多语言候选、倾斜侧车恢复 → commit `b384730` | `docs/verification/p11e-windows-local-ocr.md`、`docs/verification/p11f-tilted-ocr-persistence.md`、`docs/verification/p11g-chinese-local-ocr.md`。
- P14e/f/h 性能基线与压缩轻量长文 → commit `b384730` | `docs/verification/p14e-persisted-search-baseline.md`、`docs/verification/p14f-panel-readable-baseline.md`、`docs/verification/p14h-compressed-light-text.md`；内存收益伴随载入/查询成本，历史比较非受控 A/B。
- P14g/i/j/k/l/m 取消、加载门禁、减少动画及生命周期 → commit `b384730` | `.agent/MEMORY.md:330`；保留文件间协作取消、独立动画 stop 后写终态、纯展示角色白名单与代次保护。
- S00 P18 移除与 S00a 编辑夹具前提 → commit `b384730` | `docs/verification/p18-removal-and-paste-slices.md`、`docs/verification/s00a-edit-contract-preconditions.md`；四项通过分属两轮，删除前二进制动态对照未执行。
- P15f–o/q 许可原字节、Qt 完整源码/配置、来源绑定及 Release 安装/读回 → commit `b384730` | `.agent/MEMORY.md:368`、`docs/verification/p15n-qt-source-and-config.md`、`docs/verification/p15q-cross-build-alias-persistence.md`；完整材料义务仍 partial，文件切换、受控别名读回与应用级迁移分开判断。
- P16b/c SDK/普通包授权、P17d 固定样本相关推荐 → commit `b384730` | `docs/verification/p16b-official-python-sdk.md`、`docs/verification/p16c-packaged-ordinary-sdk.md`、`docs/verification/p17d-real-related-navigation.md`；受控宿主 exit1、有限样本等边界见报告。
- 全部早期完成切片、旧 P18 历史与原 amend 前索引 → commit `b384730` | `.agent/MEMORY.md:280`；更早 P01/P10/P11/P14/P16/P17 的入口见同文件 `:416`，不将当次构建/CTest 扩写为当前验收。

## 本次整理
- [x] 2026-12-17 FOLDER-22：清理两个 P15k 快照内已验证为空的 Python 缓存目录，归档并逐项核对本轮工作流 `config.json` / `state.json`；同步整理报告和 build 导航，仅涉及目录和工作流状态，不扩大至其它过程材料 → `docs/verification/project-folder-cleanup-2026-12-17.md:FOLDER-22`。
- [x] 2026-12-17 P15ag/CLIPBOARD-SCOPE-VERIFY-1：Release/Quick 包与安装入口收口，MCP/本地写作减法进入交付包；包/安装 EXE `858F8FB1851BD5B2E1C1368775815F6ABB289C9D042FCE008329F7910DE8BC6D`，旧回滚 `0BC056507248EF41A2B74FA74D1EE1A8C470498697720240E12E06375E50A8B2` 保留，逐文件 308/308 一致；桌面视觉 `not_run` → `docs/verification/p15ag-quick-desktop-2026-12-17.md`。
- [x] 2026-12-17 Dream：核对最近 15 次提交统计、当前任务与发布证据；将 QUICK-LOCATE-MOTION-1、CLIPBOARD-SCOPE-VERIFY-1 和 P15ag 安装状态压缩为可回指 L1，保留真实桌面验收未运行边界 → `.agent/MEMORY.md`、`docs/verification/p15ag-quick-desktop-2026-12-17.md`。
- [x] 2026-12-17 DE06/FOLDER-23：退役 MCP/本地写作参数统一由 `RuntimeProfile::configure` 在 profile/宿主初始化前拒绝，`profile_tests.exe` 定向 exit 0（`4795020`）；工作流状态已按 SHA-256 归档并移除根目录 → `docs/verification/de-entropy.md:DE06`、`docs/verification/project-folder-cleanup-2026-12-17.md:FOLDER-23`。完整 CMake/CTest 因环境缺 `cmake` 未运行。
- [2026-12-16] FOLDER-21 收尾记录更正：821 项临时基线未执行前后逐项复核，撤销零差异表述；清单已移除，两份未完成清单保留，归档/安装入口摘要单独复验 → `docs/verification/project-folder-cleanup-2026-12-16.md:FOLDER-21`。
- [x] 2026-12-16 P15AF-VERIFY-1：系统字体目录单变量复核三项原失败不变；安装版私有桌面精确窗口身份显隐重显通过，四项安装摘要匹配。821 项临时保护基线只建立过，未执行逐项 after 比对便已删除，不得宣称零差异；本片仅归档三份状态原文件，失败证据保留 → `docs/verification/p15af-quick-desktop-2026-12-16.md`、`docs/verification/project-folder-cleanup-2026-12-16.md:FOLDER-21`。
- [x] 2026-12-16 FOLDER-21-RECEIPT-1：据归档和安装回执更正整理记录中两处不实表述；三份归档原文件摘要、安装 EXE/包 EXE/`current.json`/桌面快捷方式四项摘要及 P15ae 回滚 EXE 摘要复核匹配。821 项前后比对证据缺失明确记录，未重建冒充。只改记忆及验证文档，不触碰产品源码、安装入口或用户数据。
- [x] 2026-12-16 FOLDER-21：将本轮代理生成且无产品引用的 `goal-verify-20261216/contracts/workflow-state-current-20261216/` 三个状态文件逐项校验后归档至 `build/cleanup-20261216/folder-21/workflow-state-current-20261216/`，移除原目录；其余失败证据和未完成动效夹具保留 → `docs/verification/project-folder-cleanup-2026-12-16.md:FOLDER-21`。
- [x] 2026-12-16 FOLDER-20：删除 FOLDER-19 后唯一确认为空的 `goal-verify-20261216/startup/__pycache__/`；失败现场及其它验证夹具保留 → `docs/verification/project-folder-cleanup-2026-12-16.md:FOLDER-20`、`build/cleanup-20261216/folder-20/empty-directory-removal.json`。
- [x] 2026-12-16 FOLDER-19：清理 5 个可再生成 Python 字节码缓存（28,210 字节），并将本轮 `codex-efficient-workflow` 状态归档至 `build/cleanup-20261216/folder-19/workflow-state-current/`；保留 `goal-verify-20261216/` 全部验证证据、源码、交付/回滚包、用户数据和未完成清单。详见 `docs/verification/project-folder-cleanup-2026-12-16.md:FOLDER-19`。
- [x] 2026-12-16 FOLDER-16：完成 P15af 过程文件归档/去重和交付记录，逐文件保留 620 MiB 构建诊断树与失败现场；不清理活动安装、测试用户数据或其它任务清单。`docs/verification/project-folder-cleanup-2026-12-16.md`、`docs/verification/p15af-quick-desktop-2026-12-16.md`、`build/cleanup-20261216/folder-16/`。
- [x] 2026-12-15 FOLDER-13：把工作流临时状态及 Quick 滚动未完成补丁移出根目录，保留摘要并更新 `build/README.md` 导航；821 个保护路径无改动，未调整已安装版本或产品源码。
- [x] 2026-12-15 FOLDER-12：按相对路径、大小和 SHA-256 确认 P15aa/P15ab/P15ac-r2 的解包副本与便携 ZIP 完全一致后清理 921 个文件（220,429,284 字节）；本轮 .codex-efficient-workflow 状态另行核验归档并移出项目根目录。保留 ZIP、当前 P15ae、回滚 P15ad、失败证据和旧工作稿；快捷方式参数与两版 EXE 哈希复核不变，stash 已恢复且保留。

- [x] 2026-12-15 FOLDER-11：仅将本轮初始化的 .codex-efficient-workflow 状态归档至 build/cleanup-20261215/workflow-current-state-20261215/ 后移除。旧根 MPasteMcpBridge.exe 与生成 Makefile 仍包含退役目标引用，但按既有历史 EXE/元数据保留边界留存并标注为不可运行输入；失败现场、未完成清单、桌面入口均未改变。未启动应用或触碰真实数据。

- [x] 2026-12-13 Dream：压缩 P04ak–P04ao 重复诊断，统一 P04aq–P04au 的近期完成记录与最终 L1 指针；保留待验收队列、用户暂停决定和 Release 未交付边界。只读 `git log -n 15 --stat` 并编辑本文件，未改业务代码、报告或证据。

