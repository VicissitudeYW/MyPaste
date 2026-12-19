# Active Tasks

- [x] AGENT-WORKFLOW-UPGRADE-1｜按最新版切片循环协议落盘一屏 `AGENTS`、项目审查门禁与记忆结构；仅改治理文件，不触碰业务代码。文档差异检查通过，构建/测试未运行。
- [ ] SETTINGS-WIDTH-1｜设置卡片样式预览现按屏幕可用宽度切换两列/三列；P04v 的默认/长快捷键/恢复/放大字体与 P04u 首次显示/短高场景均通过，横向滚动范围为 0，窗口在工作区内，短高内容仍可纵向滚动并揭示焦点。全量 CTest 为 4/5：另有 `quickHighContrastPaletteMapsAndRestores` 与 `normalPhotoCaptionAndSwatchesRemainReadable` 两条视觉断言失败，未证明与本切片相关；保留红灯，先定位再收口。日志：`build/tray-release-20261219/settings-width-aggregate-20261219-172215/ctest-output.txt`。
- [ ] QUICK-INTERACTION-TRAY-1｜Windows 手动 Widgets popup 绕开 native tray menu，定向契约与当前 Release 私有桌面三轮打开子菜单/保存样式 2/3/0 均通过；最新聚合 CTest 为 4/5（application_contracts 295 PASS/2 FAIL/7 SKIP），Explorer 物理右键/悬停、日常桌面仍未验收。先定位现存聚合红项，再做物理桌面验收；证据见 `docs/verification/quick-tray-menu-2026-12-18.md`。
- [ ] QUICK-INTERACTION-FOCUS-1｜done_when：隔离真实桌面点击测试可复现并确认 `--ui=quick --show` 外点收起，再以热键/托盘唤起做入口对照，并验证方向键卡片选择契约；依赖托盘切片收口。源码显示入口最终共用 `showPanel()`，真实事件链暂无红灯。 | depends_on: QUICK-INTERACTION-TRAY-1
- [ ] QUICK-INTERACTION-CARD-1｜核对单击选择反馈与拖拽可发现性；保留双击粘贴、卡头拖出到外部应用，以及仅自定义看板内左右排序的边界。

- 并行语法：`- [ ] T2 标题 | depends_on: T1 | parallel: worktree | branch: codex/<name> | status: running`；只用于无依赖且文件互斥的切片，扇出/回收遵循 `PROTOCOL §6`。

## Dead Ends

- [2026-12-19] `settings-width-aggregate-20261219-172215` 中 `quickHighContrastPaletteMapsAndRestores` 期望末卡可见宽度至少为卡片宽度减 0.5，实际可见宽度为 0（contentWidth 1079、contentX -596）；`normalPhotoCaptionAndSwatchesRemainReadable` 期望 `edgeRendered(true)`，实际为 false。当前只观察到一轮全量红灯，尚未定位根因；不要删弱断言或将其归咎于设置列数变更。详见 `build/tray-release-20261219/p02-contract-profile/artifacts/application-contracts.txt`。
- [2026-12-19] Quick 冷启动外点复测未形成有效红灯：候选进程需注入 Qt/MinGW PATH 才创建隔离 profile 窗口；桌面点击路由到前台 magpie HWND，`SetForegroundWindow` 返回 false，驱动前台点击返回 `foreground_unavailable`，无法证明点击抵达 Quick 或面板曾在同一真实输入序列中激活。不要改显隐行为或称其为红灯。PID `70244` 是本轮 shell 启动的隔离测试进程，驱动拒绝终止非其启动的进程；遵照拒绝不可从其他通道重试，PID/profile 留待用户关闭后清理。
- [2026-12-19] 当前 Release `CC7000D8…F89379` 的私有 Win32 probe 已三轮通过，但这只验证替代 Widgets popup 路径；旧 native-menu 崩溃仍没有转储/调用栈，根因未知。不要继续猜测修补；Explorer 物理鼠标与日常桌面验收另列。证据见 `docs/verification/quick-tray-menu-2026-12-18.md`。

- [2026-12-19] 冷启动外点探针在私有 Win32 desktop 无法提供真实前台输入：`SetThreadDesktop` 在已初始化的控制线程失败；改用仅空窗线程后 `SetForegroundWindow` 仍返回 false 且 `GetForegroundWindow()==0`。这是探针桌面限制，不是应用失败或红灯；不要将合成鼠标消息伪装为真实桌面点击。

