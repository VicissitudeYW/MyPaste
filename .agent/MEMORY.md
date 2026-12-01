# Active Tasks

- [x] P02f4｜将日常 Quick 快捷键改为 Alt+V（2026-12-01）：备份旧值 `Meta+Alt+V` 与 PID/安装路径/哈希，Alt+V 空闲探测成功后仅改 HKCU 当前快捷键；旧实例正常结束，同一 P02f3 Release 重启为 PID55372。运行时探针返回1409，真实 Alt+V 唤起/隐藏/再次唤起及前台 PID 通过；系统剪贴板未碰。Alt+V 可能截获其他应用菜单键，回滚值保留在 `build/p02f4-hotkey/shortcut-before-change.json`；见[验证记录](../docs/verification/p02f4-alt-v-hotkey.md)。
- [x] P02a｜Quick底部面板与苹方排版基座（2026-11-30实现/隔离完成）：底部无边框透明宿主、DIP边界/屏幕变化、Quick专用苹方选择与视觉参数已完成；原生Qt探针实际PingFang SC，400/500/600与中英标点通过。独立审查P2短卡片滚动RED→GREEN，最终Quick28/0、Widgets14/0、各4CTest/119+107fixture/20原文件哈希通过；本轮仅PrepareOnly，原生多DPI/材质/IME/前台待验承接P02d，未把整个Paste复刻或原P02勾选。见`docs/verification/p02a-panel-typography.md`。
- [x] P02b｜Paste工具栏与导航视觉（2026-11-30实现/隔离完成）：轻量搜索、胶囊导航/色点与线图标、完整ID元数据已完成；旧31/1定位为QtTest混合时钟，统一测试事件后通过。一次独立审查的窄屏Tab/反向Tab可见、标题/提示纯文本及反向Tab搜索焦点集中修复；最终Quick`354a8c5c`36/0、Widgets`458b1761`14/0，各4CTest/119+107fixture/20原文件哈希通过。仅PrepareOnly，原生待验与P02c/d保留；见`docs/verification/p02b-toolbar-navigation.md`。
- [x] P02c｜Paste多类型卡片与内容层级（2026-11-30实现/隔离完成）：独立类型卡片、紧凑类型/相对时间/来源图标、文件名数量和安全域名角色完成；旧36/2 RED→38/0，懒MIME和稳定ID不变，图标实际像素后截图。Quick默认`01357357`、Widgets`10eeb986`各4CTest/两次fixture/20原文件哈希通过；图片尾部适配/颜色对比及状态由P02d接续，原生未验。见`docs/verification/p02c-type-cards.md`。
- [x] P02d｜Paste视觉状态、动效与整屏（2026-11-30实现/隔离完成）：空态/加载/错误/深浅色、图像失效回退、透明色对比、克制动效及短屏滚动完成；唯一审查无标题同站链接Important已真实RED→GREEN，Quick46/0与125/150/200%各46/0，默认c915637a与Widgets78aa6841各4CTest/119+107fixture/20原文件哈希通过。相对时间刷新Minor暂留；物理DPI/材质/IME/外部前台仍待原生验收，不勾P02/P03/P04整项。见`docs/verification/p02d-visual-states.md`。
- [x] P02e｜更新日常应用并启动新进程（2026-11-30用户明确授权）：Quick Release SHA `E054BE6D` 安装至 `%LOCALAPPDATA%/Programs/MyPaste/versions/2026-11-30-p02d-e054be6da09a`；桌面 `MyPaste.lnk` 固定Quick启动，Win+Alt+V注册；原`.MPaste`4文件逐项备份校验。PID22620运行、19个Qt模块从安装目录加载。初始show后窗口又隐藏，当前须用户按Win+Alt+V确认桌面画面；CUA被浏览器来源校验终止。见`docs/verification/p02e-daily-app.md`。
- [x] P02f1｜修复Quick日常启动显示被失焦计时器隐藏（2026-12-01）：面板按显示周期记录实际激活，仅已激活的当前周期才因ApplicationInactive隐藏；再次显示/显式隐藏使旧延时回调失效。策略RED→GREEN；Quick50/0、Widgets14/0，两配置各4 CTest及Windows verify通过。Release SHA `C4113043E395AEDD803C4DACC0E56A4C9F0D287AF8E6C1892A870F9F7B0CE05A`安装并启动为PID27756；窗口`0xFE0EF4`标题`MyPaste — Qt Quick`，Windows IsWindowVisible与响应均true，在其他进程获得前台后仍可见。无原生截图目标，未宣称截图级材质/字体验收；见[P02f2日常与可见性验证](../docs/verification/p02f2-toolbar-centered-labels.md)及原方案。
- [x] P02f2｜工具栏居中、完整显示导航名称并移除说明文字（2026-12-01）：保留居中布局，按名称自然宽度；宽屏完整显示，窄屏视口仍滚动/揭示焦点；无真实状态时隐藏左下角快捷键说明。旧实现两项新增断言RED，Quick应用契约50/0、Quick/Widgets各4CTest、两隔离verify及1600/800/300/268截图核对通过。日常包已启动供用户检查，见[验证记录](../docs/verification/p02f2-toolbar-centered-labels.md)。
- [x] P02f｜Paste工具栏窄宽度视觉精修（2026-12-01最终采用P02f2修正方案）：最终界面在保持工具栏居中的同时，导航宽度按内容与视口协商，避免长标题固定180 DIP省略；导航仍可滚动，搜索/收起可达。1440/800/300/268契约、搜索展开及日常Release启动通过；原方案A的贴边排列依用户截图反馈由P02f2替换。P02f2验证及截图见正式记录；过程材料留待C01统一清理。Paste动效另列P02g。
- [ ] P02g｜Paste面板与内容动效对齐（2026-11-30用户补充1:1要求）：官方产品短片可见卡片横向位移，MacStories实机评测记载面板唤起时从屏幕底部滑入；MyPaste Quick当前仅有内容层140ms/8DIP淡入位移、选中边框色过渡，隐藏即时。先盘点可核实的进出/选择/滚动动效及系统减少动画偏好，按可观察证据设计有中断处理的入场/退场与必要连续性动画，再做逐帧/运行时检查；未公开的时长与曲线不伪称精确。作为前端独立片，排在P02f之后；方案待批准，不在P02f顺手实现。
- [ ] C01｜前端完成后统一清理（2026-11-30最新约定）：用户明确“先把前端统一做完，然后统一给我最终的删掉命令”，过程材料保留至同一清理入口。脚本`build/cleanup-p02-frontend.ps1`无CIM、默认预览、显式Apply，目标仅P02b/c/d scratch、ledger、全DONE CSV及旧清理入口；保留源码、正式报告、全部可用构建与日常包、官方参考、所有手工profile、根原运行包及日常数据。语法与非删除预览已验证，真实删除留用户运行。
- [x] C01a｜清理入口CIM初始化兼容（2026-11-30）：原脚本Get-CimInstance失败发生在删除前；同一路径已改Get-Process，任意MPaste/font-probe运行即拒绝，不停止进程。禁用CIM的RED→GREEN、禁止删除边界下预览/运行进程拒绝及真实预览通过，928文件待清、20原文件哈希不变；未实际删除，C01仍[ ]，P02b在制现场明确保留。统一命令见P02b交接，不修系统WMI。
- [x] P01e2｜修复恢复场景的接收进程前台再授权（2026-11-30）：父面板前台先定向授权receiver，已有target/decoy前台直接复位，外部前台拒绝；独立reset回复校验及逐阶段诊断完成。RED9与审查P1误用read校验RED1→GREEN；默认`e0473748`三CTest、receiver28、119+107fixture、20原文件哈希通过。后续`e1e7837c`已完整通过真实联合验收，三次前台恢复获得同轮证据；旧`416e8897`仍为0/10前置恢复失败，P02未开始，见`docs/verification/p01e2-foreground-restore.md`。
- [x] 接入 agent-coding 范式：建立项目规则、架构交接与验证边界（2026-11-28；仅规范文件，不改业务代码）。
- [x] P00｜Paste Windows 复刻调研与验收基线：已核对官方公开界面、源码与技术路线，完成 19 片设计和独立复核；用户已批准（2026-11-28）。
- [x] P01｜Windows 可复现构建与隔离回归：已构建独立工具链/profile、7 类合成样本和验证入口；22 项契约与实际采集通过，受控粘贴曾读回成功但重复验证焦点不稳定。缺陷另列 P01a/P01b，两个临时构建目录清理受策略阻拦，见验证记录（2026-11-28）。
- [x] P01a｜修复分页长文本全文检索：从全索引建立异步候选，补齐索引完成后重试和旧结果作废；55 条历史两模式及两次启动回归通过，独立审查与测试等待竞态修正完成，见 `docs/verification/p01a-fulltext-search.md`（2026-11-28）。
- [x] P01b｜Windows 粘贴焦点契约：`7e462f92` 已完整通过用户点击握手、正文10/10、逐轮decoy空、实际decoy前台、真实ForegroundChanged和取消后两正文空；三项CTest/71+59默认fixture/108系统fixture及20原文件哈希通过。按用户要求将未定位正文异常独立移入P01c/P01d，焦点契约完成不代表该异常已修；旧报告及全部过程文件保留（2026-11-28）。
- [x] P01c｜偶发正文读回失败定位：协议v3/唯一正文、owner/sequence、按键/MIME消费/正文摘要及独立有界日志完成；系统 `e5a56d40` 第2轮复现，Qt明确OLE发布失败但产品仍返回true并Sent，实际81字符≠预期76；已定位本轮失败阶段，不证明旧 `8475487b` 同因。最终默认三项CTest/13项receiver/71+59fixture/20原文件哈希通过；系统失败证据保留而非记绿。见 `docs/verification/p01c-paste-readback-diagnosis.md`（2026-11-28）。
- [x] P01e1｜修复联合桌面验收同轮复位阻断（2026-11-30）：已用同轮reset-round保留严格prepare递增与身份/握手/无锁边界，协议v4拒绝旧receiver；RED→GREEN及审查P2“已终结但回调未执行”窗口回归通过。独立 `build/p01e-reset-build` 构建、默认 `9523a569` 三CTest/receiver17项/119+107fixture/20原文件哈希通过；原手工PID46096和EXE未动。测试设施已收尾，后续`e1e7837c`已完整通过P01d/e真实联合验收；见 `docs/verification/p01e1-receiver-reset.md`。
- [x] P01d｜Windows发布失败返回与阻止发送（2026-11-30联合验收完成）：发布失败false/清状态/恢复监听及双击失败不改历史已完成默认回归；当前同轮`e1e7837c`真实持锁拒绝、零发送、双正文空、释放锁及原十轮10/10/末尾切窗拒绝全部通过。旧`eac93ca1`自然发布失败和`416e8897`前台恢复失败保持原结果，不反推旧正文异常同因；见`docs/verification/p01de-joint-acceptance.md`。
- [x] P01e｜Qt MinGW会话状态兼容与剪贴板忙恢复（2026-11-30联合验收完成）：用户执行当前`a2c6298`构建，`e1e7837c`持锁四次耗尽/零发送、实际等待中切窗取消、短锁第三次恢复/一次发送/精确正文、三次前台恢复、十轮10/10及末尾ForegroundChanged双空全部通过；系统124/124、默认119+107、三CTest、20原运行文件哈希通过。`manualDesktopAcceptance=not_run`仍指单独手工表，系统联合已跑且通过；P02未开始，下一片先方案审批。见`docs/verification/p01de-joint-acceptance.md`。
- [x] P01f｜手动验收快捷键简化：用户已批准Win+Alt+V，新手工profile使用Meta+Alt+V，脚本/断言/提示同步；2026-11-30复用旧隔离profile启动新构建PID46096，配置与启动日志已核对。真实按键唤起仍待用户观察，不改日常快捷键或系统注册者；见 `docs/verification/p01fg-shortcut-icon.md`。
- [x] P01g｜应用图标更新：蓝紫底白色叠页剪贴板SVG/PNG512/九帧ICO同步，EXE九帧哈希一致，CMake追踪ICO增量依赖；2026-11-30构建及默认 `01c673ec` 三CTest/115+103fixture/20原文件哈希通过，独立审查无阻断项。新隔离实例已启动，真实托盘/Explorer显示未作视觉验收；不迁移名称、数据或许可。
- [ ] P02｜C++ 应用接口与 QML 适配（2026-11-30实现及隔离验证完成，真实桌面待验）：已抽取共享session/application，Widgets回退与独立Quick顶层共用稳定ID、原始MIME和既有发布/取消机制；安全角色/有界图片缓存、可选构建及手工入口就绪。审查5项P2与第二页捕获均有RED→GREEN；Quick21/0、Widgets14/0，两配置各4CTest和119+107fixture、20根文件哈希通过，契约复跑通过。Agent仅PrepareOnly；用户随后用同一合成profile先启动Quick再启动Widgets，并确认后者在屏幕底部，IME/前台/原格式读回等尚未完成；不勾选，按最新优先级先推进P02a–d视觉片，见`docs/verification/p02-qml-adapter.md`。
- [ ] P03｜主面板与窗口行为：对齐屏幕边缘布局、材质、尺寸、显示器/DPI、唤起隐藏与焦点恢复。
- [ ] P04｜卡片视觉与内容预览：对齐文字、图片、链接、文件、颜色等类型的卡片、元信息和选中状态。
- [ ] P05｜导航与快捷操作：对齐键盘导航、快捷选择、搜索入口、右键菜单和拖出内容。
- [ ] P06｜搜索与过滤：对齐全文、类型、来源应用、时间范围、组合条件和跳回历史位置；核对既有 MIME 扫描器跳过单段 >2 MiB 及不跨 HTML 标签匹配的边界。
- [ ] P07｜Pinboards 整理：对齐分组创建、排序、重命名、颜色、条目归档与拖放；保持历史格式兼容；现有置顶仅在已加载页内提升，须覆盖跨页排序。
- [x] P07a｜从工具栏「＋」创建并持久化自定义 Pinboard（2026-12-01，Task 1–4 已完成）：版本化元数据、动态会话与Quick创建表单/专属空态完成；焦点失败根因为窄视口下ListView未创建裁切区外的长标题委托，单次Tab落到加号。用延迟内容测量驱动cacheBuffer创建裁切委托，避免contentWidth同步反馈；焦点契约连续20/20通过，Quick/Widgets各4/4 CTest与Windows隔离verify通过。未实现条目归属、改名、删除或排序；原生IME/桌面验收仍按后续切片覆盖。见验证记录。
- [ ] P08｜直接与多选粘贴：对齐原格式、纯文本、组合内容及 Windows 目标窗口恢复。
- [ ] P09｜Paste Stack：实现独立的收集/消费队列、重排、撤销、逐项与全部粘贴，不混同最近条目列表。
- [ ] P10｜详情编辑与变换：对齐展开预览、新建条目、重命名、正文编辑及图片/颜色操作。
- [ ] P11｜OCR 与内容识别：对齐图片文字检索、高亮、颜色识别边界和内容导出。
- [ ] P12｜采集与历史可靠性：完善去重、原始 MIME、持久化、懒加载、保留规则及重启恢复。
- [ ] P13｜偏好设置与隐私：对齐快捷键、排除规则、暂停、历史保留、外观、托盘及屏幕共享可见性。
- [ ] P14｜性能与动效：以固定样本验证大量历史、滚动、搜索、面板动画和资源占用。
- [ ] P15｜安装更新与桌面验收：独立产物、安装卸载、升级保留数据及核心桌面视觉/行为矩阵。
- [ ] P16｜本地 MCP：实现默认关闭、逐客户端授权/撤销的本地上下文接口，单独验收。
- [ ] P17｜本地智能等效能力：调研 Windows 本地推荐/写作方案与资源预算；明确与 Apple Intelligence 的差异后实施。
- [ ] P18｜同步与共享等效能力：确定 Windows 同步、冲突和权限方案；保留现有同步文件夹接入，不假定兼容 Paste 私有 iCloud 数据。

