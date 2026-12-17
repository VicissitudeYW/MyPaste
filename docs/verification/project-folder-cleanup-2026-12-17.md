# 项目文件夹整理（2026-12-17）

## FOLDER-22：空缓存目录与工作流状态

- 只读审计在可遍历路径中未发现 FOLDER-21 后新增的 `*.pyc`、`*.tmp` 或其它明确可再生成缓存；全仓文件名扫描对 8 个 build 历史快照中的失效路径报错并以非零状态退出，因此这些不可达路径不纳入“无候选”的结论，也未读取或修复。按本轮“先整理项目文件夹”的范围，另清理两个历史 P15k 基线快照中已确认为空的 `tools/__pycache__/` 目录。删除前均重新解析绝对路径，确认位于仓库 `build/` 内、不是重解析点、子项数为 0；目录时间均为 `2026-12-16T12:17:12Z`，早于 FOLDER-21 记录。删除后两路径均不存在；未删除任何快照文件。
- 本轮 `codex-efficient-workflow` 状态目录仅含 `config.json`、`state.json`。两文件先复制到 `build/cleanup-20261217/folder-22/workflow-state-current/`，长度及 SHA-256 逐项相同后移除根临时目录；回执见同目录 `manifest.json`。
- 本轮操作未修改原有未提交产品改动、当前/回滚交付、失败现场、用户数据与两份未完成清单；没有运行应用、构建或测试，也没有访问真实剪贴板、历史或配置。未对这些保留范围建立全量前后摘要基线，不宣称做过全量一致性复核。
- 技能状态显示模型目录刷新已到期；当前运行时没有可用的官方目录/账户查询工具，因此未能完成核验。失败状态和重试时间保存在归档的 `state.json` 中，工作流角色与模型均未更换。
- 首次归档前的文件名校验表达式误判并立即中止，未移动或删除文件；修正校验后重新执行且归档摘要匹配。

检查记录：`build/cleanup-20261217/folder-22/manifest.json`。

## FOLDER-23：De-Entropy 后工作流状态归档

- `codex-efficient-workflow` 本轮状态仅含 `config.json`（2,442 字节）和 `state.json`（256 字节）。两文件先复制到 `build/cleanup-20261217/folder-23/workflow-state-current/`，源文件与归档文件 SHA-256 分别为 `196EF7B32F843C805CD87C352E73F6AACD77F916ACDF19340E0E1482F50E1376` 与 `844BD23A31F9C1FE979DC64E97470FD863F549112B0AB273A68584332F1E4A78`，逐项一致；根 `.codex-efficient-workflow/` 随后移除。
- 本轮仅清理该代理生成的过程状态和已完成的 `桌面 Quick 发布与收口 TO DO list.csv`；P15ag 交付包、P15af 回滚、失败证据、源码改动、用户数据和 `P02 桌面验收 TO DO list.csv` 保留。
- De-Entropy DE06 的定向 `build/dev/profile_tests.exe` 已 exit 0；完整 CMake/CTest 因本会话 `cmake` 不在 PATH 未执行，不能把这次清理记录扩写为全量构建通过。