- [2026-12-19] 初版探针只识别 `#32768`，Debug 基线未观测到该窗口而超时，不能据此判断回调未到达或 Shell 初始化失败。后续同时识别 Qt Popup 与原生菜单，Release 默认路径复现真实崩溃。证据见 `docs/verification/quick-tray-menu-2026-12-18.md` 的 12-19 节。
- [2026-12-19] 托盘探针复测已统一等待可见 Quick 面板，并拒绝 `GetMenuState == UINT_MAX`；Widgets 对照是同一进程内 3 个连续 cycle，不是 3 次冷启动。native 退出仍真实，但具体崩溃发生在动效项的哪一步和根因仍未定论。
- [2026-12-18] 托盘菜单红测只见“菜单关闭后面板仍可见”，修复 `QMenu::aboutToHide` 后 offscreen 与原生 Windows 契约均为 3/0/0；没有进程崩溃证据，不能把该结果扩写为物理托盘悬停已修复。
- [2026-12-18] 旧失焦计时器在调度时捕获 `applicationActive`，尚未证明它导致进程退出；先用隔离事件序列验证，不按猜测改对象所有权。
- [2026-12-18] 原生托盘菜单收口复测连续两轮仍失败：新 show 周期被隐藏 (`presentationVisible=false`)，父菜单关闭但子菜单显示时窗口也消失；仅 hover 样例通过。按 §3 停止猜测修补；没有进程崩溃证据。日志见 `docs/verification/quick-tray-menu-2026-12-18.md`，源码接缝 `quick/QuickPanelHost.cpp:1185-1220,1295-1325`。
- [2026-12-19] QUICK-INTERACTION-FOCUS-1 的未批准焦点探针重复得到 `cards->hasActiveFocus() == false`；试过搜索框横向按键路由及多个 TapHandler 位置后曾有局部候选通过，但最终未保留改动，且点击/键盘焦点语义没有完成独立红绿复验。已撤回试验，后续须按独立 Plan Gate 和单一接缝重做，不能把该候选算作产品修复。
- [2026-12-18] 聚合 CTest 首轮缺少 Qt/MinGW DLL（`0xc0000135`）；注入 manifest PATH 后 4/5 测试通过，application 契约 291/4/7。三个设置/高对比失败与既有记录一致，另有 `normalPhotoCaptionAndSwatchesRemainReadable:edgeRendered(true)` 失败，未证明为本轮回归；禁止改弱旧断言换绿。

## 当前交接

- **产品目标**：MyPaste 收口为纯剪贴板 Paste 面板；继续完善显隐、选择、滚动和交互动效，维护 Apple 风格图标与 Quick 桌面入口，完成与 Paste macOS 的功能对照和范围分类。
- **已确定减法**：MCP、本地写作、同步/共享/配对及多设备不属于当前产品；生产入口已移除，旧配置/凭据/历史只保留兼容边界。多屏暂不考虑。
- **撤销边界**：官方清空历史没有撤销，不实现；Paste Stack 只保留最近一次消费撤销（`Qt::CopyAction` 成功消费后恢复原位置），不把它扩成清空历史撤销。
- **材质决定**：Windows DWM Acrylic 默认关闭；非 DWM 自绘/合成磨砂只登记为后续评估，不重开旧 Acrylic 试错。
- **当前桌面交付**：P15ag Quick Release 已安装，EXE SHA-256 `858F8FB1851BD5B2E1C1368775815F6ABB289C9D042FCE008329F7910DE8BC6D`；回滚 `0BC056507248EF41A2B74FA74D1EE1A8C470498697720240E12E06375E50A8B2`；快捷方式参数 `--ui=quick --show`。未启动或关闭日常实例，桌面视觉、物理输入、跨应用拖放、托盘崩溃与动画观感仍未验收，详见 `docs/verification/p15ag-quick-desktop-2026-12-17.md`。
- **隔离托盘证据**：旧诊断 EXE 在默认/native 路径退出 `0xc000041d`，无转储或调用栈；当前 `CC7000D8…F89379` 在唯一私有 Win32 desktop 通过三轮 Widgets popup 菜单/子菜单操作，分别持久化样式 2/3/0 并正常退出。QPA 与新路径不是同一根因证据；Explorer 物理输入与日常桌面仍待验收。详见 `docs/verification/quick-tray-menu-2026-12-18.md`。
- **前端待收口**：`P04aa` 预览/编辑/菜单/设置整屏余差，`P14n` 显隐/选择/滚动动效；P04u/P04v 设置横向溢出契约已通过。当前全量契约仍有高对比末卡不可见与普通照片边缘像素两项失败，日志和 EXPECTED/SAW 见上方 Dead Ends。
- **暂停/阻塞**：P02 EmEditor 焦点/短锁按用户要求不重试；P15p Actions 登记阻塞且不盲目重试；P05–P13 的真实接收、复杂 OCR、系统拖放、桌面与 GNOME 验收继续开放。P16/P17 因功能减法转为历史，不列当前验收。

