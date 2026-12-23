<!--
input: 依赖 utils 目录的实际结构与跨模块系统能力边界。
output: 提供 utils 目录当前态中文说明，涵盖采集、存储服务、导出、配置、平台交互、OCR 与测试隔离职责。
pos: 工具层目录说明文档。
update: 修改本目录文件或职责边界时，同步更新本 README。
-->

# utils

> `utils` 目录承载跨模块复用的系统与服务能力：剪贴板采集、持久化 I/O 与索引、导出、热键、配置、平台交互、OCR、主题/图标以及测试隔离 profile。

## 文件说明

- `ClipboardMonitor.*`：系统剪贴板监听与采集。在读取或记录日志前执行敏感/隐私过滤（密码管理器标记及忽略应用列表），处理图片 settle、WPS 分阶段写入与短窗口去重，并支持本次运行暂停/恢复采集与 Paste Stack 实时复制信号（`clipboardCopyCaptured`）。
- `ClipboardBoardService{,IO,Async}.*`：看板持久化 I/O、轻索引（含 `sourceApp` 与 OCR 可搜索标记）、受控后台 worker 池、checked 原子保存/编辑/重命名/删除、过期清理及可取消异步关键词扫描。
- `ClipboardExportService.*` / `ClipboardImageTransform.*`：从条目构建原始 MIME / 合并多选 / 颜色导出载荷；图片自动应用来源方向后执行旋转/翻转并生成 PNG 与缩略图（遵守 160 MiB 编码载荷与 64 MiB 单份解码上限）。
- `ThumbnailBuilder.*`：受控缩略图构建、富文本换行与颜色对比度适配。
- `MPasteSettings.*`：运行配置持久化（热键、隐私/忽略应用/捕获排除、保留策略、面板动效、粘贴偏好、OCR 与默认纯文本等）；保留历史 `localWriting/*` 键兼容不破坏旧配置。
- `RuntimeProfile.*`：隔离 `--test-profile`、系统剪贴板许可（`--test-system-clipboard`）及退役模式（MCP/写作）入口拒绝。
- `PlatformRelated.*` / `WindowsPasteSession.*` / `WindowCaptureExclusion.*` / `WindowBlurHelper.*`：Windows/Linux 前台追踪、原生按键粘贴会话（固定目标 HWND/PID/TID、15ms 轮询/1.5s 超时、无任意前台回退）、来源应用图标/名称解析、文件管理器定位、窗口捕获排除与原生窗口模糊后端。
- `HotKeyManager.*` / `GnomeBridge.*` / `SingleApplication.*`：全局热键注册（Windows 虚拟键码、X11 与 GNOME 51 Wayland DBus 伴侣扩展桥接）与单实例控制。
- `CopySoundPlayer.*` / `SyncWatcher.*`：由共享 `ClipboardApplication` 拥有的系统服务，分别负责提示音播放与带去抖和内部写入代次检测的本地目录监听。
- `OcrService.*` / `OcrModelDownloader.*`：文字识别（Windows.Media.Ocr、Linux `mpaste-ocr` PaddleOCR / tesseract 与可选百度后端）、v3 几何侧车原子读写及 Linux 精确模型校验下载。
- `ThemeManager.*` / `IconResolver.*` / `UrlTidy.*` / `OpenGraphFetcher.*` / `MxGraphRenderer.*`：主题调色板与 QSS token、亮暗图标解析、跟踪参数清理与共享 Markdown 链接生成、Open Graph 抓取及 draw.io 预览渲染。

## 维护约定

- 修改平台相关逻辑时，同时核对 Windows 与 Linux（含 GNOME Wayland）路径行为。
- 涉及采集、持久化与导出边界的改动，必须保持 `.mpaste` v4–v7 兼容、原始 MIME 完整性与敏感内容过滤。
- 新增或变更设置项时，同步补齐默认值、校验与回滚路径。
- 本 README 只保留当前态职责与约束，历史阶段日志归档于 `docs/verification/` 与 Git 历史。
