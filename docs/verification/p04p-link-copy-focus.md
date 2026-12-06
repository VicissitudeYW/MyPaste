# P04p 链接预览正文复制按钮键盘焦点反馈

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 基于 `fe76225` 实施。生产改动限定 `widget/LinkPreviewPane.cpp`，独立契约直接编译该真实源文件与 `utils/UrlTidy.cpp`。

## 实现与尺寸

“复制干净链接”和底部“复制网址 / 复制为 Markdown / 复制标题”四个按钮改为 `Qt::TabFocus`，并显式关闭 `autoDefault`。面板局部样式为复制按钮保留 2 DIP 透明边框，聚焦时使用既有 `#5B8DEF` 轮廓。内容高度由 32 调整为 28 DIP，primary/secondary 水平 padding 各减少 2 DIP，补偿边框占用。真实 AuroraChrome 参考按钮的 `sizeHint()` 与当前按钮相同，实际外高度为 32 DIP。

面板以自身为 receiver 连接应用的 `focusChanged`，仅当新焦点为 `column_` 的后代 QPushButton 时调用现有滚动区的 `ensureWidgetVisible`。长参数表下底部复制按钮获得焦点后会滚入视口。复制仍沿各按钮原有 clicked 连接发出原文本意图。

Qt API 已在 Context7 的 `/websites/doc_qt_io_qt-6` 核对，并通过直接官方网页交叉核对 QWidget focusPolicy、QPushButton autoDefault、样式盒模型和 QScrollArea ensureWidgetVisible。四次直接官方请求均 HTTP 200，记录见 `build/p04p/official-web-crosscheck.json`。本子流程可用工具未提供独立 web 搜索，网页交叉核对使用上述直接官方请求。本次实际编译和运行使用 Qt 6.11.2。

## 红绿验证

`tests/widgets/run_link_preview_focus.ps1` 从现有工具链 manifest 读取 Qt/MinGW，通过 moc 和 g++ 编译真实源组件。运行使用 hidden/offscreen/software，并显式提供平台插件路径，测试只观察 copy 信号。夹具不连接任何剪贴板服务。

`tests/widgets/tst_linkPreviewFocus.cpp` 在真实 AuroraChrome 样式的 QDialog 前后各放置一个 QLineEdit，以真实 Tab/Shift+Tab 进出面板。浅深主题分别覆盖普通链接和多 20 个参数的链接。四个可见按钮检查初始策略、非默认按钮属性、正向聚焦时整按钮位于滚动视口内、聚焦与失焦边框像素、正反导航和尺寸稳定。Space 逐项核对单次 clicked、copyTextRequested 次数与准确正文。Return 核对不增加复制意图。无标题和无跟踪参数两行另外核对隐藏动作被 Tab 链跳过。

| 运行 | 结果 | QtTest 耗时 | PID 与退出 |
| --- | --- | --- | --- |
| `red`，修复前真实源码 | 4 PASS / 6 FAIL / 0 SKIP | 37074 ms | 7096，exit6，已退出 |
| `green1`，仅策略和轮廓 | 8 PASS / 2 FAIL / 0 SKIP | 208 ms | 18940，exit2，已退出 |
| `green2`，补齐焦点滚动揭示 | 10 PASS / 0 FAIL / 0 SKIP | 342 ms | 47276，exit0，已退出 |
| `final`，最终字体夹具 | 10 PASS / 0 FAIL / 0 SKIP | 532 ms | 60680，exit0，已退出 |
| `red-final`，最终夹具与冻结旧源码 | 4 PASS / 6 FAIL / 0 SKIP | 37304 ms | 20680，exit6，已退出 |

各轮原始 `contracts.txt`、`result.json` 与编译日志保存在上述 `build/p04p/` 子目录。截图在数据行执行到保存点后生成，red 与 red-final 无 PNG，green1 仅保存 light-0/dark-0 两张，green2/final 各保存四张。初红四行在 NoFocus 断言失败，两行在真实 Tab 跳过按钮时失败。初绿两行暴露长参数表底部按钮在视口外，y 为 1492，随后增加面板内滚动揭示。

