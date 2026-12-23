# P02应用接口与QML适配验证

## 2026-12-15 悬浮队列与输入焦点

`quickFloatingStackConfirmsEachConsumption` 在私有 Win32 桌面核对浮窗的不激活样式、鼠标激活消息返回值和同线程输入框焦点，并用内存后端检查逐项消费。与设置及三项队列契约合跑，原生与离屏各 7 通过、0 失败、0 跳过。全量离屏 287 通过、0 失败、7 跳过，基础 CTest 四项通过。详见[验证条件和证据](paste-stack-focus-2026-12-14.md)。本次未测试真实快捷键、EmEditor 或跨进程正文接收，P02 桌面验收仍保留。

P02f6同来源应用卡片品牌色的方案、截图与定向回归见[独立记录](p02f6-source-brand-color.md)。本切片只验证Quick卡片呈现，不覆盖P02中的真实快捷键、EmEditor正文焦点或系统粘贴验收。

P02g Quick面板可反向收起动效与定向回归见[独立记录](p02g-motion.md)。

## 2026-12-04 用户桌面反馈与剩余状态

用户确认 Esc 可关闭面板，中文输入法提交后能够搜索到样本，其他应用按 Enter 粘贴有效。问题只出现在 EmEditor：按全局快捷键后插入光标跳到文件/编辑菜单，关闭面板后没有恢复。用户明确要求暂不复测该焦点问题，当时要求后续切片以功能实现优先。2026-12-06 用户已将顺序修订为先样式、再功能，当前按[切片清单](../superpowers/plans/2026-12-06-paste-remaining-slices.md)执行。

Quick 与 Widgets 两轮同 profile 历史恢复、原始 MIME 跨进程读回已有 2026-12-02 隔离报告。P02 仍待物理确认 `Ctrl+Win+Shift+V`，以及停止后的原生等待取消/晚到发送边界。EmEditor 焦点仍按用户要求保持未复测。此前三轮短锁恢复联合回归未收敛，按排错上限暂停，不将较早成功报告扩展为当前通过。

## 2026-12-02 原生粘贴等待 Esc 取消

`WindowsPasteSession` 现在在原生焦点恢复/按键释放等待期间检查 Escape；按下后以 `Cancelled` 完成本次会话，不发送粘贴组合。新增 `escapeCancelsModifierWaitWithoutSending` 行为回归，修复前精确失败为 `ModifiersTimeout`，修复后单项通过；完整 `paste_focus_tests.exe` 结果为 24/0。

Quick ON 的 `MPaste` 目标构建通过。构建输出包含 Qt 6.11.2 的弃用 API、未使用函数和未检查 `qWaitFor` 返回值警告。验证使用注入边界，没有启动桌面面板或访问系统剪贴板。真实快捷键、EmEditor 焦点、目标正文粘贴与同 profile 重启仍待桌面复核，P02保持未勾选。

## 2026-12-02 原生剪贴板导出与重启回归

Windows 热键映射修复已覆盖 F1–F24、常见导航键、PrintScreen 和未知键，PrintScreen 的回归先以错误的 `VK_PRINT` 失败，再改为 `VK_SNAPSHOT` 通过。`Win+Shift+F12` 的原始问题来自 Qt 特殊键枚举直接传入 `RegisterHotKey`，具体实体快捷键与 EmEditor 复核状态见下文。

新增 `verify.ps1 -NativeClipboard`，通过实际 Quick/Widgets 发布入口导出三个合成历史条目，分别验证中文、完整 HTML、转纯文本和图片。每次发布启动独立读回进程，读取前核对发布 PID 与序号，读取后再次核对 PID，按全部文本、HTML、自定义 MIME 和图片像素摘要比较。同一 profile 第二轮只回读已有历史。

| 构建 | 最终报告，位于对应 build/p01-verification 下 | CTest | 应用契约 | 原生读回 |
|---|---|---|---|---|
| Quick ON，Quick/Widgets 两宿主 | `p01-run-bb96ce731b8147bc902c7e1dd13e5331/summary.json` | 4/4 | 68/0 | 16/16 |
| Quick OFF，Widgets | `p01-run-6c6929f76093484aaf663c14e6285065/summary.json` | 4/4 | 23/0 | 8/8 |

