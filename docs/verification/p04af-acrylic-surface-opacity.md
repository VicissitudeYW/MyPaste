# P04af：普通浅色面板 Acrylic 前景透明度

## 改动

普通浅色常规主面板继续使用现有 Windows Acrylic 宿主调用，并把叠在其上的暖色 QML 表面从 `#b8f2e6d5` 调为 `#9ef2e6d5`，不透明度约从 72% 降至 62%。暖色 RGB、表面边框、卡片颜色及 `regularLayout && !dark && !highContrast` 门控保持不变；Compact、深色和高对比路径仍使用通用表面色。

## 验证

- Windows Debug/Quick 配置与构建通过：`pwsh -NoProfile -File tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/p04ae -Parallel 2`。
- `cardsUseTypeSpecificLayoutsAndLiteralTitles` 中新增/更新的普通浅色 token 与实际面板颜色断言通过；该方法随后在 `tests/quick/ApplicationContracts.cpp:5779` 的列表底部间距几何断言失败。此断言检查面板与列表底部的 DIP 距离，不读取颜色。独立 Skeptic 与 Verifier 均确认本切片不修改几何，该失败与 alpha 无关；未为此改动另行扩大测试范围。
- `git diff --check` 通过。

## 验收边界

本切片只调整 QML 前景层透明度，以增加宿主 Acrylic 透出的背景比例；离屏构建与断言不能证明活动桌面上的真实 DWM 模糊、阴影或物理 DPI 效果，仍需在目标 Windows 桌面目视确认。
