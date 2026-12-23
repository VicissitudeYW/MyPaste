# MyPaste 动效版桌面交付

2026-12-13，Windows Quick，Release 0.8.9。桌面入口已更新。安装后和清理后两次检查时，PID `36684` 都在运行上一版。请从托盘完全退出 MyPaste，再双击桌面 `MyPaste.lnk`。未停止、重启日常实例或清理其历史、配置。

## 使用方法

- 面板内按 `Ctrl+,`、右击看板选择“动效设置…”，或从托盘的“面板动效”子菜单进入。改动立即保存，预览仅使用三张模拟卡片。
- 默认淡入淡出 180 毫秒，可切换关闭、轻滑、缩放。快捷、标准和舒缓分别为 120、180、260 毫秒。交互动效可单独关闭。高对比、系统减少动态效果和软件渲染下直接显示终态。
- 普通唤起或收起可以中途反向。执行粘贴时直接隐藏，避免拖延目标应用接收内容。工具栏、筛选、菜单、预览、编辑、卡片和滚动提示使用共享偏好。弹层只做视觉淡入，关闭和焦点交接同步完成。
- 新图标采用暖橙底板、奶白纸张和深色粘贴箭头。`resources/mpaste.svg` 是图标源，`resources/mpaste.png` 为 512 像素派生图，`resources/mpaste.ico` 含 16、20、24、32、40、48、64、128、256 九档尺寸。已比对浅深色缩略图、正式包和已安装 EXE 的全部图标帧。

## 验证记录

工具链为 Qt 6.11.2、MinGW 13.1.0 和 CMake 3.31.6。工作区基于 `54a6aa1`，包含原有精简版改动。正式包取自当时的工作区快照。未新建提交、推送或公开发布。

| 检查 | 结果 |
| --- | --- |
| Debug Quick 带测试构建 | 通过。共享边界、`git diff --check` 和 `git diff --cached --check` 通过 |
| QML 九组离屏测试 | 182 通过、0 失败、0 跳过，含 QtTest 初始化及清理。动效 15，工具栏焦点 30，搜索宽度 38，筛选主题 9，颜色编辑 3，卡片样式 41，外描边 6，卡片动效 22，条目编辑 18 |
| Windows CTest | 应用边界、隔离配置、接收器握手、受控粘贴焦点 4/4。应用契约按平台定向运行，未运行全量应用契约和真实剪贴板测试 |
| 离屏宿主 | 最终 12 通过、0 失败、0 跳过，含初始化和清理。覆盖显隐、反向唤起、偏好写入及非法值、滚动、窄窗筛选、看板操作、预览、选择、编辑快捷键 |
| 私有 Win32 桌面与 D3D11 | 最终 8 通过、0 失败、0 跳过，含初始化和清理。覆盖显隐、反向唤起、关闭偏好、看板菜单到设置及编辑、卡片菜单 Space 激活和编辑操作目标 |
| 合成画面 | 查看动效页浅色、深色、短窗及滚动后焦点，检查独立菜单浅深画面。未使用日常剪贴板内容 |
| Release Quick | `passed=true`。交付索引 6 项、源码输入 743 个均核对摘要，22 个已移除文件未打入。便携包与安装路径的 307 个文件逐一核对。许可材料状态 `partial`，仅用于此次本地安装 |
| 正式包启动 | 独立 `--test-profile`、offscreen 和 software 启动 7 秒，19 个 Qt 模块均来自包内，未见 QML 加载或绑定错误。仅结束自建测试进程。离屏平台有字体目录、窗口遮罩和捕获排除能力告警 |

单独将 Space 原生激活契约放到 offscreen 时，子菜单关闭后没有收到 `triggered`。这一场景在 Windows 原生窗口通过，离屏差异保留记录。看板重复编辑的合成点击也曾在原生环境失败。测试现等待独立菜单窗口实际显示、布局稳定和重新激活，并分别断言两次操作均触发。两组最终结果按各自环境列出。

