# P12c 自动过期清理的实际删除结果

2026-12-05。此切片修复主 `.mpaste` 删除失败后，索引和界面仍移除条目的问题。正常 Debug 构建、定向离屏契约、星驰分组审查及独立复审通过。审查发现的 DISK-01 已在第 1 轮修复后关闭，最终 Spec PASS、Quality PASS。

## 行为与范围

`ClipboardBoardService::trimExpiredItemsChecked` 返回实际删除、失败、暂缓和 OCR 侧车清理失败四类路径。公开 `QStringList` 包装仅返回实际删除路径，session 及 Widgets 依此更新模型和缓存。主文件成功删除或原生检查确认缺失后才清侧车。主文件失败时保留索引、侧车、保存队列、模型、计数、选择及内部写入代次。侧车单独失败时完成已删除主文件的逻辑移除，并单独报告该诊断。

Windows 使用原生文件属性检查区分确认不存在与检查失败，POSIX 使用 `lstat` 和 `ENOENT`。目录、链接或不确定的检查结果作为失败。路径须属于当前服务的已知索引。该处理遵循现有文件系统语义，外部并发修改仍存在跨路径竞态边界。

保存队列或 in-flight 保存中的候选暂缓。scanner 门禁覆盖派发到最终 GUI 回调整体结束，raw 门禁覆盖派发、排队结果、缓冲及同步装载通知的重入。正常采集的下次清理机会重试暂缓项。新服务尚未发起扫描时仍可清理其同步已知条目。成功批次更新一次计数、内部代次与持久化通知，重复清理保持幂等。计数信号可能同步重建 Widgets 分页模型，调用者在通知后按稳定名称重查，恢复仍存在的选择。

本片沿用 pinned、Favorites 和 retained Pinboard 的保护及既有 `.mpaste`、MIME 与懒加载语义。普通显式删除和取消收藏的结果传播由 P12d 承接。

## 实现与验证边界

实施工作树基线为 `6d9bea8`，主工作区集成基线为 `a3cedc8`，两者间仅新增 P17c 暂停交接文档。集成前验证 11/11 源码与 README 的 SHA-256。P17c 未完成业务源码已移到独立交接树，当前构建仅含本片业务变化。新增可翻译字符串为零。

四个新增契约方法共用合成样本，覆盖锁文件及解锁重试、缺失主文件和侧车独立失败、pending/in-flight 保存、scanner/raw GUI 应用边界。另复用既有双宿主保留规则回归。唯一测试 hook `waitForHistoryReadWorkersForTest` 受测试构建、隔离 test profile 和 offscreen 三重门禁约束，只在 5 秒共用预算内等待读取 worker，保留 GUI 排队回调，供契约控制其应用时点。

正常 `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build` Debug 构建退出 0，日志为 `build/p12c-build.txt`。编译保留既有弃用及未使用函数警告。离屏 application suite 运行四个新增方法及既有 `captureAppliesRetentionAndPreservesPinnedAndFavoritesInBothHosts`，含数据行、初始化和收尾共 10 passed、0 failed、0 skipped，耗时 1072 ms。

独立 profile 为 `build/p12c-contract-20261205-210814-554553`，结果与输出位于其 `run-result.json`、`process-output.txt` 和 `artifacts/application-contracts.txt`。runner 显式设置 offscreen 插件路径和 software Quick，使用隐藏进程与合成样本，系统剪贴板关闭。Windows 无删除共享的真实文件句柄用于锁定失败并先确认删除 probe。日志中的失败和暂缓数量为这些夹具的预期分支。PID 31608 正常退出，随后进程清单无 MPaste。

源码静态差异检查通过，分组审查及最终独立复审通过。原生桌面、真实历史和日常安装均不参与验证。

## 第一轮审查修复

独立磁盘 Verifier 与干净上下文 Skeptic 确认 DISK-01 P2。53 条匹配历史中，第二页首项因其前方一项成功删除移到第一页，当前页恢复无法保留该失败项选择。生命周期 Verifier 的 Spec 与 Quality 均通过。

第 1 轮修复在既有轻索引中增加 `filteredItemIndex`，复用类型、关键词与异步命中筛选规则，在通知返回后以当前焦点稳定名称优先定位新页面，再恢复同页多选。多选被页界切开时，采用仍存在的当前焦点所在页优先策略，恢复该页的原选择。新增共享夹具方法含未筛选、关键词和类型三行，均跨越每页 50 条边界，并经过正常 capture 入口。主流程核对 7/7 修改前后摘要及完整 11/11 源码摘要后集成。

第 1 轮修复后正常 Debug 构建退出 0，日志为 `build/p12c-fix1-build.txt`。新跨页方法三行与既有锁失败/重试三行同次运行，含初始化和收尾共 8 passed、0 failed、0 skipped，2639 ms。证据位于 `build/p12c-fix1-contract-20261205-212836-175397`。PID 55280 正常退出，随后 CIM 无 MPaste。此次仅重复受修复影响的选择与锁重试组，其余磁盘和生命周期继续引用前次 10/0/0 证据。

独立定点复审直接核对源码、完整及增量摘要、构建日志和契约输出，结论为 Spec PASS、Quality PASS、DISK-01 ADDRESSED，无新增 P0/P1/P2。分组与复审记录分别为 `build/p12c-disk-review.md`、`build/p12c-lifecycle-review.md`、`build/p12c-skeptic.md` 和 `build/p12c-fix1-review.md`。焦点优先多选及异步命中参数传播经源码核对，动态契约覆盖三种筛选下单焦点跨页恢复。
