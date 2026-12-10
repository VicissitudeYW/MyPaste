# P03s｜普通浅色图片卡

[Paste 官网的面板图](https://pasteapp.io/img/card-1-media.f14d79fb.avif)中，照片紧贴彩色卡头，一直延伸至底部两个圆角，原图尺寸叠在照片上。改前的 MyPaste 把宽幅照片完整放进正文的矩形预览区，照片上、下露出卡底，看起来像又嵌了一张图。

普通浅色非短图片卡现在按比例居中裁切缩略图；卡头沿用来源配色和真实应用图标，照片与卡片共享下轮廓。尺寸未知时隐藏标记。裁切只改变卡片构图，未修改展开预览、复制或导出的原图。短卡、深色、Compact 和高对比沿用原有展示方式。

[拖动查看改前／改后](../../build/p03s/photo-card-preview.html)，或看[官方、改前、本轮三图并排](../../build/p03s/photo-card-comparison.png)。三张卡以相同的 247 像素卡宽展示；官方来源是照片应用，Windows 样例是文件资源管理器，素材和头色不同。MyPaste 截图来自实际 Quick 宿主，未模拟壁纸或 Windows 原生 Acrylic。

同宽裁图里，官网示例的照片从卡顶下约 54 px 开始，MyPaste 为 56 px，沿用了整排共同的卡头高度。这里比较的是图片与卡头、圆角的衔接；设备宣传图的像素不等于系统布局单位。

## 如何核对

1. 使用 `tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/p03q -Parallel 1` 构建。该工程的单个宿主测试源文件较大，平行编译曾耗尽内存。
2. 使用隔离的 offscreen/software 宿主运行 `cardsUseTypeSpecificLayoutsAndLiteralTitles,photoCardsKeepThumbnailEdgesAtDifferentHeights,normalPhotoCaptionAndSwatchesRemainReadable,quickOriginalImagePreviewLoadsPixelsAndReleasesClosedRequests`。在第一项中将原图和宽 160 的缩略图一起保存，确认轻载不加载完整 MIME，且完整加载前后的尺寸都等于原图。最后一项区分卡片缩略图和展开预览的完整像素。面板捕获使用固定时间、真实应用图标和原创海岸照片。
3. 用 `build/p03s/compare.py p03s-final` 将四张图与 P03r 已通过的截图逐像素比较（含透明度）。另用 `CardLightPolish::test_photoCoverPaintsCenterAndKeepsCornersClear` 的极宽色带图检查覆盖方式：上下边缘必须都是正中的红色，右下圆角外不能染红。

## 结果

[最终浅色面板原图](p03s-panel-light.png)来自 Windows Qt 6.11.2 Quick Debug 的隔离宿主。与 P03r 同场景相比，46,444 个变化像素全部在 247 × 191 的照片正文内；避开 1.5 px 抗锯齿带后，下圆角外没有变化。普通深色、Compact 浅色和 Compact 深色的三张截图逐像素相同。用源照片核对正文（排除尺寸文字与边框），与等比居中裁切的 RGB 平均绝对误差为 8.96，直接拉伸为 31.57。[像素结果](../../build/p03s/pixel-diff.json)与对照页保存在本地构建目录。

四个宿主用例均通过，连同初始化、清理为 **6 passed / 0 failed / 0 skipped**，进程自然退出。[最终运行记录](../../build/p03q/p03s-final/run-b485f7cc6cb74907835ef6fe93ba027f/contracts-result.json)记录的可执行文件 SHA-256 为 `5d2cc50b2c2f5bb3958bd3dc762a34557fcc9f443ac5c4c291ed790d28377380`。1672 × 941 的照片在历史条目轻载和完整加载后均保留尺寸；另一组 96 × 72 的缩略图展开后，内存及持久化两条路径都读回 1200 × 900。独立 QML 色带像素用例连初始化、清理为 3/0/0。宿主报一条 Qt 字体目录提示；最终构建中单个无关的写作测试源文件因编译器内存不足改用 `-g0`，其断言与产品 Debug 配置保留。

两组只读审查分别核对了卡片显示与数据读取，独立复核未发现阻断项。该结论覆盖固定样例；带透明边的超长缩略图仍可保留自身留白，真机 Acrylic、硬件投影及物理 DPI 不在本片验收范围内。