第一次打包选用的 Qt 缓存只有源文件，缺少收集清单。改用 `build/p15x-release-20261211-p04aj-p03aa-p03ab-r2/source/MPaste/build/qt-source-collection`，核对 14 个文件及原始清单后重新打包。最终命令为 `pwsh -NoProfile -File tools/windows/package.ps1 -BuildDirectory build/motion-delivery-1213 -Parallel 6 -QtSourceRoot build/p15x-release-20261211-p04aj-p03aa-p03ab-r2/source/MPaste/build/qt-source-collection`。

## 安装与回滚

`C:\Users\ADMIN\Desktop\MyPaste.lnk` 的目标为 `C:\Users\ADMIN\AppData\Local\Programs\MyPaste\versions\20261213-130007-978bea569015-5e1e1e5e4af7462c91b51b7a31e05233\MPaste.exe`，参数为 `--ui=quick --show`，工作目录为该版本目录，图标取同一 EXE 的索引 0。`current.json` 和 `install-result.json` 与实际文件一致，安装器返回 `installed` 和 `RequiresRestart=true`。

当前状态 `ab9d04b9d8444760a997945c3ed94565` 指向上一状态 `98791602e72d497b92015e3e7f92eea6`，上一版 EXE 摘要前缀 `A0679B7BEF79`。安装前后及清理后均核对了上一版 307 个文件的大小和 SHA-256。需要回退时可在仓库根运行 `pwsh -NoProfile -File tools/windows/install.ps1 -Action Rollback`，然后完全退出并重新打开应用。本次没有执行回滚。

| 文件 | SHA-256 |
| --- | --- |
| 已安装 EXE 与包内 EXE | `978BEA569015908A00FFB1E79662A27B2465553B180E4AE6D4CAA1096F04664E` |
| 便携包 ZIP | `0571189DE9F0CCE81EAE52B7603E883B5F683E567AD7F1A26D1A224872AA2656` |
| 源码清单 | `4F4E932256A5D82B2BA872ADC3E93CBA88B16175762B33DBE4684AD845B53C92` |
| 交付索引 | `FDE8C8510E03150BDA41B62281A56865D035AB1912730774EC53CBABB146AF5C` |
| Windows ICO | `E2722555265E5D8D8FE899D3C3A7C4A0BBB0E6C1081598F74F33D5CEABCFE3CA` |

## 清理和验收边界

清除六个本轮 `build/motion-…-1213` 目录、临时工作流目录和 48 张与隔离输出逐字节一致的根目录测试截图。按清理前盘点共 6,629 个文件，约 3.29 GiB。保留 Qt 源缓存、历史验证材料、旧版回滚与其他任务的跟踪文件。清理后核对桌面入口、新旧安装清单和进程，确认快捷方式没有依赖临时目录。

独立桌面测试使用合成数据。日常环境下的多屏 DPI、真实失焦与热键节奏、菜单和设置整屏布局、字体与图标缓存仍待目视验收。DWM Acrylic 继续关闭。产品差异及证据见 [Paste for Mac 功能对照](paste-mac-parity-2026-12-13.md)。

## 后续卡片过渡切片（2026-12-14）

在当前未提交工作区中，仅对 `qml/Main.qml` 的主卡片 `ListView` 增加三种模型变化过渡：新增条目从透明且向右 18 DIP 进入，删除条目向左 18 DIP 并淡出，其他条目以平滑的横向位移重排。三者都受 `tokens.motionEnabled` 控制，并使用现有 `panel.motionDuration`（120/180/260 毫秒）；没有新增 `populate`，没有改变模型、粘贴、焦点或持久化语义。

