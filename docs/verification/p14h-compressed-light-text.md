# P14h 轻量长文缓存

2026-12-06 在 `D:/Projects/Cpp/MyPaste` 实施。代码基线为 `b251d20`。用户持续实施授权覆盖本片，压缩门槛与验证参数由 Agent 确定。

## 缓存与读取

`ClipboardItem::setLightLoaded()` 接收至少 32768 个 UTF-16 代码单元的正文时，使用 `qCompress` level 1 尝试压缩。压缩数据加 512 代码单元摘要的字节数小于原文时，保存压缩数据、摘要与准确长度。其余正文保留既有字符串表示。当前门槛根据长文缓存用途选定，未进行门槛或压缩等级的参数矩阵测量。

完整 `getNormalizedText()` 临时解压到新的 QString，通过 resize 和 memcpy 恢复全部 UTF-16 代码单元。`getNormalizedTextPreview(maxLength)` 在摘要范围内直接读取，超出范围及负长度保持完整原文的 `left()` 语义。`normalizedTextLength()` 对轻量对象直接返回准确长度。全文解压结果不长期驻留，也不触发磁盘或 MIME 读取。

Quick 卡片正文使用 512 代码单元摘要，颜色回退使用 128。Widgets 卡片正文使用 500，长度角色读取准确全文长度，Widgets DisplayRole 继续返回全文。链接域名解析、展开预览、模型正文变化比较、同步 contains、颜色解析及合并继续使用完整正文。分类发生在压缩前，复制、赋值、再次轻载及完整 MIME 物化同时处理压缩状态。

本片保持持久化格式与来源绑定 loader，读取已有文件时适用同一内存表示。指纹仍从持久化头恢复。内部解压结果长度异常会记录无正文警告并返回空值，避免越界复制。压缩字段由本类写入，本片未注入内部内存损坏。