初次字体截图有方框，最终夹具通过系统 `msyh.ttc` 注册 Microsoft YaHei。已查看 `final/p04p-light-0.png` 和 `final/p04p-dark-20.png`，文字与焦点完整可见，深色长参数底部动作已滚入视野。其余两张由相同矩阵契约覆盖。工具仍在初始化时输出既有字体目录缺失提示，注册后的最终截图文字正常。

冻结旧源码首次使用最终夹具时，因为源码存放在 build 目录，相对 include 未能找到 `LinkPreviewPane.h`。失败编译日志保留在 `red-final-fixture/compile.log`。runner 增加现有 widget 头文件目录后得到上表 `red-final`，生产源码未为此调整。

最终源组件源码 SHA256 为 `B8862363F2CDA6FB9416458E93207537917761F2286FDEA3B5CBC57AC43C00D5`。测试源码为 `19127B62E47A248F3343E48641EA9CDB1A293AF9B1CDC04E05672E9CB972D078`，最终组件二进制为 `07CFF69A7D09ABCF91FD1557FC09B17F89FB3CB286141F98243E358E31A96340`。审查输入摘要见 `build/p04p/review-hashes.json`。

## 完整构建与相邻回归

执行 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，从 18:23:13 至 18:27:09，exit0。证据见 `build/p04p/build.log` 与 `build-result.json`。构建保留 MPasteWidget.cpp 包含 moc 但没有相应元对象宏的既有 AutoMoc 警告。

最终 `MPaste.exe` SHA256 为 `DB9BB8293E96066DEE6CAD70F5DF9A02897BF29FE11CB74A60DAB8DB6168BC94`。用独立测试 profile、hidden/offscreen/software 运行以下三个实际宿主契约，含初始化和清理共 15 PASS / 0 FAIL / 0 SKIP，3767 ms，PID 68076 exit0，已退出。

- `widgetsPreviewLongHeadersStayWithinScreen`
- `widgetsPreviewHeadersKeepLiteralAliasAndSource`
- `widgetsPreviewActionsSupportKeyboardFocus`

原始宿主结果见 `build/p04p/adjacent-result.json` 和 `adjacent-142c5853ac14462c8a279f004077b83a/profile/artifacts/application-contracts.txt`。初次启动把 stdout/stderr 放在未标记 profile 内，保护逻辑拒绝非空目录，PID 19396 exit2，未执行契约。失败证据保留在 `adjacent-startup-failure.json`。调整为 profile 外日志后得到上面的最终结果。

上述七个已登记测试 PID 均退出，检查见 `build/p04p/pid-exit-check.json`。七项保护路径的前后 SHA256 一致，见 `protected-before.json` 与 `protected-after.json`。保护范围包括既有 qml.qrc、Main.qml、ClipboardCard.qml、P17c CSV、两份 P07a 文档与 tools/__pycache__ 内既有文件。

## 独立审查

本片新增独立测试与 runner 后超过三文件或 150 行，按仓库规则由两组独立干净上下文 Verifier 分别核对组件生命周期与焦点行为、契约及证据归因，再由第三个干净上下文 Skeptic 复核。三者最终均为规格 PASS、质量 PASS，确认新增业务缺陷 0 项、未关闭发现 0 项，均未重跑应用。结论保存在 `build/p04p/verifier-behavior.md`、`verifier-contracts.md` 与 `skeptic.md`。Skeptic 首轮发现报告笼统声称每轮均有截图，已按各轮实际 PNG 数量收窄并由其追加复核关闭。正向循环检查整按钮可见，反向循环覆盖焦点、颜色与尺寸，未扩大覆盖归因。提交前 `git diff --check` 与精确五路径的 `git diff --cached --check` 均通过。

## 验收边界

独立源组件契约覆盖新增内部按钮的 Return 不复制。完整宿主的相邻 P04n 组覆盖既有顶部动作 Return 路径，尚未直接针对内部四按钮焦点运行完整宿主 Return 契约。源组件没有系统剪贴板连接，宿主使用默认关闭系统剪贴板的独立测试 profile。

本次视口为 768×560 DIP 的合成组件窗口，宿主仍使用 offscreen 屏幕。物理 DPI、真实桌面、多屏和实际键盘体验仍由 P04 总项保留。P03、P14 后续切片未在本片启动。
