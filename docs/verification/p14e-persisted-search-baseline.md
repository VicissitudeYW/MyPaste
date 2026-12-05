# P14e 持久化检索与载荷驻留基线

2026-12-06 在 `D:/Projects/Cpp/MyPaste` 完成。基线源码提交为 `b008511`，本片增加隔离契约、Windows 测量入口与相应说明。工程参数由 Agent 在用户持续实施授权下确定，三档真实测量已完成，独立审查结论见下。

## 测量条件

机器为 Intel Core i5-14490F，10 核、16 逻辑处理器，物理内存 34,194,747,392 字节。系统为 Windows 11 专业版 10.0.26300 build 26300 x64，PowerShell 7.7.0。工具链为 Qt 6.11.2、MinGW 13.1.0、CMake 3.31.6，Quick Debug，offscreen/software。环境原始记录位于 `build/p14e/environment.json`。

每个规模使用一个新 GUID profile，prepare 与 measure 各用全新隐藏进程，两阶段共用各自的合成文件。测量进程通过正常 session、model、QuickPanelHost filter 路径，期间没有创建 QML 窗口。系统剪贴板和桌面集成均关闭。CPU/内存表反映这条无窗口路径。契约入口之前已有 QApplication、主题与字体初始化，`loadMs` 从函数内提交 deferred load 开始。

`p14e-v1` 每 100 项包含 98 项 1024 字节普通 `text/plain`、1 项 2,098,176 字节长 `text/plain`、1 项 1200×900 RGB32 图片及 96×72 缩略图。内容、身份和时间确定，位置为普通文本 0–97、长文 98、图片 99。数据集清单记录所有 ID、MIME 类型、字节、SHA-256、持久化文件大小/摘要、类型汇总及整体摘要。正常 LocalSaver 写入完整长文和原图。

measure 阶段核对参数、查询、文件名、大小、修改时间和清单摘要，未重新哈希各文件内容。解析后的完整清单在 load 计时前释放。系统文件缓存未清空，prepare 写入、清单预检和前次查询都可能使缓存变热。独立进程隔开了生成器与测量对象的分配历史。

## 载入与检索

| 历史条数 | 普通文本 / 长文 / 图片 | 持久化 MiB | 完整载入 ms |
| --- | --- | --- | --- |
| 100 | 98 / 1 / 1 | 6.32 | 149.85 |
| 1,000 | 980 / 10 / 10 | 63.19 | 1412.27 |
| 10,000 | 9800 / 100 / 100 | 631.86 | 5616.91 |

完整载入的终点为真实 `deferredLoadCompleted`，此时 model 与索引均为该规模的全量条目。额外的 `loadMilestones` 分别记录首批 `itemsLoaded` 的 40 行、`indexReady` 时的行数和 pending。三档索引就绪时均只有 40 行已物化。后续载入时间属于此隐藏路径。

| 历史条数 | 查询 | 预热 ms | p50 ms | p95 ms |
| --- | --- | --- | --- | --- |
| 100 | summary | 139.40 | 127.63 | 153.33 |
| 100 | disk-tail | 125.05 | 136.63 | 158.32 |
| 100 | no-match | 127.03 | 138.90 | 146.01 |
| 1,000 | summary | 222.33 | 223.05 | 236.63 |
| 1,000 | disk-tail | 227.00 | 227.40 | 237.88 |
| 1,000 | no-match | 240.03 | 234.79 | 242.20 |
| 10,000 | summary | 1474.06 | 1482.70 | 1551.75 |
| 10,000 | disk-tail | 1513.04 | 1503.01 | 1547.18 |
| 10,000 | no-match | 1641.20 | 1643.65 | 1720.91 |

`summary` 命中每组第 0 项，`disk-tail` 命中每组长文的尾部词，`no-match` 结果为空。每类 1 次预热与 10 次记录，依次清空查询、确认全量恢复、提交新查询。计时包括正常 120 ms 防抖、同步过滤和完整异步磁盘查询，终点为精确递增 token 的 `keywordMatched` 被观测。随后核对磁盘返回集合与完整宿主结果的看板 ID、条目 ID 和数量，33 个查询均完成。

