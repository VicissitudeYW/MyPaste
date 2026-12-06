# P03g 筛选下拉框状态配色

2026-12-06 在 `D:/Projects/Cpp/MyPaste` 实施，基线为 `2d5a604`。用户持续授权样式优先，范围限定三个筛选下拉框的状态配色和现有窄窗键盘入口。

## 原始问题与修复

P03f 的深色合成色板在实际生产筛选组件中产生 `#f5e4a2` 文字与 Qt Basic `#f6f6f6` 高亮背景，对比度为 1.177561957855315。红契约 `FilterPaletteStates::test_highlightedContrast:hc-dark-on-light` 在未修改的生产组件上得到 2 PASS / 1 FAIL，77 ms，PID 63240 exit1。证据为 `build/p03g/red/`，原始只读审计截图保存在 `build/p03g/original-audit.png`。

`PanelSearchFilters` 增加默认关闭的 highContrast 展示属性，并由 Main 的既有 token 绑定。高对比框体沿用系统普通背景/前景，按下时使用 highlight/highlightedText，焦点边框 2 DIP、普通边框 1 DIP。箭头颜色与该框体正文配对。关闭高对比后通过条件 Binding 恢复原 Basic 背景、边框和箭头绑定。

选项在高对比高亮、按下或键盘焦点时使用 highlight/highlightedText，普通和禁用状态使用普通配对。正常主题的选项状态背景改用已有 button 色，修复普通深色主题同类浅背景失配。框体普通主题继续沿用 Basic 背景。所有变化局限颜色及高对比边框宽度，既有尺寸、弹窗位置、PlainText/省略、滚动和筛选派发沿用原逻辑。

## 验证

独立源组件最终证据为 `build/p03g/final-reviewed/`。Qt 6.11.2、hidden/offscreen/software、禁用 QML 磁盘缓存，18 PASS / 0 FAIL / 0 SKIP，2952 ms，PID 44224 exit0。此前像素全绿证据 `build/p03g/final-pixels/` 为 18/0/0、2808 ms、PID 58872，最终仅修正新增缩进后完整复验。该组含正常浅深主题及两套 P03f 合成高对比色板与两种底层主题组合，共六行；每行覆盖三类筛选框。

高亮配对的正常浅深对比度为 11.66 和 8.81，两套高对比色板为 8.08 和 8.72。普通、按下和禁用选项的属性配对均达到本组合成数据采用的 4.5 阈值，禁用选项及禁用框体点击不增加筛选信号。通过真实 Space 打开、Down 导航和指针按下/释放验证派发，并核对每次选中恰好一个信号。四行附加恢复检查比较高对比关闭前后的背景、边框和箭头原值。

高亮、按下及背景仍可见的禁用行通过完整窗口 grabImage 和 mapToItem 采样背景，在实际正文区域查找更接近前景色的抗锯齿像素。普通透明行的可读性由实际 Text 与弹窗背景属性核对。高亮截图保存六种组合下的三个实际弹窗。

两次完整 Debug 构建均 exit0，初次 PID 61060，最终纯缩进清理后资源重编及链接 PID 63608。初次三个完整宿主契约在独立空 profile 运行，5 PASS / 0 FAIL / 0 SKIP，1034 ms，PID 62004 exit0，保存在 `build/p03g/host/`。最终二进制使用另一独立空 profile 完整复验三组，5 PASS / 0 FAIL / 0 SKIP，1666 ms，PID 3076 exit0，保存在 `build/p03g/host-final/`。覆盖 268×168 窄窗正反 Tab、Space/Down/Return 筛选与清除、主面板高对比映射与恢复，以及紧凑搜索工具栏。两组计数均包含初始化和清理。

`build/p03g/validation.json` 确认三份最终运行输入与构建前冻结 SHA256 一致。四份已固定保护文件与片前摘要一致，收尾从全部 result.json 补齐 frame-probe PID 57668 后，12 个已记录 PID 的剩余进程为零。`tools/__pycache__` 与旧 P05g 树未纳入前后目录摘要，保护核查依据本片差异及操作范围。

