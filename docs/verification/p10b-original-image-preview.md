# P10b Quick 原图预览与缩放

Quick 的 Space 和右键预览入口现在为 Image 类型异步读取原始图片。加载期间显示现有缩略图，成功后切换到独立的版本化 `image://expanded/` URL。图片支持以滚轮指针为中心缩放、左键拖动、适应窗口和 100% 原尺寸。

磁盘图片复用 `LocalSaver::loadMimePayloads` 的定向读取，编码载荷上限为 160 MiB。后台解码前按尺寸、像素深度和行对齐估算内存，解码后再次核对，原图缓存上限为 64 MiB。尺寸未知、读取失败或超出预算时显示错误并保留缩略图。该预算由本片选定，Qt 图像解码器的进程级限制沿用现有配置。

关闭、切板、删除、模型重置和内容更新会使当前请求失效并移除原图缓存。缩略图通知保留已解码的原图。QML 图片使用 `cache: false`，关闭弹窗后清空源，换图后重置缩放。预览不会写回条目载荷。

## 验证记录

2026-12-05，Qt 6.11.2 / MinGW Debug 的 Quick + Widgets + tests 构建通过。离屏运行以下三个定向契约，共 5 passed、0 failed，包含初始化和清理。

- `quickOriginalImagePreviewLoadsPixelsAndReleasesClosedRequests` 覆盖尚未落盘的轻量图片、磁盘图片、原图像素读回、关闭后缓存释放和晚到结果丢弃。
- `quickOriginalImagePreviewZoomsAndPans` 覆盖真实 QML 入口、100% 原尺寸、拖动、滚轮、适应窗口和 300×200 DIP 短窗。
- `quickSpaceOpensReadOnlyPreviewAndRestoresCardFocus` 保留文本预览和关闭后焦点恢复。

最终日志为 `build/p10b-final-d8d707b30d5f4c909851a82e63c7b89c/artifacts/application-contracts.txt`。首轮暴露的 `Image.implicitHeight` 布局绑定循环已修正为读取原始 `sourceSize`，最终运行无该警告。交叉审查发现并修复轻量新图片已有内存载荷却误读尚未存在磁盘文件的问题。差异检查通过，离屏进程已退出。

## 验收边界

本片覆盖 Image 原始载荷与 Quick 缩放预览。富文本 HTML 展示、图片编辑保存与撤销仍在 P10 后续范围。GPU 对超大长图的纹理支持和真实桌面阅读体验需要单独确认。

64 MiB 限制覆盖单张解码结果和独立缓存。解码器内部临时分配以及关闭后尚未退出的旧线程可能产生额外瞬时内存占用。