---

# 经验与交接（Agent 自主维护）
- **2026-12-01 P07a Task 4完成**：在用户授权下重新诊断窄屏Tab失败，确认ListView懒虚拟化跳过视口外自定义板委托，焦点因而落到加号；以延迟测量内容宽度更新cacheBuffer修复，并让回归直接断言搜索焦点、单次Tab目标及失败现场。同步绑定contentWidth曾产生负缓存和绑定环，已舍弃。七项Quick焦点/创建契约连续20轮通过，Quick与Widgets构建、完整CTest及隔离Windows verify均通过；未请求系统剪贴板。详见docs/verification/p07a-create-pinboard.md。
- **2026-11-30 P02b恢复与收尾**：旧三轮31/1按规则停止后，用户“gogogo”授权接续；Flickable诊断明确负时间差，QtTest鼠标虚拟时钟/wheel墙钟混用，仅修测试输入时钟，不放松单次滚轮/完整可见/实际点击/完整ID断言。一次独立审查后4项行为RED32/4→GREEN36/0；最终Quick`354a8c5c7f1d4cd5a72ea570ab45662c`、Widgets`458b17617e8b40c19d260abb10cfbed2`双配置全绿，当前源码未做系统剪贴板或原生桌面验收。
- **2026-11-30 P02b踩坑/清理交接**：TextInput的boundingRect是绘制文字边界而非空控件命中区域；测试用item几何并处理布局队列，纯文本字宽按相同省略规则的独立Quick参考比较。产品所有延迟揭示优先键盘焦点，避免布局又滚回选中项；图片标题探针从请求1次变0。旧24清理目标已不存在；本片3目标新命令仅预览、尚未实删，见上方C01。保护构建/正式报告/全部手工profile/原运行包，不再引用旧已自删入口。
- **2026-11-30 P02b继续授权**：用户反馈旧清理脚本CIM类型初始化失败，要求“先继续做，然后最后给一个统一的删除命令”；按已展示方案实施P02b，C01a留到收尾，当前不再尝试自动删除。
- **2026-11-30 按更新清理/P02b规划**：已完成过程材料分类、入口迁移和P02b具体方案；两次删除分别在递归目录和仅旧CSV范围被策略拦截，未绕道执行，材料仍在，一次性脚本仅作非删除预览（语法0错、20原运行文件/共33保护文件哈希不变）。当前Quick为PID60704、`build/p02a-ui-build/MPaste.exe`，使用`p02-manual-c66c2c476dd54d14bffd493ef5012e36/synthetic-profile`，本轮未重启或触碰系统剪贴板；新清理约定覆盖下方历史暂留表述。
- **2026-11-30 P02a交接**：仅Quick外壳/排版基座，Qt原生字体实际PingFang SC，离屏截图是msyh回退；审查短卡片P2以真实窗口滚轮及禁用滚动变异RED→GREEN修复，最终Quick `3f7d8fcb`、Widgets `6a1641c8`默认全部通过。反向验证恢复旧mtime曾导致RCC缓存残留，更新mtime重编后通过；当时全部过程材料暂留，现按上条新约定分类清理（删除受阻），手工入口已迁至`build/p02a-ui-build/prepared-profile.txt`，P02b–d业务代码未开始。

