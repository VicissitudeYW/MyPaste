# P01e 剪贴板发布恢复：实现与待验收项

用户已批准 [12条方案](../superpowers/plans/2026-11-28-p01e-publication-recovery.md)，并明确桌面验收可在之后由用户手动启动。本轮完成代码、隔离回归和审查，不自动运行真实剪贴板测试。P01d/P01e的桌面验收继续保持未完成；P02不开始。

## 实现边界

Windows发布请求最多4次尝试，失败后间隔50/100/200ms，600ms为单调时钟调度预算；原生调用无法被中断，事件循环被其他工作占用也可能延后检查，恢复时已超预算则失败且不发送。每次尝试使用新的MIME对象，来自请求创建时的稳定导出快照，保留既有格式过滤/原始MIME/图片及颜色类型。Qt公开API没有HRESULT，日志使用“未确认发布”，不假定所有拒绝均为剪贴板忙。

固定发起时的前台和目标HWND/PID/TID；窗口失活/关闭、Esc、新请求、目标身份变化或等待期间剪贴板序号变化即取消。序号只作保守取消线索，不证明成功，也可能因延迟渲染导致保守取消。主事件循环继续响应；原生Qt/OLE调用本身的耗时仍受平台影响。取消已进入的原生调用不能撤销其剪贴板副作用，但取消后不得发送。

双击、Enter/数字快捷键、纯文本、快速粘贴、详情/预览、链接变体与OCR粘贴均等待完成；成功才隐藏和按快照名称重排。复制入口只发布不发送。耗尽通过现有托盘渠道提示“剪贴板暂时不可用，请重试”，取消静默；Windows拒绝通知或关闭通知时，托盘提示可能不可见。成功请求先终结再隐藏，监听恢复定时器绑定代次。`WindowsPasteSession`接收发布等待之前保存的身份，继续执行发送前原生检查。

## 验证记录

- 基线 `9bb47cb`；过程与日志在 `build/p01e-work/`，执行记录在 `.superpowers/sdd/2026-11-28-p01e-publication-recovery/progress.md`，CSV及全部旧profile保留。
- RED：`p01-run-9c3bd2232e664362b8725aae547f0e31`，旧单次实现无法在两次拒绝后恢复，`transient-publication-recovers`失败。
- 最终GREEN：`a4bf6c2cd3e9400c9be9b5d1f6b1ac55`，Debug构建成功、3项CTest、fixture115/103项、20个原运行文件哈希均通过；`systemClipboardRequested=false`。`git diff --check`通过。此前GREEN `68c45d43`、`f80d625c`仅作为中间证据保留。构建存在既有未使用函数警告（enableBlurBehind等），没有新增编译错误。
- 审查RED：`bf3cb99d1fb04baa9c86c488cddd8e8f`，关闭自动粘贴时无目标被提前拒绝，`p01e-copy-only-completion-is-asynchronous`失败；修复后目标仅在自动粘贴开启时必需。默认双击检查现在明确等待真正的异步失败，不再将无目标的同步拒绝当异步路径通过。
- 独立审查两项P2（仅复制模式、异步UI覆盖）与一项OCR生命周期问题已纳入同一修复；OCR临时窗口成功后恢复close，常驻预览/详情仍hide。短锁新增attempt元数据，必须实际拒绝后再成功，不能只凭锁曾打开就记恢复成功。原生调用中同步销毁整个控制器未找到当前产品可达触发，不声称复现过崩溃；辅助指纹/安装命令复制不属本片条目导出路径。
- 图片检查 `48349e7b` 的失败来自QPixmap把不透明ARGB32转换为RGB32；独立探针确认尺寸和全部像素相同，统一像素格式后的完整图像比较通过（`bf3cb99d`）。保留失败与探针，没有删除图片断言。
- `fd95a3ab` 首次fixture115/0；第二次在第3次拒绝后出现约928ms事件循环间隔，按预算提前失败，精确4次用例失败。具体阻塞来源未追踪；将独立控制器契约放到面板/全文检索UI创建之前，减少共用事件循环干扰，保留精确4次断言与600ms预算，原失败不改写。
- 回归覆盖恢复/耗尽、原始与纯文本MIME、Qt删除对象、请求替换/销毁、前台/目标/新复制/Esc取消、成功hide不取消、旧timer不提前重连、原生调用中取消及超时返回。双击禁止发布时实际UI不隐藏、无发送且历史字节/顺序不变。
- 显式系统入口已增加持续锁耗尽、180ms短租约释放后精确读回、等待中切到真实decoy取消；保留P01d单次锁拒绝和原十轮/末尾ForegroundChanged断言。**本轮未运行这些系统场景**，不能以默认回归代替它们。
- Context7解析仍为`fetch failed`；Qt QTimer/QClipboard官方页面HTTP200已保存。搜索页需要JavaScript，不能用于断言上游版本已修复。未改Qt SDK或系统服务/历史设置。

