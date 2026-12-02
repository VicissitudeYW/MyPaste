# P06a 大 MIME 全文搜索

**状态：已完成。** Quick ON Windows 构建通过。最终 P06a 聚焦契约 3 passed / 0 failed，覆盖超过 2 MiB 且 needle 横跨 64 KiB 块边界、HTML 跨内联标签匹配、`>` 位于引号属性内时不把属性内容当正文，以及单引号 HTML 注释结束后继续匹配可见正文。

`LocalSaver::mimeSectionContainsKeyword` 现在按 64 KiB 数据块扫描可搜索 MIME，不再因为单段超过 2 MiB 而跳过。扫描保留搜索词长度对应的尾部窗口以覆盖块边界，HTML MIME 在流式移除标签的同时保留文本连续性。重复 MIME 格式通过文件范围引用既有数据块，避免将整段 payload 常驻在内存中。旧 `.mpaste` 兼容路径与损坏长度检查保持不变。

聚焦契约 `persistedSearchScansLargeMimeAndHtmlAcrossTags` 创建临时 `.mpaste` 文件，检查超过 2 MiB 文本中横跨块边界的尾部短语、`<b>` 内联标签两侧的连续短语、HTML 引号属性中包含 `>` 时仍跳过属性内容，以及 `<!-- author's note -->` 之后的正文仍可匹配。注释内容按 `-->` 关闭，不让其中的引号污染标签属性解析状态。仅使用隔离磁盘文件，不启动面板，不访问系统剪贴板。

执行命令为 `tools/windows/build.ps1 -WithQuick -WithTests -BuildDirectory build/p02-qml-build -Parallel 4`。本次修复前，单项离屏契约在注释后正文断言处 RED，输出位于 `build/p02-qml-build/p06a-comment-red-c39604df5a9d436685f9fed9fef90d44/artifacts/application-contracts.txt`；修复后用 `QT_QPA_PLATFORM=offscreen`、独立 RuntimeProfile 和 `MPASTE_APPLICATION_CONTRACTS_FILTER=persistedSearchScansLargeMimeAndHtmlAcrossTags` 重跑，3 passed / 0 failed。最终输出位于 `build/p02-qml-build/p06a-comment-green-e81b1dab3cdd4cd892aeffa8f6ddcab7/artifacts/application-contracts.txt`。首次集成还将 P05a 与既有 Quick IME 搜索回归一起运行，结果 5 passed / 0 failed。

该验证只访问临时 `.mpaste` 文件与合成 Quick 样本，没有打开可见面板，也没有访问系统剪贴板。
