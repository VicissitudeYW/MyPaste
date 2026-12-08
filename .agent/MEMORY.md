# Active Tasks

> 长期架构与稳定踩坑见 `.agent/patterns.md`。状态更新于 2026-12-09。中文功能对应与样式优先顺序见 `docs/superpowers/plans/2026-12-06-paste-remaining-slices.md`。用户要求当前P03m尽快收尾并决定后续重构；本轮结束切片推进，重构范围另定。

## 当前工作区与交接
- [x] P03l｜按一比一复刻标准固定官方参考基线，收敛普通浅色面板与类型卡片的布局、字阶及素材呈现。
  - 已按批准13行方案收敛普通浅色独立间距、56卡头、15正文/链接字阶及同来源参考色；固定同内容合成夹具与统一尺度对照，原交互及完整Fit保留。正常Quick Debug exit0，八方法含初始化清理10/0/0、3678ms内/5895ms外、QWARN0但stderr另有字体目录WARN，所属进程自行退出。
  - 两组独立Verifier及干净Skeptic均规格/质量PASS，确认新增、夸大及未关闭0项。before-v2完整源未冻结、非目标截图局部差异及普通浅色残差如实保留，见 `docs/verification/p03l-light-reference-alignment.md`；完整一比一仍待P03o/P03m/P03n，update_plan不可用，根CSV按全DONE移除。L1 `dbb2d58`（回填amend前实现提交）。
- [x] P03o｜普通浅色剩余逐像素精修：横向留白/选中描边内外、字体字宽/段落和Books换行、Notes底部渐隐；P03l只完成已批准的tokens与字阶收敛。
  - R2将普通浅色无标题、无就绪媒体正文top inset 14→11 DIP；同尺度 Notes 首行墨迹top 74.2902→71.2784，参考71.5142，残差+2.7760→−0.2357，七个行簇上移3源像素。首行宽残差+1.6258、首行高+1.6177、Safari left+0.4471、footer+1.2559、段间glyph-top+2.1664等其余差异保留，后续换行仍不同。
  - R2 source 29/0/0；正常构建exit0、202217ms、二进制SHA `CCABEF01…`；宿主10/0/0（Qt内5376ms/外8489ms），QWARN1且stderr另有字体WARN，登记进程均退出。两组独立Verifier与R2干净Skeptic均规格/质量PASS，新增及未关闭实质问题0；报告见`docs/verification/p03o-light-card-polish.md`，证据见`build/p03o/comparison/results-r2/`及`build/p03o/reviews/`。
  - 用户于2026-12-07认可P03l后要求继续推进；本片只改普通浅色tokens/card和受控测试/说明，外扩选中描边归P03p。官方宣传图、Segoe候选、合成素材、原生材质/DPI边界均已诚实保留。L1 `9bfa33f`。
- [x] P03p｜普通浅色选中外描边与裁剪所有权精修，保护ListView视口边界、滚动及键盘焦点，保留P03o既有内描边。
  - `cardSurface` 内容裁切、普通浅色 current/multi 2 DIP 外描边及外层 viewport 最终裁切已实现。续查第三轮正常 Quick Debug exit0、243207ms，源6/0/0、29/0/0、22/0/0；新增宿主3/0/0、行为相邻8/0/0、视觉相邻9/0/0，首尾900×380且完整outer=visibleOuter，登记宿主与观察子进程均自然退出、四项保护摘要保持。
  - 最小编译探针证实沙箱管道拒绝，获准执行路径三轮构建均通过，但不能认定PATH是所有旧阻塞唯一根因。夹具按实际origin/端点、祖先polish和稳定selection lead修正，原完整可见阈值未放宽；133条同类生命周期QWARN与字体WARN分别保留，未逐条证明存量。两组独立Verifier及干净Skeptic均规格/质量PASS，确认新增、夸大及未关闭0项；原始失败、精确命令与原生/DPI/官方逐像素边界见`docs/verification/p03p-light-selection-outline.md`，update_plan不可用，根CSV按全DONE移除。L1 `4861897`（回填amend前实现提交）。
- [x] P03m｜沿同一参考基线收敛 Compact 与深色主题的布局、字阶和状态视觉。
  - 已按批准13行方案完成普通深色共享几何及15/19文字、Compact保留几何并采用16/20文字，独立模式门控保留筛选压缩回退、P03p外描边、高对比及完整Fit。最终正常Quick Debug r5自然exit0、252768ms，源码副本696/696与六保护保持，组件37/0、6/0、22/0、宿主视觉11/0和输入9/0通过，登记进程退出；四图实际查看，同前序普通浅色0变化像素。
  - 两组独立Verifier及干净Skeptic均规格/质量PASS，新增及未关闭实质问题0项；首审唯一短图片标题P2已红34/3→绿37/0修复，R1 FAIL保留。两处旧夹具前提已修且阈值保持；r2观察器中断和r3增量exit0仍留坏PE的失败完整保留，r4恢复及r5最终PE/真实链接已核对。字体/生命周期告警、官方深色参考不足与原生/DPI边界见`docs/verification/p03m-compact-dark-style.md`。update_plan不可用，根CSV按全DONE移除。P03n继续暂停，P04aa/P14n为未完成交接项。L1 `2e1531f`（回填amend前实现提交）。
- [ ] P03n｜核对并收敛 Windows 原生材质及实际 DPI 下的视觉差异，原生桌面测试继续遵守既有暂停约束。
- [ ] P04aa｜依据可用官方参考继续收敛预览、编辑、菜单与设置的整屏样式。
- [x] P03j｜按官方参考收敛主面板与类型卡片整体样式。
  - 普通双行彩色卡头、Compact同行、居中导航、面板比例、链接/文件/图片布局已收敛。三轮正常Quick Debug均exit0，最终六方法8/0/0、QtTest内3734ms/runner外5883ms、QWARN0，四张最终浅深/Compact图已查看，所属进程退出。
  - 两组独立Verifier及干净Skeptic均规格/质量PASS，四项P2已合批修复、未关闭0，长图边缘措辞已收窄。宣传图相对拟合、来源素材和原生/DPI边界见docs/verification/p03j-paste-panel-and-cards.md。L1 `6ee074f`。
- [x] P04z｜预览、编辑、菜单与设置的整屏视觉对照。
  - 独立编辑气泡与大预览按工作区定位，选区格式、方向键/Tab与焦点恢复、菜单表面和设置侧栏字阶已收敛。最终源Editor10/0/0、66ms，P03k r3正常构建exit0且P04z三方法通过，设置与九相邻沿既有r4通过记录。
  - 两组独立Verifier及干净Skeptic均规格/质量PASS，确认新增和未关闭0项。r3总11/1的卡片夹具、保存重试几何观察、历史失败与原生/DPI边界见docs/verification/p04z-floating-surfaces-and-settings.md。L1 `889ecfc`。
- [x] P03k｜承接用户反馈，集中重做卡片整体视觉。
  - 普通约256方形、Compact约196方形，面板留白、来源图标、链接标题/域名、文件自适应、完整Fit图片与富文本缩略图及缓存全文计数已进入正常Quick。四轮正常构建均exit0，最终类型3/0/0、783ms，四张浅深/Compact图已查看；元数据及九相邻通过沿r3记录。
  - 两组独立Verifier与干净Skeptic均规格/质量PASS，角色编号冲突P2已修、未关闭0。r2/r3失败、1720夹具调整、UTF16与合成素材、日常Release/原生DPI边界见docs/verification/p03k-card-layout-and-scale.md。L1 `29cf1f0`。
- [ ] P14n｜整体显隐、选择、滚动动效的视觉收敛，承接P03j/P04z/P03k后继续。

- [x] P15t｜普通Windows打包与Actions接入Qt伴随源码交付。
  - 普通入口默认收集或显式复用已完成Qt材料，三固定模块、七配置/三SBOM与同kit及包内副本关联，Actions核对并上传七工件。唯一正常Release exit0、248391ms，helper7/0共48断言，三ZIP逐文件与原样工作流尾段通过。
  - 1035冻结保持至核对结束，484观察身份及五登记宿主退出，三份独立审查均规格/质量PASS、确认新增/夸大/未关闭0项。当前交付根build/p15t-release-20261207-r1，首冻结/首verifier修正、dirty/版本/诊断、默认联网及许可partial等边界见docs/verification/p15t-ordinary-qt-source-delivery.md。

- [x] P15s｜包含最近四项界面与颜色修正的统一Windows Release。
  - 唯一正常隐藏打包exit0、209234ms，305便携文件、680项目源加清单、137材料/164载荷、Qt四副本及七配置/三SBOM逐项一致，三ZIP由交付索引关联。1056冻结项保持至文件核对结束，479观察身份及三个登记宿主退出，本片应用/安装/测试0次。
  - 两组独立Verifier与干净Skeptic均规格/质量PASS，确认新增、夸大及未关闭问题0项。当前交付根build/p15s-release-20261207-r1，来源dirty、0.8.9/空PE版本、诊断、许可partial和P04v首轮完整契约副本缺失见docs/verification/p15s-current-ui-release.md。有限剩余表见build/p15s/remaining-scope.md，未确认新的独立源码缺口。
- [x] P07k｜看板颜色重复激活保持单选。
  - 同父色块增加autoExclusive，首色及第二色重复Space/鼠标、唯一checked、实际中心点/焦点内圈及重开恢复共3/0/0、310ms。一次正常Quick Debug exit0、184058.8861ms，270输入与五保护保持，四登记身份退出。
  - 两组独立Verifier与干净Skeptic均规格/质量PASS，新增业务缺陷0项。宿主尺寸口径1项已更正关闭，完整首轮源、单主题新建取消与编辑保存源码范围见docs/verification/p07k-board-color-exclusive-selection.md；随后P15s统一交付。
- [x] P04y｜看板弹窗已选颜色键盘焦点。
  - 局部4 DIP内缩与1 DIP内圈沿既有选中点色，真实首色四阶段像素、Tab/Backtab及既有取消/Esc共3/0/0、421ms。一次正常Quick Debug exit0、178839.1431ms，270输入与五保护保持、四登记身份退出。
  - 两组独立Verifier及干净Skeptic均规格/质量PASS，新增/夸大/未关闭0项。Space后单选显示为已登记的既有逻辑候选，首轮完整源、单主题与原生/旧Release边界见docs/verification/p04y-board-color-keyboard-focus.md。
- [x] P04w｜正文编辑器 Tab 焦点导航。
  - 正文KeyNavigation.BeforeItem沿用取消/保存目标，三入口正反Tab保持草稿与Return/Ctrl+Enter单次派发。真实源一次8/0/0、30ms，正常Quick Debug exit0、140088ms，269输入/五保护保持、三登记身份退出。
  - 两组独立Verifier及干净Skeptic均规格/质量PASS，确认新增及未关闭0项。一处conhost计数已复核修正，完整首轮源保留；组件/宿主记录器、滚动文档及原生边界见docs/verification/p04w-item-editor-tab.md。
- [x] P04x｜Widgets详情来源标题字面显示。
  - 构造显式PlainText，正常showItem覆盖空来源与标记/实体来源，原文/可见/参考布局及相邻P04k共4/0/0、137ms。一轮正常Quick Debug exit0、192024.5077ms，270输入与五保护保持，三登记身份退出。
  - 两组独立Verifier与干净Skeptic均规格/质量PASS，新增/夸大/未关闭0项。字体告警流名已更正并复核，完整首轮源、单主题/原生及旧Release边界见docs/verification/p04x-details-literal-source-title.md。
- [x] P04v｜设置快捷键字段完整显示。
  - 解除100 DIP上限，按内部实际NativeText、字体及留白测宽，外层阻塞恢复和样式/焦点变化排队刷新。两轮Quick Debug均exit0，最终同filter4/0/0、384ms，浅深默认/长组合/恢复及13→20px均完整，269输入/五保护保持、四登记身份退出。
  - 两组独立Verifier与干净Skeptic均规格/质量PASS，业务及当前证据夸大0项，B的一项首轮源码留存P2已关闭。首轮3/1、字体覆盖不足、首轮完整契约副本缺失及原生/旧Release边界见 `docs/verification/p04v-settings-shortcut-text.md`。