- **2026-11-30 UI优先规划**：用户要求先尽量复刻Paste主面板外观、苹方族，之后再推进新功能；已分P02a–d，首片12行方案见`docs/superpowers/plans/2026-11-30-paste-ui-first.md`，具体方案已于2026-11-30获用户批准并完成P02a实现/隔离验证。已实际查看官方Paste on Mac紧凑面板图，本机GDI枚举16个相关族、Qt枚举27个相关名并实际匹配PingFang SC；字体QImage探针与原生面板/DPI验收分开，后者仍待验。
- **新旧宿主归因校正**：用户用同一合成profile先启动Quick后启动Widgets，确认Widgets为底部面板；原普通窗口来自Quick，不称Widgets回归。当前Agent未自动重启实例或重跑系统剪贴板；P02桌面剩余项目保留，UI片承接P03/P04部分范围而不自动勾选原整片。

- **2026-11-30 P02实现交接**：共享会话拥有service/model，应用命令按board/name快照解析；Quick不创建隐藏Widgets，QML只见安全显示角色，图片由detached QImage有界缓存提供。初次采集移到共享装载完成后单次prime；第二页捕获、搜索Shift+Enter、重复CTest、磁盘轻图片及两宿主过期清理回归均已闭环，最终默认Quick `9b98e910`、Widgets `66d02803`全绿，详见P02验证文档。
- **P02验收边界与下一步**：两次链接中断留下零头EXE，已分别保留并重新链接；不是产品正文粘贴失败。10项启动/脚本守卫、4样本PrepareOnly复用哈希通过；合成手工profile入口存于`build/p02-work/prepared-profile.txt`。下一步由用户真实对照Quick/Widgets的IME、前台恢复、原格式/纯文本/图片读回及等待取消；本轮不自动启动，P02仍[ ]。过程/CSV全部暂留，Linux/Wayland与发布包未验；交接已超过80行，建议以后另片提纯至patterns，不在本片顺带整理。

