# Active Tasks

> 长期架构与稳定踩坑见 `.agent/patterns.md`。

## 未完成切片

- [ ] P02｜C++ 应用接口与 QML 适配：共享 application/session、原始 MIME、稳定 ID 和 Widgets/Quick 入口已实现，中文 IME/Esc 手测及原生跨进程 MIME 导出/同 profile 重启回归通过；Windows 默认及当前用户快捷键改为 `Ctrl+Win+Shift+V`，Quick 主动隐藏会安全恢复原窗口；原生等待阶段现在可由 Esc 取消且聚焦回归通过，实体快捷键、EmEditor 正文焦点、目标粘贴和同 profile 重启仍待桌面复核。三次当前系统短锁回归失败后已停止该诊断分支，见 `docs/verification/p02-qml-adapter.md`。
- [ ] P02f3r｜日常窗口可见时复验窄屏导航标题：359 DIP 收起搜索、204 DIP 展开搜索的隔离契约通过，全宽 Quick 原生截图已取得，日常窗口窄屏视觉复核仍待完成。见 `docs/verification/p02f3-toolbar-title-visibility.md`。
- [ ] P02f5｜完成隔离样本清理并验证 Win+V 双向交互：外部复制的唯一标记已由用户确认出现在 Win+V 面板，MyPaste 发布到 Windows History 尚未验证。旧隔离 profile 的 7 条标记样本已备份但未删除，4 条无标记样本保留；后续 profile 中新增的 4 条来源未明记录与日常目录中的 `1796103061163.mpaste` 均保留未读。见 `docs/verification/p02f5-winv-sync.md`。
- [ ] C01｜前端完成后统一清理：用户要求届时提供一条最终删除命令。清理范围限 P02b/c/d 临时文件和全 DONE CSV；保留源码、正式报告、可用构建、手工 profile、原运行包及日常数据。清理尚未开始。
- [ ] P03｜主面板与窗口行为：屏幕边缘布局、材质、尺寸、多显示器/DPI、唤起隐藏与焦点恢复。
- [x] P03a｜Quick Windows 主面板接入原生 DWM acrylic，保留不可用时的 QML 半透明底色回退；构建通过，未打开窗口实看。见`docs/verification/p03a-quick-panel-material.md`。
  - [x] P03b｜Quick 面板上缘拖动调高或调低，底边锚定工作区。低于 240 DIP 进入紧凑布局，本次运行内记住高度。Quick Windows 构建与离屏几何契约通过，真实多屏与 DPI 验收留在 P03。
- [ ] P04｜卡片视觉与内容预览：文字、图片、链接、文件、颜色、元信息和选中状态。
- [x] P04a｜按卡片层级要求收敛 Quick 版式：两行类型/时间头部、右上应用图标、正文/元信息分区、常规窗口较近方比例和选中边框，覆盖图片失败、短窗及深浅主题。只呈现当前支持的内容类型。见 `qml/ClipboardCard.qml`、`qml/PanelTokens.qml`、`qml/Main.qml`。
- [ ] P05｜导航与快捷操作：键盘导航、快捷选择、搜索入口、右键菜单和拖出内容。
- [x] P05a｜Quick 卡片焦点下支持 Alt+1–9 粘贴当前过滤结果，Shift 组合以纯文本粘贴，不截获搜索输入或 IME；聚焦离屏契约通过。见`docs/verification/p05a-quick-keyboard-paste.md`。
  - [x] P05b｜Quick 查询有结果时，Return 或小键盘 Enter 先进入当前结果，再按一次粘贴。空查询直贴、Shift+Enter 和输入法保护已通过离屏键盘契约。
  - [x] P05c｜Quick 卡片支持 Space 和右键展开同窗预览，显示只读文本、受控图片或色样。离屏契约验证了 Space、预览正文和 Esc 恢复卡片焦点。
  - [x] P05d｜Quick 从卡片标题拖过面板边界可发起系统复制拖放，继续支持面板内排序和归类。离屏覆盖了来源 ID、原格式 MIME 和面板内归类，系统接收与 Esc 取消后的再次拖动仍待桌面验证。