## 已实现但仍需真实验收

- 定时暂停采集（5/15/30/60 分钟/手动恢复及倒计时）、恢复后跳过旧剪贴板；看板与日期范围组合筛选；可配置默认纯文本（当前初值仍为 `false`）；搜索按元数据优先、正文异步延迟，`Ctrl+F` 聚焦，`Esc` 先清词再收起，`Ctrl+G` 回所属看板。
- OCR 是图片像素文字识别，不是 Office/PDF 文档解析；自动 OCR 默认关闭，识别结果以 sidecar 缓存并进入搜索索引，合成契约通过但批量负载、语言质量和真实桌面仍待评估。
- 快速粘贴数字提示、链接元数据预览/复制、图片 PNG 拖出、Stack 连续收集和最近消费撤销已有实现；物理键盘/IME、目标程序接收、跨进程 Stack 焦点与真实拖放格式仍未验收。
- Stack 文本当前只识别十六进制颜色，普通卡片另识别 `rgb()/rgba()`；是否统一仍待产品决定，不自动改行为。
- 近期视觉已进入 P15ag：圆角面板、苹方优先字重、Apple 风格图标、编辑气泡头栏、卡片菜单图标/操作名、菜单快捷键与 Space、搜索筛选、窄窗标签和 Quick 定位过渡；Acrylic 保持关闭。

## 验证与环境

- Windows 推荐聚合入口：`pwsh -NoProfile -File tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/agent-verify`，然后 `ctest --test-dir build/agent-verify --output-on-failure --parallel`、`git diff --check`。当前 shell 默认找不到 cmake/ctest，但私有工具链存在于 `%LOCALAPPDATA%/MyPasteDev/toolchains`，脚本会注入匹配 Qt 6.11.2/MinGW 13.1/CMake 3.31.6 PATH。
- 只读排查确认项目没有 `.agent/skills/` 或生效 Git Hook；使用全局 `code-review-loop`、`de-entropy` 与模板 `PROTOCOL.md`。
- 调试必须使用隔离 `--test-profile`、合成数据和独立 TEMP；不得访问真实剪贴板/历史/配置，或启动、退出、覆盖日常 MyPaste。

## 经验与交接边界

- De-Entropy 模板的本机适配仍称项目没有 `.agent/patterns.md`，但仓库已跟踪该文件且 `AGENTS.md` 明确引用它；按项目规则保留两层记忆，不据此移动或删除 patterns。
- 跨会话交接固定使用 `PROTOCOL §4.1` 四字段：`Goal & done_when`、`Verification Evidence`、`Touched Files & Undo Tier`、`Dead Ends`；未运行的验证明确写 `not run`。
- QML/offscreen/私有桌面、构建、契约、截图和真实桌面是不同证据；分轮通过不能写成同一最终二进制全量通过，离屏不能替代 DWM、物理 DPI、物理输入或目标应用接收。
- 保持 `.mpaste` v4–v7 读取兼容、原始 MIME、懒加载路径、稳定来源身份和敏感剪贴板过滤；UI 留在主线程，磁盘 I/O 走现有服务层。
- `QuickPanelHost` 的 tray/menu 归宿主，菜单树持有子菜单和动作；没有证据时不重写所有权或把面板失焦误报为进程崩溃。
- Windows 渲染须等待布局/图标/缩略图实际就绪；测试进程退出与用户桌面接受是两个门禁。

## 历史决策与踩坑索引（L1）

> L1 只保留关键词与可回指入口；完整契约、日志和旧版记忆仍在 Git/L2。

