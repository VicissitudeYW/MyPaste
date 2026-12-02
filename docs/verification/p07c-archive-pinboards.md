# P07c Quick 看板归档与恢复

## 验证范围

`quickPanelArchivesAndRestoresCustomBoardWithoutMovingItems` 是针对真实 `Main.qml` 和 `QuickPanelHost` 的隔离应用契约。它使用固定 UUID `11111111-2222-4333-8444-555555555555`、临时目录中的版本 1 元数据和合成看板条目，覆盖右键菜单归档、导航隐藏与 Clipboard 选择回退、版本 2 元数据写入、从创建对话框打开归档清单、恢复操作及会话和条目保留。

契约通过 `Main.qml` 的归档菜单项、归档列表及恢复按钮覆盖真实界面。为了避免重复覆盖 P07b 已通过的右键事件分发，归档菜单的打开由真实 `PanelToolbar.editBoardRequested` 信号驱动。P07b 的 `quickPanelEditsCustomBoardTitleAndColorFromContextMenu` 单独验证了实际右键点击会打开同一个菜单。

契约还通过临时目录中的目录阻塞元数据目标来触发原子保存失败，检查调用 API 后的旧文件字节、导航、选择和会话状态，并在恢复目标文件后检查 API 归档与恢复成功。该流程不使用用户配置目录或系统剪贴板。

## 当前状态

Quick ON 构建命令 `cmake --build build/p02-qml-build --parallel` 通过。

`quickPanelArchivesAndRestoresCustomBoardWithoutMovingItems` 在新建隔离 profile `build/p02-qml-build/p07c-contract-cf2c890c2f0e4b0dab459c859fbcf71f` 中通过，QtTest 汇总为 3 passed、0 failed、0 skipped，包括初始化、目标用例和清理。日志位于该 profile 的 `artifacts/application-contracts.txt`。此前运行捕获到恢复最后一项时委托上下文失效的 QML 警告，修复后最终日志无 QML 警告。

`git diff --check` 通过。未启动可见桌面窗口、EmEditor或系统剪贴板，没有做桌面 GUI 验收。