- **2026-11-30 P02方案准备**：已锁定首个未完成片P02，只读核对后提出12行实现方案；Qt6Qml/Quick/QuickControls2开发模块尚缺，补齐依赖也在方案批准之后。已批准的是整体C++＋QML路线，当前新片方案尚未展示前不视为获批；本轮只写方案/跟踪，不创建产品或测试脚手架。

- **2026-11-30 12:14当前完成状态**：用户执行联合轮`e1e7837c490b4134b93b45daa4d0e255`，同次握手/采集/拒绝/三恢复及前台交接/十轮精确正文/末尾真实切窗拒绝全部通过；独立只读核验124项系统检查、十轮身份/摘要/decoy、全部诊断0丢弃/0写失败，P01d/P01e已勾选。当前MPaste与receiver测试产物哈希匹配P01e2最终构建，旧`416e8897`summary哈希未变；本轮只记验收并提交文档，不重跑、不改业务，P02未开始。
- **2026-11-30 P01e2实施交接（12:14联合通过前）**：只修测试恢复编排，父面板/receiver target/decoy来源分别处理；reset同轮清空成功不能替代原生前台成功，read专属校验不能复用来校验reset。最终独立构建和默认`e04737485a8b4a6987ba705514955dc8`全部通过，独立审查P1已以共用校验RED→GREEN及定点复核闭环；原`416e8897`失败/所有过程及CSV保留，本轮未启动系统剪贴板联合测试。
- **P01e2当时待验步骤（已由e1e7837c完成）**：桌面准备好后仅一次`./tools/windows/verify.ps1 -BuildDirectory 'build/p01e-reset-build' -SystemClipboard`并配合一次接收窗口点击；仍须同轮完整短/长锁、等待取消、三次前台恢复、原十轮及末尾ForegroundChanged通过，不能把旧Enter反馈或默认suite拼作通过。交接已超过80行，建议后续单独将稳定经验抽到`.agent/patterns.md`并保留MEMORY入口，本片不顺带整理。
- 当前用户约定（2026-11-30，覆盖2026-11-28暂留约定）：每次更新完成后删除该片过程文件及全DONE的临时CSV；必要结果先汇总到正式文档，移除重复截图、临时探针/日志/备份/审查工作包。保留源码、正式文档、可用构建、仍需手工验收的合成profile及运行依赖；不清真实历史、配置或根运行包，不以此默认授权清空全部历史build。
- 当前验收约定（2026-11-28 P01e批准）：用户可在后续按步骤手动启动应用验证，不要求Agent反复启动自动桌面验收；本轮只执行构建和默认隔离回归，准备手工路径并如实保留桌面未验收状态。
- 当前继续范围（2026-11-28手工入口）：用户明确选择先准备P01d/P01e手动入口；入口位于 `tools/windows/manual.ps1`，不直接启动根旧包。用户以后运行时系统剪贴板会替换为合成内容；本轮仅PrepareOnly，不启动真实手工桌面、不以旧系统报告拼接验收。
- 当前手测反馈（2026-11-29）：用户继续后已启动隔离手工应用，并确认Enter可粘贴图片、文本；希望快捷键简化为Win+Shift+V。默认Ctrl+Alt+P与Win+Shift+V原生注册均返回1409，本次仍使用已注册成功的Ctrl+Alt+Shift+M，未更改占用者；新记录覆盖此前“尚未启动手工”的当前状态，历史记录保留。
- 当前快捷键核查（2026-11-29）：用户按Win+Shift+V无可见反应；微软Windows快捷键官方页明确该组合“Cycle through notifications”。备选Win+Alt+V原生探针可注册并已释放，尚未应用；不再要求用户寻找第三方占用软件，现有RegisterHotKey路径不能取得Win+Shift+V。
- 当前实例更新（2026-11-30，覆盖上条候选未应用状态）：用户已批准Win+Alt+V和图标更新，随后明确已退出旧应用并要求更新实例。新构建已复用原隔离profile启动PID46096，保留6条合成历史；配置Meta+Alt+V、interactive/desktopIntegration为true，进程仍运行。窗口未被CUA枚举为可操作目标，未自动注入Win组合键，不将启动或资源检查当作真实快捷键/托盘视觉验收；P01d/P01e仍待联合桌面验收，P02不开始。

