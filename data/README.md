<!--
input: 依赖 data 目录的实际结构、职责分工与近期实现变化。
output: 提供 data 目录的中文说明与文件清单。
pos: 数据层目录说明文档。
update: 修改本目录文件时，同步更新本 README。
-->

# data

图片条目可携带原图像素尺寸供卡片展示。新捕获使用已读到的图片或编码头；历史轻载只在已经打开的 MIME 段中查找，最多检查 64 个格式、共 16 KiB 的图片载荷前缀。无法确认时留空，不以缩略图尺寸代替。提示不写入 `.mpaste`，也不替代完整图片查询。

P03u 将历史图标读取上限设为 128×128，以保留 Quick 高 DPI 卡头所需像素；P03x 提高到 256×256，让 EXE 原生大图能到达 Quick 展示缓存。`.mpaste` 序列化格式及 MIME 载荷保持兼容。

> `data` 目录负责剪贴板条目的数据模型、持久化存储以及链接元数据结构。

## 目录职责

- 统一定义剪贴板条目的数据表示、比较逻辑与类型识别结果。
- 负责当前 `.mpaste` 文件的读写与目录级加载。
- 为链接预览等功能提供可持久化的结构体模型。

## 文件说明

- `ClipboardItem.h`：剪贴板条目核心模型，负责文本、图片、文件、链接等内容的统一表示。
- 轻量未载入条目的大小写不敏感搜索直接匹配缓存文本与元数据字段，避免为每个候选生成整段小写副本。
- 持久化轻量正文达到 32768 个 UTF-16 代码单元时，`setLightLoaded` 尝试以 level 1 压缩原始代码单元字节。仅压缩结果与 512 代码单元摘要合计小于原文时替换完整字符串表示，并记录准确全文长度。全文读取临时解压并按代码单元恢复，保留首 BOM、嵌入 NUL 和不配对代理项，同步搜索仍匹配完整正文。`getNormalizedTextPreview(maxLength)` 与完整正文的 `left(maxLength)` 同义，512 以内的非负摘要读取和 `normalizedTextLength()` 可直接使用缓存。完整正文读取后释放临时解压结果。复制与赋值保留该状态，再次轻量加载和完整 MIME 物化会清理旧压缩状态。原始 MIME 和磁盘序列化继续使用既有表示。
- `ContentClassifier.h` 从独立的六位十六进制纯文本识别颜色，允许外侧空白。带 `#` 的六位数字有效，省略 `#` 时必须含 A–F 字母。历史轻加载按相同规则识别旧文本条目，预览直接使用文本计算色值并保留原始 MIME。
- `ClipboardItem::getColor` 可读取轻量原生颜色 hint，保留 Alpha，调用时保持轻量状态。`LocalSaver` 对颜色条目定向扫描 MIME 的文件范围，仅读取至多 256 字节的 `application/x-color` 载荷，并支持引用此前相同载荷的去重索引。Qt 负责将载荷转换回 QColor，hint 不改变规范化正文、指纹或文件格式。复制条目保留 hint，替换颜色 MIME、重新设置轻量元数据及完整物化时清除旧 hint。
- `CardPreviewMetrics.h`：卡片预览尺寸常量，供缩略图生成与 UI 渲染保持一致；`cardPreviewSize` 给出某个卡片缩放下的预览尺寸（缩略图按它生成、读回时也按它保留）；`cardPictureThumbnail` 把图片裁成卡片比例，形状差太多（细长条、超长页，超过 `kCardPictureCoverLimit`）时改为完整缩放、四周透明；`cardTextThumbnail` 让旧比例的文字类缩略图按宽度缩放、保留顶部；两者都按像素绘制，高分屏读回的缩略图不会缩成一角。
- `CfHtml.h`：去掉部分应用（如 WPS）放进 text/html 的 Windows CF_HTML 头（Version/StartHTML…）；`cleanClipboardHtml` 再去掉 `</html>` 之后的多余字节（Linux 版 WPS 会带上一段内存内容），采集、缩略图、预览与粘贴都用它。
- `LocalSaver.h` / `LocalSaver.cpp`：本地存储服务，负责当前格式条目的序列化、反序列化与懒加载。文件头 Flags 的 `0x1` 表示富文本缩略图已按卡片底色调整过内联颜色，`0x2` 表示它就是 HTML 的渲染图（保存时富文本不再改用剪贴板里的图片当缩略图），`0x4` 表示它是原尺寸（高分屏上读回后改形状曾把它画成一半大小），`0x8` 表示它按清理过的 HTML 绘制（去掉 CF_HTML 头和 `</html>` 之后的多余字节，读取不带引号的 `<img src>`，图片完整缩放而非裁切）；缺任何一个的富文本缩略图读取时会被丢弃，卡片出现时从 HTML 重新生成（旧版本读取时忽略 Flags）。`0x10` 表示链接的缩略图是网页自己的预览图；旧版本保存链接时按网址画的占位图（浏览器窗口 + 站点首字母）尺寸与之相同，没有这个标记的链接缩略图读取时丢弃。`0x20` 表示富文本缩略图是按深色主题画的（文字颜色随主题）；与当前主题不一致时读取丢弃并按当前主题重画，运行中切换主题时当前页持有的富文本缩略图也会重画。`0x40` 表示富文本缩略图绘制时整段丢弃了 `<style>`/`<script>`/`<title>` 的内容，表格按卡片宽度排版（之前写在 `<style>` 里 `<!-- -->` 之后的 CSS 会被当成正文画出来，例如腾讯文档），缺它的也属于缺标记、会重画。
- `LocalSaver::mimeSectionContainsKeyword` 以固定大小的块扫描可搜索 MIME，避免跳过超过 2 MiB 的单段正文；HTML 流扫描会在移除标记后连接相邻文本，以支持跨内联标签的短语检索。
- 外部严格 keyword scanner 将 MIME charset 传入块扫描，支持显式 UTF-16LE/BE 和 UTF-16 BOM，按字节序处理 HTML 标记与正文匹配。UTF-16 块和尾部重叠保留偶数字节，支持跨块短语与代理对；声明为 UTF-16 却缺少 BOM、BOM 与显式字节序冲突或遇到不完整末尾代码单元时报告读失败。旧三参数 scanner 沿用现有编码探测与匹配行为。
- `LocalSaver::readPlainTextBounded` 为本地 MCP 读取存储的 plain MIME，支持 UTF-8 与显式 charset/BOM 的 UTF-16，按完整 Unicode 字符返回至多 65536 UTF-8 字节并报告截断及源载荷大小。去重表保存文件范围，其他载荷通过 seek 跳过。外部 reader 严格使用快照 offset，解析上限为 4096 个 MIME 格式、每格式名 8192 序列化字节，工作线程不创建 QMimeData/QPixmap。keyword scanner 的可选读成功输出与取消标记供独立 MCP 请求使用，旧调用继续可用。
- `LocalSaver::readRelatedPlainTextBounded` 是独立的推荐读取入口，返回正文前扫描完整 MIME 目录，最多 4096 项、每格式名 8192 序列化字节、累计目录头 1 MiB，核对所有载荷文件范围和去重引用。KDE secret hint、Windows 两项排除格式及原始/Qt wrapper 的历史 DWORD 标记参与检查，标记值最多读取 64 字节，未知或异常值保守拒绝，历史 DWORD 仅明确的 little-endian `1` 放行。读取支持取消和前后文件 stat 核对，正文按完整 Unicode 字符截断，来源最多 2048、候选最多 512 UTF-8 字节。普通正文 reader 保留原行为。
- 推荐只能核验文件当前保留的敏感标记。旧记录可能已丢失标记，v4–v6 来源应用为空而被跳过，不能据此识别全部敏感正文；磁盘格式继续使用 v7，兼容读取 v4–v6。
- `OpenGraphItem.h` / `OpenGraphItem.cpp`：链接元数据模型，用于保存标题、描述、预览图等信息。