2026-12-15 使用私有工具链 Qt 6.11.2 / MinGW 13.1 / CMake 3.31.6 增量构建 `build/dev`，Debug Quick + Tests 构建通过。`tst_mainMotion.qml` 15/0/0，覆盖淡入淡出、轻滑、缩放、反向唤起、减少动画与弹层关闭；`quickClipboardPreferencesAndFloatingQueue` 3/0/0；`quickFloatingSurfacesFitWorkAreaAndCloseWithPanel` 3/0/0。后两项在 Windows 构建的 offscreen/software 隔离 profile 中运行，仅使用合成数据，出现窗口 mask/opacity 不支持的 offscreen 告警；不能代替原生桌面淡入淡出观感。

同日完整 CTest 5 项中 `application_boundary`、`windows_paste_focus` 通过；`application_contracts`、`runtime_profile`、`windows_receiver_handshake` 失败。应用契约运行约 245 秒后退出，报告只有 Qt 字体目录警告，没有定向指向本轮动效的结果。三个失败未在本轮修复，也不据此宣称为本次变更回归。`git diff --check` 通过。真实 Windows 主面板显隐、卡片加载和焦点节奏仍需桌面验收；Reveal 退场、DropArea 和异步图片预览的瞬时状态留作下一轮。

### 浮动 Stack 淡入淡出切片（2026-12-14）

`qml/FloatingPasteStack.qml` 的 `present()` 在定位后淡入并可中断/反转退场；新增 `dismiss()` 用于隐藏且保留队列，`dismissAndClear()` 则先清空队列再退场。系统关闭事件也拒绝原生即时关闭并复用关闭语义；减号隐藏保留，关闭按钮清空。`qml/Main.qml` 在主 Stack 展示前淡出浮动 Stack。无焦点窗口标志、位置策略、队列消费和清空时机保持不变。构建及前述 `quickClipboardPreferencesAndFloatingQueue` 通过；offscreen 的 `window opacity` 告警表示该环境不执行真实 opacity 合成，因此视觉曲线仍需 Windows 桌面验收。

### 主卡片过渡边界收敛（2026-12-15）

独立只读复核先发现连续插入可中断之前新卡片的淡入，红测复现透明度停留在 `0.16` 左右；也复现关闭面板/交互动效时可见委托仍停留在中间透明度。第一版归位补丁的组件结果为 21/0/0，但后续长列表回归发现它忽略非零 `originX`，且活动转场可在关闭动效后的后续帧覆盖终态；该结果不作为当前实现已收敛的结论。

当前源码把显示变换与列表布局分开：真实 `x` 由 ListView 管理，插入、移除和重排只动画委托私有的横移与透明度；关闭动效时立即关闭显示变换门控，移除中的委托保持透明且不可交互。没有改变模型、焦点、队列消费或持久化。

初次直接加载源组件的检查为 `tst_mainMotion.qml` 24/0/0、`tst_floatingStackMotion.qml` 8/0/0、`tst_cardMotion.qml` 22/0/0，三个进程均 exit 0。覆盖真实映射显示坐标、多卡片插删、连续插入、非零 `originX`、进退场中关闭两种动效开关、50/80 毫秒中间帧、再次开启和超过原时长的稳定性，以及窄设置窗。日志在 `build/motion-boundaries-20261215/cleanup-confirm-387360e8900245948419df60339919a7/`。均使用 Hidden/offscreen/software 与合成数据，浮窗透明度合成及真实 Windows 焦点不在这些结果证明范围内。

独立审查指出的离屏转场取消问题已连续复现两次。新卡淡入途中滚出视口，随后在它之前插入另一项，滚回同一委托后透明度仅约 0.21。纯滚动对照通过，二次插入组失败。现在索引变化时，若卡片布局范围和显示范围都完全在视口同一侧，便停用旧转场显示。视口内、仍有一部分可见以及移除中的卡片继续使用各自过渡。修复后对照组 4/0/0，主面板全组 26/0/0，独立复核通过。日志在 `build/motion-boundaries-20261215/` 下的 `cached-card-baseline-1.txt`、`cached-card-baseline-2.txt`、`cached-card-control.txt`、`cached-card-fixed.txt` 与 `main-verified.txt`。

