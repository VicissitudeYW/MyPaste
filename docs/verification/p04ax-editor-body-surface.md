# P04ax｜普通编辑正文表面收敛

日期：2026-12-13

## 范围

普通浅色、非 Compact 的新建文本、普通文本编辑和富文本编辑现在共用暖白正文区与浅暖边线。编辑气泡外壳、头栏、遮暗门控、正文焦点、保存行为及工作区夹限保持原实现；深色、Compact、重命名和高对比继续使用通用卡片正文表面。

## 实现

- `qml/PanelItemEditor.qml` 增加 `editorBodyReferenceStyle` 门控，由普通浅色、非 Compact 且非重命名决定正文滚动区是否使用 `tokens.richTextEditorBody` 与 `tokens.richTextEditorBodyBorder`。
- `tests/quick/tst_itemEditorFocus.qml` 增加表面契约：新建、普通文本、富文本在浅色常规布局下使用暖白正文；深色与 Compact 回退到 `card`/`cardBorder`。
- `qml/README.md` 与 `quick/README.md` 同步 P04as 已交付状态，并记录 P04ax 的门控范围。

## 验证

| 检查 | 结果 |
| --- | --- |
| Windows Quick Debug、Tests 构建 | `pwsh -NoProfile -File tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/p04ax`，exit 0；MPaste、Quick、Tests 目标完成 |
| 源组件编辑器契约 | `qmltestrunner.exe -input tests/quick/tst_itemEditorFocus.qml -o build/p04ax/item-editor-results.txt,txt -v1`，16 PASS / 0 FAIL / 0 SKIP |
| 差异格式检查 | `git diff --check` 通过。后续[选区和插入光标](p04ay-editor-selection.md)补齐后的编辑器契约为 18 PASS / 0 FAIL / 0 SKIP |

定向测试使用 Qt 6.11.2、Windows `offscreen`、software Quick 后端及独立结果文件；未启动日常实例，也未切换桌面快捷方式。构建输出中的 deprecated/unused 警告来自现有 C++ 路径，与本 QML 门控无关。

