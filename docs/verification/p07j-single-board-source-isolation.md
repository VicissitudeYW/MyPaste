# P07j 单条加入看板来源隔离

2026-12-06 在 `D:/Projects/Cpp/MyPaste` 实施，基线提交为 `0fd9f70`。

单条 `addItemToBoard` 使用来源会话解析出的条目及其原路径 MIME 懒加载器。原载荷读取失败或为空时，显示现有“无法将条目加入此看板”错误并返回 false。移除了可能接受内建看板同名正文的宽泛 rehydrate 回退。有效来源继续进入既有 checked 异步复制，目标身份分配、去重、处理中预留及晚到状态门禁沿用原实现。卡片菜单与工具栏投放共用这个入口。

## 实际验证

`./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build` 的 Quick Debug 构建 exit0。现有 QDateTime 弃用和计数窄化警告保留，原始证据位于 `build/p07j/build.log` 与 `build-result.json`。

仅执行 `quickPanelAddsCardToActiveCustomBoard,quickBatchBoardCopiesAggregateResultsAndIgnoreLateStatus`。连同初始化清理共 4 PASS / 0 FAIL / 0 SKIP，903 ms，PID 21228 正常 exit0。新 profile 为 `build/p07j/contracts-36babe30f40e4b5a800470cffc559ff5`，使用 hidden/offscreen/software，系统剪贴板关闭。执行与退出证据位于 `contracts-result.json`、`process-check.json` 及 profile 的 `artifacts/application-contracts.txt`。

单条正常组保留实际菜单、异步保存失败与重试、MIME/元数据和已有内容等原断言。缺失源组复用 P07i 的真实删除原文件及 Stared、Clipboard 两份同 ID、不同正文夹具。既有断言先证明旧恢复路径会读到其他正文，再新增十条断言，检查单条入口返回 false、错误文案与 Error、目标零行与空文件集合，以及来源行、指纹、原路径、轻量 MIME 状态和原文件仍缺失。

随后原批量断言继续通过，有效的另一来源被保存，失效来源与两份其他正文均未进入目标。日志中的原文件不可读及单条保存失败警告对应故障夹具。

五个实现与说明文件构建前后 SHA256 一致，记录为 `frozen-sources.json` 与 `frozen-after-verification.json`。保护记录确认原有 qml.qrc 与暂停树 Main.qml 摘要一致。原测试断言保留，定点差异检查通过。

## 独立审查

两组星驰 Verifier 分别核对来源隔离及契约证据，随后由干净上下文 Skeptic 复核，三份结论均为 PASS，确认缺陷 0 项。报告位于 `build/p07j/verifier-source.md`、`verifier-contracts.md` 与 `skeptic.md`。旧 v4–v7 格式兼容来自未改动的解析链路静态核对，本片动态覆盖为上述两组契约。

## 范围

本片使用合成数据和独立 profile。新增故障断言通过宿主单条入口，正常菜单路径由既有契约覆盖。真实桌面拖放及跨应用接收继续归属 P05/P07 总项。底层 checked 复制的外部抢写和保存后轻读失败边界继续按 P07h 报告保留。