修复后通过 `tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/dev -Parallel 4` 重建开发版。首次启动因测试日志写入未标记的非空配置目录被保护规则拒绝。改用全新空目录并把日志放到外层后，定向宿主契约 `quickClipboardPreferencesAndFloatingQueue,quickFloatingSurfacesFitWorkAreaAndCloseWithPanel` 为 4/0/0，边界、隔离配置、接收器握手和粘贴焦点四项 CTest 通过。证据在 `build/motion-boundaries-20261215/verified-c023c0b96194492db96f34d0e63ae5e4/`。此次未复跑全量应用契约。

同一工具链下较早的完整 CTest 为 4/5 通过，`application_contracts` 中 269 通过、17 失败、7 跳过；边界、隔离配置、接收器握手及粘贴焦点四项通过。失败跨设置几何、卡片布局/可见性、搜索焦点、菜单和保存路径，不据此归因于动效补丁。随后在既定 1200×480、96 DPI、DPR 1 的 offscreen 屏幕配置下，精确复跑 `settingsShortcutTextRemainsFullyVisible,settingsFitShortWorkAreaAndRevealFocus` 为 4/0/0，水平滚动上限为 0，证据在 `build/motion-boundaries-20261215/settings-short-904a6ecd3164461ea599811d4078cf09/artifacts/application-contracts.txt`。这确认两项裸 offscreen 失败受屏幕夹具影响，但不改变原全量结果。Windows 的配置路径使用仓库相对路径，避免盘符冒号被平台参数解析截断。无标题链接测试的 `visualText()` 可能先取到隐藏 caption，仍只作待复测假设；尚未针对所有失败复跑或分类。

当前仍不具备完整产品验收条件。真实桌面显示器 DPI、快捷键/焦点切换和动画观感仍需验收；P15aa 桌面 Release 未替换，没有启动或关闭日常 MyPaste，也没有访问真实剪贴板。

### 窄窗与原生窗口交互复核（2026-12-15）

`PanelToolbar.qml` 在窄视口为内建看板保留可读的完整标题：240×200 DIP 下标记不再挤占标题的 42 DIP，实际标题曾被压到 34 DIP；自定义看板仍显示色点，搜索焦点与筛选操作保持不变。最新 `tst_toolbarSearchWidth.qml` 在普通浅/深色和高对比浅/深色为 46/0/0。当前 `build/dev/MPaste.exe` SHA-256 为 `50262620C10F09A76308D5725ADD1CAD7E394528960E1A9BDFC9007B9390D34B`；`quickHostClearsOnlyEligibleHistoryWithCheckedResults`、`quickHostBindsItsOwnFontWithoutChangingWidgets`、卡片参考图和菜单编辑四项在软件离屏隔离 profile 为 6/0/0。

首次相邻视觉/搜索/菜单组使用 Win32 私有桌面、D3D11、`QSG_RENDER_LOOP=basic` 与关闭 vsync，18 个过滤条目含数据行合计 36/1/0。卡片浅色参考对照在该组合中 `outside=4198`，期望 0。同一 EXE 在另一组六项中首先运行该方法时通过。更早独立主机组合曾 32/0/0，不能覆盖该次失败或默认渲染路径。

另一个独立原生宿主组 7/1/0，唯一失败为第二次打开自定义看板右键菜单后 QTest 鼠标点击“重命名和配色”未发出 `triggered`，计数为 0/预期 1；软件离屏同一方法通过。私有桌面 basic/no-vsync 复跑仍现此问题。删除测试独有的 `requestActivate()` / `isActive()` 前置没有改动真实右击、按下/释放、`triggered`、boardId、保存或失败重试断言，但不再单独检查点击前 `isActive`。现有 Qt 焦点日志显示鼠标移到正确菜单项并使其获得 active focus，随即焦点清除、菜单隐藏；日志未记录第二次按下/释放的接收窗口，尚不足以确定是 Qt 合成事件、菜单窗口还是窗口状态的原因。按下/释放路由和关闭顺序应另行取证，避免靠激活或等待次数猜测修复。