- [x] P15r｜含P04u/P04v的最新Windows Release及三包关联交付。
  - 唯一正常隐藏打包exit0、214094ms，305便携文件、674项目源加清单、137材料/164载荷、Qt四副本及七配置/三SBOM逐项一致。1048冻结项在构建及核对完成时保持，489观察身份和三个登记宿主均退出，应用/安装/测试0次。
  - 两组独立Verifier与干净Skeptic均规格/质量PASS，确认新增、夸大及未关闭问题0项。来源dirty、0.8.9/空PE版本、编译与部署诊断、材料partial及P04v首轮完整契约副本缺失见 `docs/verification/p15r-current-settings-release.md`，当前交付根为 `build/p15r-release-20261207-r1/`。
- [x] P15q｜两个实际 Release 构建间的合成别名写入与重开读回。
  - 唯一普通入口 A1→B→A2 客户端 exit0、5359ms，三次官方SDK会话、两次别名写入及五次1868字节全文逐字读回通过。36输入、五保护与八准备器冻结保持，八登记PID退出，产品构建及Debug契约0次。
  - 两组独立Verifier与干净Skeptic均规格/质量PASS，确认新增及未关闭0项。同名义版本0.8.9、宿主受控exit1、三条字体WARN与正常退出/不同语义版本边界见 `docs/verification/p15q-cross-build-alias-persistence.md`。
- [x] P04u｜完整设置窗口短工作区适配与滚动可达。
  - 固定标题栏与单个透明滚动区，按内容自然尺寸及工作区夹限窗口，正反Tab揭示低位控件。两轮Quick Debug均exit0，最终short3/0/0、large4/0/0，横向maximum均0，大屏纵向0，269输入与五保护保持，最终15登记身份退出。
  - 首轮固定784宽横裁已按截图修正并补契约，两组独立Verifier与干净Skeptic均规格/质量PASS，确认新增及未关闭0项。侧栏整页滚动、动态屏幕/原生及旧Release边界见 `docs/verification/p04u-settings-work-area.md`。

- [x] P16c｜正式包普通入口的持久授权与 SDK 读取联验。
  - 复用 P15o Release，普通 Quick 入口与官方 SDK 单会话 exit0，内2813ms/外3125ms，自动发现、中文检索、1868字节Unicode全文及Stared越权拒绝通过。产品构建/Debug契约0次，22冻结文件及合成条目保持。
  - bridge由SDK正常exit0，普通宿主受控exit1，四登记PID均退出。字体目录1条WARN、包内路径与模块观察、正常退出及P15边界见 `docs/verification/p16c-packaged-ordinary-sdk.md`。两组独立Verifier与干净Skeptic均规格/质量PASS，确认及未关闭问题0项。

- [ ] P15p｜实际 GitHub Actions 构建与产物联验，工作流登记阻塞。
  1. 有限样式审视沿现有收敛结论，本片承接 P15 已登记的实际 Actions 余项及用户持续授权。
  2. 初始只读核查确认凭据可用、Actions启用、默认分支已有手动工作流文件；随后已推送固定开发提交，结果见下方交接。
  3. 两子智能体并行，A仅编写build/p15p内的API helper，B只读核对待推送提交及当前工作流，root独占状态/文档与远程写动作。
  4. 固定03ff112来源与五保护、P15o交付摘要，检查待推送路径及工作流调用现有脚本、手动触发和发布条件。
  5. 仅以非强制方式推送codex/p01-windows-isolation至origin同名分支，记录目标SHA和远程读回。
  6. 使用禁交互的既有凭据按release.yml及该分支发起一次workflow_dispatch，记录HTTP状态和run身份。
  7. 在当前任务跟踪真实run及Windows/Ubuntu job，按实际失败诊断修复可恢复问题，保留原始失败与重跑记录。
  8. 成功后下载本轮工作流产物到build/p15p，核对来源SHA、三文件摘要、源码/绑定及实际包内材料，执行计数按实记录。
  9. 本片不依赖本地应用启动；真实检查后由独立Verifier与干净Skeptic核对CI身份、产物与证据限定。
  10. 精确更新正式报告、MEMORY及总表并提交回填，update_plan不可用，根CSV五步保持恰好一项IN_PROGRESS。

- P15p 已非强制推送 `03ff112455f2b6cc2405812707961c039ec7b724` 至 origin 同名开发分支并读回一致。dispatch 404、单工作流 enable 404、仓库 enabled=true 重设 204 后工作流仍为 0、文件名查询 404、运行 0。三种有限恢复已到上限，本会话停止进一步恢复试探。
- 默认 master 已有合法路径及 workflow_dispatch 文件，两个固定工作流人工检查未确认源码缺陷。隐藏 Actions 页未登录且已关闭，owner 首次启用门禁尚未确认。下一步检查 owner 已登录页面提示，登记恢复后再派发与核对 CI 产物，见 `docs/verification/p15p-github-actions-registration.md`。
- P15p 根 CSV 保留第二步 IN_PROGRESS。现有 P15o 交付及五保护共 16 文件保持，应用/安装/测试执行 0 次。实际 Actions run、Windows/Ubuntu job 与下载产物继续待验。 两独立 Verifier 与干净 Skeptic 均规格/质量 PASS、确认及未关闭问题 0 项，结论限于阻塞交接。

- 当前实施根为 `D:/Projects/Cpp/MyPaste`，分支 `codex/p01-windows-isolation`。C 盘 P05g 隔离树保留其既有状态，当前交付与后续实施以 D 盘主工作区为准。
- [x] P15o｜当前代码 Windows Release 及三包关联交付。唯一正常入口 exit0、186297ms，305便携文件、668源文件加清单、137材料/164载荷及Qt四副本逐项一致，两独立Verifier与干净Skeptic均规格/质量PASS，确认新增缺陷及未关闭问题0项，B的1项P2证据限定提示已关闭。
  - 隐藏构建51736与文件核对24752已退出，319冻结项保持。P17d修正与P15n配置已进入新Release，来源dirty、同版本号/空PE版本、诊断及partial边界见 `docs/verification/p15o-final-windows-delivery.md`，应用/安装/测试执行0次。

- [x] P15n｜Qt完整模块源码及供应商构建配置交付。三官方完整归档、七配置与三SBOM形成独立91,901,540字节伴随源码ZIP，唯一正常入口exit0、47714ms。108原件/14文件/15ZIP项核对通过，三材料场景3/0，137材料/164既有载荷。两独立Verifier及干净Skeptic均规格/质量PASS，确认及未关闭问题0项。
  - 隐藏宿主38888/80792已退出，13/152输入、五保护与旧298文件/五外部工件摘要保持。QtDeclarative tree-tag、样本范围、旧Release及相同二进制重建边界见 `docs/verification/p15n-qt-source-and-config.md`，本片应用及完整构建0次。
- [x] P17d｜真实模型相关推荐与结果导航。前两轮中文误选记录保留，第三轮仅补逐候选资格及独立主题示例，固定中英文各一例唯一相关、稳定ID导航与来源读取排队取消通过。一次最终Quick Debug exit0、4/0/0、10454ms，两组独立Verifier与干净Skeptic均规格/质量PASS，确认及未关闭问题0项。
  - 60个三轮登记进程身份已退出，七冻结/五保护与旧79证据保持。两个固定样本、额外提示预算及Debug/Release边界见 `docs/verification/p17d-real-related-navigation.md`；P02/P17c三轮暂停维持。
- [x] P15m｜最新Release交付与真实包安装切换。一次完整Release打包exit0、204692ms，298便携文件、664项目源文件加清单、130材料/164载荷逐项绑定。真实A→B→A第二轮72/0，七登记PID退出，两独立Verifier与干净Skeptic均规格/质量PASS，证据限定提示1项已处理、未关闭0项。首轮runner误报、修前源码未留副本、dirty、同版本号/空PE版本及应用执行0次等边界见 docs/verification/p15m-current-release-install.md。

- [x] P04t｜颜色编辑器短窗口焦点揭示。无效HEX后Alpha底部20DIP被裁，现按实际内容坐标在聚焦及视口/内容高度变化后局部滚动。最终真实源九检查点3/0/0、376ms，一次Quick Debug exit0、135115ms，颜色相邻3/0/0、518ms。322构建输入和五保护摘要保持，登记宿主及观测子进程退出，两组Verifier与干净Skeptic均规格/质量PASS、确认新增及未关闭问题0项。首次Backtab编码、夹具6→9差异及原生边界见 `docs/verification/p04t-color-editor-focus.md`。
- [x] P16b｜官方 Python MCP SDK 第三方联验。一次Quick Debug exit0，官方mcp/mcp-types 2.3.0通过自动发现2026-07-28、真实bridge、中文尾部搜索、1868字节Unicode全文及未授权看板-32001拒绝。322构建输入与五保护摘要保持，两组Verifier及干净Skeptic均规格/质量PASS、确认及未关闭问题0项。客户端/bridge/所属宿主均退出，宿主受控exit1、固定私有进程观测及其他边界见 `docs/verification/p16b-official-python-sdk.md`。

- [x] P15l｜四项新增版权承载原件。固定官方提交补入HarfBuzz两项、qimagescale.cpp及YarrErrorCode.cpp，来源表、原字节属性和双白名单已同步。一次材料核验15/0、exit0、165227ms，实际130材料/164旧载荷，119输入及五保护摘要保持，三独立审查均规格/质量PASS、确认及未关闭问题0项。应用和构建0次，旧载荷、历史PID与partial边界见 `docs/verification/p15l-copyright-originals.md`。
- [x] P04s｜图片卡叠层标题与扩大缩略图。图片就绪后使用8 DIP内边距及缓存图比例自然高度，固定顶部类型/时间/来源图标叠层配对对比底色，别名/来源可达并移除图片卡分隔线。保留完整Fit、短卡四边滚动、选择与拖动入口。两轮Quick Debug exit0，最终五方法7/0/0、11663ms，两宿主及观测子进程退出，322构建输入与五保护摘要保持。首轮高对比夹具几何修正及原生边界见 `docs/verification/p04s-photo-card-composition.md`。两组Verifier与干净Skeptic均规格/质量PASS，确认新增及未关闭问题0项。
- [x] P11g｜中文及中英混合图片 OCR。修复非空白长度同分时误选日语候选，优先 Windows 用户识别语言。Quick Debug exit0，最终三行5/0/0、1734ms，倾斜prepare相邻3/0/0、1799ms，两宿主及观测子进程退出。两组Verifier与干净Skeptic最终PASS，证据位置P2已关闭，未关闭0项，三清晰样本与原生边界见 `docs/verification/p11g-chinese-local-ocr.md`。
- [x] P15k｜Windows 便携包对应的项目源码快照。固定工作树实际字节后构建 Release，完整入口一次 exit0、398842ms，便携294文件与源码651+根清单逐项摘要一致。合成11/0/0共120断言，两组独立Verifier与干净Skeptic均规格/质量PASS、确认缺陷及证据夸大0项，应用执行0次。dirty、警告、CI及完整依赖许可边界见 `docs/verification/p15k-project-source-snapshot.md`。
- [x] P04r｜Widgets 预览正文键盘滚动。Quick Debug exit0，浅深纯/富文本及头部/关闭相邻共22 PASS / 0 FAIL / 0 SKIP、12948ms，PID41332已退出，五保护摘要一致。两组独立Verifier与干净Skeptic均PASS、确认缺陷0项，短正文与原生边界见 `docs/verification/p04r-preview-body-keyboard-scroll.md`。
- [x] P14m｜Widgets 大预览关闭生命周期。Quick Debug exit0，新增关闭/重开及P04k/n/o相邻宿主共25/0/0、12869ms，P04p真实源组件10/0/0、392ms。两登记PID退出，五保护摘要一致，两组独立Verifier与干净Skeptic均规格/质量PASS、确认缺陷0项。零延时适配、显式hide与原生边界见 `docs/verification/p14m-preview-close-lifecycle.md`。

- [x] P04q｜链接正文长令牌完整纯文本换行。最终真实源14/0/0、P04p相邻10/0/0，完整Quick Debug exit0，宿主相邻15/0/0，十个登记PID退出，643保护摘要一致。两组独立Verifier与干净Skeptic均规格/质量PASS、确认缺陷0项，原始失败、OOM、不同夹具及原生边界见 `docs/verification/p04q-link-long-token.md`。

- [x] P03i｜长看板名下展开搜索保留正文宽度。最终真实源三档逻辑缩放各38/0/0、相邻P03h为28/0/0，完整Quick Debug exit0，宿主9/0/0，34个登记PID退出，两组独立Verifier与干净Skeptic均规格/质量PASS、确认缺陷0项。半宽导航和18 DIP正文保底、DPR采样修正、首轮OOM及原生验收边界见 `docs/verification/p03i-long-board-search-width.md`。

