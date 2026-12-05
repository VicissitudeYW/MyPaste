# P18b 显式关联共享与双向更新

2026-12-05。共享窗口提供发布并关联所选条目、导入并关联、发布更新和应用所选版本四项显式操作。Quick 与 Widgets 共用同一窗口。双方保留各自稳定条目 UUID，按直接后继版本交换完整原始 MIME，接收端保留最新本地元信息。

## 版本与事务

交换包 v2 在原有固定文件和有界校验上增加 `originPublisherId`、`lineageId`、`parentVersionId`，当前版本 UUID 沿用 `id`。根版本没有父版本且 publisher 等于 origin，后继绑定父版本。v1 快照入口和独立副本导入继续可用。

完整 MIME 基线沿用正文编辑的序列化算法，格式名排序后以 `QDataStream::Qt_6_0` 序列化格式名列表及每个原始 QByteArray，再计算 SHA-256。基线包含名称、长度及全部原始字节。目标模型、磁盘与不可变父包都须通过核对，才应用直接后继。版本推进从最新完整元信息读取中保留接收端 alias、pin、时间、来源、完整 icon/favicon 等本地字段。

本地账本 v2 保留旧 entries，增加 links 和 operations。读取和写入共用 schema 及三数组总量 10000 的约束。纯序列化先固定版本身份、本地 UUID 和旧/新 MIME revision，pending 意图持久化成功后才创建交换目录及载荷。恢复遇到精确旧内容时继续提交，遇到精确新内容时补齐账本，第三种内容报冲突。已完成版本重放保留后来本地编辑及删除。相同版本 ID 的包被篡改、错误父版本、分叉、来源失效或本地基线变化均拒绝覆盖。

操作持有的 QLockFile 跨 worker 与 GUI 生命周期，取消作废代次并等待自有 worker 退出。内容已提交时继续账本收尾，失败反馈保留可恢复状态。所有包、来源及账本读取继续采用既有大小、路径与类型限制。

## 实际验证

执行 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build` 成功，最新修复后的日志为 `build/p17b-p18b-retry-build.txt`。环境为 Qt 6.11.2、MinGW GCC 13.1.0。`git diff --check` 通过。

使用全新独立 profile、明确 offscreen 插件路径、内存剪贴板边界和隐藏进程，重跑两个定向契约。结果 4 passed、0 failed、0 skipped，含初始化和清理，用时 3368 ms，退出码 0，无超时。最新证据为 `build/p18b-fix1-retry-20261205-185505-892566/run-result.json` 及 `artifacts/sharing-contracts.txt`。

| 契约 | 核验内容 |
| --- | --- |
| `linkedProfilesBidirectionalRoundtripAndRestart` | 实际独立 A/B 子进程经四个 service 入口完成 A→B→A，重启沿用关联和各自 UUID，核对 HTML、自定义 MIME 原字节、接收端最新元信息及完整大图标尺寸和像素 |
| `linkedConflictsRecoveryAndCancellation` | v1 迁移、pending 已落盘且目录未创建时保持固定身份恢复、发布暂存/完整包恢复、无内容后继、old/new/third 恢复、编辑与删除重放、同 ID 篡改、错误父与分叉、缺失基线、提交前后取消、queued 来源失效、账本总量边界及实际 Widgets 设置按钮至首次关联根发布 |

契约显式把本地时间设为合成固定旧日期 `2025-03-04T05:06:07Z`，产生一条 `TIME REGRESSED` warning，该项及其后断言通过。关联根意图落盘后通过双门控测试故障点暂停，其他恢复窗口通过构造账本和磁盘状态验证。`importLink` 与 `publishUpdate` 的 pending 窗口尚未分别合成。运行结束后查询未发现 MPaste 进程。

修复后首次执行曾因新增 Widgets 夹具重复插入同 UUID 失败。checked 保存已同步通知真实分页模型加载来源，夹具现检查自动物化和完整原始 MIME，再继续实际设置按钮、来源选择及发布。上述最新结果对应此夹具修正后的版本。

## 审查与验收边界

格式/MIME、事务/生命周期和界面/契约三组星驰审查，经独立 Skeptic 确认四项 P2。round1 修复后，新的干净上下文星驰 Skeptic 逐项复核，Spec PASS、Quality PASS，四项均关闭，未发现 fix-only 新增的阻断问题。冻结清单 15 个文件的 SHA-256 与修复 manifest 全部匹配。审查记录位于 `build/p18b-format-review.md`、`build/p18b-transaction-review.md`、`build/p18b-ui-review.md`、`build/p18b-skeptic-review.md` 和 `build/p18b-fix1-skeptic-review.md`。

发布者和版本链 UUID 提供目录信任下的逻辑身份。可信发布者认证、逐接收人权限及撤销继续保留在 P18。已读取或导入的数据由持有方控制。云同步、自动同步和删除传播仍待后续范围确定。

最大 16 MiB 的 checked 保存、原始 MIME 回读、图片解码与缩略图准备继续走同步 GUI 路径。最终清单提交及完整包复验也在 GUI 段，最大载荷停顿尚未测量。路径检查和实际操作之间仍有目录树被替换的竞态，网络盘 I/O 没有硬截止时间。

未注入真实磁盘写失败或强杀进程。多机网络目录、ACL、原生文件选择器和桌面视觉仍待验收。P18 父项继续开放。