| 最终输入 | SHA256 |
| --- | --- |
| qml/PanelSearchFilters.qml | `7CF2BA54815BE7C3C2FDC43774B3AF5E46F6DE740212008459604E42D3BB3C03` |
| qml/Main.qml | `0A10162F75CC19C889480F306DF62C0C3D0C23D30598B974519BA8C7D97E01A7` |
| tests/quick/tst_filterPalette.qml | `7ACBCA9CA5E0DCA19A0B24524140D26419F4FE90DBBBF7ED1A2343442114EC8B` |
| build/MPaste.exe | `55287F33CA0565CF4E5BD4DBDECF6F1FC86CA18D57EFF823CFAE82FDC0775DB4` |

## 迭代与边界

首轮生产尝试对 palette.dark 分组属性进行局部写入并回读 palette.buttonText，触发 Binding loop。已改为绑定 Basic 箭头本身的颜色，18 项恢复和状态契约通过，测试将后续 Binding loop 视为失败。首轮夹具还保留前一行用户选择后的 currentIndex，现每行重置自身当前项并把指针移到控件外。

增加实际帧检查时，直接 grabImage(row) 的截取位置未对应弹窗行的场景位置，现抓取完整窗口并映射采样点。原字形检查要求接近实色，实际 14px 抗锯齿 Text 字样没有足够全覆盖像素，现在正文区域使用前景距离小于背景距离的覆盖判据。失败证据保存在 `round1/`、`final-source/` 和 `final/`，单行映射核对位于 `frame-probe/`，最终排版复验为 `final-reviewed/`。这些验证夹具修正没有改变 4.5 的配对阈值。

独立源组件夹具复刻 Main 的 palette 映射及 ThemeManager 的正常 window 背景，没有装载完整 QuickPanelHost。完整宿主额外覆盖窄窗流程和主面板高对比映射，全部筛选状态与两套高对比色板的宿主组合尚未专项验证。恢复后的全部交互、visualFocus 单独成立及状态交叉组合未逐项形成数据行。构建输入为保留既有 qml.qrc 差异的当前工作树，该文件摘要纳入保护核验。真实 Windows 高对比切换、物理 DPI、多显示器、原生 IME 与桌面焦点仍保留为既有总项边界。独立 Qt 工具扫描 Windows 字体目录产生 FT_New_Face 诊断，最终实际文字像素检查通过。构建保留 WrapVulkanHeaders 缺失提示和既有 AutoMoc 警告，宿主 stderr 保留 Qt fonts 目录提示。软件离屏后端的两次构建和最终契约均通过。

已使用 Context7 的 Qt 当前索引核对自定义 ComboBox/ItemDelegate，并对照本机 Qt 6.11.2 Basic 组件实现。客户端未提供独立网页搜索接口，网页复核通过直接读取 Qt 官方 `https://doc.qt.io/qt-6/qtquickcontrols-customize.html` 和 `https://doc.qt.io/qt-6/qml-qtqml-binding.html`。两页 HTTP 200 及摘要保存于 `build/p03g/official-web-crosscheck.json`。Binding 文档说明条件绑定失效时默认恢复先前绑定或值，并提示新代码无需显式设置 restoreMode。在线默认文档包含 6.12 内容，运行验证绑定本机 Qt 6.11.2。update_plan 工具调用返回 unsupported call，本片使用根目录 CSV 保持唯一 IN_PROGRESS，完成后归档并删除。

## 独立审查

两组干净上下文 Verifier 分别核查 QML 状态配色与恢复、契约证据和范围保护，均为规格 PASS、质量 PASS、确认缺陷 0 项。报告归档为 `build/p03g/verifier-palette.md` 与 `verifier-evidence.md`。独立干净上下文 Skeptic 重新核对真实源码、原始运行记录、像素归因和七份审查摘要，最终规格 PASS、质量 PASS、确认新增及未关闭发现 0 项，报告为 `build/p03g/skeptic.md`。三份审查结论对应收尾前快照，随后仅补齐审查归档、MEMORY 状态与 frame-probe 退出记录。