- [ ] P06｜搜索与过滤：全文、类型、来源、时间和组合条件、回到历史位置；覆盖单段大于 2 MiB MIME 与 HTML 跨标签匹配边界。
- [x] P06a｜磁盘全文搜索完整扫描超过 2 MiB 的文本 MIME，并让 HTML 标签间的文本可连续匹配；Quick ON 构建及聚焦离屏契约通过。见`docs/verification/p06a-large-mime-search.md`。
  - [x] P06b｜Quick 当前看板接入内存全文及异步磁盘搜索，按查询与看板区分结果。离屏契约通过，跨看板全局搜索、条件筛选和跳回历史留在 P06。
  - [x] P06c｜Quick 非空查询可搜索历史、收藏和活动 Pinboard，预览、粘贴和入队按来源看板及条目 ID 解析。结果菜单可回到来源并定位条目，定向离屏检查覆盖同 ID 的跨板结果。类型、来源和时间的组合筛选留在 P06。
  - [x] P06d｜Quick 可组合全文、类型、来源应用和本地复制日期，也可在空查询时筛选当前或全部活动看板。离屏覆盖近七天的日期边界、跨板及重置。
  - [x] P06e｜从收藏或 Pinboard 条目按内容指纹定位真实历史行；同 ID 内容冲突时回退匹配，失败时保留筛选与选中状态。定向 Quick 离屏契约通过；历史仍在载入时提示稍后重试。
- [ ] P07｜Pinboards 整理：条目归属、排序、重命名、颜色、归档和拖放；保持历史格式兼容并覆盖跨页排序。
  - [x] P07d｜Quick 自定义看板排序：活动板块右键上下移动，原子持久化并保持归档项、会话和条目不变。
  - [x] P07g｜Quick 活动自定义看板内卡片拖排，按稳定条目ID写入元数据v3；v1/v2读取兼容，提交失败回滚模型。
- [x] P07e｜Quick 卡片条目加入自定义看板：按复制语义保存至独立 UUID 目录，并跳过历史过期清理。
  - [x] P07f｜Quick 卡片拖放到活动自定义看板时复制归类，来源卡片保持不变。
- [ ] P08｜直接与多选粘贴：原格式、纯文本、组合内容及 Windows 目标窗口恢复。
  - [x] P08a｜Quick 通过 Ctrl+点击选择文本/链接/富文本卡片；单选沿用原格式与 Shift 纯文本，多选按当前看板顺序以空行合并为纯文本，并复用 Windows 目标恢复路径。图片/文件组合留后续切片。Quick ON 构建及定向离屏契约通过，详见`docs/verification/p08a-multi-select-paste.md`。
  - [x] P08b｜多选本地文件按展示顺序合并，并按规范化 URL 首次出现顺序去重；混合内容、缺载荷和相对文件路径整体拒绝。Quick/Widgets 定向契约通过，真实接收端仍待桌面验收。
- [ ] P09｜Paste Stack：至少两项由原生接收端按序读回及桌面拖放验收仍待完成。
  - [x] P09a｜Quick 和 Widgets 已接入独立队列、单条和多选入队、排序、逆序、撤销、逐项和批量发送，以及显式关闭清空。Windows 批次固定目标身份并在发送前复核剪贴板。见 `docs/verification/p09-paste-stack.md`。
  - [x] P09b｜Widgets 和 Quick 支持主动开启的连续复制收集，停止后可继续整理队列，清空或粘贴时停止。合成监控器验证了实时入队、启动快照边界和延迟 MIME 补全。Windows 两种构建通过，真实桌面收集留在 P09。
  - [x] P09c｜Widgets 队列行和 Quick 手柄支持原格式拖出。独立队列 ID 对应的复制投放成功后消费，取消保留，撤销恢复原位置；离屏状态契约已通过，真实接收与取消后再次拖动待验。
