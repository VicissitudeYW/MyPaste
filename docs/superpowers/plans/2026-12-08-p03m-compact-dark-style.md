# P03m Compact 与深色样式实施计划

> **For agentic workers:** 按本计划顺序执行；只读及隔离工具准备可并行，构建和业务修改须顺序执行。使用 code-review-loop 在真实验证后完成审查。

**Goal:** 完成已批准的普通深色共享几何和 Compact 文字节奏收敛，并提供四模式稳定帧与回归证据。

**Architecture:** PanelTokens 将普通展示几何与普通浅色参考门控分开，新增显式 Compact 模式输入。ClipboardCard 按普通/Compact/短卡/高对比选择文字节奏，外描边继续仅跟随 lightReferenceLayout。Main 只提供既有高度判断，不改交互。

**Tech Stack:** Qt 6.11.2 / C++17 / Qt Quick / MinGW，沿用当前 Debug Quick 构建入口。

**Spec:** [批准设计](../specs/2026-12-08-p03m-compact-dark-style-design.md)，用户于 2026-12-08 回复“批准”。

## Global Constraints

- 普通浅色、P03p 外描边和 viewport 所有权保持；高对比仍用系统颜色配对。
- 普通深色采用 25/17/26 留白、24 纵距、25 卡距、56 卡头、20 圆角及 30 工具栏作为共享工程几何。
- Compact 保留 18 留白、16 间距、36 工具栏、约 196 方卡和 22 同行头；文字目标为正文/链接 16 px、链接 600、正文固定 20 px 行高，保留宿主字体。
- 普通深色采用普通模式正文/链接 15 px、19 px 固定正文行高与已安装 Segoe UI 回退；来源色、媒体、安全带和内边框不扩大改动。
- 只有合成数据、Hidden/offscreen/software、新 GUID profile、独立 TEMP；不启动日常应用，不接触真实剪贴板和物理输入。
- 证据根 `build/p03m/approved-20261208`；旧 P03p runner 与证据只读；同一问题最多三轮修复。
- `update_plan` 不可用，根 CSV 保持恰好一项 IN_PROGRESS；只提交本片，保留既有脏文件。

## Task 1：受控基线与观察契约

**Files:** `tests/quick/ApplicationContracts.cpp`、`tests/quick/README.md`、新证据根内隔离 runner。

- [x] 固定四模式类型夹具的字体、时钟、布局与首端，保存窗口/字体/DPR、卡片及文字几何 JSON，保留已有六类型断言。
- [x] 增加正常深色/Compact 目标断言，以专用 baseline 开关仅跳过新目标值，默认运行移除该开关。
- [x] 使用现有业务 QML 构建并捕获 before；留存完整编译输入、二进制及原始日志。
- [x] 更新 `tst_cardLightPolish.qml` 目标数据并运行旧实现，确认失败来自新目标而非运行环境。

## Task 2：主题布局与文字节奏

**Files:** `qml/PanelTokens.qml`、`qml/Main.qml`、`qml/ClipboardCard.qml`、`tests/quick/tst_cardLightPolish.qml`、`qml/README.md`、`quick/README.md`。

- [x] 新增 `compactLayout` 和独立普通展示几何门控，Main 传 `root.height < 320`，不以 `!regularLayout` 代替 Compact。
- [x] 将布局几何 token 的普通分支覆盖浅深，保留 `lightReferenceLayout` 原表达式及 P03p 使用处。
- [x] 普通深色启用普通文字节奏，Compact 使用 16/20 的正文与 16/600 链接；短卡、高对比继续原节奏。
- [x] 只将正文溢出渐隐扩展到新文字分支，仍排除媒体、空正文、到底状态及短卡；内容不被改写。
- [x] 同步 QML/宿主 README，运行三个组件夹具确认目标及保护通过。

## Task 3：真实构建、回归和交付

**Files:** `docs/verification/p03m-compact-dark-style.md`、`.agent/MEMORY.md`、当前剩余切片表。

- [x] `pwsh -NoProfile -File tools/windows/build.ps1 -Configuration Debug -WithTests -WithQuick -Parallel 4`，由新 `run-build.ps1` 隐藏执行并冻结输入。
- [x] 新 `run-source.ps1` 分别执行 `tst_cardLightPolish.qml`、`tst_cardOuterBorder.qml`、`tst_cardMotion.qml`。
- [x] 新 `run-contracts.ps1` 执行视觉保护组及输入保护组，保留每组实际方法/计数/QWARN、stderr 和进程退出身份。
- [x] 查看四张 after 图与几何 JSON，记录相对 before 的变化、普通浅色保护及仍无法证实的官方字体/深色/原生边界。
- [x] 两组独立 Verifier 分查视觉范围与契约证据，再由干净 Skeptic 筛查；修复或说明关闭所有实质问题。
- [x] `git diff --check`、精确暂存及 `git diff --cached --check`；标记完成、移除全 DONE CSV、本地提交并回填短 SHA 后 amend。

## 执行记录

- 2026-12-08：方案获批；六项保护文件和七份初始源码已保存，HEAD 为 f965dc0。
- Ruling：Compact 的“16 px级别”落实为正文/链接 16 与固定20行距，普通深色采用15/19普通字阶；这些是工程一致性选择，不声称由官方深色图实测。若不适合实际字体可逆调整并记录差异。
- Ruling：使用当前开发分支和文件互斥分区，子任务仅写夹具及忽略的证据目录；不新建会遗漏既有 qml.qrc 状态的 worktree。
- 组件首组：`source-light-green-r3` 33/0/0、`source-outer-green-r1` 6/0/0、`source-motion-green-r1` 22/0/0，均自然退出且输入保持。首轮Compact测试误用255方卡已修为实际196；green-r2在创建子进程前遭沙箱管道拒绝，无测试计数，获准路径r3通过。标题观察器修正已由after验证，before原件保持。
- r4 正常入口实际重链接自然exit0、204485ms；696冻结、副本及六保护保持，PE有效。r2观察器内存不足中断及r3增量exit0仍留坏PE的证据保留，源码不变且坏文件原字节保全后触发重链接，未以无效增量通过代替验收。
- r4 同二进制 `after-visual-r3` 11/0/0、15881ms内/18640ms外，`after-input-r2` 9/0/0、3809ms内/5410ms外；登记宿主及子进程自然退出。两处旧夹具前提修正保持阈值，32探针及12品牌可见日志通过；四图已查看，同前序普通浅色0变化像素。视觉QWARN2、输入133及stderr字体WARN如实保留。
- Verifier A 首审指出就绪图片短卡标题漏用短卡字体回退，新增四模式组件先34/3/0复现，再将该处字号绑定改为已有textPixelSize，同夹具37/0/0。该修正随后进入r5最终重建与定向复审，未扩展其余业务。
- 最终r5正常构建exit0、252768ms，源码副本696/696及六保护保持；有效PE与EXE SHA DC0B223D…3469AA绑定。最终视觉11/0/0、16205ms内/18921ms外，输入9/0/0、4163ms内/5870ms外；登记进程自然退出，四图实际查看，同前序普通浅色0变化像素。组件37/0、6/0、22/0通过，QWARN与原失败记录见正式报告。
- 2026-12-09：用户要求尽快收尾并决定后续重构；本片完成交接后结束当前切片开发，后续范围另定。
- 收尾审查：A R2、B及独立干净Skeptic均规格/质量PASS，首审唯一P2已关闭，新增及未关闭实质问题0项；R1 FAIL和全部原始失败保留。
