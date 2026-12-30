# utils/

跨平台系统能力与基础设施层。

## 核心职责
- `ClipboardMonitor` / `ClipboardBoardService`：系统剪贴板监听、敏感内容过滤与本地历史服务。
- `PlatformRelated*` / `WindowBlurHelper` / `RuntimeProfile`：Windows/Linux 平台差异封装、窗口模糊、单实例与隔离运行配置。
- `OcrService` / `OpenGraphFetcher`：本地 OCR 调度与链接 OpenGraph 元数据抓取。