## 维护约定

- `LocalSaver::mimeFormatNames` 跳过磁盘 MIME 载荷，供文本编辑检查格式白名单，失败返回空结果。显式编辑通过 `loadMimeSection` 关闭缓存正文回退，无法读取真实载荷时拒绝保存。`saveToFile` 默认保留已有缩略图，正文替换可显式关闭该回退，以清除旧正文的预览。
- `loadMimeSection` 的可选 `preserveMimeBytes` 参数用于编辑版本核对及撤销快照，默认值为 `false`。启用后直接接管完整原始 MIME，保留 CF_HTML 头尾、空载荷格式及元数据，避免显示构造器清理 HTML 或补充图片格式。编辑版本使用格式名与原始载荷的 SHA-256，实际修改后的富文本仍按 Qt 支持的 HTML 语义重建。
- 元数据重写在复制完原 MIME 后关闭源文件，再原子提交临时文件，以兼容 Windows 的文件替换共享规则。复制或提交失败会保留旧文件并记录失败阶段。
- 新增数据字段时，同时检查当前序列化格式与轻加载路径是否一致。
- 修改条目判等、指纹或归一化逻辑时，注意去重、筛选和保存路径是否受到影响。
- 若本目录结构或职责发生变化，请同步更新本 README。

## Recent Notes

