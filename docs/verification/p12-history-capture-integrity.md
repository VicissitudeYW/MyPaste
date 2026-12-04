# P12 历史与采集完整性闭环

日期：2026-12-04

P12 覆盖重复采集、并发到达、MIME 保真、懒加载、`.mpaste` v4–v6 兼容、v7 回写、保留保护和重启读回。每项对应的实现或验证证据如下。

| 验收点 | 证据与结果 |
| --- | --- |
| 内容去重与丰富内容升级 | `captureUpgradePreservesIdentityAndMetadataInBothHosts` 和 `duplicateAtFrontKeepsItsExistingTimestampInBothHosts` 覆盖 Widgets 与共享板块会话的指纹去重、身份/别名/置顶保持和复制时间不变。 |
| 索引就绪前的并发复制 | `startupPreservesEveryCopyWhileHistoryIndexBuilds` 的 RED 阶段复现三条只留下末条。修复后按到达顺序回放，三条均落盘，最新项仍置顶。详见 [P12b](p12b-startup-capture-queue.md)。 |
| 原始 MIME 持久化与导出 | P01 七类合成样本逐项回读正文和额外 MIME。P02 Quick/Widgets 原生隔离读回覆盖中文、HTML、自定义 MIME 与图片，并验证同一 profile 的历史重启读回。详见 [P01](p01-windows-isolation.md) 与 [P02](p02-qml-adapter.md)。 |
| 懒加载 | `cardDisplayMetadataDoesNotExposeUrlsOrLoadMime` 验证磁盘轻量链接在显示摘要时 MIME 仍未加载，`lightImageLoadsThumbnailFromDiskOnceOnDemand` 验证图片缩略图按需只读取一次。详见 [Quick 契约说明](../../tests/quick/README.md)。 |
| v4–v6 读取与 v7 回写 | 旧格式样本分别验证别名/置顶默认值、正文和自定义 MIME，迁移后的 v7 再读回来源应用名与 MIME。详见 [P12a](p12a-legacy-format-roundtrip.md)。 |
| 保留保护 | `captureAppliesRetentionAndPreservesPinnedAndFavoritesInBothHosts` 确认历史超期条目清理与置顶/收藏保留行为。 |
| 重启恢复 | P01 隔离 fixture 两次启动均精确恢复七条合成历史；P02 NativeClipboard smoke 的 Quick 与 Widgets 汇总均记录 `nativeClipboardRestartVerified=true`。历史和剪贴板样本均由测试生成。详见 [P01](p01-windows-isolation.md) 与 [P02](p02-qml-adapter.md)。 |

P12 以隔离合成数据完成。实时剪贴板的重复通知与桌面环境行为仍遵循 P02、P03 等各自的桌面验收状态，不将这些状态合并进本片结论。
