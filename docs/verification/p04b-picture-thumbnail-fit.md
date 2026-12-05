# P04b 图片卡片完整展示缓存缩略图

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施，接续用户批准的样式优先切片。

## 改动

`data/CardPreviewMetrics.h` 定义已塑形的 256×180 图片缩略图应在卡片中完整展示。特别长图由 `cardPictureThumbnail` 缩放后居中放到透明画布。Quick 卡片的图片槽位高度随卡片和说明变化，原 `PreserveAspectCrop` 会在槽位比例不同的时候再次裁切。

`ClipboardCard.qml` 的预览图片统一使用 `PreserveAspectFit`，沿用当前卡片分区、说明和纵向滚动视口。

## 验证与审查

Windows Quick Debug 构建 exit0，日志为 `build/p04b/build.log`。使用以下既有入口。

```powershell
./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build
```

定向运行新图片边缘契约、`normalPhotoCaptionAndSwatchesRemainReadable` 及 `shortCardsKeepHeaderTimeAndBodyVisible`，782 ms，5 passed / 0 failed，含初始化与清理。入口使用 offscreen/software、显式平台插件目录和新 GUID 空 profile。`build/p04b/test-result.json` 确认 PID 43608 已正常退出。

新增 `photoCardsKeepThumbnailEdgesAtDifferentHeights`，通过真实 image provider 和卡片 QML 渲染普通四边彩色缩略图，以及调用生产缩略图函数生成的透明留边长图。浅深主题分别检查 238×240 和 238×104 的局部卡片。断言 painted 尺寸、比例和真实帧边缘像素，短视口将采样点滚入可见区，同时核对头部时间。

首次运行时，相邻图片说明和短卡片正文契约通过，新边缘契约在浅色普通图的底边像素处失败。夹具先以默认 1×1 窗口显示，且缓存了仍可能变化的 painted 尺寸。随后调整为显示前设置尺寸，并在每次取帧前按当前绘制尺寸计算采样点。首次记录保留于 `build/p04b/test-result-first.json`。

最终证据目录为 `build/p04b/profile-be025407110143efa52970bc3842026c/artifacts/`，含 QtTest 报告与八张图片。实际查看浅色常规图及深色短窗长图，普通图四边保留，长图上下边缘通过滚动后的实际像素检查。短窗截图仅记录最后采样状态。

两组星驰 Verifier 分别核对图片显示实现与契约证据，独立干净上下文 Skeptic 再次检查源码、执行记录和两张合成截图，均 PASS，确认缺陷 0 项。审查记录为 `build/p04b/visual-verifier.md`、`build/p04b/contract-verifier.md` 和 `build/p04b/skeptic.md`。

## 文档依据与边界

本轮 Context7 返回月度额度耗尽，随后直接读取 Qt 官方 Image 文档，HTTP 200，核对 `PreserveAspectFit` 的完整等比显示规则和 painted 尺寸属性。记录见 `build/p04b/qt-doc-check.json`。

本轮未运行旧 `PreserveAspectCrop` 实现作动态对照。合成卡片及相邻宿主回归的覆盖范围在此报告登记。原始大图内容、系统剪贴板、EmEditor、物理快捷键及原生桌面验收继续按相关总项管理。