## 项目定位与接入基线

- MyPaste 是 `https://github.com/VicissitudeYW/MyPaste`，基于 `https://github.com/SeptemberHX/MPaste` 继续开发；本次接入不包含程序品牌、标识、数据路径或功能改造。
- 工作根目录：`D:\Projects\Cpp\MyPaste`；2026-11-28 从 fork 的 `master` 拉取，基线 `2c85b1ad2d2c4403705fbfbe7abfe0c0724c4c0a`；`origin` 为 fork，`upstream` 为 MPaste。远程更新以实际 Git 状态为准。
- 原目录是解压运行包，无源码或 Git 元数据；本次补入源码与历史，20 个原有运行文件保留，路径仅在本机 `.git/info/exclude` 排除。源码翻译与运行翻译共用 `translations/`，不要整体删除该目录或把运行包加入提交。

## 核心架构约定

1. 启动与编排：`MPaste.cpp` 初始化 Qt、单实例、日志和热键；`widget/MPasteWidget.cpp` 管面板，`widget/ClipboardAppController.h` 编排采集、粘贴、OCR 和板块服务，避免把后台服务塞回窗口。
2. 数据与导出：`data/ClipboardItem.*` 保留原始 MIME；`data/LocalSaver.cpp` 当前写 `.mpaste v7`、兼容读 v4–v6，别名/置顶/来源应用与轻加载元数据必须一致；粘贴经 `utils/ClipboardExportService.cpp`，缩略图不能替代原始内容。
3. 线程与持久化：`utils/ClipboardBoardService.h` 声明线程边界；索引/调度在 `ClipboardBoardService.cpp`，写盘在 `ClipboardBoardServiceIO.cpp`，后台工作在 `ClipboardBoardServiceAsync.cpp`；GUI 更新留在主线程。
4. 隐私与路径：`utils/ClipboardMonitor.cpp` 有敏感格式与忽略应用过滤；`utils/MPasteSettings.cpp` 默认保存到用户目录 `.MPaste`，`MPaste.cpp` 日志默认同目录，可用 `MPASTE_LOG_DIR` 改日志位置；改名不能隐式迁移或重置历史/设置。
5. 平台与构建：`CMakeLists.txt` 是 C++17/Qt 6 构建入口，目标仍叫 MPaste；Windows 平台粘贴与 Linux X11/DBus/Wayland 分支分别核对；发布入口为 `.github/workflows/release.yml`，架构文档 `docs/clipboard-item-architecture.md` 只作参考，行为以源码为准。

## 验证边界

- 构建、检查和诊断命令见根目录 `AGENTS.md`；`CLAUDE.md` 的特定条目先诊断规则继续保留，已有文件没有覆盖或改写。
- 2026-11-28 接入检查时，本机 PATH 未检测到 CMake、Qt 开发工具或 C++ 编译器，常见 Qt 安装目录也未发现；仅有应用运行库不等于具备开发工具链。本次不安装依赖，不启动运行包。
- 唯一已发现的桌面回归入口是 `tests/gnome-wayland/run.py`，要求 Linux/GNOME Shell 51、Qt 开发包与私有 D-Bus/无头合成器；当前 CMake 未注册 CTest，Windows 无现成自动化入口。本次规范变更仅做文档、Git 与原文件保留检查，未验证构建或实际剪贴板行为。

