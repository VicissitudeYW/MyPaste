# P04a Quick 卡片版式

**状态：已完成。** Quick ON Windows 构建通过，三项聚焦的离屏契约通过（5 passed / 0 failed，含 QtTest 初始化与清理）。

卡片头部将类型与相对时间上下排布，置顶标记与应用图标位于右上角。剪贴板内容和预览留在纵向滚动区，来源应用信息固定于底部并由轻分隔线区分。常规窗口会按卡片高度缩小宽度以贴近方形，短窗保持较宽的可读卡片并减少正文显示行数。图片加载中和失败状态使用主题预览底色；现有支持类型、选中描边和深浅主题 token 保持原行为。

验证使用 `tools/windows/build.ps1 -WithQuick -WithTests -BuildDirectory build/p02-qml-build -Parallel 4`，随后以独立 profile 和 software Quick backend 运行 `cardsUseTypeSpecificLayoutsAndLiteralTitles`、`previewLoadingAndUnavailableStatesAreVisible`、`quickPanelCapturesFixedLightDarkAndNarrowLayouts`。生成的合成截图位于 `build/p02-qml-build/p04a-contract-7ef3428b54a044809bd4305b466311e0/artifacts/`，包含五类卡片浅色图、浅深主题与300×200短窗图。

该实现根据 P04a 的文字要求和当前 Quick 面板作为既有界面上下文完成。工作区与本次附件没有独立的 Mac 产品视觉稿，因此此次结果不声明对某张 Mac 稿件的像素级还原。

测试窗口运行于 Qt offscreen software backend，没有打开可见桌面窗口、EmEditor或系统剪贴板。

## 2026-12-04 短卡片视口回归

Quick 完整回归发现 268×168 短窗口中的头部与底部元信息曾把正文 `Flickable` 压到 0 DIP。短卡片现在将内边距收至 5 DIP、区块间距收至 2 DIP；`shortCardsKeepHeaderTimeAndBodyVisible` 用真实视口滚轮事件验证正文可滚入视口，且相对时间保持在头部可见。Quick 完整 CTest 为 4/4，离屏验证没有打开可见桌面窗口、EmEditor或系统剪贴板。
