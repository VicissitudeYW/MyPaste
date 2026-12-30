# data/

数据模型、`.mpaste` 持久化格式读写与内容解析层。

## 核心职责
- `ClipboardItem`：标准化剪贴板条目、MIME 载荷、缩略图与元信息。
- `LocalSaver`：`.mpaste` v4–v7 格式读写（向后兼容旧版读取）、图标与缩略图缓存及索引管理。
- `ClipboardItemImageDecoder` / `CardPreviewMetrics` / `CfHtml` / `MathMLRenderer`：图片解码、卡片预览指标、CF_HTML 与公式渲染支持。