## 切片交接

- 2026-11-28：新增 `AGENTS.md` 与本文件，完成 36 行规则、21 处文件引用和流程检查、Git 差异检查及 20 个原运行文件 SHA-256 核对；作为独立本地提交收尾，未推送远程。
- 接入时发现工作目录原先只有运行包，已补齐 fork 源码及 Git 历史；Qt DLL 不能替代开发工具链，后续业务切片开始前先核对构建环境。接入时无待开发切片；后续需求以 Active Tasks 为准。
- 2026-11-28 P00：用户确认 Windows 优先并委托 Agent 选型；已选择保留 C++ 核心、逐屏引入 Qt Quick，19 片设计与 P01 的 12 行方案见 `docs/superpowers/specs/2026-11-28-paste-windows-design.md`，后续用户已批准设计与 P01。官方证据、源码观察与真实验收已分开。
- 2026-11-28 P00 交接：本机仍未发现开发工具链；当前仅历史/收藏两组、多选 Enter 不粘贴、光标旁最近条目列表不等于 Paste Stack。P01 须在启动前隔离配置/数据/日志/IPC/钩子，fixture 优先；同一系统剪贴板仍会影响日常监听实例，不得自动退出日常应用或用独立 profile 冒充完全隔离。
- 2026-11-28 P01：Qt 6.11.2 / MinGW 13.1 / CMake 3.31.6 已在独立工具目录准备，普通及测试 Debug 构建通过；`verify.ps1 -SystemClipboard` 完成两次 fixture 启动、22 项 QtTest、采集落盘/SendInput 受控窗口读回，20 个根运行文件哈希不变，报告见 `docs/verification/p01-windows-isolation.md`。INI、历史、日志与 IPC 隔离，默认自动 fixture 关闭系统采集/显式导出与全局钩子。
- P01 踩坑与下一片：Qt 内部焦点不保证 Windows 原生前台，fixture 增加 foreground 条件后曾通过，但最终重复系统回归仍有焦点/输入不稳定，列 P01b，不将单次成功视为稳定验收；默认分页长文本尾部搜索已复现失败、磁盘载荷完整，优先按 `docs/superpowers/plans/2026-11-28-p01a-fulltext-search.md` 待批准修复。下载/合成 profile 已清理，`build/profile-contract{,-src}` 删除被自动审批拒绝（`blocked by policy`），保留待处理，不绕过；真实历史/生产配置未作样本，系统剪贴板保留合成文本。
- 2026-11-28 P01a：产品代码仅改板块全文搜索候选/生命周期，保存格式、服务后台读取和敏感过滤不变；独立 Debug 构建、CTest、最终 `p01-run-2b7d66fec010473c946d95b5c27a554a` 两次启动 71/59 项检查及 20 个原运行文件哈希均通过，本片未访问系统剪贴板。过程 CSV/profile/报告暂留，最终统一提供清理文件。
- P01a 踩坑：连续模式可先从已加载文本显示命中，再收到磁盘搜索结果，回归须先排空启动和串行查询结果再测异步切词/清空；仅看列表或信号总数可能误报。单段 >2 MiB MIME、HTML 跨标记语义、大历史调度和跨页置顶仍需 P06/P07/P14 覆盖，不据本片宣称任意载荷全文或性能已验收。
- 2026-11-28 P01b 实现已保存：`WindowsPasteSession` 固定 HWND/PID/TID、最多 1.5 秒/3 次恢复、按键与前台复核，替换/取消不留旧定时器；初始 RED 11 失败后焦点 QtTest 最终 22 项通过，最新默认回归 `p01-run-cd722e65eaba43cb9c2282400c628ed0` 的两项 CTest、71/59 项 fixture 及 20 个原运行文件哈希通过。独立审查无 P0–P2，隐藏窗口用例已更名，不声称独立覆盖 own-PID 分支；所有过程文件暂留。
- **P01b 卡点交接（已三轮停止）**：系统轮 `93f462f95b214a26be5a0b7aa25dd1eb`、`b0ea08bc165b4cc09887ed79dca0ba6f`、`412044c1595f42b0ad680760cd128eb8` 均合成采集落盘成功，但首轮 receiver 等待原生 foreground 30 秒失败，发送/读回 0/10。无效路径：自动 show/activate/SetForeground；CUA 点击合成 target 报 `foreground window did not report a process id`；用户确认桌面可操作后重跑仍同样失败（无点击成功证据）。不能归因锁屏，不能放宽前台断言伪装通过；详见 `docs/verification/p01b-windows-paste-focus.md`、`build/p01b-work/`。建议新会话先诊断测试进程与输入桌面/foreground 权限，取得可复现的受控前台后再验收 10 轮及 decoy 拒绝，不从头重写；P01b 未勾选，不开始 P02。当前系统剪贴板保留合成内容，未自动退出日常应用，未改真实历史/配置。
- **P01b 用户复测与测试时序（随后更新）**：用户从前台 PowerShell 运行 `p01-run-b59c67e4effe4255af266f3403768ef6`，采集、10 轮正文及每轮 decoy 空内容全部通过，末尾 `decoy-native-foreground` 失败。测试跨线程 `SetForegroundWindow` 后立即断言，现用有界 `SendMessageTimeoutW(WM_NULL, SMTO_BLOCK|SMTO_ABORTIFHUNG)` 等接收线程处理激活，再核对实际前台；不分发父粘贴定时器，不改产品会话。读回证据提前独立记录，脚本失败也汇总轮数/失败项。新构建及默认轮 `eaeb33d258b0498491285dde38b1e7ea` 的 2 项 CTest、71/59 检查和原 20 文件核对通过；失败报告读取重放通过，**修正后的真实前台变化检查尚未运行**，请用户前台复测。Context7 请求网络失败、搜索遇验证页，改查微软官方 API 与异步激活说明，详情见验证文档；过程文件保留。
- **P01b 再次失败与停止（最新）**：用户报告 `p01-run-41632addbbd84066815bc6027b2b9e25`，采集落盘通过，但 18:05:42–18:06:12 等待首轮接收窗口前台超时，0/10；该处返回在 `pasteToTarget` 之前，不能判为发送后的正文失败，也不能评价 `5c72439` 的末尾修正。当前只读探针为 session 1、线程/输入桌面均 Default、前台为宿主应用，未发现锁屏依据；不能反推失败时的准确前台/拒绝原因。原报告缺首轮激活返回值与前台身份，现停止重跑/改码，调查及 12 行新会话接管建议见验证文档末尾。下次先补握手诊断与接收窗口内显式开始入口，再在已确认的原生前台上验收；保留全部过程文件，P01b 不勾选、P02 不开始。
- **P01b 显式握手接管（最新）**：本轮仅改测试设施/文档，原生诊断确认 receiver 线程 active/focus 可指向目标而全局前台属于其他 PID；按钮鼠标释放、目标 HWND/PID/TID、nonce、正文焦点和具体父 PID 授权经双端复核后才开始，120秒未点击不发送，脚本实时提示/逐事件写盘。人工握手两次通过，`8475487b` 第三轮正文失败仍原因未定；补按键/长度摘要后 `8ccf373c` 10/10，但末尾 decoy 前提失败，不能合并成整体通过；CUA点击geometry不可用且截图不符后已停自动输入。
- 本轮末尾切换改为父定向授权 receiver，`SMTO_BLOCK|SMTO_ABORTIFHUNG` 原生专用消息让 receiver 同队列同步激活 decoy，仍双端确认实际前台再测 `ForegroundChanged` 和两正文空；Debug、最终默认 `3703a1d2` 三项CTest/71+59/20文件哈希及独立审查通过，干净exe目录握手协议5/0。最后系统 `45936ca9` 无点击超时，未验证此末尾修正；不再追加本轮系统重试。过程/新旧CSV全保留，详细证据与下次当前握手入口见验证文档，P01b保持未完成。
- **P01b 当前桌面验证与失败调查（19:05 最新）**：用户准备好后启动 `7e462f92777f4ba09686efdedd0fa779`，全部桌面契约通过，decoy actual=expected=5377476，真实控制器ForegroundChanged且两正文空；用户不需要再重复验证本轮。旧跨队列时序不可靠已获得当前同步版本成功证据，但旧8475487b正文异常缺按键/摘要/owner现场，无法追溯具体原因；本轮每轮完整Ctrl/V事件和精确正文通过，不猜锁屏/输入法/剪贴板争用，也不改业务。Qt6.11.2官方源码使用OLE有限重试，旧日志无相关警告，不能据此认定或排除所有数据读取故障；详见 `build/p01b-work/failure-investigation/findings.md`。保留旧异常而不整体勾选P01b；后续仅在复现或获得新证据时定点调查，不盲目要求用户连跑。
- **用户调整优先级与切片（最新）**：按用户要求将未定位正文异常拆成P01c诊断定因、P01d证据驱动修复，均高于P02；P01b按已经通过的焦点契约收尾，历史失败明确迁移而非消失。本轮仅登记切片、编写P01c方案和维护文档；P01c方案待批准，未改业务/测试实现，过程文件继续保留。
- **P01c诊断完成（最新）**：用户批准后仅扩展测试设施；协议旧receiver RED5/2→12/0，身份/连接/正文/观察/容量变异均被回归发现；独立审查1P2缺decoy误报空已RED→GREEN修正，最终 `e4ebcd58` 三CTest、receiver13/0、71+59fixture和20哈希通过。过程在 `build/p01c-work/`，全部保留。
- **P01c当前系统复现与移交**：用户实际点击 `e5a56d40` 握手，1/10后第2轮精确正文失败；日志明确 `OleSetClipboard 0x800401d0`，产品却报wrote/true且Sent；receiver完整Ctrl/V和MIME消费、原生前台在target、decoy空、IPC身份匹配，实际81字符≠预期76。owner仍parent/sequence674不变不能指认占用者；旧8475487b不反推同因。两端日志0丢弃/写失败，未继续系统重跑；当前已知机制移P01d修复，P02不开始，方案待批准。
- **P01d实施与独立审查**：用户批准后仅修Windows发布结果/失败收尾；发布拒绝3项RED→GREEN。审查发现P2双击失败仍无条件重排/持久化时间，真实UI路由RED `e8918302` 后将移动放到发布成功分支并复制条目/名称；最终Debug及默认 `eccb6219` 三CTest/86+74fixture/20根运行文件哈希通过。P3延迟重连检查可能由首个成功timer满足，仅登记于验证文档；未修改业务timer。全部过程/CSV保留在 `build/p01d-work/` 和报告目录。
- **P01d桌面证据与下一步**：系统 `17fc51ad` 第3轮自然发布失败，正确false/清guard/重连且未再Sent，整体2/10失败。将受控拒绝前移到首轮prepare后，再经用户点击执行 `eac93ca1`：真实OpenClipboard锁下false、fingerprint空、sessionStarts0、target/decoy空、锁释放全部通过；随后第2轮自然失败被正确阻止，整体1/10失败，不勾选。两次发布前后openWindow采样同为HWND591582/PID9148，当前映射svchost/cbdhsvc_84a2f（剪贴板用户服务，进程早于两轮启动）；是本轮占用线索，未证明连续覆盖OLE调用、未反推旧失败。未停服务/改OS/自动重试/放宽断言，测试进程已退出。后续先围绕占用阶段与产品忙碌反馈制定具体方案，不直接重复十轮；原十轮+ForegroundChanged仍需完整当前版本验收，P02暂停。
- **P01d占用调查（20:28后）**：Windows OpenClipboard独占机制已核对；同PID9148的cbdhsvc占用为两轮最强线索，本机历史启用，当前100次被动采样均未见openWindow，不据此否认瞬时占用。另确认Qt6.11.2 MinGW `isSessionLocked` 比较flags1，与微软LOCK0/UNLOCK1相反；WTS实测Level1/Flags1实际未锁定，工具链qwindows.dll（SHA256 dadb8696…）导入/反汇编证实同一比较和busy后提前退出分支，足以立P01e兼容/恢复片，尚不证明旧运行每次调用分支或旧847同因。所有证据在 `build/p01d-work/occupancy-investigation/`，本轮未改业务/SDK/OS、未重跑桌面，P01d仍[ ]；后续先方案审批，不盲跑或停系统服务。
- **P01e方案（待批准）**：已比较自编译修正Qt与应用侧异步恢复，推荐后者；当前bool API不能直接后台重试，须同步迁移Windows UI完成回调、固定目标和取消生命周期。公开Qt无HRESULT，故恢复条件表述为未确认发布，不能假定所有失败都是占用；计划保留单次拒绝回归并新增短租约恢复/长期拒绝/焦点取消。600ms为调度预算而非原生API硬超时；本轮仅提交方案与记忆，全部过程/CSV保留，实施需用户批准。
- **P01e批准后实施（最新）**：恢复与全部既有粘贴入口已迁移；短暂失败RED `9c3bd223`→GREEN，独立审查仅复制目标误拦/异步测试盲点RED `bf3cb99d`→最终GREEN `a4bf6c2c`（三CTest、115/103、20哈希）。OCR临时窗口成功close、monitor代次、稳定MIME及发布前固定目标均保留；系统新增短/长锁及等待切窗，原十轮不放宽，本轮按用户安排不运行桌面，P01d/P01e不勾选。
- **P01e踩坑与交接**：QPixmap可将不透明ARGB32变RGB32，图片断言比较统一格式后的完整像素；一次第二fixture遇928ms事件循环间隔，产品按600ms预算正确提前失败，精确4次契约移到UI创建前后通过，延迟具体来源未定位。全部失败/探针/CSV/审查记录在 `build/p01e-work/` 与 `.superpowers/sdd/2026-11-28-p01e-publication-recovery/` 保留；之后先准备用户手工运行方式（test profile默认无热键/窗口追踪），不直接启动根旧包或把旧系统报告拼接为通过。
- **P01e手工入口准备**：新增Windows测试专用interactive许可，自动profile仍禁热键/追踪/托盘；纯准备只种4条合成历史和Ctrl+Alt+P设置，实际用户启动才先确认合成种子发布再建monitor。PrepareOnly RED `cedd0af4` 发现主题提前创建INI，已调整到主题初始化前，GREEN `1fe0aca6`；最终默认 `65372e57` 三CTest/115+103fixture、非法参数/无测试宏拒绝/重复准备不覆盖和20哈希通过。独立审查修正同profile准备误唤起，app-less IPC/离屏回归RED→GREEN；完整手工步骤、退出及结果记录在P01e验证文档，全部过程保留于 `build/p01e-manual-work/` 等；真实桌面仍未验收，P01d/P01e保持[ ]。
- **2026-11-29手工验收进展**：`p01-manual-aa4ab8aa589c495e8e3d96c42e4ba4d3`首次启动因Ctrl+Alt+P注册失败退出3，原生探针确认为1409；仅改本轮独立INI至Ctrl+Alt+Shift+M后进程67692启动，日志interactive/desktopIntegration为true。用户明确反馈Enter可以粘贴文本和图片，按用户观察记部分通过；未确认双击/复制、短长锁或等待取消，不整体勾选。用户要求Win+Shift+V，但探针同为1409，占用方未定；证据/原失败/配置备份和用户原话在该run目录保留，业务代码未修改。
- **2026-11-30 P01f/P01g交接**：接续既有未提交实现，补齐资源README与文件头；新鲜默认 `01c673ec9c4f485b8734e311aa8e31dd`、同源渲染/PE逐帧核对及独立审查通过。按用户授权复用原手工profile启动更新实例，凭据见 `build/p01fg-shortcut-icon/takeover-launch.json`；启动去重仅更新旧种子时间戳（内存还原后整文件哈希匹配），另5文件哈希不变，无需改码。旧报告/CSV/旧exe全保留，未重跑系统十轮、未改根运行包，真实快捷键和图标显示仍需用户观察。
- **2026-11-30 P01e1交接**：只读审计发现恢复restorePanel错误重放prepare(1)，现用受限同轮reset修复，原十轮和握手断言不放宽；审查发现!done可能只是Cancelled回调尚排队，真实控制器RED后补只送达当前完成context的MetaCall再判等待。当前验证独立目录 `build/p01e-reset-build`，默认 `9523a56972af4f708af2b27bf9c1091a` 全绿；原build手工实例仍运行，系统入口守卫会拒绝它，未自动退出或重跑系统十轮。后续使用 `./tools/windows/verify.ps1 -BuildDirectory 'build/p01e-reset-build' -SystemClipboard`，须用户先结束冲突实例并准备一次点击握手；过程全保留，P01d/e不勾选、P02不开始。
