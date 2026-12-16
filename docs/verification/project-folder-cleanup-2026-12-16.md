# 项目文件夹整理（2026-12-16）

## 整理范围

本轮只处理有逐项摘要或明确重复证据的 P15af 交付过程文件；保留未提交产品改动、桌面当前/回滚版本、活动失败现场、用户数据和未完成任务。没有把“可再生”当成“现在就应删除”。

## 已完成的归位与去重

- 将仓库根 `.codex-efficient-workflow/` 的 `config.json`、`state.json` 按文件长度与 SHA-256 核对后归档至 `build/cleanup-20261216/folder-16/workflow-state/`，原位置已清除。核对摘要位于 `folder-16-manifest.json`。
- 删除 `build/p15af-release-20261216-quick/source/MPaste/build/package/MPaste/` 中与外层 `package/MPaste/` 逐相对路径、字节数及 SHA-256 相同的 308 个文件（99,620,917 字节），以及源码快照构建目录内与外层便携 ZIP 完全重复的 ZIP（36,889,347 字节）。合计 309 个文件、136,510,264 字节；其外层包、ZIP 与索引均保留。文件清单、目录摘要和 SHA-256 比对结果记录在 `build/cleanup-20261216/folder-16/folder-16-manifest.json`。
- 交付 ZIP SHA-256 为 `C953D645F40E00BCE342EFA7174FB4DF7B05574CC9F938B83B28696855A8989C`；外层 308 文件包共 99,620,917 字节。源码包和安装 EXE 的摘要另见 [P15af Quick 桌面交付](p15af-quick-desktop-2026-12-16.md)。

## 明确保留

- 保留 `build/p15af-release-20261216-quick/source/MPaste/build/`：520 个文件、650,738,148 字节、88 个目录，无重解析点。它含本次实际 CMake/Qt 部署树与未剥离构建 EXE，和外层发布包不是完全相同的副本。仅 164 个相对路径重合项中 160 项哈希完全相同；另 4 项为 EXE 与三个 MinGW 运行库。依据 `CMakeLists.txt` 的打包步骤，这些运行库和 EXE 在复制到外层包时会被剥离，因此不应只删除看似重复的单项。
- 这棵源码快照构建树可由源码、工具链和配置重新生成，源码清单与 ZIP 均不包含它；但其 EXE 与发布件不同、自动测试未在 Release 构建启用，且交付存在待收口验证，故本轮不删除。全量逐文件清单为 `build/cleanup-20261216/folder-16/p15af-source-build-before.json`。交付验收和失败归因收口后可再单独评估整体移除。
- 保留 `build/dev/Testing/Temporary/LastTest.log`、`build/dev/p02-contract-profile/artifacts/application-contracts.txt` 及相关 profile/失败截图。全套 CTest 为 4/5；应用契约 288/3/7，三个失败见 P15af 交付记录。没有根据失败现场清理 profile。
- 保留根 `CMakeLists.txt.user`（本机 IDE 状态）和根 Qt GUI DLL。它们不是明确的临时垃圾；现有材料不足以确认根副本的用途与安全删除路径。
- 保留 `P02 桌面验收 TO DO list.csv` 和 `Quick 选择滚动动效 TO DO list.csv`，两者均有未完成事项。

## 安装与验证边界

- 只读复核桌面 `MyPaste.lnk` 目标、参数 `--ui=quick --show`、工作目录、图标索引 0，并以安装记录核对 P15af EXE SHA-256 `0BC056507248EF41A2B74FA74D1EE1A8C470498697720240E12E06375E50A8B2`。P15ae 保留为回滚版，SHA-256 `D21E8C8B8DDE2AF205F26A8F52BEBF5717E46DEA837307330624EA3F778C9A02`。
- 外层 P15af ZIP、包内 EXE、源码 ZIP 与交付索引的摘要保持一致；桌面交互/视觉验收字段仍是 `not_run`，许可材料状态是 `partial`。
- 整理期间没有启动或关闭 MyPaste、运行测试或安装器，也没有访问或修改真实剪贴板、历史、配置。既有开发版测试失败是保留的审计输入，不代表本次整理引入或修复了产品行为。

