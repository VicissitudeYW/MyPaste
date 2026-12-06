# P03f Quick 主面板高对比配色

2026-12-06 在 `D:/Projects/Cpp/MyPaste` 实施，基线为 `1a7be9f`。Quick 主面板原有浅深主题颜色，本片增加 Windows 高对比颜色的只读适配。

宿主公开 `contrastPalette`。仅在 `SPI_GETHIGHCONTRAST` 成功且 `HCF_HIGHCONTRASTON` 启用时，返回 `active` 及 `COLOR_WINDOW`、`COLOR_WINDOWTEXT`、`COLOR_HIGHLIGHT`、`COLOR_HIGHLIGHTTEXT` 对应颜色。`COLORREF` 按 RGB 分量转换。未启用、读取失败和非 Windows 平台返回空 map。

Windows 应用的 `ApplicationPaletteChange` 事件与每次显示面板刷新既有 `appearanceChanged`。Qt 6.10 起额外订阅 `QAccessibilityHints::contrastPreferenceChanged`，头文件和订阅使用版本编译保护。Qt 官方 v6.11.2 的 `qguiapplication.cpp` 在调色板改变后向 `qGuiApp` 发送该事件，保存于 `build/p03f/qguiapplication.cpp`。

高对比 token 将普通面板、卡片、搜索与控件背景映射为不透明 `window`，文字、弱字、微信来源文字、错误及普通边框映射为 `windowText`，强调色使用 `highlight`。颜色卡保留实际样本色及已有黑白文字计算。工具栏状态使用边框，悬停 1 DIP，选中、焦点、按下及投放 2 DIP。这两个宽度为工程选择。Paste Stack 当前行和拖动手柄也使用边框显示状态。

高对比期间关闭面板阴影与过渡动画，卡片悬停遮罩透明。根窗口的 `window`、`toolTipBase`、`toolTipText`、`highlightedText` 仅在高对比期间使用条件 Binding，关闭后恢复原有 palette 值。OCR 和润色结果的选择文字以及工具栏计数徽标使用系统选中文字色。

## 实际验证

正常构建入口为 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`。首轮 Quick Debug exit0。保留既有 QDateTime 弃用及计数窄化警告。

首轮隐藏离屏运行新组 `quickHighContrastPaletteMapsAndRestores` 及两项卡片标题回归。连同初始化清理为 4 PASS / 1 FAIL / 0 SKIP，19434 ms。新夹具只调用后台 `host.setSearch`，实际搜索框为空，故全选 `HC` 断言失败。两项旧回归通过。修复夹具从实际搜索框的 `text` 提交查询并等待 `host.filterText()`，随后仅复验新组。首轮证据保留为 `build/p03f/round1-*`，profile 为 `contracts-39755c02767443aa8469855d76ca8075`，PID 56628 已退出。

修正搜索夹具后，第二轮 Quick Debug exit0，单组连同初始化清理共 3 PASS / 0 FAIL / 0 SKIP，235 ms。profile 为 `build/p03f/contracts-a48f57fffef94b4385a6c8b874269d15`，PID 54176 已退出。该轮证据保留为 `build/p03f/round2-*`。

独立审查发现导航像素归因过强后，移除未裁剪的导航采样并补几何日志。第三轮 Quick Debug exit0，仅复验该新组，连同初始化清理共 3 PASS / 0 FAIL / 0 SKIP，234 ms。最终 profile 为 `build/p03f/contracts-5952d7bcf22a491ea6774ab514e2ab99`，PID 72052 已退出。两项卡片标题回归的通过记录属于首轮，第三轮未重复它们。三轮均使用 Hidden/offscreen/software 与独立 profile。

随后用同一二进制定点运行既有 `toolbarSelectedBoardTitlesStayReadableInCompactSearchLayout`，正常主题的宽窄导航标题可见性契约连同初始化清理共 3 PASS / 0 FAIL / 0 SKIP，129 ms，PID 32640 已退出。证据保存在 `build/style-navigation-scope/`，该运行不注入高对比配色。本轮未确认正常事件循环后的新增导航布局缺陷，高对比导航像素覆盖仍保持上述边界。

最终输出位于 `build/p03f/build.log`、`build-result.json`、`contracts-result.json`、`process-check.json` 及 profile 的 `artifacts/application-contracts.txt`。11 路径源码的构建前后 SHA-256 一致，见 `frozen-sources.json` 和 `frozen-after-verification.json`。`protected-after.json` 核对既有 `qml.qrc` 及原暂停树 Main.qml 摘要一致。

新组在正常 QuickPanelHost/Main 的实际 `presentationTokens` 中注入完整合成 map。浅深主题各使用两套非默认色板，检查面板、普通及微信卡片、来源/类型/相对时间文字和搜索选择文字的实际像素。选中导航仅覆盖背景、边框颜色和宽度属性。两张截图未显示导航标题，原采样区没有祖先裁剪检查，现已移除该像素断言。最终两帧导航的裁剪后区域为空，contentWidth 为 93，contentX 为 0，按钮映射范围为 (184,28,93,32)。这些值确认该组截图未覆盖导航呈现，尚不能判定正常事件循环后的布局行为。导航可见性与边框像素归属留待独立核对。颜色卡样本、来源看板、稳定 ID 和原始 MIME 字节逐项核对。清空 map 后检查该主题 token、卡片以及四项根窗口 palette 恢复。

两个结果 Dialog 的选择文字和 Paste Stack 状态边框采用源码审查。单组注入验证覆盖展示层，真实 Windows 高对比主题切换、Qt 6.10 之前的实际构建、物理 DPI、多显示器及原生输入焦点仍按桌面边界保留。

## 独立审查

两组星驰 Verifier 与独立干净上下文 Skeptic 最终均 PASS，未关闭确认缺陷 0 项。QML 组首轮发现导航像素归因过强，已按属性覆盖边界关闭。报告保留于 `build/p03f/verifier-host.md`、`verifier-qml.md` 和 `skeptic.md`。离屏软件渲染本身关闭动效与阴影，对高对比禁用分支的核对采用源码审查。

## 文档依据

Context7 查询返回月度配额耗尽，已通过网络搜索、Qt 与 Microsoft 官方正文及本机 Qt 6.11.2 头文件交叉核对。Qt 6.11 网页当前标题为 6.11.3，本机工具链维持 6.11.2。查询索引位于 `build/p03f/qt-docs.json` 和 `windows-docs.json`。Qt 的 accessibility 接口从 6.10 引入，高对比偏好有变化通知。[QStyleHints](https://doc.qt.io/qt-6.11/qstylehints.html) · [QAccessibilityHints](https://doc.qt.io/qt-6.11/qaccessibilityhints.html)

Microsoft 文档要求高对比界面采用相配的系统前景/背景色，并在系统颜色变化时刷新。本片读取 Windows 设置，合成注入位于独立测试 profile 的 QML token。[高对比参数](https://learn.microsoft.com/en-us/windows/win32/winauto/high-contrast-parameter) · [GetSysColor](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsyscolor) · [SystemParametersInfoW](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-systemparametersinfow)