- [x] P14l｜纯展示更新避免重建全量选择快照。C++ 仅放行明确非空的四角色展示白名单，源精确 PreviewStateRole 才映射，ItemRole/元数据/结构保守修剪。三轮 Quick Debug 均 exit0，最终50行连初始化清理52/0/0且QWARN0，相邻23/0/0含70条旧夹具警告，七所属PID退出，三份独立审查PASS，首红夹具修正、警告分类及验收边界见 `docs/verification/p14l-presentation-selection-prune.md`。

- P03h 已完成高对比选中看板的键盘焦点内圈。源组件红14/14/0、绿28/0/0，完整Quick Debug exit0，宿主相邻6/0/0，四登记PID退出。两组独立Verifier与干净Skeptic均规格/质量PASS、确认缺陷0项，内缩尺寸选择、固定字体与完整宿主/原生边界见 `docs/verification/p03h-selected-board-focus.md`。

- P04p 已完成链接正文四个复制动作的键盘焦点反馈及长参数滚动揭示。最终真实源组件10/0/0、532ms，完整Quick Debug exit0，宿主相邻15/0/0、3767ms，七登记测试PID已退出。两组独立Verifier与干净Skeptic均规格/质量PASS、确认业务缺陷0项，截图数量报告已收窄并复核，证据及边界见 `docs/verification/p04p-link-copy-focus.md`。

- [x] P14k｜主面板入场动效关闭即时终态。两轮 Quick Debug 均exit0，最终真实源组件9/0/0、2997ms，卡片相邻回归22/0/0、3834ms，最终真实宿主三组5/0/0、6272ms。九个登记所属PID均退出，两组独立 Verifier 与干净 Skeptic 均为规格/质量PASS、确认缺陷0项，首轮失败、工作树来源及原生边界见 `docs/verification/p14k-main-entry-motion.md`。

- 本轮在主工作区 `D:/Projects/Cpp/MyPaste` 完成 P04h 卡片相对时间刷新。Quick Debug exit0，两组定向契约连同初始化和清理共 4 PASS / 0 FAIL，855 ms，PID 51984 已退出。两组星驰 Verifier 与独立 Skeptic 均 PASS、确认缺陷 0 项，报告见 `docs/verification/p04h-card-relative-time.md`。
- P04h 使用一个展示期 60 秒共享时钟，并在每次开始运行的事件循环首触发刷新。持久 delegate 的刚刚/分钟/小时与短窗呈现已核对，未真实等待一分钟。P05g 已提交，原暂停树仍只读保存。
- C01 已完成精确清理命令交付，见 `docs/verification/c01-frontend-cleanup.md`。P14e 三档持久化检索与载荷驻留基线已完成，Quick Debug exit0，三档六进程及关联契约均通过，七个所属 PID 已退出，两组星驰 Verifier 和独立 Skeptic 均 PASS、确认缺陷 0 项。10000 条三类搜索 p95 为 1551.75/1547.18/1720.91 ms，搜索 Private Bytes 采样峰值 903.82 MiB，边界见正式报告。
- P14f 正常首卡可读与完全隐藏后重显基线已完成。Quick Debug exit0，100/1000/10000 首显单样本为 122.59/170.06/1218.78 ms，十次重显 p95 为 31.30/31.23/44.82 ms，关联契约 4 PASS / 0 FAIL / 1 SKIP，七所属 PID 全部退出。两组星驰 Verifier 与干净 Skeptic 均 PASS、确认缺陷 0 项，边界见正式报告。P03/P04 整体样式及真实桌面验收继续开放。P15 本地许可审计未找到新增原件候选，见 `build/p04h/p15-following-scope-audit.md`。
- P14g 已完成文件间的过期磁盘搜索取消。Quick Debug exit0，两个新组最终 9 PASS / 0 FAIL，3917 ms，三项旧搜索回归初轮通过，两个所属 PID 均已退出。两组星驰 Verifier 与干净 Skeptic 均 PASS，确认缺陷 0 项，报告见 `docs/verification/p14g-obsolete-search-cancellation.md`。
- P04i 已完成颜色卡键盘焦点内圈对比色。Quick Debug exit0，单契约连同初始化和清理共 3 PASS / 0 FAIL，10434 ms，PID 24320 已退出。两组星驰 Verifier 与独立 Skeptic 均 PASS，确认缺陷 0 项，报告见 `docs/verification/p04i-swatch-keyboard-focus.md`。
- P04j 已完成归档看板名称的字面显示。Quick Debug exit0，单契约连同初始化和清理共 3 PASS / 0 FAIL，266 ms，PID 42268 已退出。两组星驰 Verifier 与独立 Skeptic 均 PASS，确认缺陷 0 项，报告见 `docs/verification/p04j-archived-board-literal-title.md`。下一核心片修复单条加入看板的实际保存结果与目标身份冲突，范围审计见 `build/p04i/next-core-scope.md`。
- P17c 业务源码保存在 `C:/Users/ADMIN/.codex/worktrees/p17c-handoff/MyPaste`。最终 Debug exit0，context 2/1/0，19166ms，`LocalWritingContracts.cpp:453` 焦点/可见性断言失败。三轮上限已到，当前会话禁止第四轮，需新会话接管。24 路径源码、摘要和证据保留在交接树，初始功能通过不足以关闭 UI-01。
- S00 当次定向检查的四项编辑契约均在后续 renameItem 因索引未就绪失败。旧夹具只写文件并 appendLoaded，未准备索引。后续 S00a 已补齐索引及菜单前提，四项完整通过记录分属两轮，见 `docs/verification/s00a-edit-contract-preconditions.md`。删除前二进制动态对照仍未执行，S00 历史失败记录保留。

- P07h 已完成单条加入看板的实际保存结果、内容预留和身份冲突处理。Quick Debug exit0，两组定向契约含初始化和清理共 4 PASS / 0 FAIL / 0 SKIP，1174 ms，PID 71616 已退出。两组星驰 Verifier 与独立 Skeptic 均 PASS，确认缺陷 0 项，边界见 `docs/verification/p07h-checked-board-copies.md`。下一片 P05h 修复空结果恢复当前卡片缺口，随后继续 P07i 批量加入看板。

- P05h 已完成空板首条与无结果查询恢复后的有效当前卡片。Quick Debug exit0，两组定向契约含初始化和清理共 4 PASS / 0 FAIL / 0 SKIP，327 ms，PID 41044 已退出。两组星驰 Verifier 与独立 Skeptic 均 PASS，确认缺陷 0 项，行号/身份语义与离屏边界见 `docs/verification/p05h-current-card-recovery.md`。下一片 P07i 批量加入看板。

- P07i 已完成多选条目批量加入看板，按菜单完整来源快照派发并汇总实际保存结果。初轮 Skeptic 发现原载荷失效后误取别板同名正文，已限定原路径懒加载并增加真实缺失源与双诱饵回归。最终 Quick Debug exit0，两组含初始化清理共 4 PASS / 0 FAIL / 0 SKIP，765 ms，PID 49204 已退出。两组星驰 Verifier 与独立 Skeptic 最终均 PASS、确认缺陷 0 项，边界见 `docs/verification/p07i-batch-board-copies.md`。下一片 P04k 预览标题字面显示，单条同类缺口登记 P07j。

- P04k 已完成 Widgets 大预览头部字面显示。Quick Debug exit0，单组连同初始化清理共 3 PASS / 0 FAIL / 0 SKIP，149 ms，PID 47012 已退出。两组星驰 Verifier 与独立 Skeptic 均 PASS、确认缺陷 0 项，边界见 `docs/verification/p04k-preview-literal-headers.md`。下一步核对窄窗筛选区的实际呈现，再接续 P07j。

- P03e 已完成窄窗口筛选框可读与键盘揭示。Quick Debug exit0，单组连同初始化清理共 3 PASS / 0 FAIL / 0 SKIP，203 ms，PID 30772 已退出。两组星驰 Verifier 与干净 Skeptic 均 PASS、确认缺陷 0 项，边界见 `docs/verification/p03e-narrow-search-filters.md`。后续按样式实际缺口优先，再接续 P07j。

- P07j 已完成单条加入看板的原来源载荷隔离。Quick Debug exit0，两组连同初始化清理共 4 PASS / 0 FAIL / 0 SKIP，903 ms，PID 21228 已退出。两组星驰 Verifier 与干净 Skeptic 均 PASS、确认缺陷 0 项，边界见 `docs/verification/p07j-single-board-source-isolation.md`。有限样式与核心核对未确认新业务缺口，接续 S00 四项编辑夹具的索引前置条件修复。

- S00a 已完成四项编辑契约的索引、菜单异步等待与可见性前提。两轮 Quick Debug 均 exit0，文本/富文本在首轮完整通过，颜色/图片修正后仅复验两组，4 PASS / 0 FAIL / 0 SKIP，821 ms；四项通过记录分属两轮，最终二进制只复验后两组。PID 57772/12708 均退出，两组星驰 Verifier 与干净 Skeptic 均 PASS、确认缺陷 0 项，边界见 `docs/verification/s00a-edit-contract-preconditions.md`。

- P14h 已完成轻量长文的压缩内存表示和显式卡片摘要读取。最终 Quick Debug exit0，定向契约 6 PASS / 0 FAIL / 0 SKIP，322 ms；10000 条一次测量通过，搜索 Private Bytes 峰值较 P14e 历史基线下降 81.87%，三类 p95 增加 22.44%–26.99%，载入增加 31.87%。三所属 PID 已退出，两组星驰 Verifier 与干净 Skeptic 均 PASS、确认缺陷 0 项。历史比较非受控 A/B，prepare QtTest 文件被后阶段覆盖，准确证据及成本见 `docs/verification/p14h-compressed-light-text.md`。

- P04l 已完成类型与相对时间同行的紧凑卡片标题。Quick Debug exit0，两组连同初始化清理共 4 PASS / 0 FAIL / 0 SKIP，612 ms，PID 41876 已退出。浅深色常规卡及 184 DIP 置顶短卡已查看，两组星驰 Verifier 与干净 Skeptic 均 PASS、确认新增缺陷 0 项，工程尺寸选择及动态边界见 `docs/verification/p04l-card-inline-header.md`。

- P03f 已完成 Quick 主面板 Windows 高对比配色。最终 Quick Debug exit0，高对比单组含初始化清理共 3 PASS / 0 FAIL / 0 SKIP，234 ms，PID 72052 已退出。两组星驰 Verifier 与干净 Skeptic 最终均 PASS、未关闭确认缺陷 0 项。高对比导航仅覆盖属性，正常主题宽窄导航契约另为 3 PASS / 0 FAIL / 0 SKIP，129 ms，PID 32640 已退出。真实系统切换和各项动态边界见 `docs/verification/p03f-quick-high-contrast.md`。

- P15f 已完成 QtBase 三份主许可原件及来源表的离线收集与核验。十三项定向检查通过，实际材料 23 项，164 项旧包载荷路径和摘要一致，应用执行 0 次。两组星驰 Verifier 与干净 Skeptic 均 PASS，确认新增缺陷 0 项。整体状态仍 partial，旧载荷复用及 Release/ZIP 边界见 `docs/verification/p15f-qtbase-license-originals.md`。下一样式缺口为完整设置开关的键盘焦点反馈，范围见 `build/p15f/next-style-scope.md`。

- P04m 已完成完整设置开关的键盘焦点反馈。Quick Debug exit0，单组连同初始化清理共 3 PASS / 0 FAIL / 0 SKIP，1160 ms，PID 67604 已退出。两组星驰 Verifier 与干净 Skeptic 均 PASS、确认新增缺陷 0 项，工程尺寸与动态边界见 `docs/verification/p04m-settings-switch-focus.md`。有限样式及核心核对未确认新片，继续核对 P15 包内 JPEG 插件的许可原件候选。

- P15g 已完成五份 JPEG 许可原件。十三项材料检查通过，实际材料 28 项，164 项旧包载荷路径与摘要一致，应用执行 0 次。两组星驰 Verifier 与干净 Skeptic 均 PASS、确认新增缺陷 0 项，旧载荷及 SBOM 差异边界见 `docs/verification/p15g-libjpeg-license-originals.md`。下一片按已确认清单集中补齐 QtBase 嵌入材料。

