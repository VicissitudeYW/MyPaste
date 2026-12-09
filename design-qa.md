# P03q Paste 主面板视觉检查

**Problem:** 主面板的卡片层级、来源图标和浅色背景需要接近 Paste 原生参考，同时保留原有卡片布局。

## 对照材料

- 来源图：[`official-panel.png`](build/p03j/references/official-panel.png)，2400 × 916 px，包含笔记本外框、壁纸和 Paste 面板。
- 实现图：[`p03m-types-light.png`](build/p03q/green-isolated-tokens/run-9ab6ecc55aa7432288bb003b13144881/profile-de159a23ce884333b637ec97df3e04de/artifacts/p03m-types-light.png)，1720 × 360 DIP、DPR 1、1720 × 360 px；普通浅色、六张合成卡片、首卡选中，使用 Windows offscreen/software。
- 合并对照图：[`p03q-postfix-reference-comparison.png`](build/p03q/design-qa/p03q-postfix-reference-comparison.png)。上排比较完整图，下排比较面板卡片行。每栏缩放到 1168 px 宽；来源和实现的截图比例并不相同，不能用于逐像素评分。

![Paste 参考与 P03q 主面板实现的整屏及卡片行对照](build/p03q/design-qa/p03q-postfix-reference-comparison.png)

## 检查结果

卡片尺寸和横向密度仍沿用现有 Quick 布局。实现图里的卡片有共同的外圆角裁剪、暖白主体和浅暖边线；参考图同样把彩色类型区和内容区放在一个白色卡体中。首卡选中边框清楚，Notepad、Edge、Explorer 使用系统应用图标，MyPaste 使用产品资源图标。

字体与内容不能严格对照：参考图显示英文品牌内容，原型使用中文合成条目；图片卡片使用固定原创海岸照片作真实媒体缩略图。它们适合检查标题层级、卡片占比和图标槽位，不能证明字体或内容资产的一比一还原。

## 发现

- [P2] 真实 Acrylic 背板效果尚未验收。来源图可见窗口后方的壁纸，离屏原型图只显示 QML 暖色透色层，软件渲染不能显示 Windows Acrylic 背景模糊。实现保留现有 Windows Acrylic 背景模糊调用，并将面板 QML 颜色设为约 72% 不透明度。影响是目前无法判断实际壁纸颜色、模糊半径和透明度与来源图的差值。后续需在隔离的专用窗口中截取真实 Windows Quick 窗口再对照。
- [P3] 文案仍与参考图不同。当前样本使用中文固定文本，图片则使用原创海岸照片；保留固定内容是为了维持跨机离屏截图的一致性。
- [P3] 卡片投影只在硬件 Quick 渲染路径启用，offscreen/software 截图不能核对投影强度。

## 比较历史

首次代码复核发现暖色改到了共享 `surface`、`card` 和 `previewWell`，会影响主面板以外的预览与编辑表面；同轮还发现 Edge 夹具没有覆盖用户级安装目录。修复将暖色迁到 `mainPanel*` token、增加 `%LOCALAPPDATA%` Edge 候选，并用实际宿主契约检查共享色值与主面板颜色。修后沿用同一 1720 × 360 普通浅色状态重新捕获并与官方参考合并检查；该修复没有改变主面板已有暖色观感。

## 实施清单

1. 已隔离主面板暖色 token，避免影响弹窗、编辑器与 OCR 预览。
2. 已使用系统应用图标，并保留媒体夹具与四模式卡片状态。
3. 待在真实 Windows DWM 窗口中核对 Acrylic 背板和硬件卡片投影。

prototype_status: complete; native Acrylic, hardware shadow and physical DPI acceptance pending