- [2026-12-18] 托盘失焦复查与验证缺口 → `quick/QuickPanelHost.cpp:1185-1282,1610-1630`；`docs/verification/quick-tray-menu-2026-12-18.md`。
- [2026-12-19] 默认原生托盘崩溃与 Widgets 对照 → `quick/QuickPanelHost.cpp:initialize`；`docs/verification/quick-tray-menu-2026-12-18.md` 的 12-19 节。
- [2026-12-17] DE06 退役模式在 profile/宿主初始化前拒绝 → `utils/RuntimeProfile.cpp:RuntimeProfile::configure`、`tests/windows/profile_tests.cpp:retiredModesNeverStartAHost`；commit `4795020` / `0940989`。
- [2026-12-17] P15ag Release/Quick 安装、回滚和快捷方式逐项一致 → `docs/verification/p15ag-quick-desktop-2026-12-17.md`；真实桌面 `not_run`。
- [2026-12-17] Quick 定位过渡按稳定双键和 ListView contentX 收口 → `qml/Main.qml:requestProgrammaticLocation`、`qml/Main.qml:selectRangeItem`；`docs/verification/quick-locate-motion-2026-12-17.md`。
- [2026-12-16] P15AF 三项全量契约失败保留、私有桌面精确 HWND 显隐通过 → `docs/verification/p15af-quick-desktop-2026-12-16.md`。
- [2026-12-15] FOLDER-20/21/22 仅清理有逐项证据的空目录/重复包，821 项 after 对比未执行 → `docs/verification/project-folder-cleanup-2026-12-16.md`、`docs/verification/project-folder-cleanup-2026-12-17.md`。
- [2026-12-13] P04aw 浅色编辑气泡关闭遮暗、P04av 预览表面、P04au 搜索筛选与 P04at 关闭 Acrylic → `qml/PanelItemEditor.qml`、`qml/Main.qml`、`docs/verification/p04aw-editor-dim.md`、`docs/verification/p04av-expanded-preview-surface.md`、`docs/verification/p04au-search-filters.md`；当前提交锚点分别为 `f231e13`、`aeb33ca`、`6be69de`、`29c77b6`。
- [2026-12-13] DE01–DE05 共享层、搜索状态、契约拆分、service 访问器和 SearchPeriod 收敛 → `docs/verification/de-entropy.md`、`app/ClipboardBoardSession.h:service`、`quick/QuickBoardSearchFilter.h:SearchPeriod`。
- [2026-12-14] Stack 焦点/清理历史边界，清空历史撤销明确排除；Stack 仅最近消费撤销 → `docs/verification/paste-stack-focus-2026-12-14.md`、`app/PasteStackSession.cpp:undoLastConsume`。
- [2026-12-13] 八项剪贴板增强及 Paste 功能对照 → `docs/verification/clipboard-enhancements-2026-12-13.md`、`docs/verification/paste-mac-parity-2026-12-13.md`。
- [2026-12-11] 圆角、图标、字体和编辑气泡视觉收敛；DWM/物理 DPI 仍待验收 → `docs/verification/p03y-p03z-p04ai-visual-feedback.md`、`docs/verification/p04ac-rich-text-editor-bubble.md`。
- [2026-12-09] DE01 共享层依赖守卫与 DE02 搜索状态所有权 → `docs/verification/de-entropy.md`；历史失败焦点保留，不扩写为回归。
- 更早实现/验收入口 → `0940989:.agent/MEMORY.md`、各 `docs/verification/` 报告与 Git 历史；需要历史契约时回 L2 核对，不直接恢复旧结论。

## 本次整理

- [x] 2026-12-18 Dream：恢复误删的 `.agent/MEMORY.md`（453 行/86,106 字节，保留 +14 行未提交增量），核对近期提交与 L1 断链，压缩完成切片为当前交接与索引；未修改业务代码、报告、安装入口或用户数据。
- [x] 2026-12-19 Dream：核对最近 15 个提交、当前 `AGENTS.md` 与托盘诊断证据；补充可见面板就绪、同进程 cycle 与 `GetMenuState` 误判边界，未修改业务代码、报告、安装入口或用户数据。
- [x] 2026-12-19 Dream：核对最近 15 个提交、当前地图与审查准则、P04u/P04v 与聚合 CTest 日志，并验证 L1 哈希均在当前历史中；更新设置切片和两项未定位视觉失败的交接，未修改业务代码或测试断言。
- [x] 2026-12-18 AGENT-WORKFLOW-UPGRADE-1：`AGENTS.md` 收敛为一屏地图，新建 `.agent/REVIEW.md`，补齐 Dead Ends/并行语法/交接指针；文档差异检查通过，构建/测试未运行。
- [x] 2026-12-17 P15ag/CLIPBOARD-SCOPE-VERIFY-1：纯剪贴板 Release/Quick 包与安装入口收口；MCP/本地写作移除，旧配置/凭据/历史兼容边界保留；包内 EXE 与安装 EXE SHA-256 对齐。
- [x] 2026-12-17 QUICK-LOCATE-MOTION-1：稳定定位过渡进入 Quick；真实 DWM/物理 DPI 视觉验收仍开放。
- [x] 2026-12-17 DE06/FOLDER-23：退役 MCP/本地写作参数拒绝与过程文件清理完成；完整 CMake/CTest 因环境 PATH 未运行。

## 当前待用户验收

- 真实桌面：点击外部收起、快捷键/托盘淡入、方向键选择、单击卡片反馈、卡片拖拽可发现性、托盘右键/悬停与“面板动效”子菜单。
- 独立设置/预览/编辑/Stack 面板的圆角、字体、图标清晰度、窄窗搜索和显隐/滚动动效。
- Stack 跨进程焦点与消费、图片拖放目标格式、OCR 质量/语言包、快速粘贴实体键盘/IME。