同轮软件离屏定向宿主组 6/0/0，基础 CTest 4/4。原生失败证据分别保存在 `build/contracts-20261215/native-focus-df8b5b14d96a4d0382f3ec8dbcb1e7a6/` 与 `build/contracts-20261215/native-focus-62251c13ce5047f0b46c1743fc59730d/`。离屏复核在 `build/contracts-20261215/final-software-1a7fcb0649bb4d62a749ff87bf710186/`。

### 菜单、卡片与离屏焦点复验（2026-12-15）

本节各证据目录均位于 `build/contracts-20261215/`。本轮仅调整测试，未改变产品渲染参数、键盘处理或动效。下表计数依次为通过、失败、跳过，包含初始化和清理。最终开发 EXE 的 SHA-256 为 `7FBA29219EF44592EA944196005142596029136BDEEC144135BBD03D5FE8E763`。

| 环境 | 结果 | 证据目录 |
| --- | --- | --- |
| 软件离屏 1200×1000、96 DPI、DPR 1 全套 | 286/0/7 | `full-software-04bd4cf30e474f90a0ef34a7cf8f1af7` |
| 带屏幕参数及默认离屏的 Space、看板和历史回跳 | 各 5/0/0 | `popup-verify-c531803af29642db8051a9d55c7ebe9e`、`popup-bare-4b753f0053854824b921cf1f8cb1d10d` |
| 私有桌面 D3D11，默认循环，关闭垂直同步，五项菜单/卡片/搜索 | 7/0/0 | `native-focus-1379b1c214a64919baa650871e86f28a` |
| 私有桌面 D3D11，basic，关闭垂直同步，原顺序两组 | 37/0/0、8/0/0 | `native-focus-6c758285751c42e59d2b8af3cd6ec4b0`、`native-focus-7dea0325760047229b945b3add1cc0d2` |

- **编辑看板**。两次按下和释放均到达同一菜单项局部 `(118,17)`。信号记录显示第二次按下被取消，第一次表单当时仅出现一帧就提交关闭。等首次表单完全显示再输入，保留两次真实点击及触发次数、重名、保存失败、重试和重开核对。该路径不覆盖入场中立即提交并重开。原始信号见 `native-focus-19f2fa9be6d247559b6b442af6013dac`。
- **卡片参考图**。区外 4198 个变化像素分布在首卡描边 3120 个和末卡描边 1078 个。等待五张卡片的实际描边宽度和颜色达到选中状态目标，再执行原始两帧比较。最后两组 `p03l-reference-light.json` 的区内变化依次为 4172 和 4170，区外均为 0。保留底部文字变浅与真实滚轮断言。
- **离屏菜单**。最初全套 `full-software-b2ada3240bc1420a8d3fbdc31f5c0aed` 为 283/3/7。已隐藏的菜单仍保有窗口焦点，首次补救时 Space 按下后才激活父窗口，按键被取消，见 `offscreen-space-9afec0ab597d42a9b5ff9b486791c6f2`。离屏夹具仅在焦点仍属于该隐藏弹窗时请求激活可见的所属窗口。在父菜单获得窗口焦点后发送一次 Space。两个搜索回跳场景均恢复卡片活动焦点断言。原生窗口不执行辅助激活。
- **跳过项**。四个 Windows OCR 数据行须独立执行。英文、中文、混排合成图为 5/0/0，见 `ocr-d64887558ee342a69117e86321dfc9bc`。同轮倾斜图首次缺少阶段参数，被夹具拒绝。按 `MPASTE_P11F_PHASE=prepare` 和 `restore` 以同一新 profile 启动两个进程，各 3/0/0，见 `ocr-reopen-a91cb6840ac94ff88ac61bb451cc7291`。其余三项为 Windows 原生 Acrylic 区域检查和两个持久化性能矩阵，本次未计入通过。
- **渲染边界**。前一版测试程序在私有桌面默认 D3D11 循环与垂直同步下，两项动画未在时限内到达终态，见 `native-focus-b3f1ce585d9c4af3a634863eaac78e6d`。仅关闭垂直同步或仅切换 basic 后各为 4/0/0，见 `native-focus-ca834b6f3801441c941b7ce29e2ca4ef` 和 `native-focus-38026f4af5a043dfb1868e4991026375`。结果限于私有桌面。日常桌面的显隐、焦点和观感尚未确认。

