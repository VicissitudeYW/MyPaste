# P07g Quick 看板条目拖排

Quick 自定义看板现在可通过卡片拖放调整组内顺序。投放到目标卡片左半区时置于其前，右半区时置于其后。条目稳定 ID 顺序保存在 Quick 看板元数据 v3，原有 v1/v2 元数据仍可读取。过期顺序 ID 会跳过，未记录的新条目追加到当前顺序后。提交失败时不会改变模型顺序。跨看板工具栏投放仍按复制语义工作，历史和收藏板没有卡片排序 DropArea。

`quickPanelReordersCardsAndPersistsCustomBoardOrder` 用离屏 Quick 窗口覆盖左右半区拖排、旧元数据中缺失条目 ID 的处理、无效目标、元数据保存失败，以及异步重载后恢复顺序。测试比较被拖条目的 `.mpaste` 原始字节，确认内容与文件时间信息未被排序路径改写。

构建命令为 `tools/windows/build.ps1 -WithQuick -WithTests -BuildDirectory build/p02-qml-build -Parallel 4`。构建成功。应用契约选择运行 `quickPanelReordersCardsAndPersistsCustomBoardOrder`、`quickBoardStoreWritesVersionThreeAndRoundTripsItemOrder`、`quickPanelArchivesAndRestoresCustomBoardWithoutMovingItems` 和 `quickBoardStoreRejectsMalformedOrUnsupportedMetadataWithoutOverwrite`，结果 6 passed / 0 failed，其中包含 QtTest 的初始化与清理用例。运行环境为 `QT_QPA_PLATFORM=offscreen` 和独立 `--test-profile`，未打开可见桌面窗口，也未访问系统剪贴板。

构建输出包含现有 Qt AutoMoc、Qt 字体目录和其他文件的警告；P07g 的 C++ 编译未新增警告。契约输出还包含归档测试既有的几条几何诊断日志。真实桌面拖放光标与视觉尚未验收。
