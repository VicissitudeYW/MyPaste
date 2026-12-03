# P08a Quick 多选文本粘贴

## 改动

- Quick 卡片对文本、链接和富文本提供 Ctrl+点击多选，并显示多选状态。
- 按 Enter 或使用工具栏粘贴时，多选条目按当前看板模型顺序以两个换行符连接为纯文本。
- 单条选择继续使用原格式及 Shift 纯文本路径。批量发布复用既有 clipboard publication controller 和目标窗口恢复回调。
- 看板切换、实际搜索结果变更和面板关闭会清空多选状态。相同查询的重复提交不清空选择。

## 验证

- Windows Quick ON 增量构建成功，使用仓库的 `tools/windows/build.ps1 -BuildDirectory build/p02-qml-build -WithQuick -WithTests` 工具链配置。
- 仅运行 `focusedSearchRoutesShiftEnterToPlainTextCommand` 离屏契约，结果为 3 passed / 0 failed。契约验证 Ctrl+点击两张卡片、Enter 分发、稳定 ID 集合，以及 Text、RichText 和 URL-only Link 按看板顺序以空行组合。
- 测试 profile 为 `build/p02-qml-build/p08a-final-types-60ff094769b74cddb5895f53818408c4`。设置 `QT_QPA_PLATFORM=offscreen` 和 `QT_QUICK_BACKEND=software`，未访问系统剪贴板。
- C++ 目标窗口发布路径由代码审查确认复用既有 `requestClipboard`、成功后隐藏面板及 `pasteToTarget(target)`。此契约替换最终发布边界，不证明真实 Windows 目标应用焦点或实体粘贴。

## 未覆盖

图片、文件和颜色条目不参与多选文本组合。真实桌面 Ctrl+点击和目标应用粘贴仍待桌面验收。
