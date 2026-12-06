# P10h 纯文本草稿版本保护

2026-12-06，在 `D:/Projects/Cpp/MyPaste` 实施，基线为 `8c60ece`。

## 改动

普通文本编辑详情从精确磁盘来源读取原始正文与完整 MIME 版本，并核对可见模型的 fingerprint 及已物化 MIME。Quick 编辑器保存打开时的版本，提交时调用新增的严格四参数 host 入口。保存前重新读取来源，先核对 32 字节版本与模型内容，再判断无变化或执行保存。来源冲突或版本无效时，编辑窗口保留草稿、来源、版本及可见错误。

实际保存从最新磁盘项保留名称、复制时间、别名、置顶和来源应用，沿用 checked 保存与原始 MIME 单步撤销。旧 session 签名与 host 三参数入口继续支持即时编辑，在调用时取得当前版本后进入同一严格保存流程。读取当前磁盘版本到最终 QSaveFile 提交之间，继续存在外部进程并发写入的窗口。

相邻的旧文本编辑契约在首轮重命名时命中索引未就绪门禁。夹具补齐 history 和 favorites 的服务索引启动与等待，再构造宿主。原跨板、完整长正文、格式拒绝及检索断言继续执行。

## 实际验证

两轮构建使用 `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，Quick Debug。两轮均 exit 0，分别约 170.4 秒与 139.4 秒。既有 QDateTime 弃用、计数窄化和未使用变量警告保留。

独立 GUID profile 使用 Hidden/offscreen/software，系统剪贴板关闭。首轮筛选新增组和三组相邻契约，结果为 16 PASS / 1 FAIL / 0 SKIP，2319 ms，包含初始化和清理。12 个新增数据行、既有文本撤销和富文本组完整通过，旧文本编辑组在重命名时提前失败。所属 PID 46992 已退出，exit 1。文件锁拒绝保存警告来自文本撤销组已有的失败注入。

第二轮仅复验修正了索引前提的 `quickTextEditorPersistsTheSelectedBoardAndCompleteText`，结果为 3 PASS / 0 FAIL / 0 SKIP，176 ms，含初始化和清理。所属 PID 37052 已退出，exit 0。该组对错误看板及无磁盘来源的混合格式夹具产生预期读取失败警告。首轮材料以 `round-1-` 前缀保留，原始日志位于 `build/p10h/contracts-292b7754f7664407b59d135a325984c2/artifacts/application-contracts.txt`。第二轮原始日志位于 `build/p10h/contracts-609dd0c4827d450a962b72786566c881/artifacts/application-contracts.txt`。

四组完整通过记录分属两轮，最终二进制仅复验上述旧文本编辑组。11 份实施文件在第二轮构建前后摘要相同，记录在 `build/p10h/frozen-sources.json` 与 `frozen-after-verification.json`。五项保护路径摘要保持。两轮二进制 SHA-256 分别为 `F0CA6E547C70BC29F545D1C0C62A3DE40881AA464E4EB96FB6B1AC53B13642B0` 与 `03E5BAA718BC0BD02673E813500B1BDFCC90921E90E14CCE99DB8DBA80919131`。

| 新增数据行 | 实际核对范围 |
| --- | --- |
| save-undo | 正常 QML 打开与提交，保存新正文后实际撤销，原始双 text/plain MIME 字节恢复 |
| disk-body、disk-current-noop | 打开后磁盘正文替换，包含草稿恰等于当前磁盘正文的情况，仍先拒绝过期版本 |
| model-body、model-whitespace | 已物化模型的正文或相同 fingerprint 的空白字节变化时拒绝保存 |
| disk-whitespace、disk-mime-formats | 相同 fingerprint 的磁盘空白字节或完整 MIME 格式集合变化时拒绝保存 |
| stale-light-header | 打开前轻量模型头与磁盘正文冲突时，禁用编辑并返回空版本与错误 |
| metadata | 打开后正常改名、置顶，再修改磁盘时间和来源，保存及撤销均保留最新元信息 |
| noop-keeps-other-undo | 当前版本的无变化提交保持文件和模型，并实际撤销另一条目的既有编辑 |
| legacy-api | 旧 session 与 host 入口即时编辑成功，原 QML 草稿随后被拒绝 |
| invalid-revision | 空值、非 hex、长度错误及不匹配版本被拒绝，严格 session 重载同时拒绝非法字节长度 |

失败行核对文件精确字节、完整 MIME、模型行与头字段。轻量模型保持未物化，已物化模型额外核对原始载荷。失败与无变化行实际执行另一条目的既有 Undo，检查恢复完整原 MIME。元信息行同时检查保存及撤销后的磁盘与模型字段。

## 独立审查与边界

构建与动态证据完整后，两组星驰 Verifier 和干净上下文 Skeptic 均为规格 PASS、质量 PASS，确认新增缺陷 0 项。三份报告为 `build/p10h/verifier-source.md`、`verifier-evidence.md` 和 `skeptic.md`。独立核对的 22 项冻结摘要全部匹配，在内存中移除第二轮新增的四行索引前提后，契约源码摘要精确还原首轮值。

本片覆盖普通文本编辑的来源与版本保护。真实桌面、输入法、物理快捷键、原生焦点及目标应用格式接收仍按 P10 等总项保留待验。版本核对至实际提交之间未增加跨进程原子比较和交换。