## 用户之后如何测试

现在无需操作。手动入口已准备好；之后在仓库根目录的 **PowerShell 7** 中运行：

```powershell
./tools/windows/manual.ps1
```

此机器本轮已完成测试构建；若之后重新检出源码或切成普通构建，先运行 `./tools/windows/build.ps1 -WithTests`。不要双击仓库根的旧 `MPaste.exe`。脚本会检查常见剪贴板管理器，若有冲突，按提示手动退出后再启动；不会替你结束日常程序或系统服务。

入口使用新构建，每次创建独立 `build/p01-manual-<id>/手动 profile`，内有设置、历史和日志；预置A/B文本、富文本、蓝色图片4个合成条目。手工模式开启窗口追踪、快捷键 **Win+Alt+V** 和托盘。它先将共享系统剪贴板替换为明确的合成启动样本，确认发布成功后才启用采集；不读取或备份原内容。测试期间只复制合成内容，之后的复制仍会写入这份隔离历史。启动种子可能成为第5条记录，因此按内容选择A/B，不按固定位置猜条目。

建议先做前三步，几分钟即可；每次操作前都先点目标文档，再按Win+Alt+V，松开快捷键后选择：

1. 打开一个普通权限的记事本空白文档。首次显示面板时按Esc收起，点记事本正文，再按 **Win+Alt+V** 唤起；双击 `P01e-A-中文`，应向记事本插入完整内容且恰好一次。
2. 清空目标文档，再从目标唤起面板，单击 `P01e-B-第二条` 后按 **Enter**。交替A/B数次，必须每次都与所选一致，不能残留上一条。也可按Alt查看卡片编号，用 **Alt+对应数字** 单独测一次。
3. 从目标唤起面板，对某条使用界面的“复制”操作；目标不能自动出现文字。返回记事本手动Ctrl+V，才应出现所选完整内容。
4. 选中富文本条目，用 **Ctrl+Enter** 纯文本粘贴，应为 `P01e 富文本` 和 `第二段` 两行；需要检查原格式时使用支持富文本的空白编辑器，正常Enter应保留第一段粗体。记事本只能检查正文，不能验收格式。
5. 对预览（选中后Space）、详情和快速粘贴入口分别检查完整正文与仅一次插入；图片在支持图片粘贴的空白编辑器中应为120×80蓝色图块。不方便测的入口记“未测”。
6. 如果确实出现可见的发布等待，按Esc或切到另一空白文档；取消后两个文档都不能出现晚到内容。未出现等待则记“未测”，不能据普通Esc隐藏宣称等待取消通过。持续不可用时应保留面板、不给目标输入旧内容、不重排历史，并尝试显示失败通知。
7. 结束时右键系统托盘中的 **MyPaste 手动验收** 图标，选择 **Quit/退出**。Esc只隐藏面板，不会结束测试监听；托盘图标可能位于系统隐藏图标区域。

终端给出本轮 `session.json` 和目录路径；`manual-results.md`已留出记录表，日志在 `手动 profile/logs/MPaste.log`。出现问题时告诉我“本轮目录、哪一步、预期/实际、时间”即可，无需截图或真实剪贴板内容。若启动即退出，查看同目录日志：可能是合成种子未确认发布、快捷键注册失败等，不能算粘贴验收失败或通过，也不要连续盲跑。

