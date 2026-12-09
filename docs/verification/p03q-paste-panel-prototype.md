# P03q Paste 主面板视觉原型

**Problem:** 当前 Paste 主面板卡片有分段感，来源图标并非应用原图，浅色面板也遮住了 Acrylic 背景。

## 实施范围

普通浅色主面板使用暖色半透明表面，卡片改为统一暖白卡面和浅暖边线，并在硬件 Quick 渲染下增加轻微投影。暖色只由 `mainPanel*` token 提供；编辑器、展开预览和 OCR 预览继续读取原来的共享 token。卡片布局、尺寸、媒体 fit 和选择/焦点行为不变。

离屏截图夹具现从本机 Notepad、Edge、Explorer 可执行文件读取真实系统图标，并保留 MyPaste 资源 SVG。契约会确认真实图标本身可见，且通用图标回退隐藏。Edge 搜索同时覆盖 `%LOCALAPPDATA%` 用户级安装目录。图片卡片改用固定原创海岸照片 `tests/quick/fixtures/p03q-coast.png`，因此不再以几何合成图作为图片卡片缩略图，也不读取真实剪贴板。

## 视觉参考与结果

- 参考：[`build/p03j/references/official-panel.png`](../../build/p03j/references/official-panel.png)，2400 × 916 px，图中含设备外框和背景壁纸。
- 实现：[`p03m-types-light.png`](../../build/p03q/green-isolated-tokens/run-9ab6ecc55aa7432288bb003b13144881/profile-de159a23ce884333b637ec97df3e04de/artifacts/p03m-types-light.png)，Quick 离屏宿主 1720 × 360 DIP / 1720 × 360 px，DPR 1，普通浅色、首卡选中、六张合成条目。
- 同一画布内的整屏与卡片行对照：[`p03q-postfix-reference-comparison.png`](../../build/p03q/design-qa/p03q-postfix-reference-comparison.png)。为了便于检查，两张截图在画布中等宽缩放；参考卡片行裁剪为 1320 × 250 px，原型卡片行裁剪为 1720 × 270 px。来源图没有独立窗口截图，缩放后的图只用于检查总体留白、卡片轮廓、图标与头部关系，不作为逐像素基准。
- 四模式图：普通浅色和深色各 1720 × 360 px，Compact 浅色和深色各 1440 × 300 px，位于同一 profile 的 `artifacts/` 目录。

主面板卡片共用父级圆角裁剪、暖白卡面与浅暖边线，首卡蓝色选中外框仍可见。官方参考也使用同一张卡片上的彩色类型区和内容区；当前主要残差来自截图比例和合成中文内容。

## 验证

Windows Debug/Quick/Tests 构建使用：

```powershell
pwsh -NoProfile -File tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/p03q -Parallel 1
```

唯一动态测试使用隔离 profile、Hidden/offscreen/software 和精确过滤：

```powershell
pwsh -NoProfile -File build/p03q/run-contracts.ps1 -Label green-isolated-tokens -Filter cardsUseTypeSpecificLayoutsAndLiteralTitles
```

结果为 3 passed / 0 failed / 0 skipped，测试方法覆盖四模式截图、系统来源图标非空，以及共享色 token 保持原值和普通浅色主面板专属暖色。离屏契约输出 QWARN 0；stderr 仍记录 Qt 字体目录缺失。构建输出另有 AutoMoc、QDateTime 弃用、窄化转换和可选 Vulkan 头文件提示。

红验证在共享 token 尚未隔离时为 2 passed / 1 failed / 0 skipped，失败值为共享 `surface` 实际 `#b8f2e6d5`、预期 `#c8f2f2f5`。修复后相同精确过滤通过。构建和宿主契约没有启动日常应用，也没有请求系统剪贴板。

## 验收边界

离屏/software 后端不能渲染或验证 Windows Acrylic 背景模糊和硬件 Quick 投影。宿主已有 Windows Acrylic 背景模糊调用，本次只调低主面板 QML 表面不透明度；真实桌面材质效果与物理 DPI 仍待单独验收。完整对照与结论见根目录 [`design-qa.md`](../../design-qa.md)。