应用边界脚本通过，基础 CTest 的应用边界、隔离 profile、接收器握手与粘贴焦点 4/4。两组只读审查和独立复核未发现阻断。没有读写日常历史、配置或系统剪贴板。

### 独立窗口和清除确认（2026-12-15）

设置窗右上角原先用字体绘制关闭符号，离屏浅色截图中呈方框。设置、关于、详情、预览和 Widgets OCR 现在共用两条矢量线绘制的关闭键。按下时缩短线段，保留无障碍名称、焦点策略和原关闭连接。剪贴板设置里的完成、取消与清除键使用同一圆角表面。普通配色用红色文字区分清除，高对比用系统文字色和描边。打开确认框时仍聚焦取消。

下列证据目录均在 `build/contracts-20261215/`，数字依次为通过、失败和跳过，包含初始化与清理。最终开发 EXE 的 SHA-256 为 `9ACF6CAE386222C678378E9DFF545A49AD6B72B77E7871F158BA234F479AB0DF`。

| 环境 | 结果 | 证据目录 |
| --- | --- | --- |
| 1200×1000 软件离屏全量 | 287/0/7 | `full-confirm-be65315242354b718d0a819b9e164755` |
| 1200×480 短屏设置、焦点和保留规则 | 6/0/0 | `short-confirm-9b8dcdc978094eb787d6ad87327bc25c` |
| 私有桌面 D3D11，默认循环，关闭垂直同步 | 12/0/0 | `native-focus-183abcfc81054e63b50c9cf428dcb48f` |
| 240×200 窄窗 QML，普通及合成高对比各浅深两套 | 6/0/0 | `narrow-final-44bd6162102f42aa93198773284bd3de` |

- 初始化时设置窗的内容宽度和内边距曾互相依赖。现在显式指定 452 DIP 首选宽度，保持原有上限。窄窗测试核对设置和确认窗均为 224 DIP、两键完整显示、警告中文可读、Tab 转至清除、Esc 和鼠标取消均未触发清除。普通配色下按下取消缩至 0.96，高对比保持原尺寸。已在 `narrow-ready-e9e1ea079c494a868488064a190f9506` 查看四张截图，最终四张 SHA-256 逐一相同，标准错误为空。
- 初次离屏组件测试只核对几何，缺少中文字体时方框也能通过。改为显式加载本机微软雅黑，缺字体时跳过。最初按钮单独抓图不能准确反映透明背景，见 `settings-offscreen-dac2a31147674e2896eb8ba7566a32e0` 和 `native-focus-66a511a1be5240038212fe88174c732f`。设置窗口现通过整窗截图和 DPR 定位核对两种主题的叉号四臂、名称与鼠标关闭。
- 基础 CTest 4/4，应用边界检查通过。全套跳过四个需单独运行的 OCR 行、原生 Acrylic 和两项性能基准。另有两项选择与编辑测试在宿主销毁时出现既有的空引用警告。两组只读审查和独立复核未发现阻断。关于和 Widgets OCR 未逐窗点击，真实桌面、系统高对比切换及默认渲染节奏仍待验收。

