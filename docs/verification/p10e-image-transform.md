# P10e Quick 图片旋转与翻转

2026-12-05，在 Windows 11、Qt 6.11.2、MinGW 13.1 上完成源码构建与离屏契约。真实桌面菜单操作、目标应用接收和手感仍待桌面验收。

## 实现

Quick 图片菜单提供顺时针和逆时针 90° 旋转、水平和垂直翻转。菜单请求绑定来源看板和稳定条目 ID，共享会话一次接受一个图片变换。后台值任务完成完整原图解码、方向处理、像素变换、缩略图生成与 PNG 编码。

请求时分别记录模型和磁盘完整 MIME 版本，提交前重新核对。成功保存保留稳定 ID、复制时间、来源和提交时最新元信息，以一致的 `image/png`、`application/x-qt-image`、Windows PNG 三份表示替换载荷。原全部格式和字节进入现有单步撤销。像素未变化或操作失败时保留原文件及此前有效撤销。

输出采用静态 PNG。动画输入按现有静态图片解码读取的帧处理，撤销可恢复原动画 MIME。该输出语义为本片实施选择。编码载荷上限为 160 MiB，单份解码图上限为 64 MiB。原图、结果、编码、撤销快照及预览可能同时驻留，64 MiB 并非整个操作的总内存上限。

## 验证

执行 `tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build`，构建通过。日志位于本地忽略目录 `build/p10e-build.txt`。

设置 `QT_QPA_PLATFORM=offscreen`、显式 Qt platforms 路径及软件 Quick 后端，在合成独立 profile 运行以下契约。

- `quickImageTransformsKeepOriginalPixelsMetadataAndExactUndo`
- `quickRichTextEditorPreservesMimeAndRejectsStaleRevision`
- `quickTextEditUndoRestoresMimeAndKeepsLaterMetadata`

含初始化和清理共 5 passed、0 failed。正式结果位于本地 `build/p10e-final-e8ca3ab492914842adbfb1b856d84ce3/artifacts/application-contracts.txt`。正文撤销契约中的提交失败警告是既有失败重试场景预期。

图片契约通过真实 Main 菜单的四个 `triggered` 入口。使用 5×3 逐像素异色且含透明度的原图，并在轻量模型放置 2×1 缩略图，手工坐标计算四方向预期。核对磁盘原图尺寸和 RGBA、三份 PNG、正常剪贴板导出、稳定 ID/复制时间/来源、任务期间别名与置顶变更，以及每次撤销后的全部原始 MIME 字节。另覆盖同板对称图片 no-op 保留已有撤销，以及任务期间外部磁盘内容变化时拒绝提交。

首跑契约在变换前误断保存后的缩略图仍为 2×1。保存器会按现有策略重建卡片缩略图，测试已在轻量模型中显式安装该缩略图，重建后通过。

本轮未单独强制覆盖 EXIF 动态样本、资源超限、session 销毁、图片保存失败重试和原生像素兜底。这些路径经源码检查，后续若改动对应逻辑再补定向验证。测试后未发现 MPaste 进程，未启动真实桌面窗口。

## 审查

构建与定向契约后由星驰代理检查异步生命周期、完整原图、精确版本、MIME 替换、元信息与撤销。规格符合和代码质量审查均通过，未发现确定 P1/P2。审查记录位于本地 `build/p10e-review.md`。