- P15h 已完成 83 份 QtBase 嵌入材料原件，双白名单和来源表扩至 91 份原件。十三项检查分两轮通过，实际 111 项材料与 164 项旧载荷摘要核对通过，应用执行 0 次。两组星驰 Verifier 与干净 Skeptic 均 PASS、确认新增缺陷 0 项。初轮临时 994 断言原因仅有执行者说明，旧包与分轮边界见 `docs/verification/p15h-qtbase-embedded-materials.md`。有限样式核对未确认新源码缺口，接续 QtDeclarative 与 QtSvg 已确认材料批次。

- P15i 已完成 13 份 QtDeclarative/QtSvg 原件及双脚本接入，31 项检查分两轮通过，实际 126 项材料、164 项旧载荷摘要一致，应用执行 0 次。两组星驰 Verifier 与干净 Skeptic 均 PASS、确认新增缺陷 0 项。旧 stale 断言及 QtBase 来源表单独缺失未复验等边界见 `docs/verification/p15i-qml-svg-materials.md`。接续当前源码 Release 便携包构建与材料核验。

- P15j 已完成当前源码全新 Release 便携包，完整入口 exit0，约 167.1 秒。ZIP 与展开目录 294 文件逐项一致，126 材料和 164 载荷摘要通过，623 构建输入及五保护路径保持。两组星驰 Verifier 与干净 Skeptic 均 PASS，stdout 诊断披露缺口已关闭。应用执行 0 次，工作树来源、警告和许可 partial 等边界见 `docs/verification/p15j-current-release-package.md`。后续 P06 定向核对确认延后定位持有旧行号，范围见 `build/p15j/p06-remaining-scope.md`。

- P06f 已完成搜索跳转的完整来源身份与延后回调失效。三轮 Quick Debug 均 exit0，18 个新增数据行和相邻历史契约的完整通过记录分属三轮，最终二进制仅复验历史菜单行为 3 PASS / 0 FAIL / 0 SKIP，147 ms。PID 43164/40364/8400 均退出，两组星驰 Verifier 与干净 Skeptic 均 PASS、确认缺陷 0 项。菜单改用 Return、鼠标与原生边界见 `docs/verification/p06f-stable-located-result.md`。下一片 P08c 修复单条原格式发布失败后按裸 ID 取别板正文，范围见 `build/p06f/p08-p09-remaining-scope.md`。

- P08c 已完成单条原格式发布的原来源恢复。一次 Quick Debug exit0，八行连同初始化清理共 10 PASS / 0 FAIL / 0 SKIP，78 ms，PID 71380 已退出。两组星驰 Verifier 与干净 Skeptic 均 PASS、确认新增缺陷 0 项。双诱饵拒绝、恢复重试和 v4–v7 offset 兼容已核对，原来源二级降级与原生边界见 `docs/verification/p08c-original-publication-source.md`。下一片 P10h 处理纯文本草稿的完整 MIME 版本保护。

- P10h 已完成纯文本草稿的完整 MIME 版本保护。两轮 Quick Debug 均 exit0，12 个新增数据行与三个相邻组的完整通过记录分属两轮，最终二进制仅复验补齐索引前提的旧长文组，3 PASS / 0 FAIL / 0 SKIP，176 ms。PID 46992/37052 均退出，两组星驰 Verifier 与干净 Skeptic 均 PASS、确认新增缺陷 0 项。跨进程提交窗口及原生边界见 `docs/verification/p10h-plain-text-draft-revision.md`。有限样式核对未确认新源码缺口，接续 P11 真实 Windows 本地 OCR。

- P11e 已完成真实 Windows 本地 OCR 的单图公共入口验证。Quick Debug exit0，单组连同初始化清理共 3 PASS / 0 FAIL / 0 SKIP，635 ms，公共请求 614 ms。PID 54828 与观测的两个直接子进程均退出，临时目录残留为零。两组星驰 Verifier 与干净 Skeptic 均 PASS、确认新增缺陷 0 项。单样本、词框视觉与应用侧车边界见 `docs/verification/p11e-windows-local-ocr.md`，P11 总项继续开放。

- P11f 已完成倾斜图片 OCR 的保存、重开与词框显示验收。首轮 `2 PASS / 1 FAIL / 0 SKIP` 暴露多空格候选被原始长度误选，修复为非空白 UTF-16 代码单元计分后，第二轮 prepare/restore 各 `3 PASS / 0 FAIL / 0 SKIP`，正文 `PASTE SAMPLE`，两阶段侧车、搜索、适应及缩放平移叠框和进程清理均通过。两组 Verifier 与独立 Skeptic 均 PASS，正式报告见 `docs/verification/p11f-tilted-ocr-persistence.md`，其他语言质量、真实桌面和原生选择器边界继续保留。
- P14i 已完成原图加载期间的统一交互门禁。两轮 Quick Debug 均 exit0，最终三组含初始化清理共 5 PASS / 0 FAIL / 0 SKIP，593 ms，PID 40860 已退出。两组平台星驰 Verifier 与干净 Skeptic 均为规格/质量 PASS，确认新增及未关闭缺陷 0 项。首轮 MouseArea 基类 getter 误读及 HTTP 403 证据保留，组件注入、真实磁盘等待和原生边界见 `docs/verification/p14i-image-loading-interaction.md`。

- P04n 已完成 Widgets 大预览头部操作的键盘焦点反馈。Quick Debug exit0，两组含初始化清理共 9 PASS / 0 FAIL / 0 SKIP，2636 ms，PID 1580 已退出。两组独立星驰 Verifier 与干净 Skeptic 均 PASS、确认新增缺陷 0 项。初始 Space 与聚焦 Return 沿用原入口，浏览器/OCR/选择器及原生桌面边界见 `docs/verification/p04n-preview-actions-keyboard-focus.md`。

- P04o 已完成 Widgets 大预览长标题和来源名的有界收缩与右省略，完整原文及安全 tooltip 保留。修复前六行超宽，最终 Quick Debug exit0，P04o/P04k/P04n 三组含初始化清理共 15 PASS / 0 FAIL / 0 SKIP，3474 ms，PID 66504 已退出。两组独立 Verifier 与干净 Skeptic 均 PASS、确认新增缺陷 0 项，串行审查与原生边界见 `docs/verification/p04o-preview-header-width.md`。

- P14j 已完成卡片三处动效的关闭即时终态。第1轮 Behavior 子动画 complete 无法控制内部 job，第2轮采用独立动画 stop 后写终态，开启仍100 ms。真实源组件独立 Qt Quick Test 22 PASS / 0 FAIL / 0 SKIP，3932 ms，PID26604已退出，七个所属PID全部退出。两组独立 Verifier 与干净 Skeptic 均 PASS、确认缺陷0项，证据和源组件/完整应用边界见 `docs/verification/p14j-card-motion-preference.md`。
- P03g 已完成三个筛选框的普通、高亮、按下与禁用配色。两次 Quick Debug exit0，真实源组件独立契约18 PASS / 0 FAIL / 0 SKIP、2952ms，最终三组完整宿主5 PASS / 0 FAIL / 0 SKIP、1666ms，12已记录PID均退出。两组独立 Verifier 与干净 Skeptic 均为规格/质量PASS、确认缺陷0项，报告见 `docs/verification/p03g-filter-state-palette.md`。

## 未完成切片

### 样式阶段

- [ ] P03｜底部面板与工具栏样式。P03a/b/c/d/e 已完成，主面板整体样式与多显示器/DPI、材质、尺寸、唤起及焦点恢复的真实桌面验收待完成。
  - [x] P03h｜高对比选中看板键盘焦点反馈。2026-12-06 完成系统 windowText 内圈与正反 Tab 焦点、窄窗揭示及高对比动态恢复。真实源组件同夹具红14/14/0、绿28/0/0，完整Quick Debug exit0，宿主相邻6/0/0，三份独立审查PASS，完整宿主像素与原生边界见正式报告。
  - [x] P03g｜筛选下拉框高对比状态配色。2026-12-06 完成框体与选项的系统颜色配对及 Basic 恢复，两套高对比高亮对比为 8.08/8.72。源组件18/0/0、最终完整宿主5/0/0，两组独立 Verifier 与干净 Skeptic 均 PASS、确认缺陷0项，像素与原生边界见正式报告。
  - [x] P03f｜Quick 主面板跟随 Windows 高对比配色。2026-12-06 完成只读系统配色适配、控件状态边框、选中文字配对及普通主题恢复，浅深合成注入和独立审查通过。导航像素归因已收窄为属性覆盖，真实系统切换等边界见正式报告。
  - [x] P03c｜主面板顶部握柄定位与悬停反馈。2026-12-06 完成表面顶部留白定位、悬停或按住显示及按住强调色，合成离屏检查与独立审查通过，边界见正式报告。
  - [x] P03d｜工具栏 IME 禁用状态反馈。2026-12-06 完成清除、导航及新建文本的内容变淡，浅深与宽窄合成离屏验证及独立审查通过，原生 IME 等边界见正式报告。
  - [x] P03e｜搜索筛选区窄窗口呈现与可达性。2026-12-06 完成单行横向筛选、最低 120 DIP 框宽与焦点揭示，单个 268×168 窗口的实际 Text、正反 Tab、弹窗边界及筛选/清除契约和独立审查通过，尺寸变化与原生边界见正式报告。
- [ ] P04｜类型卡片与预览样式。P04a 卡片短视口修复已完成，卡片视觉与预览总项仍开放。
  - [x] P04w｜正文Tab焦点导航。2026-12-07完成BeforeItem与三入口双向链，真实源8/0/0、正常Quick Debug exit0、三独立审查PASS，首轮完整副本及原生边界见正式报告。
  - [x] P04v｜设置快捷键完整显示。2026-12-07完成内部实际文字/字体/光标留白测宽与阻塞恢复后刷新，最终4/0/0、浅深及13→20px通过，三独立审查PASS。首轮完整契约副本缺失及原生边界见正式报告，P15r已包含本修正。
  - [x] P04u｜完整设置短工作区适配。2026-12-07完成自然尺寸/工作区夹限与固定标题单滚动区，短屏及大屏定向3/0/0、4/0/0，三份独立审查PASS，首轮横裁及动态/原生边界见正式报告。
  - [x] P04t｜颜色编辑短窗焦点揭示。2026-12-07完成HEX/Alpha聚焦、校验及持焦缩窗的局部滚动，源九点3/0/0、完整Quick Debug exit0、颜色相邻3/0/0，三份独立审查PASS，首次夹具及原生边界见正式报告。
  - [x] P04s｜图片卡叠层标题与扩大缩略图。2026-12-07 完成Ready图片8 DIP留边、缓存自然比例及固定标题背板，保留Fit、说明滚动与来源固定。两轮Quick Debug exit0，最终五方法7/0/0、11663ms，三份独立审查PASS，工程尺寸及原生边界见正式报告。
  - [x] P04r｜Widgets 预览正文键盘滚动。2026-12-06 完成正文 TabFocus、等外尺寸焦点边框与局部 Ctrl+Home/End，正常只读导航、正反Tab及关粘贴契约与相邻回归22/0/0，三份独立审查PASS，动态与原生边界见正式报告。
  - [x] P04p｜链接预览正文复制按钮键盘焦点反馈。2026-12-06 完成四动作 TabFocus、非自动默认、等外尺寸轮廓和长参数焦点滚动揭示。源组件最终10/0/0、同夹具旧源4/6/0、完整Quick Debug exit0、宿主相邻15/0/0，三份独立审查PASS，Return与原生边界见正式报告。
  - [x] P04o｜Widgets 大预览长标题与来源名宽度约束。2026-12-06 完成水平可收缩与字面右省略，完整 text()/tooltip 和原生 sizeHint 保留。六个浅深合成文本行及 P04k/P04n 相邻回归、两组独立 Verifier 与干净 Skeptic 通过，屏幕和原生提示边界见正式报告。
  - [x] P04n｜Widgets 大预览头部操作键盘焦点反馈。2026-12-06 完成五个动作与关闭按钮的 TabFocus、局部等外尺寸轮廓及初始焦点。浅深主题文本/图片/链接正反 Tab、Space 单次意图和 Return/Space/Esc 语义契约及独立审查通过，工程尺寸与原生边界见正式报告。
  - [x] P04m｜完整设置开关的键盘焦点反馈。2026-12-06 完成显式 TabFocus、进出焦点重绘及控件内明暗对比轮廓。浅深主题五个启用开关的正反 Tab、像素与提示音 Space 保存契约及独立审查通过，工程尺寸与原生边界见正式报告。
  - [x] P04l｜卡片类型与时间同行。2026-12-06 完成类型与时间基线同行、有界宽度与标题收紧，浅深色常规卡及 184 DIP 置顶短卡的既有定向契约和独立审查通过，工程尺寸选择与动态边界见正式报告。
  - [x] P04b｜图片卡片完整展示已有缩略图，避免动态预览比例造成二次裁切。2026-12-06 完成等比完整展示，浅深主题普通图/长图的高矮卡片边缘及相邻回归通过，独立审查通过，边界见正式报告。
  - [x] P04c｜来源图标加载失败时显示既有通用图标。2026-12-06 完成 Ready 状态互斥展示，浅深主题四阶段实际帧与相邻契约及独立审查通过，Loading 动态注入边界见正式报告。
  - [x] P04d｜OCR 查找无匹配后，复制结果反馈仍应可见。2026-12-06 完成新复制反馈清理旧查找提示，实际失败/复制中/取消、再次查找和短窗契约及独立审查通过，验证边界见正式报告。
  - [x] P04e｜Widgets 完整设置侧栏与外观分段按钮的键盘焦点反馈。2026-12-06 完成原生按钮组键盘导航与等外尺寸焦点轮廓，浅深主题实际表面、六页及主题切换契约和独立审查通过，边界见正式报告。
  - [x] P04f｜自定义空看板提示改为当前可用的右键加入看板入口。2026-12-06 完成单条提示及翻译同步，既有创建契约的 PlainText、无截断和可见几何与独立审查通过，边界见正式报告。
  - [x] P04g｜主面板成功/中性状态使用对应提示色。2026-12-06 完成宿主状态语义和现有 error/muted 配色，浅深主题及真实右键菜单契约和独立审查通过，动态与静态覆盖边界见正式报告。
  - [x] P04h｜卡片相对时间随面板展示刷新。2026-12-06 完成单个展示期分钟时钟和首显/重显刷新，两组定向契约、合成帧及独立审查通过，调度与原生边界见正式报告。
  - [x] P04i｜颜色卡键盘焦点内圈复用已有黑白对比色。2026-12-06 完成浅深主题图片与七色的焦点进入/离开及内圈左边中段实际帧检查，单契约及独立审查通过，截图局部与原生边界见正式报告。
  - [x] P04j｜归档看板列表按纯文本显示名称。2026-12-06 完成合法标记名称的原文、PlainText 与同字体省略布局检查，归档/恢复原数据断言及独立审查通过，单主题与原生边界见正式报告。
  - [x] P04k｜Widgets 大预览的别名与来源名按纯文本显示。2026-12-06 完成两个 QLabel 的 PlainText、标签与实体名称原文、来源标题回退及参考布局检查，单组定向契约与独立审查通过，边界见正式报告。