- [ ] P10｜详情编辑与变换：展开预览、新建条目、重命名、正文编辑及图片/颜色操作。
  - [x] P10a｜Quick 新建文本、编辑独立别名和安全纯文本正文；保持稳定 ID，拒绝额外 MIME 与重复正文，失败保留旧文件。Quick 离屏契约覆盖 70 KiB 原文和保存回读。
- [ ] P11｜OCR 与内容识别：图片文字检索、高亮、颜色识别边界和内容导出。
  - [x] P11a｜独立六位十六进制文本识别为颜色，轻加载识别旧历史，导出保留输入文本与原有 MIME 类型。
- [ ] P12｜采集与历史可靠性：去重、原始 MIME、持久化、懒加载、保留规则及重启恢复。
- [ ] P13｜偏好设置与隐私：快捷键、排除规则、暂停、历史保留、外观、托盘及屏幕共享可见性。
  - [x] P13a｜Quick/Widgets 托盘暂停或恢复采集，取消待采集工作并阻止延迟启动 prime；Windows 恢复后仅采集更新序列号后的复制。GNOME 扩展尚无采集代次字段，恢复后晚到的暂停期快照仍需桥接协议升级区分。
- [ ] P14｜性能与动效：固定样本下的大历史、滚动、搜索、面板动画与资源占用。
- [ ] P15｜安装更新与桌面验收：安装卸载、升级保留数据及核心桌面视觉/行为矩阵。
- [ ] P16｜本地 MCP：默认关闭、逐客户端授权与撤销，单独验收。
- [ ] P17｜本地智能等效能力：调研 Windows 本地推荐/写作方案与资源预算，明确差异后实施。
- [ ] P18｜同步与共享等效能力：确定同步、冲突和权限方案，不假定兼容 Paste 私有 iCloud 数据。

## 已完成里程碑

- [x] P01 系列｜Windows 构建、隔离回归、粘贴焦点与发布恢复已完成。P01d/e 的联合桌面验收通过；历史故障的详细证据保存在各 `docs/verification/` 报告中。
- [x] P02a–P02d、P02f1–P02f4、P02f6–P02g｜Quick 面板、导航、卡片、状态、窄屏布局、同来源品牌色与可反向收起动效已实现并通过隔离验证；日常快捷键为 Alt+V，回滚记录见 `build/p02f4-hotkey/shortcut-before-change.json`。P02g真实桌面关键帧仍待验，总体 P02 的桌面验收仍未完成。
- [x] P07a｜Quick 自定义 Pinboard 创建和元数据持久化已完成，窄屏焦点回归通过。完整结果见 `docs/verification/p07a-create-pinboard.md`。更多 Pinboard 管理能力仍在 P07。
- [x] P07b｜Quick 自定义 Pinboard 支持右键编辑名称与八色配色；更新仅接受规范 UUID，经 `QuickBoardMetadataStore` 原子保存成功后发布，失败保留表单及原状态。定向契约覆盖内建板块入口、选择/会话稳定、重名与写入失败、恢复重试及重载，详见 `docs/verification/p07b-edit-pinboard.md`。
- [x] P07c｜Quick 自定义看板归档与恢复完成。v1 元数据读兼容、v2 原子写入；归档隐藏但不删除会话/条目，创建表单可打开归档清单恢复，详见 `docs/verification/p07c-archive-pinboards.md`。
- [x] P07d｜Quick 自定义看板右键上移/下移，仅重排活动板块并原子保存；归档槽位、选择、会话及条目保持不变。Quick ON 构建、离屏契约（3 passed/0 failed）和差异检查通过，详见 `docs/verification/p07d-order-pinboards.md`。
- [x] P07e｜Quick 卡片右键将条目复制到其他活动自定义看板，保留原始 MIME/别名/置顶状态并跳过历史过期清理。Quick ON 构建、单项离屏契约（3 passed/0 failed）和差异检查通过，详见 `docs/verification/p07e-add-items-to-pinboards.md`。
- [x] P07f｜Quick 卡片拖到活动自定义看板时以复制语义归类，来源条目保持不变；Quick ON 构建和单项离屏契约通过，详见 `docs/verification/p07f-drag-cards-to-pinboards.md`。
- [x] P04a｜Quick 卡片将类型/时间、滚动正文和固定来源元信息分区，右上保留应用图标；常规高度接近方形，短窗收缩正文行数，图片失败使用主题预览底色。Quick ON 构建与三项聚焦离屏契约通过，详见 `docs/verification/p04a-quick-card-layout.md`。
- [x] P03a–P06a｜Quick Windows DWM acrylic、卡片 Alt+1–9 / Shift 纯文本快捷粘贴及磁盘大 MIME / HTML 跨标签全文搜索均已实现；Quick ON Windows 构建通过，三项聚焦离屏契约 5 passed / 0 failed。P03a 未打开可见窗口检查真实 DWM 材质，见`docs/verification/`对应报告。
- [x] P02 原生导出回归子项｜Windows 特殊热键映射及显式跨进程 MIME 检查已完成，Quick/Widgets 两轮共 24 次读回通过。完整 P02 仍待其余桌面矩阵。