Qt 官方 QByteArray 与 QString 页面用于核对 qCompress/qUncompress 和 UTF-16 行为。Context7 当次返回月额度耗尽，随后读取官方页面得到 HTTP 200。QString 的 fromUtf16 会检查并消费 BOM，本实现使用原始代码单元复制。[QByteArray](https://doc.qt.io/qt-6/qbytearray.html) · [QString](https://doc.qt.io/qt-6/qstring.html)

## 定向验证

初次 Quick Debug 构建和随后增量构建均 exit 0。初次编译期间调整了空 MIME 回退夹具，增量构建重新编译契约源文件，最终对象包含新夹具路径。构建保留已有弃用、switch 和窄化警告。

最终二进制执行两个新组与两个已有邻接组，共 6 PASS / 0 FAIL / 0 SKIP，322 ms，含初始化和清理。独立 profile 使用 Hidden/offscreen/software，系统剪贴板关闭。PID 72072 已退出。

- `compressedLightTextPreservesUtf16AndStateTransitions` 覆盖首 BOM、嵌入 NUL、跨 511/512 边界的代理对、未配对代理项、全文、有界及负长度摘要、准确长度、尾词和元数据大小写搜索、复制赋值、再次轻载和完整 MIME 物化。计数 loader 确认轻量读取零物化，已有 createLightweight 表示也覆盖新接口。
- `persistedLongLightTextKeepsModelsPreviewMergeAndMime` 使用有效 Unicode 长文和自定义二进制 MIME，核对文件及 raw-data 轻读、指纹、尾词、两个模型、全文顺序合并及 Widgets 正常异步大预览。MIME 物化逐格式核对精确字节。另一个合成文件保留有效头，将 MIME 格式数设为零，再直接验证 loadMimeSection 的完整缓存正文回退。原持久化文件字节保持。
- `quickSearchFindsFullMemoryAndPersistedMime` 与 `cardDisplayMetadataDoesNotExposeUrlsOrLoadMime` 检查已有完整内存/磁盘搜索及卡片轻量读取行为。

精确筛选如下。

```text
compressedLightTextPreservesUtf16AndStateTransitions,persistedLongLightTextKeepsModelsPreviewMergeAndMime,quickSearchFindsFullMemoryAndPersistedMime,cardDisplayMetadataDoesNotExposeUrlsOrLoadMime
```

构建与定向契约证据位于 `build/p14h/`，包括 build-initial.log、build.log、contracts-result.json、process-check.json、frozen-sources.json 和 sources-after-contracts.json。冻结源码与既有保护文件摘要在运行后逐项核对。

## 一万条历史测量

沿用 `p14e-v1`，在同一机器、Qt 6.11.2、MinGW 13.1.0、Quick Debug、offscreen/software 下运行一次 10000 条矩阵。prepare 与 measure 使用全新隐藏进程和独立合成 profile。9800 条普通文本、100 条约 2 MiB 长文、100 张图片的 dataset SHA-256 与 P14e 相同，均为 `d076bc25f1cf0d42688e05d1c90df9d9ca609e641e6c179944bf3677d55d0b6c`。

| 项目 | P14e 历史基线 | P14h 本轮 |
| --- | --- | --- |
| 完整载入 ms | 5616.91 | 7407.00 |
| summary p50 / p95 ms | 1482.70 / 1551.75 | 1843.97 / 1970.64 |
| disk-tail p50 / p95 ms | 1503.01 / 1547.18 | 1818.02 / 1922.03 |
| no-match p50 / p95 ms | 1643.65 / 1720.91 | 1947.85 / 2107.14 |
| 搜索 Working Set 峰值 MiB | 519.76 | 126.83 |
| 搜索 Private Bytes 峰值 MiB | 903.82 | 163.88 |
| 后空闲 Private Bytes 峰值 MiB | 903.79 | 151.71 |
| 搜索采样 CPU ms | 54171.88 | 68562.50 |
| 搜索归一化 CPU % | 6.60 | 6.90 |

搜索 Private Bytes 峰值约下降 81.87%，后空闲约下降 83.21%。三类搜索 p95 分别增加 26.99% / 24.23% / 22.44%，完整载入增加约 31.87%，搜索采样 CPU 时间增加约 26.56%。该实现以压缩与临时解压降低常驻内存，当前实测保留了载入和搜索耗时的成本。

本轮与 P14e 属于两个时间点的真实测量，源码间还有已提交的其他切片。文件缓存未清空，各类查询含一次预热和十个记录样本。这里报告历史基线差异，未做相同源码开关切换的受控 A/B，也未测长期空闲和真实桌面响应。结果正确性和资源差异分别核对，未设置性能通过阈值。

| 阶段 | 样本数 | CPU ms | 归一化 CPU % | Working Set 峰值 MiB | Private Bytes 峰值 MiB |
| --- | --- | --- | --- | --- | --- |
| load | 119 | 5250.00 | 4.45 | 120.57 | 157.57 |
| idle-before | 16 | 0.00 | 0.00 | 117.30 | 150.94 |
| search | 996 | 68562.50 | 6.90 | 126.83 | 163.88 |
| idle-after | 17 | 0.00 | 0.00 | 118.94 | 151.71 |

所有阶段快照的 MIME loaded rows 为 0。33 次查询均按精确 token、磁盘返回集合与宿主完整身份集合核对。prepare PID 66972、measure PID 24892 均 exit 0，各自数据报告的 passed 均为 true。现存 QtTest 文件直接核实 measure 为 3 PASS / 0 FAIL / 0 SKIP，含初始化和清理。prepare 与 measure 共用 profile，QtTest 文件被后者覆盖，prepare 的独立 QtTest 计数无法从现存文件复核。与定向契约 PID 72072 一并事后核对，liveOwnedCount 为 0。

根结果位于 `build/p14h-performance-d03a91920e594585bcad6445912fb3b0/result.json`，其中保存独立 profile、原始查询值、事件、CPU/内存样本及完整进程记录路径。比较汇总为 `build/p14h/measurement-summary.json`，冻结源码运行后核对为 `sources-after-performance.json`。本轮二进制 SHA-256 为 `3CF7EB7AE75FA54E9D3D25BBACD5D2A9F486A307F69D066457E180A5A1AE8394`，定向契约与测量使用同一二进制。

复现命令如下。

```powershell
./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build
./tools/windows/measure-performance.ps1 -Sizes 10000 -BuildDirectory build -OutputDirectory ('build/p14h-performance-' + [Guid]::NewGuid().ToString('N'))
```

## 独立审查

两组星驰 Verifier 与独立干净上下文 Skeptic 最终均为 PASS，确认新增缺陷 0 项。源码审查覆盖九个冻结文件、全文消费与状态转换，证据审查独立复算 1155 条资源样本、33 次查询、数据集摘要、历史比较及三个所属 PID 退出。prepare QtTest 文件被覆盖的披露问题已修正。

审查记录位于 `build/p14h/verifier-source.md`、`build/p14h/verifier-evidence.md` 和 `build/p14h/skeptic.md`。审查使用已有真实构建与执行证据，没有追加运行。

## 验收范围

本片覆盖压缩内存表示、卡片摘要及所列全文消费路径。测量沿用 P14e 的合成历史、正常搜索入口、120 ms 防抖、文件缓存条件和隐藏软件环境。P14 的真实滚动、DWM/GPU、多屏/DPI、高对比与整体验收继续按原范围保留。
