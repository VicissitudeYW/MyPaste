# P04v 设置快捷键字段完整显示

2026-12-07，在 `D:/Projects/Cpp/MyPaste` 的 `7d6c2d7956aa1bf384f39a71634ed19d2fbfb34b` 基线上实施。P04u 实际截图中默认快捷键的前缀被裁，`.ui` 将输入框最小和最大宽度都固定为 100 DIP。本片解除该限制，并沿用 P04u 的窗口工作区适配。根 CSV 跟踪五步，当前环境没有 `update_plan`。

`fitToScreen()` 使用 polished 内部 `QLineEdit` 的 `displayText()` 与实际字体，计算文本 advance、样式/文字留白、内外层宽差和光标宽度。内部输入框的 queued `textChanged` 覆盖外层信号阻塞下的旧值恢复。内外层字体、样式及焦点变化排队到同一入口。单组合上限继续为 `maximumSequenceLength(1)`，保存沿既有入口执行。

Qt 文档已通过 Context7 `/websites/doc_qt_io_qt-6`、官方页面及 Bing 官方结果交叉核对。未取得独立 6.11.2 文档索引，测宽中 `minimumSizeHint()` 的字符基线与留白组成另外核对供应商 Qt 6.11.2 原始源码。字体夹具依据 Qt 文档中的样式表优先级改为内部输入框的局部字号规则。[QLineEdit](https://doc.qt.io/qt-6/qlineedit.html) [QWidget](https://doc.qt.io/qt-6/qwidget.html)

本片两轮各执行一次既有增量入口 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，均 exit 0。首轮 191453.9378 ms，第二轮 171816.4638 ms。两轮仅运行相同的两个方法 `settingsShortcutTextRemainsFullyVisible,settingsFitShortWorkAreaAndRevealFocus`，独立合成 profile、系统剪贴板关闭、Hidden/CreateNoWindow、offscreen/software 与显式插件路径。

首轮为 3 PASS / 1 FAIL / 0 SKIP、19017 ms，浅色默认/长组合/恢复文字已通过首尾光标像素比较，相邻 P04u 方法通过。失败发生在复用同一隐藏窗口后的深色 `isActiveWindow()`。该轮请求放大字体后实际仍为 13px，放大字体覆盖不足。首轮源码摘要、说明、构建与运行证据保存在 `build/p04v/round1/` 及 `build/p04v/run-7ac7d503e2ca46e48a7fe0429f38fe16/`。首轮契约完整源码副本未留存，`before/tests/quick/ApplicationContracts.cpp` 为 P04v 之前版本。第二轮只修正原单方法夹具，为每个主题创建独立窗口并设置实际生效的内部局部字号，业务 cpp/h/ui 三文件及 widget README 摘要保持首轮冻结。

第二轮结果为 4 PASS / 0 FAIL / 0 SKIP、384 ms，计数包含初始化与清理。离屏工作区为 1200×480、96 DPI、DPR 1，Qt 为 6.11.2。运行目录为 `build/p04v/run-36d6f8714bc24f3e863b4376883e1f27/`。两主题分别完成默认组合、较长组合、外层阻塞恢复、字号由 13px 到 20px 的实际增大、首尾光标比较、正反 Tab 可达及离开焦点后的足够文字宽度检查。

| 两主题均覆盖的状态 | 实际 NativeText | 字号 | 输入框宽度 | 实际文字区宽度 | 文字 advance | 光标外变化像素 |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| 默认组合 | Ctrl+Shift+V | 13px | 149 DIP | 123 DIP | 80 DIP | 0 |
| 长组合及恢复值 | Meta+Ctrl+Shift+F12 | 13px | 167 DIP | 141 DIP | 136 DIP | 0 |
| 放大后的长组合 | Meta+Ctrl+Shift+F12 | 20px | 236 DIP | 210 DIP | 205 DIP | 0 |

表中的 Meta 来自该次 Qt NativeText 实际输出。合成序列用于显示回归。相邻 P04u 方法首显及重显 frame 均为 908×480，横向 maximum 均为 0，正反 Tab 和六页方向键通过。root 查看本轮 `p04v-dark-settings.png` 和 `p04v-light-default-start.png`，前者放大后的长组合完整呈现。截图属于合成离屏环境。

269 个构建输入在第二轮构建前后及契约后摘要一致，五项保护文件与运行前后二进制摘要一致。Debug `MPaste.exe` SHA-256 为 `2a95468a6e63f2c16d0e4e189068ada66d89caa929eba79c5421683497ab1cc7`。第二轮登记的构建宿主 30868、契约 runner 77892、MPaste 44660 和观测 conhost 2584 均已退出，未强制终止契约。首轮四登记身份此前已确认退出。记录见 `build/p04v/owned-processes-after-round2.json`、`inputs-after-contracts.json` 及各运行结果。

首轮原始构建日志包含 11 条编译 warning，第二轮包含 7 条，其中弃用 5、narrowing 2。两轮各保留一个 AutoMoc warning 块。第二轮契约有 9 条 offscreen `propagateSizeHints()` 提示，stderr 有一条 Qt 字体目录 WARN。原始日志及 `build/p04v/build-diagnostic-summary.json` 保留诊断。`git diff --check` 通过。

当前证据覆盖固定离屏工作区、两个主题及一档实际字号放大。原生多屏/DPR、物理快捷键和真实桌面体验仍按 P03/P04 总项验收。P02、EmEditor 与 P17c 三轮暂停继续适用。已有 P15o Release 的设置代码为此前版本，后续 P15r 将从本片最终提交生成新交付。

真实验证后，两组独立 Verifier 分别审查业务测宽/生命周期与契约/证据，随后干净上下文 Skeptic 独立复核。三份均为规格 PASS、质量 PASS，确认新增业务或契约缺陷 0 项、当前证据夸大 0 项、未关闭问题 0 项。B 的一项首轮源码留存表述 P2 已收窄并复核关闭，完整副本缺失边界继续记录。报告归档为 `build/p04v/verifier-geometry.md`、`verifier-evidence.md` 和 `skeptic.md`。
