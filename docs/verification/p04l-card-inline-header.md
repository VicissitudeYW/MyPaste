# P04l 卡片类型与时间同行

2026-12-06 在 `D:/Projects/Cpp/MyPaste` 实施，基线为 `569397d`。已保存的 Paste Compact Mode 参考图 `build/paste-ui-planning/paste-compact.png` 显示类型和相对时间同行。本片将卡片内层标题由纵向改为横向布局，两个 Label 按文字基线对齐，保留既有字级、颜色与字面文本。

标题首选高度采用 `Math.max(22, implicitHeight)`，22 DIP 是本次工程选择。类型宽度以自然文字宽为上限，类型和时间均允许收缩及右省略。置顶、来源图标和来源回退图标分别保留 14、22、18 DIP 最低宽度。正文继续由既有布局分配空间。

## 实际验证

`./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build` 的 Quick Debug 构建 exit0。构建保留现有 QDateTime 弃用和计数窄化警告，日志及结果位于 `build/p04l/build.log` 与 `build-result.json`。

Hidden/offscreen/software 独立进程只执行现有 `cardsUseTypeSpecificLayoutsAndLiteralTitles` 和 `shortCardsKeepHeaderTimeAndBodyVisible`。连同初始化、清理共 4 PASS / 0 FAIL / 0 SKIP，612 ms，PID 41876 已退出。profile 为 `build/p04l/contracts-07b96d42f4a14e99b413090427a234fb`，未请求系统剪贴板权限。

常规卡片契约在浅深色下检查文本、链接、图片、文件和颜色五类卡片的类型、相对时间、来源图标完整可见及横向顺序。实际 `baselineOffset` 映射至场景后的基线差不超过 0.5 DIP。短卡复用 268×168 DIP 宿主与 184 DIP 卡宽，检查置顶及来源图标，保留原正文、滚动、共享时钟及重显断言。两组保留原始身份、内容及 MIME 断言。

本片几何断言采用标题高度小于 32 DIP、正文与标题间距在 −0.5 至 8.5 DIP 的工程容差。主流程已查看 `p02c-types-light.png`、`p02c-types-dark.png`、`p02a-short-card-body.png` 和 `p04l-short-card-dark.png`，确认同行与正文空间。截图均为合成数据。

四源码文件的构建前后 SHA-256 一致，清单位于 `frozen-sources.json` 与 `frozen-after-verification.json`。`protected-after.json` 确认原有 `qml.qrc` 和暂停树 `Main.qml` 摘要一致。执行结果及进程退出记录位于 `contracts-result.json` 和 `process-check.json`。

## 独立审查

两组星驰 Verifier 分别核对布局及数据边界、契约及执行证据，干净上下文 Skeptic 已读取两份最终报告并完成复核，均 PASS，确认新增缺陷 0 项。报告位于 `build/p04l/verifier-layout.md`、`verifier-evidence.md` 和 `skeptic.md`。

本轮实际帧展示来源回退图标，Ready 来源图标切换和强制省略没有新增动态注入。短卡浅色阶段执行原正文及滚动断言，深色阶段核对标题几何和时间，边界按实际执行保留。

## 文档依据与范围

Qt 6.11 的 Layout 文档列出 `Qt.AlignBaseline`，RowLayout 文档确认横向布局约束。Context7 本轮返回月额度耗尽，已通过网络搜索与 Qt 官方页面交叉核对，记录位于 `build/p04l/official-docs-versioned.json`。当前网页标题为 6.11.3，本机工具链为 6.11.2。[Layout](https://doc.qt.io/qt-6.11/qml-qtquick-layouts-layout.html) · [RowLayout](https://doc.qt.io/qt-6.11/qml-qtquick-layouts-rowlayout.html)

本片执行范围为单机、合成内容和离屏软件渲染。多显示器、系统 DPI、原生焦点和整体面板视觉验收继续列在 P03/P04 总项。