两份汇总均为 `passed=true`、`systemClipboardRequested=true`、`nativeClipboardRequested=true`、`nativeClipboardExportsVerified=true`、`nativeClipboardRestartVerified=true`、`systemPasteRequested=false`。20 个原运行文件哈希未变，结束核验 MPaste 和 paste_receiver 进程均为零。系统剪贴板保留合成内容，原值未读取或备份。

首次原生 HTML 比较发现 Qt 6.11.2 在 Windows CF_HTML 读取路径中返回带 `StartFragment`/`EndFragment` 注释的完整 HTML。测试据精确版本源码比较全部转换后字节，覆盖第二段正文与自定义 MIME。源码证据保存在 `build/p02-work/qt-6.11.2-qwindowsmimeregistry.cpp`。[Qt 6.11.2 官方源码](https://code.qt.io/cgit/qt/qtbase.git/plain/src/plugins/platforms/windows/qwindowsmimeregistry.cpp?h=6.11.2)

Widgets 首轮四项原生读回均成功，但汇总脚本将单宿主列表展开为字符串，首次种子断言错误比较了单个字符。使用显式数组后完整复跑通过，失败证据保留在 `p01-run-0c903f676e4744fc905a8795b077aee9`。默认契约另覆盖五种缺许可/冲突入口，均在设置和宿主初始化前退出 2。

原生导出检查关闭自动粘贴，目标编辑器中的前台恢复、实体快捷键及等待取消仍待继续完成，P02 保持未勾选。复跑命令如下。

```powershell
./tools/windows/verify.ps1 -BuildDirectory 'build/p02-qml-build' -NativeClipboard
./tools/windows/verify.ps1 -BuildDirectory 'build/p02-widgets-build' -NativeClipboard
```

## 2026-12-02 当前工作树回归与原生窗口复核（未完成）

- Quick ON 当前工作树构建通过。`tools/windows/verify.ps1`默认隔离验证通过，报告为`build/p02-qml-build/p01-verification/p01-run-3c00bae838344e41918bfe56395c6a2f/summary.json`；4项CTest通过且`systemClipboardRequested=false`。随后Widgets OFF构建及默认回归也通过，报告为`build/p02-widgets-build/p01-verification/p01-run-5d0c89b90874460784c11822669ebf81/summary.json`，4项CTest全通过且20个原运行文件未变。
- 独立重跑`application_contracts`为1/1通过。当前测试profile的`artifacts/application-contracts.txt`记录62项通过、0失败，包括`independentQuickHostRendersAndDefersImeSearchAndFailedPaste`的合成输入法预编辑契约，以及窄屏选中导航标题和键盘可达性契约。
- 2026-12-02继续核对时，Quick build下4项CTest全部通过，耗时15.15秒；该结果仍不覆盖真实桌面输入和粘贴。
- `p02.ps1 -PrepareOnly`准备的新合成profile为`build/p02-qml-build/p02-manual-7f0394c09bb64548b3c6265ad0f680d8/synthetic-profile`。截图证实测试面板确实曾显示；2026-12-02再次启动Quick后，PID63024报告有效主窗口句柄7669956和标题`MyPaste — Qt Quick`，运行日志也记录窗口可见。CUA的`listWindows`仍未列出该窗口，`getApp({windowId:7669956})`返回窗口不存在，因而无法经桌面自动化取得可交互截图或发送真实IME输入。这是自动化窗口绑定限制，不能据此判定产品失败。
- 随后尝试独立的Windows桌面入口`@oai/sky`，本轮Quick PID64088启动后，其`list_apps`与`list_windows`仍未返回该窗口。两个入口都没有可绑定的目标窗口；PID63024与PID64088均已核验后关闭。
- 两个自动化入口均未能绑定Quick顶层窗口，PID63024与PID64088已关闭；此前真实IME和其它原生矩阵仍待用户手测。P02继续未勾选。
- 用户提出可由其手工操作完成桌面测试。为避免复用此前启动后可能捕获后续剪贴板变更的profile，本轮重新运行`p02.ps1 -PrepareOnly`，创建干净profile `build/p02-qml-build/p02-manual-2bb51260501a4acca5ac68f3c7600f89/synthetic-profile`；只生成4条已知合成样本，未打开窗口、未启用监听器或改写系统剪贴板。启动命令如下；启动时会把Windows共享剪贴板写为合成种子，测试结束从测试托盘选择退出。

```powershell
./tools/windows/p02.ps1 -BuildDirectory 'D:\Projects\Cpp\MyPaste\build\p02-qml-build' -Ui quick -ProfileDirectory 'D:\Projects\Cpp\MyPaste\build\p02-qml-build\p02-manual-2bb51260501a4acca5ac68f3c7600f89\synthetic-profile'
```
- 用户2026-12-02手测报告：Esc可关闭面板；真实中文输入法提交“中文”后能搜索到`P01e-A-中文`。按Win+Alt+V时EmEditor插入光标离开正文，Quick关闭后焦点仍位于文件/编辑等菜单；用户明确说明粘贴本身正常，其他应用Enter粘贴可用。PID41480已关闭，剪贴板可能仍保留合成启动样本。当时源码仅用`RegisterHotKey`接收全局组合，并在Alt松开后打开Quick；“Alt+V触发EmEditor菜单”仍是假设，未改动产品代码。后续已补充的目标焦点恢复见下文。
- Quick 的 Windows 隐藏路径现在仅在面板仍是原生前台时恢复唤起目标，并校验 HWND、PID、TID，避免失焦后切换到其他应用时抢回焦点；发布成功隐藏仍由粘贴会话负责恢复。隔离 profile 和 EmEditor 上的 Esc 后正文焦点尚未复验。
- **2026-12-02 当前系统粘贴回归**：Quick ON 构建及 `application_contracts` 通过。三次已完成握手的 `verify.ps1 -SystemClipboard` 均在 P01e 短租约恢复场景失败，报告为 `p01-run-630ff0ea01c84cd9b800129ed6591a41`、`p01-run-83abf5d02e73491a94d59a90bc2085a0` 与 `p01-run-21d2f68101624374a8f8a59f818d09ec`。40ms 租约下第2次重试发布成功并报告 Sent，但受控编辑器仍为空且没有输入事件；180ms 与120ms租约下第3次重试的原生剪贴板调用分别阻塞722ms及754ms，超过600ms预算并失败。三轮的单次持锁拒绝、持续锁耗尽与等待时切换到 decoy 均通过，十轮正文阶段尚未开始。另有两次握手超时，没有执行粘贴。此前2026-11-30同构建联合报告 `build/p01e-reset-build/p01-verification/p01-run-e1e7837c490b4134b93b45daa4d0e255` 曾以180ms租约通过3次恢复、10/10读回及末尾切窗拒绝。当前运行环境的剪贴板阻塞原因尚未确定。按三轮排错上限暂停该诊断分支；运行摘要和诊断保存在各 `build/p02-qml-build/p01-verification/<runId>/`，本轮结束时的系统剪贴板为合成样本，原值未读取或备份。
- 为区分快捷键菜单冲突与Quick焦点恢复，本轮另建干净诊断profile `build/p02-qml-build/p02-manual-94097625f9d74dc1be62d5a6efa6c512/synthetic-profile`，将快捷键改为`Meta+Shift+F12`（Win+Shift+F12），不含Alt。只改隔离profile的`settings.ini`和标记，4条样本未变，未启动桌面或改写系统剪贴板。若用户愿意，可用它在EmEditor空白文档中对照菜单/插入焦点；不要改日常快捷键配置。
- 2026-12-02用户报告该快捷键不能唤起面板。隔离进程确实占用了 `MOD_WIN|MOD_SHIFT` 与 Qt 编码的 `Qt::Key_F12`，而 Win32 探针仍能注册正确的 `VK_F12`，错误点是 `HotKeyManager` 把 Qt 特殊键值原样传给 `RegisterHotKey`。新增映射契约先以7项失败复现，再通过。
- 修复后Quick和Widgets两种Windows测试构建、默认隔离验证均通过。最新验证目录分别为 `build/p02-qml-build/p01-verification/p01-run-8e3a91d9638b4602ba5311fd25eb0dfe` 和 `build/p02-widgets-build/p01-verification/p01-run-f2529ddaeb0f4ceab3d2e26fa9c52147`，两份报告均为 `passed=true` 且 `systemClipboardRequested=false`。新profile `build/p02-qml-build/p02-manual-697ea07d318e4e47b97413ee34b52fc7/synthetic-profile` 用于实际Quick运行；正确组合在应用运行时返回重复注册错误1409，向其线程投递 `WM_HOTKEY` 两次后面板可见状态依次变为隐藏、显示。PID 62472 已结束。此处验证了 Win32 注册及应用事件处理，未模拟物理 Win 键输入。
- 该手测入口启动时把共享Windows剪贴板替换为合成种子，原值未读取或备份；目前系统剪贴板保留合成内容。物理 `Win+Shift+F12` 和 EmEditor 编辑焦点仍需按下方手测步骤确认。P02 保持未完成。
- 用户随后要求试 `Ctrl+Win+V`。原生 `RegisterHotKey(MOD_CONTROL|MOD_WIN, VK_V)` 在测试进程启动前后均返回错误1409。微软当前快捷键表将该组合列为打开声音输出设置，与本机占用结果一致。Context7 的 Win32 文档确认重复组合通常无法注册；另经网页搜索及微软官方原页交叉核对。原页同时注明 F12 为调试器保留，因此后续手测使用字母组合。
- 本轮自行选择 `Ctrl+Win+Shift+V` 作为隔离候选，将既有合成 profile `p02-manual-f90b5b61e6d64300807610f75374b06f/synthetic-profile` 的设置及标记同步为 `Ctrl+Meta+Shift+V`。该候选在启动前可注册且成功释放，Quick PID24080运行时重复注册返回1409，结束后再次可注册且成功释放。已核验 PID24080退出、当前MPaste进程数为0。证据保存在 `build/p02-qml-build/p02-manual-649f0c5e9952428b930c1cc5f140fe2a/ctrl-win-v-probe.json`，此结果只覆盖注册与释放。
- 启动通过现有 `p02.ps1` 执行，共享剪贴板再次写入合成种子。受 computer-use 技能的Windows键自动输入限制，实体组合键、Esc后的EmEditor正文焦点仍待用户手测。当前工具没有 `update_plan`，进度继续在根目录CSV中跟踪。

2026-11-30 P02b收尾更新：工具栏与导航、一次独立审查及集中修复完成，最终Quick36/0、Widgets14/0，各4CTest/119+107fixture/20原运行文件哈希通过。旧31/1已定位为测试鼠标/滚轮时钟混用，未放松可达或完整ID断言；原P02真实桌面矩阵仍未完成。当前美化版构建与PrepareOnly入口为`build/p02b-ui-build`，使用方法见[P02b验证](p02b-toolbar-navigation.md)，下方旧P02入口作为当时的对照记录保留。

2026-11-30。12行方案已批准，实现基线283c95b；P01d/e用户联合通过仍为e1e7837c，不重跑/覆盖。本片实现、独立审查修复及隔离验证已完成，真实桌面尚未验收，P02保持未勾选，不进入P03。

2026-11-30 UI优先更新：用户先后启动Quick/Widgets并明确Widgets在底部，旧普通窗口属于Quick。获批P02a为Quick加入底部无边框外壳与独立苹方排版，新增几何/字体/合成布局及短卡片滚轮查看契约；P02b工具栏现已完成实现/隔离验证，后续P02c/d继续类型卡片和整屏视觉，P02真实IME/前台/MIME矩阵仍未验，不以截图自动勾选。见[P02a](p02a-panel-typography.md)。

## 范围

固定Qt6.11.2/MinGW13.1，bootstrap -WithQuick下载官方Declarative并核对SHA-1、记录SHA-256。默认关闭Quick，独立两build。sessions共享service/model与数据规则，application共享采集/发布/原生会话/OCR/同步；Widgets兼容，Quick独立顶层。稳定ID、MIME留C++、安全角色、版本化有界QImage缓存。发布确认后才隐藏/发送/重排。

## RED/GREEN

过程保留于build/p02-work和.superpowers/sdd/2026-11-30-p02-qml-application-adapter。

| 记录 | 结果（含init/cleanup） |
|---|---|
| red-profile | 4项缺实现失败，不把配置错误算行为RED |
| roles-cache-red-dfcf67ce → roles-cache-green-12723258 | 角色/图片版本容量，RED→6/0 |
| application-red-41734165 → application-green-c6a05aac | 所有权/稳定ID/MIME/拒绝不重排，RED→8/0 |
| host-capture-red-d8e724ee → host-import-path-check-1735d931 | 跨宿主升级/QML/IME，RED→10/0 |
| boundary-startup-red-3b7e9a8f → boundary-startup-green-9197db67 | sourceModel间接暴露/微小图片项数/实际CLI，RED→12/0 |
| view-policy-red-557575bd → compatibility GREEN | 首项时间/收藏跨逐出/分页待保存/离屏字形4项RED，修复后16/0 |
| second-page-red-b598bdcb → second-page-green-final-6ec33f5d | 55条磁盘历史第二页捕获不提前清行；RED→17/0 |
| shift-enter-red-ad5d5c58 | 真实Main.qml搜索焦点Shift+Enter参数RED，纳入下行最终GREEN |
| review-fixes-red-942f6265 → review-fixes-green-4ff22d03 | 首次采集/Shift+Enter/轻图片/保留期，17/4→21/0 |
| repeat-ctest-red.txt → qml-repeat-ctest-green.txt / widgets-repeat-ctest-green.txt | 唯一板块名隔离持久化场景；两配置重复application_contracts均通过 |

独立只读审查发现5项P2，无P0/P1；第二页问题另计，全部修复并有行为回归。搜索按键使用真实QML与QTest，仅替换发送边界；首次采集仅替换OS monitor输入，真实装载、去重、保存照常执行。持久化场景用UUID板块名保留旧数据而不污染复跑。审查报告保留于`.superpowers/sdd/2026-11-30-p02-qml-application-adapter/review-final.md`，最终修复对应上表，无延后小项。

两次客户端链接中断分别留下全零头95,550,528及94,968,834字节EXE，保留为`build/p02-qml-build/MPaste.interrupted-20261130-132641.exe`及`MPaste.interrupted-20261130-142705.exe`；重新链接恢复，不记产品正文粘贴失败。

## 最终隔离结果

| 配置 | 默认报告（均在对应build/p01-verification下） | 应用契约 | CTest | fixture两次启动 | 根运行文件 |
|---|---|---|---|---|---|
| Quick ON | p01-run-9b98e91087794c93b449b80a39b96ce2/summary.json | 21/0 | 4/4 | 119+107，零失败 | 20个哈希未变 |
| Quick OFF / Widgets | p01-run-66d02803193848d7a66402138873b0ee/summary.json | 14/0 | 4/4 | 119+107，零失败 | 20个哈希未变 |

两报告均为`passed=true`、`systemClipboardRequested=false`、`manualDesktopAcceptance=not_run`。两配置在默认CTest后再次执行application_contracts均通过；详见`build/p02-work/final-suite-evidence.json`和两份repeat-ctest-green日志。构建/验证日志为该目录的quick-reviewed与widgets-reviewed文件；测试结果不扩展为系统剪贴板验收。

真实main子进程离屏启动显示三条合成卡片，断言无Widgets顶层；已查看`build/p02-qml-build/p02-contract-profile/startup-child-c7f71d59484246d7890aeb7c4c1d237f/artifacts/quick-startup.png`，中英文可读。此图仅是P02最小界面与字形检查，不是正式Paste视觉或真实桌面验收。

`build/p02-work/final-boundary-check.json`记录7项真实子进程CLI退出2（Quick OFF请求Quick、非法/重复/缺值宿主、smoke/契约缺profile及smoke宿主错误）和3项手工脚本拒绝（profile越界、无标记、OFF构建）。PrepareOnly复用4条样本后，历史/INI/标记文件前后哈希一致；未启动桌面或系统剪贴板。补查脚本最初两次断言分别误匹配诊断文本、选用了build外的无标记路径，已校正验证脚本；产品拒绝行为未改。

## 自动命令

```powershell
./tools/windows/build.ps1 -WithTests -BuildDirectory 'build/p02-widgets-build'
./tools/windows/verify.ps1 -BuildDirectory 'build/p02-widgets-build'
./tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory 'build/p02-qml-build'
./tools/windows/verify.ps1 -BuildDirectory 'build/p02-qml-build'
./tools/windows/p02.ps1 -PrepareOnly
```

默认verify不访问系统剪贴板；Quick CTest软件/offscreen。qt.conf和手工入口提供导入路径；发布包扫描已接线，包未验收。

## 桌面待验

p02.ps1 -PrepareOnly只种4条合成样本并保留JSON/手测表/启动命令。用同ProfileDirectory分别-Ui quick/widgets启动，切换前托盘退出；实际启动会替换共享剪贴板为合成种子，输出该profile中配置的快捷键，开放托盘/追踪，先手动退出冲突管理器。

## 物理快捷键与 EmEditor 手测

当前已准备的隔离 profile 设置为 `Ctrl+Win+Shift+V`，来源为 `build/p02-qml-build/p02-manual-0c505c2c821c400b8789156c495f487e/synthetic-profile`。启动会把系统剪贴板写为合成种子：

```powershell
./tools/windows/p02.ps1 -BuildDirectory 'D:\Projects\Cpp\MyPaste\build\p02-qml-build' -Ui quick -ProfileDirectory 'D:\Projects\Cpp\MyPaste\build\p02-qml-build\p02-manual-0c505c2c821c400b8789156c495f487e\synthetic-profile'
```

当前用户设置和 Windows 新配置默认快捷键为 `Ctrl+Win+Shift+V`。面板启动后先按 Esc 隐藏，切到 EmEditor 空白文档并点击正文确认插入光标，按快捷键唤起面板后再按 Esc，输入一个测试字符以确认正文焦点。此路径已增加 Windows 原生目标焦点恢复，但仍需实体复验。另一次唤起后搜索“中文”并按 Enter，确认粘贴位置。结束时从测试托盘选择退出，Esc 只隐藏面板。记录物理按键是否唤起、Esc后的焦点位置以及Enter的粘贴位置。

本轮已准备的profile及使用方法（先退出冲突实例；第二次启动前从托盘退出第一个宿主）：

```powershell
$profile = (Get-Content -LiteralPath 'D:/Projects/Cpp/MyPaste/build/p02-work/prepared-profile.txt' -Raw).Trim()
./tools/windows/p02.ps1 -Ui quick -ProfileDirectory $profile
# 对照时先退出Quick，再执行：
./tools/windows/p02.ps1 -Ui widgets -ProfileDirectory $profile
```

profile为`build/p02-qml-build/p02-manual-1bbbbf1e4592426aa16b4c799c0a29df/synthetic-profile`；初次session.json仍为prepared/not_run、无PID，每次实际启动另留session与manual-results，不自动判通过。本轮没有启动上述桌面命令。

尚需真实观察：中文IME选词/提交、同profile双宿主、原格式/纯文本/图片读回、唤起前目标、失败/等待取消无晚到发送、重启保留。不把合成事件/截图/旧P01结果写成上述通过。搜索限载入预览，不是P06；最小面板不是P03/P04视觉完成证据。真实历史/配置、根运行包及敏感过滤保持原边界。

## 官方资料

Context7 /websites/doc_qt_io_qt-6无6.11.2专版，明确返回当前；官方网页HTTP200，标题6.12.1，未因此升级。记录build/p02-work/official-docs-check.json。

最终补查Keys/TextInput仍为官方当前6.12.1页，核对BeforeItem、特定键处理与accepted规则；Context7同主题检索在本轮实施期间已执行。两次限定官方域的Bing网页搜索返回无关结果，未作为技术依据；当前客户端无独立web搜索工具，直接HTTP保留搜索和官方原页核对记录于`build/p02-work/official-keys-web-check.json`。无精确6.11.2在线文档覆盖的部分，以固定6.11.2实际构建及按键/预编辑回归为准，不据当前文档声称版本完全相同。

- [图片provider](https://doc.qt.io/qt-6/qquickimageprovider.html)：请求可重入，engine拥有provider。
- [ListModel](https://doc.qt.io/qt-6/qabstractlistmodel.html)：roles和行信号。
- [TextInput](https://doc.qt.io/qt-6/qml-qtquick-textinput.html)：预编辑保护。
- [Keys](https://doc.qt.io/qt-6/qml-qtquick-keys.html)：按键优先级与传播。
- [Controls](https://doc.qt.io/qt-6/qtquickcontrols-styles.html)：Basic样式。
