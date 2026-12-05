# P07i 多选条目批量加入看板

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施，基线为 `72781a2`。

## 改动

卡片右键的“加入到看板”使用打开菜单时的完整来源看板与条目 ID 快照。多项时显示数量，目标列表允许包含目标自身与其他来源的混合选择，全部来自同一目标时排除该目标。单条菜单及工具栏投放沿用既有入口。

宿主新增 `addItemsToBoard(entries,targetBoardId)`，返回本批 Started 数。派发前核对活动自定义目标、规范 UUID、元数据写入能力、会话与完整索引。输入按完整双键去重后逐项重新解析活动来源，支持现有多选的文本、链接、富文本和文件。当前显示结果发生变化时仍消费捕获的来源身份。

每条复用 P07h 的 checked 异步复制、内容预留和独立副本。MIME 使用来源条目绑定原文件路径的懒加载器，原载荷读取失败计为失败并继续处理其余项。已有内容、处理中内容与目标自身的有效条目计为跳过，失效来源和不支持类型计为失败。完全相同双键在统计前合并。全部已启动请求完成后按真实结果汇总新增、跳过和失败，派发期间的同步完成受 dispatching 门禁约束。

整批只捕获一次状态代次，完成时核对宿主、目标会话的 QPointer、application 目标映射及状态代次。后续操作拥有新提示代次。纯跳过使用 Info，有失败使用 Error，其余实际成功使用 Success。三条新菜单和状态文案已定点补入中文翻译。

## 实际验证

执行 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，Quick Debug 构建 exit0。既有 QDateTime 弃用和计数窄化警告保留，原始证据为 `build/p07i/build.log` 与 `build-result.json`。

仅运行 `quickPanelAddsSelectedSnapshotToCustomBoard,quickBatchBoardCopiesAggregateResultsAndIgnoreLateStatus` 两组，连同初始化与清理共 4 PASS / 0 FAIL / 0 SKIP，765 ms。新 GUID profile 为 `build/p07i/contracts-34ebc39e366a4689a34e486c5dca0726`，hidden/offscreen/software 所属 PID 49204 已退出。新增缺失源场景产生预期的原文件不可读警告。原始结果见 `contracts-result.json`、`process-check.json` 与该 profile 的 `artifacts/application-contracts.txt`。

菜单组通过真实 Ctrl+A、右键、子菜单与目标点击，检查两来源同名不同正文及目标自身条目。菜单打开后清除当前选择，仍按捕获的三项快照完成新增 2、跳过 1、失败 0。逐份读回目标原始 MIME、别名、置顶、时间、来源应用和三文件集合，并逐字节核对原两来源文件。全部来自目标的多选会排除该目标，归档目标没有菜单项。

Host 组在当前展示结果为空时提交八项输入，覆盖完整双键、重复双键、同内容不同身份、失效来源、四种支持类型与不支持图片。索引未就绪时零启动，就绪后返回 Started 4、立即模型仍为空，实际完成后新增 4、跳过 1、失败 2。按传入顺序保留首个同名身份，另一个同名不同内容分配 UUID，四份持久化内容和精确文件数符合预期。随后检查已有内容与目标自身纯跳过、另一在途批次的 Pending、晚到成功保留新提示，以及非法和归档目标拒绝。

初轮 Skeptic 确认原载荷失效时，宽泛 `rehydrate` 可能选中内建看板的同名正文。批量入口已移除此恢复分支。宿主组追加一个独立批次，保留原来源轻量模型行并删除原文件，在隔离 profile 的 Stared 与 Clipboard 中写入同名、不同正文的合成条目，直接核对旧恢复路径会选中 Stared 条目。批量入口要求只启动仍有效的另一项，最终新增 1、跳过 0、失败 1，目标无缺失来源或两个其他正文。初轮证据保存在 `build/p07i/round1/`，最终记录以重新冻结与验证结果为准。

九项所属源码及说明的冻结哈希在构建前后匹配，清单为 `frozen-sources.json` 与 `frozen-after-verification.json`，差异为 `review.diff`。`protected-after.json` 确认既有 qml.qrc 与暂停树 Main.qml 的哈希一致。定点 `git diff --check` 与新翻译 XML、所属 context 和唯一条目检查通过。

## 独立审查

异步聚合与生命周期、契约与证据两组星驰 Verifier 及独立干净上下文 Skeptic 最终均为 PASS，确认缺陷 0 项，初轮 P2 已关闭。最终报告见 `build/p07i/verifier-async.md`、`verifier-contracts.md` 与 `skeptic.md`。初轮两份 Verifier 漏查了恢复链，初轮 PASS 由最终报告替代，原报告保存在 `round1/`。

## 覆盖边界

本轮使用合成数据及隔离 profile。单批部分失败通过失效来源与不支持类型验证，未新增同批部分真实磁盘失败夹具，P07h 保存失败重试与 owner 生命周期契约保留。本轮没有重跑完整套件、P07h 两组、宿主或会话销毁与目标映射替换组合。真实桌面多选、跨应用拖放及物理输入继续由对应总项验收。

新副本按现有异步完成时的插入行为呈现。Pending 计为跳过，原请求晚到成功可能只更新模型并保留较新提示。底层继续沿用 P07h 已登记的外部抢写窗口和保存后轻读失败保留磁盘文件的边界。
