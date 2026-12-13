# P04aw｜浅色富文本编辑气泡遮暗

日期：2026-12-13

## 范围

普通浅色、非 Compact 的 Quick 富文本编辑气泡继续保持 `modal` 和焦点行为，但关闭 Popup.Window 的背景 `dim`，让气泡外的主面板和卡片保持明亮。深色、Compact、普通文本、重命名和高对比路径继续使用原遮暗。头栏、正文颜色、格式按钮、保存、关闭、焦点恢复、工作区夹限及原始条目字节均未改变；DWM Acrylic 仍保持关闭。

## 实现

- `qml/PanelItemEditor.qml` 将 `dim` 绑定为 `!(richTextEditing && pasteReferenceStyle)`；其中 `pasteReferenceStyle` 仍由普通浅色与非 Compact 门控控制。
- `tests/quick/ApplicationContractsInteraction.cpp` 在浮层契约中断言浅色富文本 `dim=false`、深色富文本 `dim=true`，并在短工作区进入 Compact 后断言 `dim=true`。
- `qml/README.md` 与 `tests/quick/README.md` 记录门控范围和隔离桌面验收边界。

## 验证

| 检查 | 结果 |
| --- | --- |
| `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 1 -BuildDirectory build/p04aw` | exit 0；Debug、Quick、Tests 目标完成 |
| `quickFloatingSurfacesFitWorkAreaAndCloseWithPanel` | 3/0/0 |
| `tst_itemEditorFocus.qml` | 11/0/0 |
| `git diff --check` | 通过 |

隔离浮层运行使用 `build/p04av/run-contracts.ps1`，独立 profile/TEMP、Hidden/offscreen/software 和 Qt 6.11.2；更新后 Debug/Quick 二进制 SHA-256 为 `9E0925213F0ECBCD87D4B90C69FD3B78A0FDFFE42AC3EE2B1EE45152B71AD4D8`。截图位于 `build/p04av/after-p04aw-6e5860efdd7e4f578a30bd1d55df2f98/profile/artifacts/`：`p04z-editor-panel-light.png` 中编辑气泡外的暖色面板保持明亮；此前 `build/p04av/after-c7525873f2dd4efe8c8d22fcac1a6550/profile/artifacts/p04z-editor-panel-light.png` 的同一区域呈压暗灰色。深色及短工作区截图仍用于回退证据。

独立审查未发现逻辑缺陷。普通文本、重命名和高对比没有新增直接 `dim` 断言，但实现条件分别由 `richTextEditing` 和 `lightReferenceLayout` 门控保证；这属于覆盖范围记录，不构成失败。离屏截图不能替代真实桌面 DWM 合成、物理 DPI 或日常安装版目视验收；本切片未生成 Release，也未启动日常实例。
