# P04av｜展开预览表面一致性

日期：2026-12-13

## 范围

普通浅色、非 Compact 的 Quick 展开预览复用编辑气泡的暖色外壳和暖白正文语义 token。深色、高对比、窄窗以及预览自身 Compact 路径继续使用原浮层/卡片配色。头栏、元信息、正文只读选择、原图懒加载、缩放平移、稳定来源身份、焦点恢复和工作区夹限均未改变；DWM Acrylic 仍保持关闭。

## 实现

- `qml/PanelTokens.qml` 新增 `expandedPreviewSurface`、`expandedPreviewBorder`、`expandedPreviewBody` 和 `expandedPreviewBodyBorder`，值复用既有编辑气泡 token。
- `qml/Main.qml` 新增 `pasteReferenceStyle`，只在 `tokens.lightReferenceLayout && !compact` 时替换展开预览外壳和正文颜色；新增 `expandedPreviewSurface`、`expandedPreviewBodySurface` 对象名供契约定位。
- `tests/quick/ApplicationContractsInteraction.cpp` 在浮层契约中核对浅色/深色门控颜色及 `pasteReferenceStyle`，原有打开、截图、关闭、焦点和原始内容断言保持。

## 验证

| 检查 | 结果 |
| --- | --- |
| `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 1 -BuildDirectory build/p04av` | exit 0；Debug、Quick、Tests 目标完成 |
| `quickFloatingSurfacesFitWorkAreaAndCloseWithPanel` | 3/0/0 |
| `quickSpaceOpensReadOnlyPreviewAndRestoresCardFocus` | 1/0/0 |
| `quickOriginalImagePreviewLoadsPixelsAndReleasesClosedRequests` | 1/0/0 |
| `quickImagePreviewBlocksGesturesWhileOriginalLoads` | 1/0/0 |
| 合计精确 FILTER | 6/0/0，3370 ms |
| `git diff --check` | 通过 |

默认并行构建首次在 `ApplicationContractsCards.cpp` 编译阶段因环境内存不足退出；同一隔离目录将并行度降为 1 后完整构建通过，未改变源码或验收条件。

隔离运行脚本为 `build/p04av/run-contracts.ps1`。基线使用旧二进制 SHA-256 `6033088C73C68136A3177A7D30E9A6929C268241BA498FB1C68156D1AD7324ED`；更新后隔离 Debug/Quick 二进制 SHA-256 `A86FE6CA8F701CC4D4B4E6E5F7467AA6D84E92546A3A688210E4B00666B1BC54`。截图保存在 `build/p04av/after-c7525873f2dd4efe8c8d22fcac1a6550/profile/artifacts/`，其中 `p04z-preview-light.png` 显示暖色外壳/暖白正文，`p04z-preview-dark.png` 保持深色表面。

契约使用合成历史、独立 profile、offscreen/software 和临时目录；Qt 报告的窗口 mask 不支持是该隔离平台的既有提示，不影响颜色、身份、关闭和图片生命周期断言。截图不代表真实桌面 DWM 合成、物理 DPI 或日常安装版已目视验收；本切片未生成 Release，也未启动日常实例。
