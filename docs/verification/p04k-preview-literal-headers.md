# P04k 预览头部字面显示

2026-12-06 在 `D:/Projects/Cpp/MyPaste` 实施，基线提交为 `7a42f88`。

Widgets 大预览的标题和副标题使用 `Qt::PlainText`，别名与来源名中的标签和实体字符按原文呈现。名称选择继续使用现有别名优先、来源回退与默认标题逻辑，副标题继续组合来源、类型、时间和字符数。

## 实际验证

`./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build` 的 Quick Debug 构建 exit0。现有 QDateTime 弃用、计数窄化警告保留，证据位于 `build/p04k/build.log` 与 `build-result.json`。

hidden/offscreen/software 进程仅执行 `widgetsPreviewHeadersKeepLiteralAliasAndSource`。连同初始化和清理共 3 PASS / 0 FAIL / 0 SKIP，149 ms，PID 47012 已退出。profile 为 `build/p04k/contracts-a979b037683248cf9faf0307438e30dc`，结果和退出检查位于 `contracts-result.json`、`process-check.json` 及 profile 的 `artifacts/application-contracts.txt`。offscreen 的 raise 与 propagateSizeHints 提示属于平台能力提示。

合成内存纯文本的别名和来源名均含 `<b>`、`<i>` 与 `&amp;`。两次正常 `showItem()` 等待实际正文与对话框可见，分别检查别名标题、完整来源副标题和无别名时的来源标题回退。两个 QLabel 均保留原始字符串并使用 PlainText，sizeHint 与同字体、文本、margin、indent、wordWrap 和 alignment 的独立纯文本参考标签相等。每轮检查后关闭窗口，失败清理使用 scope guard。

四个实现与契约文件构建前后哈希匹配，冻结清单为 `frozen-sources.json` 与 `frozen-after-verification.json`。`protected-after.json` 核对原有 qml.qrc 和暂停树 Main.qml 的哈希一致。

## 独立审查

两组星驰 Verifier 分别核对展示语义及契约证据，干净上下文 Skeptic 完成复核，均 PASS，确认缺陷 0 项。报告位于 `build/p04k/verifier-view.md`、`verifier-contracts.md` 与 `skeptic.md`。

## 范围

本片聚焦合成纯文本条目的头部展示，使用单主题、离屏软件后端。整体预览排版、多主题视觉和真实桌面焦点仍在 P04 总项范围内。