- [ ] P14｜动效与大量历史下的流畅度。P14a–d 已完成轻量搜索过滤、OCR 等待动效、原图 token 复用及滚动动效偏好，固定机器综合性能矩阵与真实交互/高对比验收待完成。
  - [x] P14m｜Widgets 大预览关闭时失效旧请求。2026-12-06 完成首显前reject/close/直接hide失效，后台/fallback与两处图片适配按token保护，关闭后可重开。宿主25/0/0、P04p组件10/0/0，三独立审查PASS，动态覆盖与原生边界见正式报告。
  - [x] P14e｜固定机器持久化检索与载荷驻留基线。2026-12-06 完成 100/1000/10000 条合成混合历史、三类正常异步查询的原始耗时与 p50/p95、隐藏 CPU/内存采样和 MIME 驻留统计，真实矩阵及独立审查通过，测量边界见 `docs/verification/p14e-persisted-search-baseline.md`。
  - [x] P14f｜正常首卡可读与重显基线。2026-12-06 完成正常载入/显示顺序、身份/正文/几何/实际文字像素终点与三档各十次完全隐藏后重显，真实矩阵及独立审查通过，暖缓存、单首显样本和软件离屏边界见 `docs/verification/p14f-panel-readable-baseline.md`。
  - [x] P14g｜连续输入时取消过期磁盘搜索。2026-12-06 完成文件间协作取消、原 token 完成与最新查询接续，查询/范围及同板数据失效跳过剩余文件，别板刷新保留有效扫描。定向契约与独立审查通过，性能及原生边界见正式报告。
  - [x] P14h｜压缩持久化轻量长文的内存缓存。2026-12-06 完成保留全部 UTF-16 代码单元的压缩表示、有界摘要与准确长度，全文搜索/预览/合并及 MIME 回退定向契约与独立审查通过。一万条测量降低常驻内存，同时增加载入与查询耗时，历史比较和证据边界见正式报告。
  - [x] P14i｜原图加载期间的缩放与拖动门禁。2026-12-06 完成按钮、MouseArea、缩放函数及拖动回调的共享条件，等待期间保留生命周期复位，成功与失败回退后恢复交互。新契约和相邻两组最终 5/0/0，三份独立审查 PASS，组件注入及原生边界见正式报告。
  - [x] P14j｜卡片减少动画即时终态。2026-12-06 完成选中边框宽度/颜色及悬停遮罩的独立停止与终态更新，开启保留100 ms。浅深主题中途关闭、重新开启、初始化与主题同步共22/0/0，两组独立 Verifier 与干净 Skeptic 均 PASS、确认缺陷0项，边界见正式报告。
  - [x] P14k｜主面板减少动画即时终态。2026-12-06 完成透明度与位移的独立停止、终态同步及完全隐藏准备，保持140ms和原宿主收起/反向唤起。最终源组件9/0/0、卡片22/0/0、真实宿主5/0/0，两组独立 Verifier 与干净 Skeptic 均PASS、确认缺陷0项，边界见正式报告。
- [x] C01｜2026-12-06 完成精确清理命令交付。原 P02b/c/d 七目标已清理，旧入口已自删；当前仅对已跟踪的全 DONE P02f4 CSV 提供默认预览命令，实际清理由用户执行，证据与保留约定见正式报告。

### 核心功能与交付阶段

- [ ] P02｜快捷键呼出与焦点。双宿主共享 application/session、原始 MIME、稳定 ID 与入口已实现，Esc、中文搜索及其他应用 Enter 粘贴已有确认。当前快捷键 `Ctrl+Win+Shift+V`，物理按键未确认。EmEditor 焦点跳至菜单栏且关闭后不恢复，用户要求暂不复测。原生等待取消短锁诊断三轮未收敛，保持暂停，见 `docs/verification/p02-qml-adapter.md`。
- [ ] P05｜键盘选择、预览与拖出。P05a–d/f/g 已完成，系统拖放接收及取消后重拖仍待桌面验收，编辑快捷键边界见 P05g 报告。
- [x] P05g｜重命名、编辑与撤销快捷键。2026-12-06 完成精确 F2/Ctrl+E/Ctrl+Z、稳定目标、轻量 alias 和菜单派发，两组定向契约及独立审查通过，真实桌面边界见正式报告。
- [x] P05h｜空模型恢复为非空后恢复有效当前卡片。2026-12-06 完成空板首条插入、无结果查询恢复及有效 lead/current 保持，定向契约与独立审查通过，验证边界见正式报告。
- [ ] P06｜搜索、筛选与跳回历史。P06a–f 已完成搜索、跨看板条件过滤、按内容指纹跳回历史及延后定位保持身份。总项真实交互仍待验收，历史加载中可稍后重试。
  - [x] P06f｜延后定位保持完整来源身份。2026-12-06 完成最新双键重定位、稳定 lead 与后续操作失效，18 行及相邻契约分轮通过，独立审查通过。最终二进制仅复验历史菜单行，菜单鼠标与原生边界见正式报告。
- [ ] P07｜彩色看板整理。P07a–g 已完成看板整理与兼容实现，真实桌面拖放验收待完成。
  - [x] P07k｜颜色重复激活保持单选。2026-12-07完成同父互斥及正常入口首色/第二色Space与鼠标、像素和重开检查，3/0/0、正常Quick Debug exit0、三独立审查PASS。宿主尺寸证据口径已更正关闭，原生及共用编辑保存范围见正式报告。
  - [x] P07h｜单条加入看板按实际后台保存结果提交，失败保留模型并允许重试，目标名称冲突分配新 ID，按内容预留处理中请求并拦截晚到状态。2026-12-06 完成定向契约与独立审查，外部抢写与同进程恢复边界见正式报告。
  - [x] P07i｜多选条目批量加入看板。2026-12-06 完成跨板完整双键快照、实际保存结果聚合及原载荷失效时的来源隔离，两组定向契约与独立审查通过，动态边界见正式报告。
  - [x] P07j｜单条加入看板限定原来源载荷。2026-12-06 完成空原路径 MIME 时明确拒绝及缺失源与双诱饵回归，两组定向契约与独立审查通过，正常 checked 复制与桌面边界见正式报告。
- [ ] P08｜原格式、纯文本与多项粘贴。P08a/b 已完成直接与多选粘贴，合并文本及去重本地文件列表已实现，真实目标接收待验收。
  - [x] P08c｜单条原格式发布限定原来源恢复。2026-12-06 完成首次导出失败后精确读取非空原路径，缺失/损坏/空来源的双诱饵拒绝、恢复重试、驻留 MIME 与 v4–v7 offset 兼容契约及独立审查通过，原来源二级降级与原生边界见正式报告。
- [ ] P09｜临时粘贴队列 Paste Stack。P09a–c 已完成 Paste Stack，原生接收端顺序读回及桌面拖放待验收。
- [ ] P10｜重命名与编辑内容。P10a–g 已完成文本、富文本、图像、颜色、链接操作及撤销。总项仍开放，各片桌面、格式和资源边界按正式报告保留。
  - [x] P10h｜纯文本草稿按打开时完整 MIME 版本提交。2026-12-06 完成精确磁盘来源、模型及完整版本校验，冲突保留草稿与 Undo，成功保留最新元信息及旧即时入口兼容。12 行与相邻契约分两轮通过，独立审查通过，跨进程提交及最终二进制覆盖边界见正式报告。
  - [x] S00a｜修复四项编辑契约的运行前置条件。2026-12-06 完成五个服务索引准备，以及颜色/图片的菜单异步等待与可见性前提，原业务断言保留。四项完整通过分属两轮，定向验证与独立审查通过，边界见正式报告。
- [ ] P11｜图片文字、颜色与保存为文件。P11a–d 已完成颜色识别、OCR 即时搜索、内容保存及词框高亮。P11e/f/g 已完成英文单图、清晰中文及中英混合识别、倾斜词框保存和跨进程恢复。其他语言质量、原生选择器、焦点恢复及真实桌面体验仍待验收。
  - [x] P11e｜真实 Windows 本地 OCR 的单图公共入口验证。2026-12-06 完成一次隔离 requestOcr、HELLO WORLD 正文与两个有效词框、主线程单次回调和尺寸摘要核验。单组及独立审查通过，后端内部语言循环、线程对象与侧车边界见正式报告。
  - [x] P11f｜倾斜图片 OCR 的保存、重开与词框显示验收。2026-12-06 完成 1200×700、11° 合成图片的一次公共 OCR、两个分类的实际 v3 侧车保存、第二进程正常恢复、`SAMPLE` 搜索及适应/缩放平移词框画面。首轮 `2/1/0` 失败记录保留于 `build/p11f/round1/`，修复非空白 UTF-16 计分后第二轮两阶段各 `3/0/0`，两组 Verifier 与独立 Skeptic PASS。报告见 `docs/verification/p11f-tilted-ocr-persistence.md`，同分候选、其他语言、真实桌面和原生选择器边界保留。
  - [x] P11g｜中文及中英混合固定图片 OCR。2026-12-07 完成三行已知源文、每行单次公共requestOcr，按Windows用户识别语言打破非空白长度同分。首红3/2/0与诊断保留，最终5/0/0、倾斜prepare3/0/0，三独立审查最终PASS，复杂图片、其他语言与原生边界见正式报告。