# 经验与交接

- **最近完成**：`ef5b768` 收录了 P07a 创建流程。此前关于 Task 4 暂停、焦点间歇失败和三轮停止的交接已被后续诊断及回归解决，不再作为当前状态。
- **P02f6（2026-12-02）**：Quick卡片按`sourceApp`将微信/WeChat/Weixin映射到深浅主题品牌绿，颜色卡和未知来源回退保持原规则。定向契约红绿通过并保存离屏截图，未打开桌面窗口或访问系统剪贴板，详见`docs/verification/p02f6-source-brand-color.md`。
- **P02g（2026-12-02）**：普通关闭先取消等待并开始可反向的Quick层状态过渡，Alt+V再次唤起会恢复同一过渡；成功发布保留既有即时隐藏/焦点恢复。关闭Windows客户区动画或Quick动效时立即结束，卡片选中宽度与悬停遮罩加入主题动效。离屏行为契约已通过，真实桌面关键帧仍待验，详见`docs/verification/p02g-motion.md`。
- **P07b（2026-12-03）**：内建看板不启用右键编辑，自定义看板复用创建表单修改标题/颜色；规范UUID作为接口输入边界，存储层原子提交成功后更新导航。Quick ON 构建、offscreen 单项契约（3 passed/0 failed）和`git diff --check`通过；测试未打开日常窗口、EmEditor或系统剪贴板。
- **P07c（2026-12-03）**：Quick Pinboard 元数据 v1 读取后兼容映射为未归档，所有更新写 v2。归档看板隐藏于普通导航但保留会话/条目，恢复不自动改变选择；最后一项恢复会关闭归档对话框。端到端单项契约通过。恢复按钮回调在宿主发出列表变更后不能再次读取可能已销毁的 delegate `modelData`，由 QML 通知统一关闭空列表。
- **P07d（2026-12-03）**：右键上移/下移只交换相邻活动自定义板块，归档项留在原数组槽位；非法 ID、方向和边界请求不改变状态文本。契约首次运行时发现 v2 活动条目必须包含 `archived: false`，修正测试夹具后 Quick ON 构建及契约通过。
- **P07e（2026-12-03）**：Quick 卡片右键菜单可复制到其他活动自定义看板，来源和目标按稳定 ID 解析；懒加载条目通过既有 MIME loader 恢复后沿用异步 `.mpaste` 保存。自定义会话跳过 Clipboard 历史过期清理。初次聚焦契约暴露夹具误调用 `getMimeData()` 会主动完成懒加载，改用 `isMimeDataLoaded()` 后验证通过。
- **P07f（2026-12-03）**：卡片拖动开始时显式启动 Qt Quick internal drag，释放时调用`Drag.drop()`，让 DropArea 在释放后发出`dropped`并复制条目。定向契约最初使用导航布局重排前的缓存目标坐标，更新为拖动开始后读取目标位置；Quick ON 构建与单项离屏契约通过，来源 MIME 与独立看板持久化回读一致。独立加载卡片的预览契约夹具也需初始化必填`sourceBoardId`。未打开可见桌面窗口，详见`docs/verification/p07f-drag-cards-to-pinboards.md`。
- **P07g（2026-12-03）**：同板卡片 DropArea 用 `drop.x` 中点判断前后，宿主先原子提交元数据v3中的完整稳定ID次序，再移动 Quick 会话模型；异步载入完成后按存储顺序恢复，过期ID跳过并附加未记录条目。旧v1/v2兼容、保存失败、左右半区拖放、重载和 `.mpaste` 原始字节由单项离屏契约覆盖。Quick ON Windows 构建及选定的4项契约6/0通过，真实桌面拖放视觉未验。详情见`docs/verification/p07g-reorder-pinboard-items.md`。
- **P04a（2026-12-03）**：卡片头部按类型/时间上下排布，正文与来源应用信息分离；常规窗口利用高度收窄卡片，短窗保留较宽内容区域并减少正文行数。图片加载中/失败提示放入主题预览底色，现有选中框和深浅主题 token 保留。以文字需求和现有 Quick 界面为参照，未取得独立的 Mac 产品视觉稿；离屏图片保存在构建 profile，三项定向契约与 Quick ON 构建通过。
- **P03a/P05a/P06a（2026-12-03）**：Quick 顶层窗口复用 Windows acrylic helper，QML 保留半透明可读回退；卡片 Alt+1–9 只在卡片列表焦点时将过滤序号映射到稳定 ID，Shift 请求纯文本。磁盘 MIME 按 64 KiB 有界块扫描并流式跳过 HTML 标签，3 项聚焦契约 5/0 通过；P05 README 仅描述实际覆盖的快捷键行为，DWM 材质未目视验收。
- **导航回归**：`Text.contentWidth` 在 `ElideRight` 后会反映省略后的宽度，完整性断言使用 `Text.truncated`，并确认按钮位于视口内。Quick `showPanel()` 会异步恢复初始几何，窄屏测试等尺寸稳定后再操作。
- **Windows 构建**：缺少 `libwinpthread-1.dll` 会使 `cc1plus` 以 `0xC0000135` 静默退出；使用 `tools/windows/build.ps1` 注入工具链 PATH。静默构建失败时核对原始子进程退出码。
- **样本与日常数据**：P02f5 报告记录隔离 profile 和日常目录的保留样本。清理时先按报告核对边界，不读取或覆盖来源未明条目。
- **清理约定**：过程材料留至统一清理入口；正式报告、源码、可用构建、待手工验收的合成 profile、运行依赖和日常数据保留。不要将单个任务的删除授权扩展为清空全部 build。
- **项目定位**：工作根目录为 `D:\Projects\Cpp\MyPaste`，基于 `SeptemberHX/MPaste` 的 fork。程序目标、资源与配置标识仍为 MPaste，仓库改名不隐式迁移应用品牌、历史或设置。
- **验证入口**：按仓库根目录 `AGENTS.md` 选择构建、测试和检查命令；构建成功、隔离验证、系统剪贴板验证与桌面视觉验收分开记录。
- **P02桌面验收交接（2026-12-02）**：用户截图证实Quick测试面板曾显示。CUA和独立Windows `@oai/sky`都未提供Quick窗口的可绑定句柄。Quick 4项CTest通过。用户手测确认Esc隐藏面板，真实中文输入法提交“中文”后能搜到`P01e-A-中文`。Win+Alt+V唤起Quick后，EmEditor插入焦点离开正文并停在菜单栏，即使Quick关闭也不恢复；用户确认粘贴本身正常，其他应用Enter粘贴可用。猜测Alt+V触发了EmEditor菜单，需用隔离profile的Win+Shift+F12对照，不要擅自更改日常快捷键。PID41480已关闭，剪贴板可能保留合成样本。富文本/纯文本/图片读回、等待取消、Widgets对照和重启检查仍待完成。
- **P02 Win+Shift+F12 根因（2026-12-02）**：Windows `RegisterHotKey` 收到的是 Qt 编码的 `Qt::Key_F12` 而非 `VK_F12`，导致错误组合被注册、真实 F12 不触发。`WindowsHotkeyKey` 映射 F1–F24、常见导航键及 ASCII 字母数字；Windows 可打印字符按当前键盘布局解析，未知键拒绝注册。application_contracts 先红后绿，Quick/Widgets默认验证通过。运行时确认正确组合已注册，`WM_HOTKEY` 可隐藏/显示Quick，PID62472已关闭；真实物理按键和EmEditor光标恢复仍待用户手测。系统剪贴板保留了合成种子，供后续手测另准备新 profile `build/p02-qml-build/p02-manual-f90b5b61e6d64300807610f75374b06f/synthetic-profile`，快捷键设为 `Meta+Shift+F12`，尚未启动。
- **P02 Ctrl+Win+V 对照（2026-12-02）**：用户指定组合在本机注册返回1409，微软当前快捷键表对应声音输出设置。自行选用可注册的 `Ctrl+Win+Shift+V`，将上述合成profile的设置及标记同步为 `Ctrl+Meta+Shift+V`。启动前可注册、Quick PID24080运行时已占用、退出后可再次注册并释放；PID24080已退出，当前无MPaste进程。证据为 `build/p02-qml-build/p02-manual-649f0c5e9952428b930c1cc5f140fe2a/ctrl-win-v-probe.json`。该profile现已启动过，来源未明后续记录不读取；系统剪贴板再次写入合成种子。实体按键及EmEditor焦点仍待手测，当前候选与入口见P02报告。
- **P02 原生导出（2026-12-02）**：`verify.ps1 -NativeClipboard` 在 Quick ON 构建运行两宿主两轮，在 Widgets OFF 构建运行两轮，24 次跨进程中文/完整 HTML/转纯文本/图片读回通过。最终报告为 `p01-run-bb96ce731b8147bc902c7e1dd13e5331` 与 `p01-run-6c6929f76093484aaf663c14e6285065`，两配置各 4/4 CTest，应用契约 68/0 与 23/0，20 个原运行文件哈希未变，无测试进程残留。Qt 6.11.2 的 CF_HTML 会给完整原 HTML 添加片段注释；测试比较转换后的全部字节。Widgets 首次汇总因 PowerShell 单元素数组展开而误判，已修复复验。此入口关闭自动发送，尚不覆盖目标粘贴和等待取消；系统剪贴板保留合成内容。
- **P02 Quick 焦点恢复（2026-12-02）**：Windows Quick 面板由自身前台主动隐藏时，先确认目标 HWND 仍属原 PID/TID，再在隐藏后恢复目标；失焦后切到其他应用不会抢焦点，发布成功仍交给粘贴会话。Quick ON 构建及单项 `application_contracts` 通过；没有做 EmEditor 实体焦点复验。改动和手测入口见 `docs/verification/p02-qml-adapter.md`。
- **P02 快捷键切换（2026-12-02）**：`Ctrl+Win+V` 在本机被系统占用，注册返回1409。保留回滚备份后，将当前用户设置从 `Alt+V` 切为 `Ctrl+Win+Shift+V`，Windows 新配置默认值同步更新，其他平台默认不变。隔离注册/释放检查此前已通过；实体按键与 EmEditor 正文焦点仍未验。回滚值备份见 `build/p02f4-hotkey/shortcut-before-ctrl-win-shift-v.json`，变更记录见 `docs/verification/p02f4-alt-v-hotkey.md`。
- **P02 原生等待取消（2026-12-02）**：`WindowsPasteSession` 现每个会话计时 tick 读取 Escape 状态，按下后返回 `Cancelled` 并停止输入。`escapeCancelsModifierWaitWithoutSending` 修复前为 `ModifiersTimeout`、修复后通过；完整 `paste_focus_tests.exe` 为24/0，Quick ON `MPaste` 构建通过。测试没启动桌面面板或访问系统剪贴板；实体快捷键和 EmEditor 焦点仍待手测。
- **P02 手测快捷键 profile（2026-12-02）**：P02 新建的 `p02.ps1 -PrepareOnly` profile 现在使用 `Ctrl+Win+Shift+V`，标记中的快捷键与 `settings.ini` 一致；显式复用 profile 保持原设置。新手测 profile 为 `build/p02-qml-build/p02-manual-0c505c2c821c400b8789156c495f487e/synthetic-profile`，状态 `prepared`，尚未启动面板或写入系统剪贴板。
- **P02 短锁系统恢复交接（2026-12-02）**：按 systematic-debugging 三轮上限停止试改租约。40ms下发布返回Sent但正文空且receiver没有输入事件；180ms和120ms下第三次原生发布分别阻塞722ms/754ms，超过预算。三轮均通过单次拒绝、持续锁耗尽和等待时切到decoy，但未进入10轮。另两次握手超时没有发送正文。当前测试源恢复既有180ms实现，历史同构建通过记录仍在 `p01-run-e1e7837c490b4134b93b45daa4d0e255`，不能反推当前环境同样通过。接手时先诊断native clipboard阻塞与receiver读回差异，不继续盲改租约。详见 `docs/verification/p02-qml-adapter.md`。
- **P02f3r 当前视觉复核（2026-12-02）**：Quick `application_contracts` 1/1通过；隔离359/204 DIP截图可见。独立Quick HWND无法由Sky绑定，测试profile的原生桌面截图为2528×360全宽布局；窄屏日常视觉验收仍待完成。PID9364已关闭。另发现已安装Release D57B2D39的qrc_qml.cpp时间10:16早于源码qml/PanelToolbar.qml时间22:18，无法确认Release包含修复，撤回2026-12-01先前结论。详见P02f3r报告。
- **P08a（2026-12-03）**：Quick Ctrl+点击多选状态会在 IME composition 结束后的重复搜索提交中被无条件清理；将清理留给实际 `searchChanged`，避免同查询提交清空选择。看板顺序组合契约覆盖文本、富文本和 URL-only 链接。Quick ON 构建与单项 offscreen 契约通过，未访问系统剪贴板或真实目标应用；详见`docs/verification/p08a-multi-select-paste.md`。
- **P10a/P13a（2026-12-04）**：文本正文仅允许纯 UTF-8 MIME，按稳定条目 ID 保存并避免在失败时替换原文件；Windows 原子元数据重写需先关闭源读句柄。暂停会使异步采集 token 失效并停止 Paste Stack 收集；Windows 恢复依剪贴板序列号等待新复制，GNOME 桥接仍需代次标记。
- **P06e/P08b（2026-12-04）**：跨板历史定位优先验证同 ID 内容指纹，冲突时查找同内容历史项；文件多选按显示顺序输出，规范化 URL 只保留首次出现。组合粘贴在合成 MIME 出口拒绝混合类型与无效项。
- **P09a（2026-12-03）**：两个宿主共用同一批次状态。Windows 固定 HWND/PID/TID 并要求续项时原目标仍在前台，发送前复核剪贴板所有权及序列号。每次发送结果只交给发起它的批次。离屏验证覆盖队列状态和 Quick 初始化，实际接收端读回留在 P09。详见 `docs/verification/p09-paste-stack.md`。