只想准备文件而不启动桌面时可运行 `./tools/windows/manual.ps1 -PrepareOnly`。其 `prepared` 状态和真实启动的 `started` 状态都不等于验收通过；最初实现仅执行PrepareOnly，后续手工启动见下文记录。

这些手工步骤验证产品体验，无法保证人为制造短暂/持续占用或精确覆盖600ms边界。需要严格占用证据时，可由用户在仓库根的PowerShell 7中自行运行；这不是本轮要求用户立即执行的步骤：

```powershell
./tools/windows/verify.ps1 -SystemClipboard
```

它会检查其他剪贴板管理器，使用独立合成profile；看到接收窗口后点击一次“开始验证”，随后约15秒不打字、不切窗。报告自动保留，无须截图。脚本可能因为真实前台/通知/占用等环境条件失败；失败应读取报告定位，不自动重跑、不降低断言。共享系统剪贴板将留下合成内容，原内容不会被读取或备份。

只有当前版本受控正文、decoy空内容、取消与占用场景有完整证据后，才能将联合桌面验收标记完成；手工成功不与旧报告拼接成完整通过。

## 手动入口实现验证（2026-11-28）

- 新增测试专用interactive权限及纯准备入口；参数RED 25通过/1失败 → GREEN 26/0。普通运行路径与自动profile桌面权限分别保持原约定。
- PrepareOnly首次 `cedd0af4` 暴露主题初始化先创建INI导致新目录被误拒绝；保留拒绝覆盖断言，将合成准备移至主题初始化前。修正后 `1fe0aca6` 创建4样本和Ctrl+Alt+P，未启用桌面/系统剪贴板。
- 中间默认回归 `c44c664b6ba44bb6bd487fc783600582` 通过，但无测试宏检查仅看退出码2，可能被缺少receiver协议参数掩盖。已加具体拒绝诊断断言；`4198cd73` 的qCritical未出现在重定向输出，改为标准错误后 `381e5c1e`通过，旧报告保留。
- 独立审查发现纯准备命中同profile运行实例时会发送show并成功返回；`profile-review-red.txt`复现退出0。现在次实例明确拒绝准备，app-less IPC持有者+offscreen子进程断言退出2、具体诊断、无show/toggle消息、无新增设置/样本。
- 最终默认回归 **`65372e57e94b44aba7910e028119a60c`**：Debug构建、3项CTest（profile27项）、115/103 fixture、非法参数/非测试宏具体拒绝/离屏重复准备不覆盖、20原运行文件哈希通过。`manualPreparationVerified=true`，`systemClipboardRequested=false`，`manualDesktopAcceptance=not_run`。脚本PrepareOnly最后一次 `2e55f9d4`成功，所有真实桌面路径仍未运行。
- 审查保留一项轻微限制：`session.json`的sourceChanges不列未跟踪源码，提交前的记录不能还原完整源码快照；二进制SHA256已保留，交付版本由本次Git提交标识。常见管理器检查并非穷举，未识别监听器仍可能影响后续手测；既有发布恢复全面正确性仍须联合桌面证据。
- 过程文件在 `build/p01e-manual-work/`、所有 `build/p01-manual-*` 和对应验证目录；CSV/执行记录继续保留。真实热键、托盘显示、目标正文和占用恢复尚待用户实际启动验收；本节不将P01d/P01e勾选完成。

## 用户手工反馈（2026-11-29）

该次手测使用提交 `5d74b2f`。用户要求继续后，启动隔离run `p01-manual-aa4ab8aa589c495e8e3d96c42e4ba4d3`；默认Ctrl+Alt+P注册失败，应用按既定规则退出3。独立原生注册探针返回1409（ERROR_HOTKEY_ALREADY_REGISTERED），不能据此认定某个具体程序占用。Ctrl+Alt+Shift+P也冲突；Ctrl+Alt+Shift+M探针成功后立即释放，随后只修改本轮独立INI并启动，进程67692，日志确认interactive和desktopIntegration为true。原失败 `session.json`、配置备份及 `manual-relaunch.json`保留；没有修改日常配置或业务代码。