- `PreviewKind.h` / `PreviewClassifier.h`: shared preview mode enum + classifier used by cards and thumbnail workers.
- `OpenGraphItem` now tracks whether the fetched image is a preview or favicon, so link cards can render the correct thumbnail style.
- `LocalSaver` now preserves alias/pin metadata when rehydrating MIME payloads.
- `LocalSaver` now falls back to cached text/URLs when MIME payloads are missing or empty to avoid empty pastes.
- `LocalSaver` now supports metadata-only updates that preserve existing MIME blobs.
- Clipboard items now preserve Windows clipboard MIME formats in lightweight capture to keep Office shapes editable.
- Clipboard items now classify Office clipboard payloads as a distinct content type.
- Content classification is centralized in `ContentClassifier` with shared `ContentType`.
- ContentClassifier now exposes shared image format lists and HTML/image helpers to keep thumbnail + preview decoding consistent.
- Clipboard items now prefer decodable image MIME bytes in lightweight capture and classify light items using the source clipboard snapshot to avoid blank image cards.
- `ClipboardItem` 现在会缓存可搜索纯文本，减少重复关键字扫描开销。
- `ClipboardItem` 现在提供轻量级内容指纹，用于更快地定位去重候选项。
- `ClipboardItem` 现在会把协议文本和原始 MIME 数据统一归一化为 URLs / 文本，供共享的类型识别逻辑使用。
- `ClipboardItem` 现在支持创建保留原始 MIME 但跳过立即图片物化的轻量快照条目，减少复制大图时的主线程阻塞。
- `LocalSaver` 现在只读写当前 `.mpaste v4`，并依赖 `CardPreviewMetrics` 提供的预览逻辑尺寸与 HiDPI backing pixels 的居中缩略图及 MIME 偏移来支持轻加载。
- `LocalSaver` 现在只会在轻加载阶段把“无文本、无链接但带缩略图且头部漂移成 Text”的条目纠正回 `Image`，避免富文本快照被误判成图片。
- `ClipboardItem` 现在会优先把已物化的本地图片 MIME 载荷判成 `Image`，避免带着 WPS HTML 的条目在后续显示时又回退到远程 HTML 图片路径。

- `ClipboardItem` now exposes a data-layer `PreviewKind` so rich-text cards and thumbnail workers can share one text-vs-visual preview decision instead of re-deriving it independently.
- `LocalSaver` now exposes a thumbnail-only header rewrite path so preview cache maintenance can clear/rebuild persisted thumbnails without rewriting MIME payload blobs.
- LocalSaver now writes .mpaste v5 with custom alias metadata while still reading v4.

- LocalSaver now writes .mpaste v6 with alias + pin metadata while still reading v4/v5.
- `CardPreviewMetrics.h`: `kCardHeaderHeight` reduced from 64 to 56, giving card content areas more vertical space.
- `ContentClassifier`: Link classification now requires http/https scheme URLs; arbitrary-scheme strings are no longer classified as links.
- `ClipboardItem::buildFingerprint` no longer includes `contentType` in the hash, so fingerprints are now purely content-based.
- `ClipboardItem` 现在保存来源应用名（`sourceApp`）；`LocalSaver` 写入 `.mpaste v7`（在 pinned 之后增加 sourceApp），仍可读取 v4–v6，旧文件的应用名为空。
