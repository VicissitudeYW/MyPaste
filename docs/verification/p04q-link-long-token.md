# P04q 链接正文长令牌显示

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 基于 `b2ee62b` 完成。生产改动位于 `widget/LinkPreviewPane.cpp`，随附真实源组件 QtTest、runner 和目录说明。原有 `qml.qrc`、P17c CSV、两份 P07a 文档与 `tools/__pycache__/` 差异按切片前记录保护。

## 实现和范围

标题、参数名和参数值使用局部 `WrappingLinkLabel`。外层 QLabel 保留完整原文和样式身份，内层 QTextBrowser 使用纯文本与 `WrapAtWordBoundaryOrAnywhere`。内部文档无边框、无滚动条、无键盘焦点，鼠标选择能力保留，长内容由既有外层滚动区访问。高度按实际宽度和字体计算，首选宽度上限为 176 DIP。该尺寸属于工程选择。

内部正文跟随标签字体及浅深色主题，并通过局部样式显式配对主题文字颜色。复制继续使用已有原始数据与信号，四个复制按钮沿用 P04p 的焦点、Space 与 Return 语义。未新增 tooltip。原始 MIME、历史格式、磁盘服务和真实剪贴板服务不在本片改动范围。

## 源组件验证

runner 为 `tests/widgets/run_link_preview_wrapping.ps1`，从本地工具链 manifest 读取 Qt/MinGW，直接编译真实 LinkPreviewPane/UrlTidy 源码，运行固定为 hidden/offscreen/software。实际 Qt 版本为 6.11.2。可从仓库根运行以下命令。

```powershell
./tests/widgets/run_link_preview_wrapping.ps1 -BuildDirectory build/p04q/recheck
./tests/widgets/run_link_preview_focus.ps1 -BuildDirectory build/p04q/p04p-recheck
```

矩阵覆盖浅深主题、600 与 768 DIP 宽度，各自检查连续 180 字符标题、120 字符参数名、510 字符参数值。断言包含原始纯文本、逐行字符覆盖与行宽、文档及容器完整高度、字体及颜色、鼠标选择标志、QTextCursor 全选结果、原始复制信号、Space/Return 与窗口尺寸。随后在同一标题实例中复用字面标记和 Unicode 文本。

| 证据目录 | PASS / FAIL / SKIP | 耗时 | 所属 PID | 生成 PNG 数量 |
| --- | --- | --- | --- | --- |
| `red` | 2 / 4 / 0 | 94 ms | 49644 | 0 |
| `red-final` | 2 / 12 / 0 | 239 ms | 61816 | 0 |
| `green` | 10 / 4 / 0 | 585 ms | 50636 | 8 |
| `green-final` | 14 / 0 / 0 | 505 ms | 28928 | 12 |
| `p04p-regression` | 10 / 0 / 0 | 351 ms | 72228 | 4 |
| `color-red` | 2 / 12 / 0 | 238 ms | 76000 | 0 |
| `final-source` | 14 / 0 / 0 | 632 ms | 1324 | 12 |
| `final-p04p-retry` | 10 / 0 / 0 | 390 ms | 58104 | 4 |
| `final-visible` | 14 / 0 / 0 | 754 ms | 75560 | 12 |

上述目录均在 `build/p04q/` 下，保留编译日志、QtTest 原始输出、摘要和进程退出状态。`red-final` 使用冻结的旧源码，十二行在完整所需高度断言失败。`green` 的四个参数名数据行在实际行宽断言失败。`color-red` 的十二行在主题文字颜色断言失败，实际为黑色，预期为浅色主题 `#1C1E25` 或深色主题 `#ECEDF2`。这些旧输出与最终通过输出分别保留。

`final-p04p` 在并行编译期间报 `cc1plus.exe: out of memory`，没有测试结果；`final-p04p-retry` 后续成功。最终 `final-visible` 与 `final-source` 使用相同生产源码，前者在截图前清除 QTextCursor 的合成全选并将焦点交还窗口，其夹具摘要与当前文件一致。初红、最终行为红、增加颜色断言后的红和最终夹具分属不同摘要，不能合并声称最终夹具与旧源码执行过完整对照。

