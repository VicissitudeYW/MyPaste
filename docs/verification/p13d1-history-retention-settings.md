# P13d1 历史保留设置

2026-12-05。双宿主现在共用历史保留设置内容，支持日、周、日历月、日历年和永久，草稿经明确保存后生效。正常 Debug 构建和两组定向离屏契约已通过，星驰分组审查及修复后的独立定点复审均通过。

## 保存行为

有限期限接受 1 至 9999 的整数。新 profile 缺省一个日历月，旧完整合法配置继续采用已保存值，包括原有 30 天。月和年按日历计算，缩短判定使用同一参考时刻比较 cutoff。永久转有限以及有限期限的实际缩短均须确认，取消确认保留草稿。确认期间其他设置内容若已改变运行策略，保存前重新比较并按需再次确认。

Widgets 在原保留区嵌入 `HistoryRetentionSettingsWidget`，Quick 通过托盘打开相同内容的专用对话框。普通父设置页保存与 accept 保留草稿，关闭并重新打开设置会话时重新读取已应用值。保存失败显示内联错误，保留原运行策略及草稿，解除错误条件后可原地重试。

`configureHistoryRetention()` 每次创建新的 QSettings backend，写入四个保留键，调用 `sync()` 并核对 `status()`。全部成功后才更新运行策略并发送一次设置级通知。失败时尽力恢复旧键及其原存在性。通用 `saveSettings()` 已移除保留键写入，以免其他设置操作覆盖草稿或兼容信息。QSettings 的跨键写入和失败回滚属于尽力恢复，异常环境下磁盘四键的事务性没有保证。

成功反馈仅表示策略已保存。下一次成功新增历史条目的正常 capture 按现有清理路径应用策略，历史仍在加载或保存时可继续暂缓。去重 capture 分支没有独立清理时钟。固定项及实际磁盘失败保护沿用 P12c，相关证据见 `p12c-checked-history-expiry.md`。

## 配置兼容

旧日、周、月单位编码 0、1、2 保留，新年、永久编码为 3、4。新版写入 `main/historyRetentionValueV2` 和 `main/historyRetentionUnitV2`，同时写入旧 `main/historyRetentionValue` 和 `main/historyRetentionUnit` 的有限投影。年投影为 `min(value * 12, 9999)` 月，永久投影为 9999 月。

四键全缺失时采用新缺省值。只有完整合法旧两键时沿用旧值。完整合法 v2 与旧投影相符时采用 v2，旧两键偏离投影时视为旧程序已编辑并采用其当前有限策略。半套键、非整数、未知单位、越界值或其他不完整组合在内存中保守采用永久并提示配置异常，用户明确保存后才修正保留键。

旧程序对永久和大年数只支持 9999 月的有限投影。旧 Widgets 的加载自动保存链及数值上限也可能重存旧键。旧程序编辑后的最终位值恰好等于投影时，四个标量键无法辨别该次编辑，新版继续采用 v2。这些兼容规则是本片的实现决定。

## 窗口生命周期

Quick 设置对话框由 host 以 QPointer 管理，重复打开激活已有窗口并保留草稿。打开前完成面板隐藏周期并取消 publication。设置或缩短确认打开期间，show/toggle 入口在捕获活动目标之前激活对应窗口并返回，Windows 目标排除自身进程。host 在 QML engine 销毁前关闭和销毁设置及确认窗口。

Widgets 的初始化草稿入口和共享内容的取消确认入口均检查 `event->spontaneous()`。系统最小化及恢复产生的 hide/show 保留当前草稿和确认，普通关闭与重新打开继续执行会话收尾和初始化。

离屏契约核对了对象状态、入口门禁和 owner 销毁。原生前台焦点、实体快捷键、物理 IME 与桌面窗口效果未参与本次验证。

## 实际验证

主流程将独立树的 22 个交付路径按摘要核对后集成，三方合并保留已提交的 P12c。集成后 XML 解析及 `git diff --check` 通过，新增业务方法恰好为以下两组。

```text
historyRetentionConfigurationAndCheckedSaveContracts
historyRetentionSharedHostsAndCaptureContracts
```

一次正常 Debug Quick 构建通过，命令为 `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，退出 0，日志为 `build/p13d1-build.txt`。编译保留既有警告，新增日历夹具含 QDateTime 构造函数弃用警告。

配置组覆盖缺省及旧配置、四键读取表、旧投影和旧编辑识别、非法输入及边界、月末和闰年、缩短方向、无效日期、checked 保存失败、草稿保留、解除阻塞重试及成功后新进程恢复。双宿主组覆盖草稿与普通父页保存、缩短取消及确认、策略变化后二次确认、程序性刷新、Quick 单实例与唤起门禁、关闭和 owner 销毁，以及下一次正常新增 capture 的策略应用。

定向 runner 在独立合成 profile `build/p13d1-contract-20261205-215459-522604` 中同次执行两组，包含初始化和收尾共 4 passed、0 failed、0 skipped，耗时 2877 ms。证据为该目录的 `run-result.json`、`process-output.txt` 及 `artifacts/application-contracts.txt`。Qt 使用显式 offscreen 平台插件路径和 software Quick，系统剪贴板关闭。进程 PID 15200 正常退出，随后 CIM 未发现 MPaste 或 profile_tests 进程。

新 profile probe 使用普通 QProcess。Qt 官方 v6.11.2 的 `qprocess_win.cpp` 在父进程没有控制台时默认设置 `CREATE_NO_WINDOW`，已有控制台时沿用父控制台。probe 没有请求新控制台或覆盖 flags。核对记录为 `build/p13d1-probe-window-check.md`，原源码摘要保持一致。

Qt QSettings 的 sync/status、首个错误状态和默认原子同步要求，及 QProcess Windows 创建参数接口，已通过 Context7 当前 Qt 6 文档和 Qt 官方页面交叉核对。Context7 未提供精确 6.11.2 文档索引，控制台 flags 另以官方 6.11.2 源码核实。

两份分组 Verifier 对配置持久化和宿主生命周期分别给出 Spec/Quality PASS。独立 Skeptic 确认 UI-01 P2，原 Widgets `showEvent()` 会在系统恢复仍打开的设置窗口时初始化草稿，造成未保存输入丢失。第 1 轮修复为父 show 与共享 hide 增加非 spontaneous 门禁。后者也保留最小化前已有的缩短确认。

修复后正常 Debug 增量构建退出 0，日志为 `build/p13d1-fix1-build.txt`。仅复跑受影响的 `historyRetentionSharedHostsAndCaptureContracts`，包含 init/cleanup 共 3 passed、0 failed、0 skipped，364 ms，证据位于 `build/p13d1-fix1-contract-20261205-221422-764709`。该组分别以合成 spontaneous hide/show 核对 dirty 草稿和已有确认对象。PID 67796 正常退出，随后 CIM 未发现 MPaste/profile_tests 进程。合成事件验证入口处理，真实桌面最小化及前台焦点仍待验收。

故障注入通过独立 INI 目标路径被目录阻塞实现，没有模拟逐键部分写入、回滚失败、其他 QSettings backend 或进程中断。失败候选规范化后与旧运行策略相同，内存保护的完整判断同时依据成功分支之后才更新策略的源码顺序。

独立干净上下文定点复审给出 Spec PASS、Quality PASS，UI-01 CLOSED，未确认新增 P0/P1/P2。审查记录为 `build/p13d1-settings-verifier.md`、`build/p13d1-hosts-verifier.md`、`build/p13d1-skeptic.md` 及 `build/p13d1-fix1-rereview.md`。