- [ ] P13｜设置与隐私。P13a–c 与 P13d1 已完成暂停/恢复、GNOME 快照代次、Windows 捕获排除及历史保留设置，GNOME Shell 51 与屏幕共享程序桌面联验待完成。
- [ ] P15｜Windows 安装升级与交付。P15a–e 已完成便携包、当前用户安装/回退、Windows CI 入口及许可材料核验。日常安装切换、实际 Actions、完整许可/资源/对应源码义务及原生桌面验收待完成，材料整体仍为 partial。
  - [x] P15t｜普通入口与Actions的Qt伴随源码交付。2026-12-07完成默认收集/显式复用、同kit十材料绑定、三ZIP及七工件索引；唯一正常Release与文件核对通过，三独立审查PASS，1035冻结保持、484观察身份及五宿主退出，实际Actions及许可partial边界继续开放。
  - [x] P15s｜最近四项界面与颜色修正统一交付。2026-12-07完成唯一正常Release、305便携/680项目源加清单及Qt三包关联，三独立审查PASS，1056冻结保持至核对结束、479观察身份和三宿主退出。dirty、版本、诊断、partial及原生边界见正式报告。
  - [x] P15r｜含P04u/P04v的最新Windows交付。2026-12-07完成一次正常Release、305便携文件、674项目源加清单、137材料/164载荷及Qt伴随源码三包关联，三独立审查PASS，1048冻结保持至核对结束、489观察身份退出。dirty、版本身份、警告、partial及原生边界见正式报告。
  - [x] P15q｜固定实际Release之间合成别名持久化。2026-12-07完成A1→B→A2两次写入、五次1868字节全文读回、49冻结及八PID退出，三独立审查PASS。两个构建均0.8.9，正常退出、正文编辑及不同语义版本迁移等边界见正式报告。
  - [x] P15o｜含P17d及P15n的最新Windows交付。2026-12-07完成一次正常Release、305便携文件、668项目源加清单、Qt伴随源码及三包索引关联，三独立审查PASS，319冻结项保持。dirty、版本身份、警告、许可partial及原生边界见正式报告。
  - [x] P15n｜Qt完整源码与供应商配置。2026-12-07完成三完整6.11.2归档、七配置/三SBOM、来源索引及独立伴随ZIP；一次正常入口和三材料场景3/0、三独立审查PASS。归档108样本一致，完整树/DLL对应和供应商重建边界见正式报告。
  - [x] P15m｜含P04t的最新Release及真实包文件切换。2026-12-07完成298文件便携包、664文件项目源快照加清单及来源绑定，真实A→B→A为72/0，三独立审查PASS。应用执行0次，跨版本应用数据、原生桌面和完整许可边界见正式报告。
  - [x] P15l｜四份新增版权承载原件及材料入口。2026-12-07 完成固定官方响应原字节、三份QtBase与一份QtDeclarative来源记录及双白名单。一次十五场景15/0、130材料/164旧载荷，三独立审查PASS，完整版权、对应源码、资源和旧包复用边界见正式报告。
  - [x] P15k｜固定项目源码快照与对应二进制交付。2026-12-07 收尾，实际固定源 Release、伴随源码ZIP、逐文件清单与绑定JSON完成，合成11/0/0及三份独立审查PASS。应用执行0次，依赖完整对应源码、资源出处与材料状态partial继续保留，见正式报告。
  - [x] P15j｜当前源码 Release 便携包。2026-12-06 完成全新 Quick Release、完整打包入口、294 个归档文件及 126 材料/164 载荷核验，独立审查通过。应用执行 0 次，工作树来源、警告、桌面验收及许可 partial 等边界见正式报告。
  - [x] P15i｜QtDeclarative 与 QtSvg 嵌入材料批次。2026-12-06 完成两个固定官方提交的 13 份原件、模块来源表及双脚本接入。31 项检查分两轮通过，126 项材料与 164 项旧载荷摘要一致，独立审查通过。整体保持 partial，覆盖和交付边界见正式报告。
  - [x] P15h｜QtBase 嵌入组件材料批次。2026-12-06 按同一固定提交补齐 83 份许可、attribution、作者及版权承载原件，来源表与双白名单扩至 91 份原件。十三项分轮材料检查与独立审查通过，整体状态保持 partial，旧载荷、SBOM 与完整版权范围见正式报告。
  - [x] P15g｜包内 JPEG 插件的 libjpeg-turbo 3.2.0 原件。2026-12-06 按 QtBase 固定提交保存五份许可、版权及 attribution 文件，接入来源表、离线收集与打包核验。十三项材料检查与独立审查通过，整体状态保持 partial，旧包及 SBOM 差异边界见正式报告。
  - [x] P15f｜QtBase 6.11.2 三份主许可原件。2026-12-06 按本机 SBOM 对应的官方完整提交保存 GPLv2、GPLv3、LGPLv3 原始字节与来源表，接入离线收集、材料索引和打包核验。十三项定向检查及独立审查通过，整体许可状态保持 partial，交付边界见正式报告。

### 核心体验之后的可选扩展

- [ ] P16｜可选 AI 工具访问授权（MCP）。P16a 已完成默认关闭的本地 MCP，P16b 已通过官方Python SDK 2.3.0的一次现代stdio自动发现、两项读取和越权拒绝。P16c 已补正式Release普通入口持久授权恢复、包内bridge和两项读取。其他第三方产品、跨用户端点、Unix权限及真实桌面继续待验收。
  - [x] P16c｜正式包普通入口 SDK 读取。2026-12-07完成P15o普通Release的持久授权加载、中文搜索、1868字节正文及Stared拒绝，一次SDK会话通过，22冻结项保持，受控终止和原生边界见正式报告。
  - [x] P16b｜官方Python SDK联验。2026-12-07完成，Quick Debug exit0、单次会话passed、三份独立审查PASS，固定依赖及进程终止边界见正式报告。
- [ ] P17｜可选相关推荐与文字润色。P17a/b 已完成本地润色与相关条目，P17d 已通过本机固定中英文样本的真实推荐与导航。广泛质量、资源及屏幕上下文仍按正式报告保留待验边界。
  - [x] P17d｜固定中英文真实相关推荐与结果导航。2026-12-07完成独立主题提示示例、既有隐私契约和真实入口验证，最终4/0/0、三独立审查PASS，来源读取排队取消及前两轮失败、Release边界见正式报告。
- [ ] P17c｜可选当前文本框查找。Windows 标准 Win32 Edit 主动上下文查找已实现，窄窗可达性三轮未收敛并暂停，阻塞和源码位置见上方交接及 `docs/verification/p17c-current-application-context.md`。

## 已完成里程碑

- [x] S00 移除全部 P18 专用源码、入口、设置及契约，取消加密/撤权等后续项，完成中文 Paste 功能清单与样式优先排序。主目录 Debug 构建与三路静态审查已完成，四项编辑契约失败及动态验证边界见 `docs/verification/p18-removal-and-paste-slices.md`。
- [x] P01 系列完成 Windows 构建、隔离回归、发布恢复与 P01d/e 联合桌面验收。P02a–d、P02f1–g 及 P03a/b/c/d、P04a 已有实现，整体桌面验收仍按上方开放项保留。
- [x] P05a–d/f/g、P06a–e、P07a–g、P08a/b、P09a–c 完成导航、范围选择/全选、列表编辑快捷键、搜索过滤、看板整理、批量粘贴与 Paste Stack。
- [x] P10a–g 完成文本新建/别名、安全正文与富文本编辑、原图预览/缩放/旋转/翻转、颜色编辑、链接派生复制/粘贴及单步撤销。
- [x] P11a–d 完成颜色识别、图片 OCR/搜索、文本/HTML/原图保存与 Windows OCR 词框高亮，执行边界见各片正式报告。
- [x] P12 及 P12a–d 完成采集、去重/保留、懒加载、旧 v4–v6 格式迁移、启动捕获排队、原始 MIME 重启恢复，以及按实际磁盘结果提交的自动过期/普通删除/取消收藏。验收映射见 `docs/verification/p12-history-capture-integrity.md`。
- [x] P13a–c/d1、P14a–d 完成隐私与保留设置及轻量搜索/动效/图像复用优化。P15a–e 完成 Windows 交付工具链与当前材料核验，完整许可义务继续开放。
- [x] P16a 完成本地 MCP 授权管理及 stdio bridge。P17a/b 完成默认关闭的本地润色与相关条目。P18 已按 2026-12-06 指令取消，历史共享和身份实现随本轮删除。

## 历史决策与踩坑索引

- 2026-12-07 P15t 普通入口Qt源码交付 -> commit `38fdb3a`（收尾amend前），docs/verification/p15t-ordinary-qt-source-delivery.md。复用收集器及快照校验接通七工件与Actions，唯一正常Release/全三ZIP核对及三份独立审查通过。默认联网、首冻结/首verifier修正、dirty、诊断、partial及原生/远程边界保留。

- 2026-12-07 P15s 统一界面交付 -> commit `8b1e2c7`（收尾amend前），docs/verification/p15s-current-ui-release.md。固定P07k来源包含正文Tab、来源字面标题、颜色焦点及单选修正，唯一正常Release与三包关联通过、三份独立审查PASS。dirty、空PE版本、诊断、partial、P04v首轮源码留存及原生边界保留。

- 2026-12-07 P07k 看板颜色单选 -> commit `7d91223`（收尾amend前），docs/verification/p07k-board-color-exclusive-selection.md。一行autoExclusive修复重复激活显示丢失，正常入口3/0/0、三独立审查PASS。宿主尺寸口径1项已关闭，完整首轮源、单主题与原生边界保留。

- 2026-12-07 P04y 已选看板颜色焦点 -> commit `2f15b02`（收尾amend前），docs/verification/p04y-board-color-keyboard-focus.md。局部4 DIP内缩与1 DIP描边，正常入口四帧像素与键盘导航3/0/0，三份独立审查PASS；Space后单选反馈作为既有逻辑另片处理。

- 2026-12-07 P04x 详情来源纯文本 -> commit `b9e4678`（收尾 amend 前），`docs/verification/p04x-details-literal-source-title.md`。唯一业务为QLabel PlainText，真实双方法4/0/0、正常构建exit0、三独立审查PASS。首轮完整源与单主题/原生/旧交付边界保留。

- 2026-12-07 P04w 正文Tab导航 -> commit `5dfc676`（收尾amend前），`docs/verification/p04w-item-editor-tab.md`。单行BeforeItem、真实源8/0/0、正常Quick Debug exit0，三独立审查PASS，完整首轮五文件保留，宿主记录器及原生边界明确。

- 2026-12-07 P15r 最新设置样式交付 -> commit `aad58ed`（收尾 amend 前），`docs/verification/p15r-current-settings-release.md`。唯一正常Release及三包关联核对通过，305便携/674项目源加清单、三独立审查PASS，1048冻结保持至核对结束、489观察身份退出。来源dirty、同名义版本/空PE版本、诊断、材料partial、P04v首轮完整契约副本缺失及原生边界保留。

- 2026-12-07 P04v 快捷键完整显示 -> commit `e1153d0`（收尾 amend 前），`docs/verification/p04v-settings-shortcut-text.md`。按实际NativeText、字体和留白动态测宽，最终同filter4/0/0、浅深及13→20px通过，三份独立审查PASS。首轮完整契约源码副本缺失，仅留摘要与日志，首轮3/1、原生及旧Release边界保留。

- 2026-12-07 P15q 跨构建合成别名读回 -> commit `e0d088f`（收尾 amend 前），`docs/verification/p15q-cross-build-alias-persistence.md`。普通Release A1→B→A2及官方SDK三会话通过，三独立审查PASS。49冻结保持，八PID退出，同版本号/受控宿主退出/字体WARN和真实数据迁移边界保留。

- 2026-12-07 P04u 设置短工作区 -> commit `20626a7`（收尾 amend 前），`docs/verification/p04u-settings-work-area.md`。单滚动区及自然宽高/工作区夹限，最终short3/0/0、large4/0/0、三独立审查PASS。首轮数值漏检横裁、第二轮修复和动态/原生/Release边界保留。

- 2026-12-07 P16c 正式包普通入口SDK读取 -> commit `4ab334e`（收尾 amend 前），`docs/verification/p16c-packaged-ordinary-sdk.md`。现有DPAPI授权存储准备合成profile，普通Release/实际bridge完成一次官方SDK会话、1868字节全文及越权拒绝，三独立审查PASS；宿主受控exit1、字体WARN及正常退出/原生边界保留。

- 2026-12-07 P15p Actions登记阻塞交接 -> commit `7b0ee5c`（交接 amend 前），`docs/verification/p15p-github-actions-registration.md`。固定开发提交已推送并读回，dispatch404、workflow enable404、repo开关204后仍零工作流/运行，三种有限恢复停止。owner页面待核、CSV未完成，16冻结保持及三独立审查PASS，实际CI继续开放。