长文尾词不在服务的 512 字符轻索引中，但完整 `normalizedText` 仍保存在轻量 header。部分结果可能早于磁盘查询结束可见，表内数值按磁盘查询完成信号计时。nearest-rank 的 p50 为 10 个排序样本中的第 5 个，p95 为第 10 个。本片没有设定性能通过阈值，`passed` 表示数据与执行正确性。每个查询的原始 10 个值、预热和全部 11 个 token/结果集合均保留。

## 隐藏阶段资源

| 历史条数 | 阶段 | 样本数 | CPU ms | 归一化 CPU % | Working Set 峰值 MiB | Private Bytes 峰值 MiB |
| --- | --- | --- | --- | --- | --- | --- |
| 100 | load | 3 | 15.62 | 0.79 | 27.85 | 8.94 |
| 100 | idle-before | 16 | 0.00 | 0.00 | 32.46 | 17.61 |
| 100 | search | 73 | 546.88 | 0.77 | 33.45 | 18.09 |
| 100 | idle-after | 16 | 0.00 | 0.00 | 32.95 | 17.48 |
| 1,000 | load | 22 | 296.88 | 1.41 | 68.35 | 81.44 |
| 1,000 | idle-before | 17 | 0.00 | 0.00 | 77.80 | 99.21 |
| 1,000 | search | 120 | 4218.75 | 3.53 | 78.95 | 100.02 |
| 1,000 | idle-after | 16 | 0.00 | 0.00 | 78.93 | 99.99 |
| 10,000 | load | 90 | 3421.88 | 3.86 | 508.98 | 885.41 |
| 10,000 | idle-before | 17 | 0.00 | 0.00 | 518.25 | 902.72 |
| 10,000 | search | 826 | 54171.88 | 6.60 | 519.76 | 903.82 |
| 10,000 | idle-after | 16 | 0.00 | 0.00 | 519.74 | 903.79 |

采样目标间隔为 50 ms，保留实际 UTC、Stopwatch elapsed、累计 CPU 毫秒、Working Set 和 Private Bytes。100、1000、10000 条三档的实际相邻采样间隔分别为 60–76、59–79、58–78 ms。四阶段依次为 load、idle-before、search、idle-after，两个 idle 各等待约 1000 ms。

每阶段只使用 begin/end 闭区间内部样本。CPU ms 为内部首尾样本累计 CPU 的差，采样墙钟为二者 UTC 差。归一化百分比为 `100 × CPU ms ÷ 采样墙钟 ms ÷ 16`。表内内存峰值为阶段采样最大值。四阶段均取得至少两个有效样本，原始点、事件墙钟、采样墙钟与首尾时间完整保留。短 load 若不足两点，入口会报告空 CPU 值和 `insufficient_samples`。三个非 load 阶段样本不足会失败。

各规模八个阶段快照的已加载 MIME 行数均为 0，load.begin 为 0 行，load.end 及以后为 100、1000、10000 行。探针仅通过已物化行的 `itemPtrAt()->isMimeDataLoaded()` 观察状态。完整 header/normalizedText、索引、缩略图、线程临时分配和分配器保留都可能占用内存，实际占用由进程采样体现。两个短 idle 区间内采样 CPU 差均为 0，持续空闲功耗与长期内存行为仍需独立测量。

## 验证与保留证据

构建命令为 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，exit 0。日志保留既有 QDateTime 弃用及 QSignalSpy count 窄化警告，本片固定时间夹具也使用同一已弃用 QDateTime 重载。构建并非无警告。

