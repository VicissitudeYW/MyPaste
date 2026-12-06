# P03h 高对比选中看板的键盘焦点反馈

2026-12-06 在 `D:/Projects/Cpp/MyPaste` 实施，基线 `5109b03`，承接 P04p 已提交状态。用户授权本片实现、隐藏离屏验证、独立审查和精确提交。`update_plan` 返回 unsupported，根目录专属 CSV 保持唯一 IN_PROGRESS。

## 问题与修复

`PanelToolbar.qml` 原高对比背景把 checked 和 activeFocus 都映射到 2 DIP 强调色外圈。选中按钮通过真实 Tab 或 Shift+Tab 获得 visualFocus 后，外圈和其他绘制属性相同，焦点前后实际按钮像素完全一致。

修复在原背景内增加一个透明 Rectangle。仅 highContrast、checked、visualFocus 同时为真时显示 1 DIP 的 windowText 内圈，内缩 4 DIP，圆角随原背景内缩。两项尺寸属于本地工程选择。轮廓作为背景子项绘制，按钮、内容及导航的既有尺寸来源继续生效。激活按钮沿原信号返回搜索框，visualFocus 失效时内圈隐藏。

## 红绿证据

专属 `tests/quick/tst_toolbarFocus.qml` 通过相对导入加载真实 PanelToolbar、PanelTokens 和 PanelIcon。夹具使用四个英文合成看板，覆盖普通浅深主题、P03g 的两套合成高对比色板、历史与自定义看板以及正反 Tab。

在未修复的生产组件上运行同一完整夹具，14 PASS / 14 FAIL / 0 SKIP，6212 ms，PID 2556 exit14。八行高对比宽窗焦点像素均为零变化，四行高对比窄窗及两行动态恢复因缺少内圈失败。原有普通浅深主题和窄窗导航前提通过。原始结果和可独立复跑的源组件快照保存在 `build/p03h/red/`。

修复后同夹具 28 PASS / 0 FAIL / 0 SKIP，6243 ms，PID 29036 exit0，证据在 `build/p03h/green/`。十六行宽窗检查焦点进出、按钮外尺寸及 Space 恰好一次携带正确 boardId 的派发。高对比历史和自定义按钮分别出现 278、268 个变化像素，普通主题原焦点外圈分别保持 334、324 个变化像素。宽窗按钮为 95×32 和 90×32 DIP。

八行窄窗使用 256×140 DIP 夹具窗口和 216 DIP 工具栏，正反 Tab 每经过一个看板均核对完整揭示，Tab 不产生切板信号，当前选中按钮的焦点轮廓可见。两行动态切换检查持有键盘焦点时打开高对比显示内圈，关闭后普通焦点帧逐像素恢复。完整窗口抓帧以 mapToItem 定位按钮区域，避免独立子项抓帧的坐标偏差。绿色运行共保存 40 张 PNG，已查看深色高对比宽窗和浅色高对比窄窗代表帧。

夹具在 Windows 上通过 FontLoader 读取本机 `C:/Windows/Fonts/segoeui.ttf` 以提供英文合成文字。该入口依赖此字体路径。Qt 工具使用 Hidden、offscreen、显式平台插件路径、software 后端和 QML_DISABLE_DISK_CACHE=1，命令行、环境、退出信息、源码及夹具 SHA256 写入各阶段 `run.json`。快照夹具仅将相对导入改为同目录，以便冻结版本独立复跑。

## 完整宿主

`./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build` 的完整 Quick Debug 构建 exit0，173447 ms，PID 23016 已退出。输出保留既有 WrapVulkanHeaders 缺失提示和 MPasteWidget AutoMoc 警告，见 `build/p03h/build.json` 及 stdout/stderr。

最终 `MPaste.exe` 的独立空 profile 运行四个既有宿主组。`quickHighContrastPaletteMapsAndRestores`、`toolbarSelectedBoardTitlesStayReadableInCompactSearchLayout`、`toolbarKeyboardFocusRevealsClippedBoardsWithoutSelecting` 和 `toolbarBacktabShowsCompactSearchFocus`，连同初始化清理共 6 PASS / 0 FAIL / 0 SKIP，980 ms，PID 49748 exit0。准确入口、profile 和环境见 `build/p03h/host/run.json`。宿主 stderr 保留既有 Qt fonts 目录提示。

生产组件最终 SHA256 为 `BB84FCFA80481FD57AB97047412CA0E0DB60CABB33038C6E95FDA95D55CAF3E0`，红绿夹具 SHA256 均为 `8DDB50B6435E43A57E6D93869B1458C9A0E5E312E4513F56488055C431B2173F`。最终二进制 SHA256 为 `BEBA7928F5550493399DAEF4D2F92D7C56E93D8FE359799C2FE4540CFEE0AA4A`。

宿主组核对既有高对比映射及键盘导航行为，其中历史高对比组的导航视口仍记录为零宽。高对比内圈的像素结论来自真实源组件夹具，尚未在完整宿主内专项采样。实际 Windows 高对比切换、多显示器、物理 DPI 和原生桌面焦点继续保留为 P03 总项边界。

## 范围与审查

片前冻结 qml.qrc、P17c CSV、两篇 P07a 文档、tools/__pycache__ 既有文件以及 P04p 已提交的组件、独立测试和报告，共九项文件摘要。P04p 的 MEMORY 原文由片前副本核对，本片只插入 P03h 条目。构建沿用当前工作树的受保护 qml.qrc。

Context7 使用 Qt 当前索引核对 visualFocus 和背景自定义，并读取 Qt 官方 Control 与 Customizing Qt Quick Controls 页面进行网页复核，两页 HTTP 200 及摘要保存在 `build/p03h/official-web-crosscheck.json`。当前客户端缺少独立网页搜索接口，网页复核采用官方页面直读。在线默认文档用于交叉核对，动态结论绑定本机 Qt 6.11.2。

两组独立 Verifier 与干净上下文 Skeptic 均为规格 PASS、质量 PASS，确认缺陷 0 项。三份结果分别归档为 build/p03h/verifier-source.md、verifier-evidence.md 与 skeptic.md。提交前再次逐项核对九项保护文件、已验证源码/夹具/二进制摘要、原有 MEMORY 正文和四个登记 PID，见 build/p03h/final-check.json。