- 2026-12-07 P15o 最新Windows交付 -> commit `1ede98e`（收尾 amend 前），`docs/verification/p15o-final-windows-delivery.md`。正常Release与三包来源/实物关联，唯一入口exit0、一次文件核对及三独立审查PASS。SBOM成员路径按主索引与关联清单分别定位，应用0次、dirty与partial边界保留。

- 2026-12-07 P15n Qt源码与构建配置 -> commit `0c52ac5`（收尾 amend 前），`docs/verification/p15n-qt-source-and-config.md`。三完整归档及七配置/三SBOM独立ZIP，108样本/14清单/15ZIP核对及三材料场景3/0，三审查PASS。QtDeclarative tag为tree SHA，旧载荷、静态拒绝路径及完整树/重建边界保留。

- 2026-12-07 P17d 真实相关推荐 -> commit `58998f7`（收尾 amend 前），`docs/verification/p17d-real-related-navigation.md`。两次误选后用独立主题示例收紧资格，原固定中英文各一例及导航最终4/0/0、三独立审查PASS，60登记身份退出；广泛质量、取消阶段和现有Release未含修正的边界保留。

- 2026-12-07 P15m 最新Release与真实安装切换 -> commit 6e51b35（收尾 amend 前），docs/verification/p15m-current-release-install.md。固定源/ZIP/二进制绑定和真实A→B→A 72/0，三独立审查PASS。首轮runner排序误报和修前源未留副本保留，应用级数据读回、原生与partial边界仍开放。

- 2026-12-07 P04t 颜色编辑焦点 -> commit be0dd89（收尾 amend 前），`docs/verification/p04t-color-editor-focus.md`。内容坐标单次映射和局部延后揭示，最终源3/0/0、宿主3/0/0，三审查PASS；首次Backtab编码和6→9夹具差异保留，P03/P04整体原生验收仍开放。

- 2026-12-07 P16b 官方Python SDK联验 -> commit `6af30e4`（收尾 amend 前），`docs/verification/p16b-official-python-sdk.md`。测试专用新profile宿主复用真实board保存/读取/授权，官方SDK自动发现与两读取/越权拒绝通过。一次构建、一次会话和三独立审查PASS，宿主受控exit1、私有观测及跨用户/Unix/其他产品边界保留。
- 2026-12-07 P15l 四份版权承载原件 -> commit `bf3a722`（收尾 amend 前），`docs/verification/p15l-copyright-originals.md`。四份官方响应保持LF原字节，内存CRLF诊断匹配SPDX。一次15/0、130材料/164旧载荷、三审PASS，旧交付保持；chunked头时序、历史PID、partial及完整许可边界明确保留。
- 2026-12-07 P04s 图片卡构图 -> commit `d85868d`（收尾 amend 前），`docs/verification/p04s-photo-card-composition.md`。真实缓存图按自然比例布局，唯一标题固定叠层及配对底色。最终7/0/0、三独立审查PASS，首轮几何前提与未知探针、工程尺寸及原生边界保留。
- 2026-12-07 P11g 中文与混合 OCR -> commit `7995b77`（收尾 amend 前），`docs/verification/p11g-chinese-local-ocr.md`。同分按Windows用户识别语言选择完整结果，固定三图最终5/0/0、倾斜prepare3/0/0。三独立审查最终PASS，首红及证据位置更正保留，复杂图片/其他语言/原生边界继续开放。
- 2026-12-07 P15k 固定源码交付 -> commit `dfb57a8`（收尾 amend 前），`docs/verification/p15k-project-source-snapshot.md`。按实际工作树字节冻结并编译，源码清单/ZIP/便携包/二进制/真实Cache摘要绑定；完整Release一次exit0、合成11/0/0、三份独立审查PASS，原始失败、dirty及完整依赖许可边界保留。

- 2026-12-06 P04r 正文键盘滚动 -> commit `e2b8b0e`（收尾 amend 前），`docs/verification/p04r-preview-body-keyboard-scroll.md`。mouse-only后设置TabFocus，Ctrl首尾仅当前可见聚焦正文接受。Quick Debug exit0、宿主22/0/0，三独立审查PASS，短正文/切页静态边界与原生验收保留。

- 2026-12-06 P14m 大预览关闭生命周期 -> commit `5d1daf7`（收尾 amend 前），`docs/verification/p14m-preview-close-lifecycle.md`。reject/close/显式hide推进token并清pending，两处0ms适配捕获代次。完整Quick Debug exit0，宿主25/0/0、P04p组件10/0/0，三独立审查PASS，关闭后重开及原生边界保留。

- 2026-12-06 P04q 链接正文长令牌 -> commit `5cd3e48`（收尾 amend 前），`docs/verification/p04q-link-long-token.md`。局部可选择纯文本文档按实际宽度报告完整高度，主题字体显式同步。最终源14/0/0、P04p10/0/0、宿主15/0/0，三独立审查PASS；不同夹具、OOM与原生边界保留。

- 2026-12-06 P03i 长看板搜索正文宽度 -> commit `c7a2874`（收尾 amend 前），`docs/verification/p03i-long-board-search-width.md`。导航预留上限为工具栏一半，正文/预编辑/组合保留左右padding之外一个图标宽度；三档逻辑缩放各38/0，缩放像素用Screen DPR定位并排除光标，正文ROI与窄窗几何分别核对。

- 2026-12-06 P14l 纯展示选择快照分流 -> commit `2833424`（收尾 amend 前），`docs/verification/p14l-presentation-selection-prune.md`。四角色白名单与源精确单角色映射，带ItemRole继续全角色。最终52/0/0、相邻23/0/0，三审查PASS；首红额外夹具失败、首绿警告与相邻70条分类及原生/规模性能边界保留。

- 2026-12-06 P03h 高对比选中看板焦点 -> commit `bd8dae3`（收尾 amend 前），`docs/verification/p03h-selected-board-focus.md`。背景子项以 windowText 内圈区分键盘焦点，4 DIP 内缩及 1 DIP 描边属于工程选择。同夹具红14/14/0、绿28/0/0，完整构建及宿主6/0/0，三份独立审查PASS。固定字体、完整宿主像素与原生边界保留。

- 2026-12-06 P04p 链接正文复制焦点 -> commit `df86db5`（收尾 amend 前），`docs/verification/p04p-link-copy-focus.md`。以面板为context限定focusChanged滚动揭示，透明边框补偿既有32DIP外高。最终同夹具红4/6/0、绿10/0/0，宿主相邻15/0/0；正反Tab与Return归因、字体及首次profile拒绝证据保留。

- 2026-12-06 P14k 主面板减少动画 -> commit `4780bc3`（收尾 amend 前），`docs/verification/p14k-main-entry-motion.md`。独立动画停止后同步目标与终态，完全隐藏时先准备收起端点，保留140ms OutCubic与宿主时序。源组件9/0/0、卡片22/0/0、最终真实宿主5/0/0，三份独立审查PASS，原始两项红和首轮首次显示失败保留。

- 2026-12-06 P03g 筛选状态配色 -> commit `b763e01`（收尾 amend 前），`docs/verification/p03g-filter-state-palette.md`。Basic 高亮背景不会自动配对局部 buttonText，使用系统强调色对并条件恢复框体和箭头。源组件18/0/0、完整宿主5/0/0、三份独立审查PASS，工作树构建和实际桌面边界已披露。

- 2026-12-06 P14j 卡片减少动画 -> commit `352359e`（收尾 amend 前），`docs/verification/p14j-card-motion-preference.md`。Behavior.enabled 不会停止运行中的内部 job，改用独立动画 stop 后写终态，启动前同步 to。原12行红契约保留，真实源组件22/0/0，两组独立 Verifier 与干净 Skeptic 均 PASS、确认缺陷0项。

- 2026-12-06 P14i 原图加载交互门禁 -> commit `4fbbb7a`（收尾 amend 前），`docs/verification/p14i-image-loading-interaction.md`。统一使用 imageReady && !loading，MouseArea 的 enabled 独立于 Item.enabled，契约读取 QML 属性并保留真实合成手势。两轮构建通过，最终 5/0/0，首轮失败与 HTTP 403 保留，三份独立审查 PASS。

- 2026-12-06 P04o 大预览长名称约束 -> commit `2fa7fe5`（收尾 amend 前），`docs/verification/p04o-preview-header-width.md`。水平 Ignored 解除完整名称的最小宽度，溢出只改变绘制文本，完整 PlainText 和转义 tooltip 随 showItem 更新。六行 18315/22815 DIP 红证据与最终 15/0/0 保留，三轮独立审查 PASS，实际悬停和多屏/DPI 边界保留。

- 2026-12-06 P04n 大预览操作键盘焦点 -> commit `a311c33`（收尾 amend 前），`docs/verification/p04n-preview-actions-keyboard-focus.md`。五动作关闭 autoDefault 并恢复 TabFocus，揭示后焦点回对话框，透明边框与聚焦轮廓等外尺寸。浅深六数据行与相邻回归 9/0/0，三轮独立审查 PASS，外部动作及原生桌面边界保留。

- 2026-12-06 P11f 倾斜图片 OCR 保存与词框 -> commit `322e7d8`，`docs/verification/p11f-tilted-ocr-persistence.md`。首轮原始长度误选多空格候选，修复为非空白 UTF-16 代码单元计分并保留同分顺序。第二轮两进程实际侧车恢复、搜索与两种视图叠框通过，两组 Verifier 和独立 Skeptic PASS，真实桌面及其他语言边界明确保留。

- 2026-12-06 P11e 真实本地 OCR 单图 -> commit `df4d785`（收尾 amend 前），`docs/verification/p11e-windows-local-ocr.md`。精确单方法 opt-in 与隔离门禁，结果先落 JSON 再断言。一次公共请求内部沿用多语言最长正文策略，观测范围及后续待验项明确保留。

- 2026-12-06 P10h 纯文本草稿版本保护 -> commit `c95420f`（收尾 amend 前），`docs/verification/p10h-plain-text-draft-revision.md`。完整 MIME 版本先于 no-op 核对，失败保留草稿与旧 Undo，成功沿用最新磁盘元信息。两轮覆盖和既有跨进程提交窗口明确保留。

- 2026-12-06 P08c 原格式发布来源隔离 -> commit `2ee0f65`（收尾 amend 前），`docs/verification/p08c-original-publication-source.md`。首次导出失败后限定原路径，双诱饵失败与恢复重试通过，二级纯文本降级仅静态核对。

- 2026-12-06 P06f 搜索跳转稳定身份 -> commit `4b86f05`（收尾 amend 前），`docs/verification/p06f-stable-located-result.md`。排队前捕获双键、执行时重找并保存 lead，失败新定位和输入往返同样失效旧请求。三轮通过范围及菜单导航前提明确保留。

- 2026-12-06 P15j 当前源码 Release 包 -> commit `c4a135b`（收尾 amend 前），`docs/verification/p15j-current-release-package.md`。新目录完整构建与打包，工作树 623 输入绑定；stderr 34 条诊断与 stdout AutoMoc、配置提示分别披露。

- 2026-12-06 P15i QML/SVG 嵌入材料 -> commit `e8c1c44`（收尾 amend 前），`docs/verification/p15i-qml-svg-materials.md`。13 份原件和两表按原字节保存，三模块 repo107，108 暂存 blob 一致。31 项分轮通过，QtBase 来源表单独缺失未复验。

- 2026-12-06 P15h QtBase 嵌入材料 -> commit `ece2175`（收尾 amend 前），`docs/verification/p15h-qtbase-embedded-materials.md`。83 原件保留响应字节，八个精确路径保留上游空白。分轮检查和临时夹具失败证据边界明确保留。

- 2026-12-06 P15g JPEG 许可原件 -> commit `e8e9a66`（收尾 amend 前），`docs/verification/p15g-libjpeg-license-originals.md`。五份原件以固定官方响应字节落盘，来源表与双白名单同步扩为八份正文，七个暂存路径逐字节核对。

- 2026-12-06 P04m 设置开关焦点 -> commit `3ce497d`（收尾 amend 前），`docs/verification/p04m-settings-switch-focus.md`。焦点先调用基类再重绘，轮廓位于固定尺寸内，像素检查在相同 checked/hover 与动画终点下执行。