## 历史合成测试空目录补充整理（FOLDER-17）

本片限定为 79 个历史合成验证目录：69 个名称含 contract、profile 或 final 的专题目录，以及只读审计确认的 10 个旧隔离测试构建/工作目录。未进入当前 `dev/`、`contracts-20261215/`、`motion-boundaries-20261215/`、当前 P15af、回滚 P15ae、P15ad 历史交付、Qt 源码缓存、`p17-runtime/` 与旧恢复材料。P02 清单仍引用的 `p02-qml-build/p02-manual-*` 整体排除。

- 对 6,388 个无文件候选逐项复查，只删除目录名为 `history`、`logs` 或 `Stared` 且删除当时确实为空的 6,130 个目录，未删除任何文件。其余 258 个候选保留，包括故障夹具、空看板、用户创建的目录、安装目录布局，以及仍含保留子目录的 `history`。
- 4 个测试安装目录的重解析点不遍历、不删除。具有 `.mpaste` 或 `.ocr.json` 文件名形状的故障目录、`user-created-empty` 等合成边界夹具保留；`handshake-contract-*` 证据根目录保留。未按顶层树整体删除，未移动旧证据路径。
- 清理前保存 27,731 个现存文件的路径、长度与 SHA-256，合计 1,699,735,736 字节，清理前后全部一致。覆盖本片各合成目录的文件、当前工作区源码与已有未提交文件、根本机配置/Qt DLL、当前与回滚交付包、开发 EXE、失败日志/回执和桌面快捷方式。报告、项目记忆和本片临时清单属于预先排除的计划修改文件。
- 初次执行的路径分隔符检查在首个候选处拒绝操作，未删除目录；修正为按 Windows 原生分隔符校验后执行。原窄范围计划与拒绝说明保留，不据此改写历史结果。

执行材料在 `build/cleanup-20261216/folder-17/`：`synthetic-manifest.json` 为候选和文件保护基线，`removal-receipt.json` 记录每个删除/保留路径，`verification.json` 记录最终复核。这里的候选数字只对应上述 79 个历史专题目录，不是全仓库或整个 `build/` 的空目录总量。

本片继续保留两份未完成根清单；本片自己的清单在全部完成后删除。目录导航更新于 `build/README.md`。本次仅验证目录整理与文件完整性，没有运行产品构建、自动测试或桌面应用；当前版本的测试与目视验收状态仍以 P15af 交付记录为准。

## FOLDER-18：根状态归档与生成物复核

- 本轮新建的根 `.codex-efficient-workflow/` 仅含 `config.json` 与 `state.json`。两份文件先复制到 `build/cleanup-20261216/folder-18/workflow-state-current/`，再逐项核对字节数和 SHA-256（2,442 + 239 字节，合计 2,681 字节）后删除根目录；回执为 `workflow-state-current-manifest.json`。
- 只读代理复核了 `build/p02f3-daily-release/daily-package-redeploy/MPaste.exe` 与同目录主包、`daily-package/MPaste.exe` 的逐项哈希相同，但交付记录未证明重部署副本可移除，故保留。`p03m` 恢复/冲突快照、根 `MPasteMcpBridge.exe`、根 CMake 元数据和根 Qt DLL 同样按既有 README/报告边界保留。
- 未触碰 `dev/`、`goal-verify-20261216/`、`contracts-20261215/`、`motion-boundaries-20261215/`、P15af 当前交付、P15ae 回滚、`p17-runtime/`、OCR/.mpaste 数据、失败现场或任何未提交产品源码。

## FOLDER-19：可再生成缓存与工作流状态归档