最终组件源码 SHA256 为 `76FE692B508D3F77DA37C3FFA2C9312C4655AB7F89ABBF0309F96FDC0D93EA71`。最终换行测试源码为 `CF09183275C5D13C672472408B267A5D466536C0689CF5186A5B42859CA5C495`，`final-visible` 二进制为 `A3F56071FC3A5ACA6912E83D3BB43798E319B5D7F36C7912832D4FFE3BB20DE5`。最终 P04p 夹具为 `19127B62E47A248F3343E48641EA9CDB1A293AF9B1CDC04E05672E9CB972D078`。

已实际查看 `final-visible/p04q-light-600-token2.png` 与 `final-visible/p04q-dark-768-token0.png`。两张当前视口展示了参数列和长标题的换行，完整字符及高度由矩阵断言核对。参数值可能超过一个视口，截图没有覆盖整份文档的每个滚动位置。Windows 字体由系统 `msyh.ttc` 注册 Microsoft YaHei，Qt 初始化的字体目录提示与 offscreen `propagateSizeHints()` 警告仍按原输出保留。

## 完整构建与宿主相邻回归

既有完整 Quick Debug 构建记录位于 `build/p04q/full-build.log` 和 `full-build-result.json`，2026-12-06 21:00:17 完成，exit0，包含 MPaste 与 profile_tests 成功目标。该构建沿已有 Windows build.ps1 的 WithTests/WithQuick 入口执行，结果 JSON 只记录完成时间与退出码，未保存起始时间和精确并行参数。日志保留 Vulkan 头文件可选项缺失、既有 AutoMoc、Qt 弃用与窄化转换诊断。本次收尾检查核对了现有真实日志和最终源码摘要，没有重复全量构建。

2026-12-06 21:54:24–21:54:28 以当前 `build/MPaste.exe` 运行以下三个实际宿主契约。独立新 profile、hidden/offscreen/software，系统剪贴板入口关闭。

- `widgetsPreviewLongHeadersStayWithinScreen`
- `widgetsPreviewHeadersKeepLiteralAliasAndSource`
- `widgetsPreviewActionsSupportKeyboardFocus`

合计包含初始化和清理为 15 PASS / 0 FAIL / 0 SKIP，3665 ms。PID 62996，exit0，已退出，无超时。原始证据为 `build/p04q/adjacent-result.json` 和 `build/p04q/adjacent-3cb046e93fe74d9f86d5b69de723bdd5/profile/artifacts/application-contracts.txt`。宿主二进制 SHA256 为 `F134D8E19D65398E2F7AACC464D8FA7D0971BF605C14ADEE71430EC4F0A15867`。宿主输出中的 offscreen raise/propagateSizeHints 警告保留。

## 保护检查、进程与审查

`build/p04q/protected-hashes.json` 的 643 个既有保护路径在收尾前逐项重新读取，SHA256 全部匹配。此前登记的九个源组件测试 PID 和本次宿主 PID 均核对退出。进程检查使用 Get-Process，CIM 命令行查询被系统拒绝，未以此推断不可见进程的所属关系。最终检查与提交范围另存 `build/p04q/final-check.json`。

两组独立干净上下文 Verifier 分别审查组件行为与契约证据，均为规格 PASS、质量 PASS、确认缺陷 0 项。结论摘要保存在 build/p04q/verifier-behavior.md 和 verifier-contracts.md。第三个独立干净上下文 Skeptic 复核同样为规格 PASS、质量 PASS、确认新增缺陷 0 项、未关闭缺陷 0 项，结论保存在 build/p04q/skeptic.md。行为审查首份文字误写空 stdout 路径，审查者已只读确认并更正为 contracts.txt，Skeptic 复核后关闭该归因疑点。审查均只读核对现有证据，未重跑应用。提交前 git diff --check 与精确七路径的 git diff --cached --check 均通过。当前工具没有 update_plan，四步计划由 CSV 和 build/p04q/plan.json 同步，全部完成后删除临时 CSV。

## 验收边界

长令牌矩阵直接编译真实源组件，完整宿主仅运行上述相邻预览契约。完整宿主尚未针对同一长令牌矩阵或内部四按钮聚焦 Return 执行直接契约。QTextCursor 验证程序性选择，真实鼠标拖选、系统剪贴板、物理快捷键、真实桌面、多显示器和物理 DPI 验收继续开放。组件字体来自本机 Windows 字体，运行中主题切换、其他系统字体和平台的排版未在本片验证。P04 总项仍开放。