### P15ac 安装版复核（2026-12-15）

队列和富文本提示改用 Basic 后，包内启动的组件未就绪告警从六次降至零。主面板连续两轮各 27/0/0。单次和连续插入卡片均等待显示变换精确到终点，保留中间帧检查。编辑器 19/0/0，浮窗 8/0/0，私有桌面定向 14/0/0，全量离屏 287/0/7。安装版通过单实例消息在独立桌面完成显示、收起和重新显示，三次均为同一窗口。仍需在日常桌面确认外部点击、实体热键、托盘和动画观感。详情见 [P15ac 交付记录](p15ac-quick-desktop-2026-12-15.md)。

P15ad 将短文预览自适应、共享悬浮提示与搜索回跳纳入 Release/Quick。详细安装哈希、307 文件当前/回滚清单、九档图标、私有桌面启动检查和桌面验收边界见 [P15ad 交付记录](p15ad-quick-desktop-2026-12-15.md)。

### P15ad 开发复核（2026-12-15）

看板、来源、队列入口、拖柄和富文本按钮使用共用提示动效，淡入 120 毫秒、淡出 90 毫秒。提示内容仍为纯文本，窄窗可换行，最大宽度 320 DIP。动画支持中途反转，关闭交互动效后立即到达终态。测试先复现停在中间透明度的问题，再核对实际透明度、延时取消、选区、焦点和草稿。模拟宿主的生命周期覆盖 QML 引擎销毁，原先的空引用告警归零。

短文本与富文本的展开预览按换行后的正文高度收缩。长文本同时约束首选尺寸和实际尺寸，最大高度 560 DIP，并受工作区限制。图片和链接保留原尺寸策略。原生两种主题的两行文本窗口约为 820×174，长文可滚到底部并通过 Esc 恢复卡片焦点。320×200 的极短工作区仅完成组件尺寸断言，未据此宣称真实短屏与滚轮手感已验收。

搜索框或单条卡片有焦点时可按 `Ctrl+G`，清除搜索条件并回到该条目的所属看板。右键菜单显示相同快捷键，并持有右击条目的完整身份。保护多选、编辑器和输入法组合状态，不注册全局快捷键，不改变原有“前往历史记录”的内容匹配策略。

以下目录位于 `build/contracts-20261215/`，结果含初始化与清理。最终开发程序 SHA-256 为 `8A971FA58B79D92C909DFA93EF698AF3FAF9285E9428788EB694D399414228A8`。

| 环境与范围 | 结果 | 证据目录 |
| --- | --- | --- |
| 12 组离屏组件，提示与预览 | 228/0/0 | `hints-20261215/components-p15ad` |
| 回跳快捷键定向宿主与 4 组组件 | 28/0/0、117/0/0 | `hints-20261215/locate-host-1`、`hints-20261215/locate-components` |
| 最终 1200×1000 软件离屏全量 | 291/0/7，QML 错误零条 | `hints-20261215/full-locate-p15ad` |
| Windows 私有桌面，D3D11 默认渲染循环，关闭垂直同步 | 32/0/0 | `native-focus-549df91886344bedbc62b191868f18b8` |
| 英文、中文、混排 OCR 与倾斜缓存准备/恢复 | 5/0/0、3/0/0、3/0/0 | `hints-20261215/ocr-p15ad`、`hints-20261215/tilted-ocr-reopen` |

应用边界与四项基础 CTest 均通过。全量七个跳过行为四个需要独立运行的 OCR 行、原生 Acrylic 和两个性能矩阵。曾在全量中复现看板按钮尚未重建、原生多选探针尚未激活，现等待委托和真实焦点就绪后发送一次原有操作，保留身份、选择数量和消费顺序断言。失败现场未删除。以上不代替日常桌面的外部点击、物理快捷键、托盘、跨应用粘贴及拖放验收。