用户原话：“我试了，可以enter之后可以粘贴图片、文本。”据此记录 **Enter粘贴文本和图片的手工观察通过**；未得到精确轮数、所有格式或其他入口的证据，不扩大为整体验收。当前短锁恢复、长期拒绝、等待取消、当前十轮精确正文/decoy检查仍待验证，P01d/P01e保持未完成。

用户希望改为 **Win+Shift+V**。本机原生探针使用MOD_WIN|MOD_SHIFT、VK_V，返回1409，未成功注册，因此尚未切换，现有Ctrl+Alt+Shift+M继续保留。未发现正在运行的PowerToys/AdvancedPaste，不能将冲突归因给PowerToys；占用来源尚未确定。MyPaste现有设置支持Meta修饰键且注册失败会回滚，待确认释放该组合后可通过设置更改，不需要为了此偏好替换粘贴实现。

原生API契约已通过Context7核对微软[RegisterHotKey](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-registerhotkey)文档；网页搜索返回内容与该组合相关性不足，不能作为占用归属依据。探针及用户反馈只保存在本轮目录的 `win-shift-v-probe.txt`、`user-feedback-20261129.json` 等文件，不读取真实剪贴板正文。

随后用户反馈Win+Shift+V按下后无可见反应。进一步直接读取微软[Windows键盘快捷方式](https://support.microsoft.com/en-us/windows/keyboard-shortcuts-in-windows-dcc61a57-8ff0-cffe-9796-cb9706c75eec)官方页，HTTP200，页面明确列出“Windows key+Shift+V — Cycle through notifications”。因此该组合有系统通知用途，无明显窗口变化不足以判断空闲；该文档与本机1409结果一致，但不声称直接枚举了持有注册的内部线程。

接近的备选Win+Alt+V（MOD_WIN|MOD_ALT、VK_V）原生探针注册成功、立即释放成功，没有注入输入或改变系统配置。该候选尚未应用到MyPaste，仍保持当前Ctrl+Alt+Shift+M，等待用户选择。官方页面、精确摘录、搜索结果及探针在本轮目录的 `windows-keyboard-shortcuts-*`、`win-alt-v-probe.txt`、`shortcut-investigation-20261129.json`保留；网页搜索结果相关性不足，结论以直接官方页面及原生探针为据。

## 快捷键与图标交付更新（2026-11-30）

用户随后批准Win+Alt+V并要求更换图标，又明确退出旧实例、授权更新。新手工种样、脚本和活跃指南已同步Win+Alt+V（Qt配置为Meta+Alt+V），窗口/托盘/EXE资源已更新。原隔离profile的6条合成历史保留，新构建于00:23启动为PID46096；启动日志确认interactive和desktopIntegration为true。

默认隔离回归 `01c673ec9c4f485b8734e311aa8e31dd` 三项CTest、115/103 fixture及20原运行文件哈希通过，PNG/ICO/PE一致性和独立审查通过。实际快捷键唤起与真实托盘显示仍待用户观察；本次未执行系统十轮、短锁/长锁/等待取消，不据此将P01d/P01e标为完成。详情及启动证据见 [P01f/P01g验证记录](p01fg-shortcut-icon.md)。

## 联合验收设施修复（2026-11-30 P01e1）

只读审计确认恢复场景复位重复发送第1轮prepare，receiver按严格递增规则必然拒绝，后续场景无法完成；现改用同身份、已握手、无持锁的`reset-round`，原prepare规则和十轮精确读回不变。切窗前还需排除已取消但完成回调仍排队的窗口；真实控制器回归已RED→GREEN证明该前提不能伪通过，详见 [P01e1验证记录](p01e1-receiver-reset.md)。

新构建在`build/p01e-reset-build`，原手工PID46096及`build/MPaste.exe`保留。最终默认`9523a56972af4f708af2b27bf9c1091a`三项CTest/119+107fixture/20原文件哈希通过；本轮未执行真实系统测试。下一次经用户准备后应运行`./tools/windows/verify.ps1 -BuildDirectory 'build/p01e-reset-build' -SystemClipboard`，不能用旧build目录的v3测试设施代替本次修正。先从托盘退出手工实例，再在接收窗口点击一次开始；没有准备好前不启动，不用默认回归拼接桌面验收。