- 2026-12-06 P15f QtBase 主许可原件 -> commit `485489f`（收尾 amend 前），`docs/verification/p15f-qtbase-license-originals.md`。来源表使用固定官方提交、URL、长度和摘要，三份正文禁用 Git 换行转换；仓库原件、暂存 blob 及包副本字节一致，缺项和旧副本按现有 partial 材料约定处理。

- 2026-12-06 P03f Quick 高对比配色 -> commit `ba50bf8`（收尾 amend 前），`docs/verification/p03f-quick-high-contrast.md`。系统配色只读映射，普通 palette 条件 Binding 恢复；导航像素归因经审查收窄，实际覆盖与系统切换边界明确保留。

- 2026-12-06 P04l 卡片同行标题 -> commit `adc7c07`（收尾 amend 前），`docs/verification/p04l-card-inline-header.md`。内层 RowLayout 按实际文字基线对齐，标题高度由图标和字体撑开，184 DIP 置顶短卡保留正文和来源回退图标。

- 2026-12-06 P14h 轻量长文压缩 -> commit `2d7c5f1`（收尾 amend 前），`docs/verification/p14h-compressed-light-text.md`。压缩原始 UTF-16 字节并按代码单元恢复，全文 getter 临时解压，卡片读取显式摘要；一万条历史的内存收益与延迟成本同时保留。

- 2026-12-06 S00a 编辑契约前置条件 -> commit `35be8c5`（收尾 amend 前），`docs/verification/s00a-edit-contract-preconditions.md`。服务级索引准备保留已有模型及 2×1 缩略图，菜单撤销等待既有 callLater 与可见性条件；分轮通过范围明确保留。

- 2026-12-06 P07j 单条来源隔离 -> commit `7bf7eae`（收尾 amend 前），`docs/verification/p07j-single-board-source-isolation.md`。单条与批量都只接受来源绑定 loader，缺失原文件夹具复用双诱饵并确认目标零写入。

- 2026-12-06 P03e 窄窗搜索筛选 -> commit `7607ab0`（收尾 amend 前），`docs/verification/p03e-narrow-search-filters.md`。筛选条保留一行高度，焦点揭示与 popup 定位共同使用 contentX，Control 分配文字内边距后不再重复扣除。

- 2026-12-06 P04k 预览名称纯文本 -> commit `28b4e32`（收尾 amend 前），`docs/verification/p04k-preview-literal-headers.md`。头部名称显式 PlainText，正常 showItem 等实际后台正文后检查，参考标签复制字体与布局属性。

- 2026-12-06 P07i 批量加入看板 -> commit `aea7382`（收尾 amend 前），`docs/verification/p07i-batch-board-copies.md`。每批共享一个状态代次，重复双键先合并；来源绑定 loader 失败即计失败，跨目录同名单键恢复会破坏跨板身份。
- 2026-12-06 P05h 空结果恢复当前卡片 -> commit `810178c`（收尾 amend 前），`docs/verification/p05h-current-card-recovery.md`。统一修剪在无有效 lead 且非空结果的 current 越界时回到首条；契约先完成真实空态修剪，再等待模型通知触发的恢复与保持。
- 2026-12-06 P07h checked 看板复制 -> commit `b409b8e`（收尾 amend 前），`docs/verification/p07h-checked-board-copies.md`。后台保存并轻读身份成功后才提交模型；新建看板启动 deferred load，完整索引就绪后接受复制。三个夹具失败点分别修正并保留原断言。
- 2026-12-06 P04j 归档看板名称纯文本 -> commit `f413717`（收尾 amend 前），`docs/verification/p04j-archived-board-literal-title.md`。实际归档列表在恢复前核对 PlainText 和参考布局，归档与恢复均读回元数据原文。
- 2026-12-06 P04i 颜色卡焦点内圈 -> commit `0a5b7dc`（收尾 amend 前），`docs/verification/p04i-swatch-keyboard-focus.md`。颜色卡复用已有合成底色的黑白 foreground，普通卡保持 ink，焦点条件由 current 和列表 activeFocus 共同决定。
- 2026-12-06 P14g 过期磁盘搜索取消 -> commit `9428bb7`（收尾 amend 前），`docs/verification/p14g-obsolete-search-cancellation.md`。保留 LocalSaver 三参数读取和原 token 完成，取消粒度为文件之间；空查询无其他条件恢复当前板。GNU MinGW 契约单源使用 bigobj 解决 section 上限。
- 2026-12-06 P14f 首卡可读与重显基线 -> commit `0a0a7f8`（收尾 amend 前），`docs/verification/p14f-panel-readable-baseline.md`。正常 load/show 顺序，以身份、正文、几何和真实文字像素共同判定终点，最终隐藏空闲后才编码截图；计时含观察成本。
- 2026-12-06 P14e 持久化检索基线 -> commit `ef1a6e2`（收尾 amend 前），`docs/verification/p14e-persisted-search-baseline.md`。prepare/measure 独立进程，完整 deferred load 后查询按精确 token 和完整集合验证；完整 normalizedText 仍驻留，离屏无窗口结果按实际采样间隔解释。
- 2026-12-06 C01 清理命令交付 -> commit `b8c8604`（收尾 amend 前），`docs/verification/c01-frontend-cleanup.md`。按现存文件重新盘点，旧入口成功后已自删，提供精确 WhatIf 命令并披露已跟踪 CSV 的删除差异。
- 2026-12-06 P04h 卡片相对时间刷新 -> commit `e3ede4c`（收尾 amend 前），`docs/verification/p04h-card-relative-time.md`。所有卡片绑定根时间，首显/重显等待正常事件循环首触发，运行门禁同时检查窗口与 presentation 可见性。
- 2026-12-06 P05g 列表编辑快捷键 -> commit `0e0aeaf`（收尾 amend 前），`docs/verification/p05g-quick-edit-shortcuts.md`。重命名只读轻量 alias，菜单和键盘分开核对关闭/输入状态，延后操作按完整身份重定位。
- 2026-12-06 P04g 主面板状态提示色 -> commit `07eef0a`（收尾 amend 前），`docs/verification/p04g-panel-status-tones.md`。文本和语义任一变化发通知，空文本恢复 Info，成功及处理中复用既有 muted 色。
- 2026-12-06 P04f 空看板提示 -> commit `56e3ff4`（收尾 amend 前），`docs/verification/p04f-empty-board-guidance.md`。提示对齐现有 P07e 右键入口，复用实际创建空板契约检查完整可见呈现。
- 2026-12-06 P04e 设置键盘焦点 -> commit `2951cd4`（收尾 amend 前），`docs/verification/p04e-settings-keyboard-focus.md`。保留 Qt 原生互斥组单 Tab 入口，初始策略与实际主题在焦点导航前分别核对。
- 2026-12-06 P04d OCR 复制反馈 -> commit `ef8ff66`（收尾 amend 前），`docs/verification/p04d-ocr-copy-feedback.md`。新复制消息清理旧查找提示，后续查找仍能显示新提示，验证实际页脚文本。
- 2026-12-06 P04c 来源图标失效回退 -> commit `a31d618`（收尾 amend 前），`docs/verification/p04c-source-icon-fallback.md`。来源图标与通用图标由实际 Ready 状态互斥展示，主预览失效提示保持独立。
- 2026-12-06 P04b 图片缩略图完整展示 -> commit `c283525`（收尾 amend 前），`docs/verification/p04b-picture-thumbnail-fit.md`。图片 provider 提供已塑形缩略图，卡片使用 Fit。像素夹具在显示前定尺寸，逐帧按当前 painted 几何滚动采样。
- 2026-12-06 P03d 工具栏禁用反馈 -> commit `d1fcaa5`（收尾 amend 前），`docs/verification/p03d-toolbar-disabled-feedback.md`。只衰减内容以保留导航胶囊，像素恢复验证使用实际帧，窄窗只点击可见入口。
- 2026-12-06 P03c 顶部握柄定位与悬停反馈 -> commit `0274d49`（收尾 amend 前），`docs/verification/p03c-resize-grip.md`。握柄以表面顶部留白定位，悬停截图等待实际像素，合成鼠标停靠透明留边以避开卡片遮罩。
- 2026-12-06 S00 P18 移除与切片整理 -> commit `adf7274`（收尾 amend 前），`docs/verification/p18-removal-and-paste-slices.md`。按 context 恢复本地写作翻译，按章节恢复 P17b/P13d1 说明，避免跨功能段落误删。
- 2026-12-05 P18d1 接收身份与配对 -> commit `8bfe43d`，主工作区 `docs/verification/p18d1-recipient-identity-pairing.md`。双文件同时丢失的历史不可辨、真实 commit 失败未注入及 settings 无返回值保存边界保留。 此范围已于 2026-12-06 取消，报告只供追溯。
- 2026-12-05 P05f 稳定范围选择与列表全选 -> commit `c626651`，`docs/verification/p05f-quick-range-selection.md`。空模型显式清除 current，销毁期警告及条件覆盖边界见报告。
- 2026-12-05 P12d checked 普通删除/取消收藏 -> commit `34c368a`，`docs/verification/p12d-checked-explicit-deletion.md`。同步通知前复制稳定名称，通知后按当前模型重新定位。
- 2026-12-05 P13d1 历史保留设置 -> commit `9aedf7b`，`docs/verification/p13d1-history-retention-settings.md`。区分系统映射与会话关闭，跨键回滚为尽力恢复。
- 2026-12-05 P12c checked 过期删除 -> commit `69d869b`，`docs/verification/p12c-checked-history-expiry.md`。失败保留条目及侧车，跨页选择按当前模型坐标恢复。
- 2026-12-05 P17c 暂停交接 -> commit `a3cedc8`，`docs/verification/p17c-current-application-context.md`，未提交业务源码和第三轮最终证据留在独立树。
- 2026-12-05 P18c 发布者认证 -> commit `6d9bea8`，`docs/verification/p18c-publisher-identity.md`。原签名 pending 字节及接受前重读信任，最终读取到提交的跨进程竞态仍有边界。 此范围已于 2026-12-06 取消，报告只供追溯。
- 2026-12-05 P17b 本地相关条目 -> commit `cb67f6a`，`docs/verification/p17b-local-related-items.md`。sourceApp 贯穿轻索引与完整读取，外部结果仅映射候选本地 ID。
- 2026-12-05 P18b 双向关联更新 -> commit `9eebbe0`，`docs/verification/p18b-linked-folder-updates.md`。完整元信息从最新完整读取取值，pending 先于载荷落盘。 此范围已于 2026-12-06 取消，报告只供追溯。
- 2026-12-05 P14d/P14c 滚动动效与 OCR 图像复用 -> commits `bef711b` / `1d6b053`，`docs/verification/p14d-scroll-motion-preference.md`、`p14c-ocr-image-token-reuse.md`。
- 2026-12-05 P15e/P15d 原始头文件与材料清单 -> commits `254c785` / `e7eda61`，`docs/verification/p15e-bundled-header-materials.md`、`p15d-windows-license-materials.md`。本地无缺项仅表示当前材料核验结果。
- 2026-12-05 P15c/P15b/P15a CI、安装与便携包 -> commits `9865d5f` / `885dc44` / `541badd`，`docs/verification/p15c-windows-release-ci.md`、`p15b-per-user-install.md`、`p15a-windows-portable-package.md`。
- 更早已完成的 P10/P11/P14b/P16a/P17a/P18a 和桌面实验细节 -> commit `c626651` 的 `.agent/MEMORY.md` 及对应 `docs/verification/`。旧记忆中的“近期构建/完整 CTest”只代表当次记录。

## 继续工作时保留的约束

- 2026-12-06 用户将实施顺序恢复为先样式、再功能，覆盖此前功能优先约定。继续控制测试范围，使用合成数据、独立 profile 和隐藏/offscreen 路径，结束关闭本轮进程。物理快捷键、EmEditor 焦点及真实桌面复测按当前暂停要求执行。
- `.mpaste` 原始 MIME、懒加载、稳定 ID 和敏感过滤遵循既有分层。涉及模型/磁盘版本的修改须按精确字节核对，成功通知后重新读取可能已重建的模型。
- Windows offscreen 同时指定平台插件路径，构建通过既有脚本注入 Qt/MinGW PATH。QSaveFile 替换前关闭源读句柄，写入失败保留原数据。
- 未完成切片的源码、夹具、日志与冻结副本留在各交接树。来源未明条目保留，正式报告与日志作为 L2 入口，清理范围仍以 C01 和原报告为准。
