# P14g 连续输入时取消过期磁盘搜索

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施，源码基线为 `7562d7f`。本片接续 P14e/f 已完成的搜索与显示基线，收敛输入变化后旧磁盘请求继续读取剩余文件的问题。

## 改动

Quick 的查询、范围或正在扫描看板的数据失效时设置共享取消标记。worker 在候选文件之间检查标记，当前文件完成既有读取后跳过剩余文件。其他看板刷新保留当前扫描的有效性，filter 析构时也会设置取消标记。

每个请求保留原 token 完成通知。queued 交付前再次检查取消标记并清空旧命中，Quick 收到原完成后释放全看板共用的进行中请求，再接续最新查询及防抖状态。旧的三参数 service 调用保留默认兼容，LocalSaver 仍调用原有三参数 MIME 搜索方法。

测试构建增加实际文件读取后的 hook，受隔离 profile 和 offscreen 双门禁保护。hook 按请求复制快照，用有限屏障观察实际读取次数及 queued 交付边界。

## 实际验证

执行 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`。初次编译在大型契约对象达到 32874 sections 时触及 MinGW PE/COFF 上限，日志为 `build/p14g/build-attempt-1.log`。修复将 `-Wa,-mbig-obj` 限定在测试开启、GNU MinGW 条件下的 `tests/quick/ApplicationContracts.cpp` 单源编译选项。第二次 Quick Debug 构建 exit0，证据为 `build.log` 和 `build-result.json`。契约预期修正后的增量构建同样 exit0，见 `rebuild-contract-fix.log`。

初轮隔离运行两个新增组及三个既有搜索回归，共 11 PASS / 1 FAIL / 0 SKIP，22770 ms。唯一失败为 clear-query 夹具预期六项，实际恢复当前看板三项。基线和当前代码均只在有搜索条件时启用全局聚合，因此夹具改为从 `selectedBoard()` 生成三条预期。后续重新输入查询仍核对两板全局结果。证据保存在 `contracts-attempt-1/` 和 `contracts-2420f4adaaa64daabcb42fa7fa78e672/artifacts/application-contracts.txt`。

初轮三个既有回归均通过。

- `quickSearchFindsFullMemoryAndPersistedMime`
- `persistedSearchScansLargeMimeAndHtmlAcrossTags`
- `quickGlobalSearchKeepsDuplicateItemIdsScopedToTheirBoards`

夹具修正后仅重跑两个新增组，最终 9 PASS / 0 FAIL / 0 SKIP，3917 ms。精确筛选为 `asyncKeywordCancellationKeepsOriginalCompletionAndQueuedBoundary,quickKeywordSearchCancelsObsoleteFileScans`，证据为 `contracts-result.json` 与 `contracts-aecb5477fcb044be97b4601d3ae389ba/artifacts/application-contracts.txt`。

- 服务组核对预取消时零文件读取、原 token 空集合完成、worker 完成且结果已排队后的取消，以及同一服务随后三参数请求完整命中。
- Quick 六行覆盖替换查询、清空查询、切换范围、正在扫描看板刷新、其他看板刷新和销毁宿主。首文件后暂停，正常推进事件循环跨过防抖，再核对单请求、剩余读取次数、完整看板/条目身份及新查询继续。
- 同板刷新实际替换已读文件尾词，核对旧命中不会回填。其他看板刷新保留当前扫描三个文件的合法结果。清空查询恢复当前板，随后全局查询仍工作。

两次所属 PID 61668 和 36036 均已退出。最终二进制 SHA-256 为 `8FCC37A15BFAFFD07065A57A41BFD51FDBF284BE052704EFB4F88C0A70CCA36B`。十路径实现冻结哈希在最终测试前后相符，主树 `qml.qrc` 与暂停树 `qml/Main.qml` 的保护哈希一致，见 `implementation-frozen.json`、`process-check.json` 和 `protected-after.json`。

两组独立星驰 Verifier 与干净上下文 Skeptic 均 PASS，确认缺陷 0 项，报告为 `verifier-concurrency.md`、`verifier-contracts.md` 和 `skeptic.md`。审查核对全部冻结哈希及真实验证证据，结论覆盖上述源码快照和执行范围。

## 覆盖边界

动态检查使用合成数据、新 GUID profile 及 hidden/offscreen/software 进程。取消发生在文件之间，当前文件读取时长仍由既有 LocalSaver 路径决定。本片没有量化大历史下的输入延迟收益，P14e/f 性能矩阵沿用既有报告。真实桌面、物理快捷键及 EmEditor 验收继续按当前暂停要求保留。

Context7 月度额度已耗尽。本片通过官方 CMake 单源 `COMPILE_OPTIONS` 文档、GNU assembler `-mbig-obj` 文档和本机 `as.exe --help` 核对构建修复，HTTP 证据保存在 `official-build-options.json`。后续实际构建证明该本机工具链接受此选项。
