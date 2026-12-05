# P12d 普通删除与取消收藏一致性

2026-12-05。普通删除和取消收藏复用 P12c 的 checked 磁盘删除结果，只有实际成功的稳定 ID 才推进索引、模型和界面。当前实施已集成，正常 Debug 构建、两新增组及最后一轮单项选择回归通过，星驰分组审查与独立复审通过。

## 实现行为

持久化包装先调用 P12c 的 `removeExpiredItemFileChecked`，保留主文件先于 OCR 侧车的删除顺序、路径归属、原生不存在判断及保存/扫描门禁。成功后才更新索引、pending、计数和 generation。quiet 包装不发持久化通知，nonquiet、pending 及兼容 void 入口成功后各发一次。失败、暂缓或重复删除返回 false，兼容 void 调用方继续可用。

ActionService 在删除前解析、去重并复制实际目标名称。已有模型匹配失败后继续按现有索引查找同内容、不同名称的副本，命中后的磁盘失败直接保留失败结果。计数或持久化通知可能同步重建分页模型，成功后按稳定名称重新查当前行再更新模型。无 service 的纯模型入口继续返回实际删除结果。

Widgets 单项和批量删除共用结果提交。仅成功项移除缩略图缓存、OCR pending 及重试状态。部分失败保留仍存在的选择与预览，分页刷新后重新定位失败项，单项成功后的下一项选择沿用原行为。结果中的值在信号发出前复制，避免同步删除原行后访问悬空引用。

Application 接收取消收藏请求后，先 checked 删除 Favorites 副本，成功后再清理来源、历史及 Favorites 会话的星标。菜单、hover 和批量入口等待协调结果。失败时保留星标，控件可用于重试。保存进行中和读取结果尚未应用的暂缓需要稍后重新执行操作。

## 集成与实际验证

星驰实施树基于已提交的 P12c `69d869b`，冻结 19 个源码及所属说明路径。主流程核对逐文件 SHA-256 和字节数，再集成到包含 P13d1 的 `9aedf7b`。五个文件的冲突均为 output 文件头，解决副本从当前主目录重新生成，并绑定当前文件摘要。两个历史保留契约的完整文本在三方结果中逐字保留，包含 spontaneous hide/show 修复断言。

新增业务组为以下两组。

```text
explicitDeletionCommitsActualResults
unfavoriteWaitsForCheckedCopyRemovalInBothHosts
```

受影响的既有回归为以下两组。

```text
favoriteStateSurvivesEvictionAndRecaptureInBothHosts
widgetsBindsSharedSessionAndAppliesServiceCompletionOnce
```

删除组以 standalone、Widgets 连续和分页三行，覆盖真实 Windows 文件句柄阻止删除及解除后的重试、匹配失败、去重部分成功、保存暂缓、不同名称的未物化副本、纯模型及包装通知幂等。55 条合成历史经过 Delete 入口核对失败选择、预览、缓存、OCR pending 和页尾补入。

取消收藏组覆盖两个宿主及历史/Favorites 来源四行，核对锁失败、保存暂缓、不同名称副本及批量部分失败。Widgets 还经过菜单和 hover 的正常请求入口。P12c 的主文件/侧车顺序及扫描生命周期证据由 `p12c-checked-history-expiry.md` 承接。

首次正常 Debug Quick 构建以 Parallel8 执行时，编译器报告内存不足。相同配置降为 Parallel2 后构建退出 0，MPaste 与 profile_tests 目标完成。日志分别为 `build/p12d-build.txt` 和 `build/p12d-build-retry2.txt`。

四个 filter 首次隐藏离屏执行得到 9 passed、2 failed、0 skipped，4669ms，进程退出 2。分页场景中的最后一项实际为 page-54，夹具预期 page-49。Favorites 来源的 Widgets 重试没有发出预期计数通知。两处进入首轮诊断与修复，原有收藏和呈现完成回归均通过。

运行使用独立合成 profile、显式 offscreen 插件路径和 software Quick。证据在 `build/p12d-contract-20261205-222746-021147`，PID3348 已退出，随后 CIM 查询没有 MPaste 或 profile_tests。分组 Verifier 和独立 Skeptic 结果见下文。原生桌面交互、物理快捷键、真实目标接收和真实历史未参与本片验证。

首轮修复使合成文件修改时间与条目时间一致，并向实际列表视口显式发送 MouseMove 后核对 hover 目标，再点击真实按钮。Debug 增量构建退出 0，两新增组为 9 passed、0 failed、0 skipped，4682ms。证据目录为 `build/p12d-fix1-contract-20261205-224702-527290`，PID4648 已退出。

核心规则审查发现 P12D-CORE-01，成功单项删除未选中行时错误恢复了旧选择，违反原有下一项规则。第二轮修复范围为单项成功选择与既有删除业务组的回归断言。原有同长度早期分页窗口的成员保留行为仍存在，文件修改时间与条目时间不一致时可能影响首批顺序，该行为未在本片调整。

第二轮修复在单项成功后清空用于恢复的旧选择快照，让目标原位置决定下一项，零成功与批量路径继续沿既有恢复逻辑。正常 Debug 退出 0，删除组为 4 passed、1 failed、0 skipped，1967ms。连续列表新增选择场景通过；分页新增夹具在删除前得到反向入列顺序，第三轮只修正合成准备。证据目录为 `build/p12d-fix2-contract-20261205-225544-622118`，PID29216 已退出。

第三轮仅按分页索引 prepend 语义反转新增 A/B/C 场景的保存顺序，原有硬断言保留。正常 Debug Parallel2 构建退出 0，删除组为 5 passed、0 failed、0 skipped，2331ms，证据目录为 `build/p12d-fix3-contract-20261205-230403-374116`，PID5368 已退出。生产修复及取消收藏组自第二轮起保持字节一致。核心 Verifier 的选择发现已修复，宿主 Verifier 为 Spec PASS / Quality PASS。最终独立 Skeptic 为 Spec PASS / Quality PASS，P12D-CORE-01 已关闭，无未关闭发现。

最终审查报告为 `build/p12d-core-verifier.md`、`build/p12d-hosts-verifier.md` 及 `build/p12d-skeptic.md`。两组规则经分工核对后，由未参与实现的干净星驰上下文复核发现及三轮差异。`git diff --check` 和提交前 cached check 通过。结束后 CIM 未查到 MPaste 或 profile_tests。