三档 prepare 和 measure 均 exit 0，每进程为 3 PASS / 0 FAIL / 0 SKIP，包含 init/cleanup。最少关联契约为 `quickSearchFindsFullMemoryAndPersistedMime`、`cardDisplayMetadataDoesNotExposeUrlsOrLoadMime` 与本片方法组合，4 PASS / 0 FAIL / 1 预期 SKIP，274 ms，PID 26224 已退出。精确单方法 FILTER 门禁使大型矩阵在普通完整契约中跳过。

| 历史条数 | prepare PID | measure PID | 两进程退出码 |
| --- | --- | --- | --- |
| 100 | 13416 | 34660 | 0 / 0 |
| 1,000 | 49720 | 57788 | 0 / 0 |
| 10,000 | 53352 | 29088 | 0 / 0 |

七个所属 PID 的退出已由 runner/定向契约确认，事后 liveOwnedCount 为 0。PowerShell Parser 为 0 错误。`git diff --check` 及新脚本空白检查通过。两组星驰 Verifier 分别核对探针正确性和 runner 安全/证据，均 PASS、确认新缺陷 0 项。独立干净上下文 Skeptic 亦 PASS、确认新缺陷 0 项，包含三档查询集合和 10000 条搜索阶段采样复算。三份审查报告保留于 `build/p14e/probe-verifier.md`、`runner-verifier.md` 和 `skeptic.md`。超时与异常退出分支仅静态核验，六个性能子进程本轮均正常退出。

复现入口如下，第二次仅测尚未运行的规模。

```powershell
./tools/windows/measure-performance.ps1 -Sizes 100 -BuildDirectory build -OutputDirectory ('build/p14e-100-' + [Guid]::NewGuid().ToString('N'))
./tools/windows/measure-performance.ps1 -Sizes 1000,10000 -BuildDirectory build -OutputDirectory ('build/p14e-remaining-' + [Guid]::NewGuid().ToString('N'))
```

本轮根结果位于 `build/p14e-100-e31ecd085fe94493ba1e3d3b6db58b00/result.json` 与 `build/p14e-remaining-a72622649b0b4d28ae761351ca72ff46/result.json`。每个规模保留独立 profile、`performance-dataset.json`、`performance-result.json`、八行 `performance-events.jsonl`、stdout/stderr 及 `measure-samples.jsonl`。汇总与独立算术复核为 `build/p14e/measurement-summary.json`，构建、关联契约、冻结/保护哈希、进程退出记录均位于 `build/p14e/`。这些原始材料留在 ignored build 目录，正式报告和执行入口纳入版本控制。

本轮二进制 SHA-256 为 `1F7C91D22E9CBD1D272A48BD9FDCB5D5727925AD8F652A8BF9C72C25C909AAF7`。runner 记录 `sourceHead=b008511` 的完整 SHA 与 `sourceDirty=true`，四个冻结实现文件如下。测试后哈希仍一致，原有 `qml.qrc` 和暂停树 `qml/Main.qml` 保护值亦一致。

| 文件 | SHA-256 |
| --- | --- |
| `tests/quick/ApplicationContracts.cpp` | `3421326F8FD31295898E2652EA93A6E93558BEABDB91D22F6195A9718AA33120` |
| `tests/quick/README.md` | `AC4BB634D885AA6A528EAD2D3D2F1C847A65E43B3A3240822DC532BD4175F2BB` |
| `tools/windows/measure-performance.ps1` | `A11551BC475B76D5B6FC58BEC1C1B7D25A9FDEF634CE6F3CC8A5FA3A0F9F123C` |
| `tools/windows/README.md` | `5E8EB23442778EC259077D9D9F4AF81B26613D056682621D0EC1F19DFF14B66B` |

## 继续边界

P14e 完成无窗口持久化检索与驻留基线。P14 总项中的正常首张可读卡片、重显、原图/受限长文预览、滚动响应和帧序列仍可按独立小片推进。物理快捷键、EmEditor 焦点、DWM/GPU、真实滚轮、多屏/DPI、高对比与桌面体验沿原验收范围保留。此轮没有运行这些桌面项目。