- 只清理 5 个 Python 字节码缓存（`*.pyc`），共 28,210 字节：`goal-verify-20261216/startup/__pycache__/verify_startup.cpython-312.pyc`，以及两份旧 P15k 检查副本中的 `tracked.pyc` / `untracked.pyc`。删除前逐项记录长度、修改时间和 SHA-256，见 `build/cleanup-20261216/folder-19/pycache-before.json`；删除回执见 `pycache-removal.json`，剩余文件数为 0。
- 本轮 `codex-efficient-workflow` 生成的 `config.json` 与 `state.json` 已逐项归档到 `build/cleanup-20261216/folder-19/workflow-state-current/`，附 `manifest.json`；仓库根 `.codex-efficient-workflow/` 已移除。
- 未清理 `goal-verify-20261216/` 的 profile、日志、截图、QML 探针、结果 JSON、失败现场或空的测试数据目录；它们仍服务于 P15AF-VERIFY-1、QUICK-LOCATE-MOTION-1 和当前安装版显隐问题。也未清理任何源码、交付包、回滚包、用户数据、任务清单或历史报告。
- 本片没有启动应用、运行构建/测试、安装器或读取真实剪贴板；删前与删后只对本轮状态归档做完整性核验。

## FOLDER-20：空缓存目录收尾

- FOLDER-19 删除字节码后唯一确认为空的目录为 `build/goal-verify-20261216/startup/__pycache__/`；逐项检查目录存在且子项数为 0 后删除，回执见 `build/cleanup-20261216/folder-20/empty-directory-removal.json`。
- 本片没有遍历或删除 `goal-verify-20261216/` 的其它测试夹具、日志、截图、结果 JSON、失败现场、交付包、源码或用户数据；没有启动应用、运行构建/测试或安装器。

## FOLDER-21：P15AF 验证封存与过程文件复查

- 完成 `P15AF-VERIFY-1`：系统字体目录单变量复核三项契约仍失败；安装版私有桌面目标面板同一 HWND 显示→隐藏→重显通过，安装 EXE、包内 EXE、`current.json` 与桌面快捷方式四项摘要再次匹配。没有改标准 CTest、产品代码、安装入口或用户数据；原失败与私有桌面验证日志保留。详情见 `docs/verification/p15af-quick-desktop-2026-12-16.md` 和 `build/goal-verify-20261216/`。
- 核对 `after-integrity.json` 时发现其布尔汇总值曾被 PowerShell 管道的 `$_` 作用域误写为 `false`；重算四个路径当前 SHA-256 后四项均匹配探针及旧回执，主测试进程已退出。仅纠正汇总布尔值，不修改实测摘要。
- 曾建立 821 项源码/本机配置的临时基线（38,660,781 字节），但只确认清单存在与条目数量，未执行逐项 after 比对就删除了该清单。本片缺少这一范围的前后逐项复核证据，不能宣称 821 项零差异；不得事后重建基线代替当时结果。FOLDER-17 的 27,731 项独立前后比对回执不受影响。
- 本轮不清理仍引用于失败归因与动效边界的 `goal-verify-20261216/` 证据、未完成任务清单、当前/回滚安装或其他历史构建物。唯一确认属于本轮代理的未引用过程状态是 `contracts/workflow-state-current-20261216/`；其中 3 个文件（3,099 字节）已逐项核对长度与 SHA-256 后归档到 `build/cleanup-20261216/folder-21/workflow-state-current-20261216/`，原位置已移除。该目录保留三个原文件和 `archive-manifest.json` 回执，不只是摘要。无其它明确重复或未引用且可安全再生的候选，不扩大删除范围。
- `收口基线验证 TO DO list.csv` 已全部 DONE 并移除，不再用于下一切片；`Quick 选择滚动动效 TO DO list.csv` 和 `P02 桌面验收 TO DO list.csv` 因含未完成事项保留。

收尾纠正时重新读取归档回执，三个归档原文件的长度与 SHA-256 均匹配，原状态目录已移除；重新计算安装 EXE、包内 EXE、`current.json` 和快捷方式四项 SHA-256，均与既有回执匹配。P15ae 回滚 EXE 的 SHA-256 与安装记录一致，快捷方式仍为 P15af、`--ui=quick --show`、内嵌图标索引 0。此次只读核验不能补齐缺失的 821 项前后比对，也不代表完整安装目录或日常桌面验收。
