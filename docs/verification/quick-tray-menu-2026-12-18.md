# Quick 托盘菜单失焦收口

2026-12-18，Windows 11、Qt 6.11.2、MinGW 13.1.0。此切片针对托盘菜单打开期间发生的失焦检查被跳过、关闭菜单后未重新检查的问题。

## 改动

- 测试构建仅允许隔离 profile 且系统剪贴板关闭时，通过 `MPASTE_TEST_ENABLE_QUICK_TRAY=1` 创建 Quick 的 `QSystemTrayIcon` 和上下文菜单。该测试开关不改变 `RuntimeProfile::desktopIntegrationEnabled()`，不注册应用级热键或窗口跟踪；拖拽导出清理仍跳过测试 profile。
- 菜单 `aboutToHide` 后排队重新检查当前展示周期的失焦状态。若菜单打开期间已有收起请求被延迟，菜单真正关闭后面板能完成收起；正常菜单使用期间仍受菜单活动门禁保护。
- `quickPanelStaysVisibleWhileTrayContextMenuIsOpen` 现在打开 Quick 宿主创建的实际托盘上下文菜单和动效子菜单，触发动画样式更改，并验证菜单打开时面板保持可见、菜单关闭后收起且宿主继续存活。

## 验证

- 红测：旧 `aboutToHide` 仅清除菜单活动标志。隔离 offscreen 契约失败于“菜单关闭后窗口仍可见”的断言，进程退出码为 1（QtTest 断言失败，不是进程崩溃）。
- 绿测：同一契约在隔离 offscreen profile 下为 3 PASS / 0 FAIL / 0 SKIP，进程退出码 0。
- 原生 Windows 插件：同一契约用 `QT_QPA_PLATFORM=windows`、隔离 profile、系统剪贴板关闭执行，为 3 PASS / 0 FAIL / 0 SKIP，进程退出码 0；测试进程自行结束。
- 相邻激活周期与方向键契约分别为 3 PASS / 0 FAIL / 0 SKIP、3 PASS / 0 FAIL / 0 SKIP。Quick Debug/Tests 构建和 `git diff --check` 通过。

## 边界

自动化展示由 Quick 宿主创建的系统托盘对象和原生 Windows `QMenu`，但菜单通过测试代码弹出，不模拟 Explorer 托盘图标的物理右键、悬停命中或点击，也没有复现用户机器上的进程崩溃。当前已证实并修复的是“托盘菜单期间跳过失焦检查、菜单关闭后面板仍留在前台/后台”的宿主状态问题；真实桌面上的右键、动效悬停及可见动画仍待验收。

没有启动、关闭或重启日常 MyPaste，没有访问真实剪贴板、历史或配置，没有更新安装版或桌面快捷方式。所有测试 profile、日志和结果位于 `build/quick-interaction-20261218/`。

## 2026-12-18 后续复核与停手

- 接手时源码基线的私有桌面契约 `quickPanelTrayCloseDoesNotHideNewShowCycle,quickPanelTrayHoverKeepsMenuAndPanelAlive,quickPanelStaysVisibleWhileTrayContextMenuIsOpen` 在 `build/contracts-20261215/native-focus-036e77c234f344c9897e15ac190e3031` 失败：周期关闭断言看到 `presentationVisible() == false`，父菜单关闭/子菜单弹出断言看到 `window()->isVisible() == false`，hover 通过。
- 第一轮尝试把 `showCycle_` 改为在各菜单 `aboutToShow` 捕获。构建成功，私有桌面 `build/contracts-20261215/native-focus-8b2808050278402da1bc46b13d3ac481`（SHA-256 `f867f0d1f06fc85210dfbac8fef81e1eb181f6dab11d141799e4b3bec50580bd`）仍为 1 PASS / 2 FAIL，两个 EXPECTED/SAW 与基线相同；没有观察到进程崩溃。按两轮相同核心失败的熔断规则停止。
- 第二个 50ms 菜单代号方案只改在工作区后即被撤销，构建中断于链接阶段，未运行、未采纳；源码恢复为接手时行为。当前 `build/dev/MPaste.exe` 不代表源码最终验证，未安装。
- 后续需要先拿到用户机器上的崩溃/面板消失准确差别与时间序列，或建立能复现 Explorer 物理菜单生命周期的隔离跟踪，再重新制定 Plan Gate；程序化 QMenu 通过不能替代这一证据。

## 下一会话交接

- **Goal & done_when**：找出并修复托盘菜单/悬停后 Quick 面板异常消失的根因；原生隔离契约的展示周期、父菜单/子菜单、hover 及收尾均通过，且不再把断言失败称作进程崩溃。
- **Verification Evidence**：构建命令 `pwsh -NoProfile -File tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/dev -Parallel 1`（第一轮补丁 SHA `f867f0d…` 构建 exit 0）；原生 runner `python3.12.exe build/contracts-20261215/run-native-focus.py --filter quickPanelTrayCloseDoesNotHideNewShowCycle,quickPanelTrayHoverKeepsMenuAndPanelAlive,quickPanelStaysVisibleWhileTrayContextMenuIsOpen`（1 PASS / 2 FAIL；不代表 Explorer 物理点击）；`git diff --check` 曾 exit 0。最终源文件已恢复到本轮接手前状态，第二方案未验证。
- **Touched Files & Undo Tier**：本轮保留的记录仅 `.agent/MEMORY.md`、本 CSV 和本报告（Tier A）；本轮 QuickPanelHost 周期/延迟试验已撤销，先前存在的 QuickHost/契约工作区改动仍未提交，不得整体清理或重置。
- **Dead Ends**：原始基线与一次 `aboutToShow` 周期捕获方案连续得到相同 EXPECTED/SAW，按协议停手；增加 50ms 稳定窗与菜单代号方案未测试且已撤销。需新鲜事件时间线/可重现真实症状，不要从同一断言继续加延迟。

## 2026-12-19 原生托盘路径隔离复现

本轮完成隔离诊断，业务源码修复仍待 Plan Gate。计划工具当前未提供，沿用根目录托盘 CSV 保持单项 `IN_PROGRESS`。

### 构建与环境

- 私有工具链为 Qt 6.11.2、MinGW 13.1.0、CMake 3.31.6。`build/tray-release-20261219/MPaste.exe` 为 `Release + Quick + Tests` 诊断构建，SHA-256 为 `D0775F6F32899E1AE724E74D365AF8A133710C2A00F87BE359758E658D62358D`。
- 首次 `pwsh -NoProfile -File tools/windows/build.ps1 -Configuration Release -WithTests -WithQuick -Parallel 1 -BuildDirectory build/tray-release-20261219` 在 `ApplicationContractsCards.cpp` 因 `cc1plus.exe: out of memory allocating 2582160 bytes` 退出 1。当时系统提交内存约 46.2 / 47.8 GiB。
- 使用同一构建目录，以 `cmake --build build/tray-release-20261219 --parallel 1 -- "CXX_FLAGS=-g0 -Wall -O3 -DNDEBUG -std=gnu++17"` 续编，最终所有目标构建成功，退出 0。此前已完成的单元保留调试符号，续编单元关闭调试符号，均保留 `-O3 -DNDEBUG`。该产物属于诊断构建。
- 探针位于 `build/tray-release-20261219/probe-native-tray.py`，每轮创建独立 profile、TEMP 和私有 Win32 desktop，关闭系统剪贴板、应用热键与日常实例 IPC，仅用测试开关开放托盘对象。

### 默认路径红灯

```powershell
python3.12.exe build/tray-release-20261219/probe-native-tray.py --binary build/tray-release-20261219/MPaste.exe --cycles 1 --platform windows
```

- 原始记录为 `build/tray-release-20261219/native-callback-32b47dcc749f459097ca6ed6f6ad8590/probe.json`，探针退出 1，受测进程退出 `3221226525 / 0xc000041d`。
- 探针向该隔离进程的 `QTrayIconMessageWindow` 重放 `WM_APP+101`，`lParam=WM_CONTEXTMENU`、`wParam=packed screen position`，随后通过原生菜单循环键盘消息定位“面板动效”并进入子菜单。
- 根菜单实际为 Win32 `#32768`。观测到根菜单包含 19 项，动效子项和暂停时长混入根菜单。“面板动效”在位置 12，导航期间约 6.25 秒发生真实进程退出。
- `windows:menus=native` 独立对照也在相同菜单导航退出 `0xc000041d`，记录为 `native-callback-9c5c64f42b8e4ac98314103619ff81d9/probe.json`。
- 默认路径实际加载的插件为 SDK 的 `qwindows.dll`，SHA-256 为 `DADB869692D77613D7575570F7886BEE39F60326508EE9A1A181B920A65CD55B`，与此前 P15ag 故障模块的文件哈希相同。本轮仅记录退出码与模块身份，尚未采集新调用栈或故障 RVA。

### Widgets 菜单对照

```powershell
python3.12.exe build/tray-release-20261219/probe-native-tray.py --binary build/tray-release-20261219/MPaste.exe --cycles 3 --platform windows:menus=none
```

- 原始记录为 `build/tray-release-20261219/native-callback-40e26b89a12b4e5d984836f3e61beebb/probe.json`。同一 EXE、同一插件哈希，探针退出 0，受测进程在正常收尾后退出 0。
- 每轮均观测到独立的 Qt Widgets 根菜单与动效子菜单窗口。通过键盘 Home/Down/Return 依次选择样式 2、3、0，并逐轮读取该隔离 profile 的 `main/panelAnimationStyle`，确认持久化值与选择相符。三轮均在选项生效后关闭菜单并保持进程存活。
- 这条对照只更改诊断进程的平台选项。Windows 托盘手动 `QMenu::popup()` 路由仍是待实现候选。Qt Quick 其他菜单、Explorer 物理右键、鼠标悬停、点击外部收起和键盘打开位置继续需要覆盖。

### 官方实现与候选范围

Context7 在当前工具集中不可用，本轮查询 Qt 官方版本源码。Qt 6.11.2 Windows 后端先发射 `activated(Context)`，随后才根据已绑定菜单决定是否进入 native tracking。手动弹出 Widgets 菜单具备受支持的事件入口。[Windows 托盘实现](https://code.qt.io/cgit/qt/qtbase.git/tree/src/plugins/platforms/windows/qwindowssystemtrayicon.cpp?h=v6.11.2)

Qt 对 native menu 的默认选择会缓存首次探测结果。`windows:menus=native` 与 `windows:menus=none` 可用于强制对照。初版探针只识别 `#32768`，其 Debug 基线超时不能证明回调丢失或 Shell 初始化失败。[菜单选择](https://code.qt.io/cgit/qt/qtbase.git/tree/src/plugins/platforms/windows/qwindowstheme.cpp?h=v6.11.2) · [平台选项](https://code.qt.io/cgit/qt/qtbase.git/tree/src/plugins/platforms/windows/qwindowsintegration.cpp?h=v6.11.2)

候选根因位于 Qt 的托盘 QMenu 到 QPlatformMenu 桥接。上层递归创建各子菜单，Windows 托盘的 `createMenu()` 缓存菜单对象，结合原生根菜单混入所有子项和递归路径崩溃，需要进一步核对运行时平台菜单对象身份。当前证据支持优先验证 Windows 托盘手动 Widgets popup，具体内部对象缺陷仍保留不确定性。[递归桥接](https://code.qt.io/cgit/qt/qtbase.git/tree/src/widgets/util/qsystemtrayicon.cpp?h=v6.11.2) · [原生菜单处理](https://code.qt.io/cgit/qt/qtbase.git/tree/src/plugins/platforms/windows/qwindowsmenu.cpp?h=v6.11.2)

### 本轮交接

- **Goal & done_when** 本轮默认授权的隔离复现已得到红灯与路径对照。`QUICK-INTERACTION-TRAY-1` 保持未完成，后续需确认实现方案，随后让默认 Windows 路径覆盖相同输入并保留菜单、偏好和显隐契约。
- **Verification Evidence** 诊断 Release 构建最终退出 0，默认 native 和强制 native 的受测进程均退出 `0xc000041d`，Widgets 对照三轮实际保存 2/3/0 并正常退出。完整 CTest 本轮 `not run`，独立审查结果待回收。
- **Touched Files & Undo Tier** 本轮业务源码改动为零。新增诊断脚本与运行记录位于 ignored build，治理记录更新于本报告、项目 MEMORY 和托盘 CSV，属 Tier A。桌面交付仍为 P15ag。
- **Dead Ends** 初版只识别原生窗口的探针超时，随后修正观测范围。首次 Release 编译内存不足后通过关闭续编单元调试符号恢复。可见测试只观察了空 profile 面板，检测到其他桌面操作后停止输入，受控实例在计时结束后正常退出 0。Explorer 物理菜单输入尚未执行。

### 2026-12-19 复测校正与独立审查

- 为消除 `--show` 的 `singleShot(0)` 时序差异，探针现等待同一隔离进程的可见 Quick 面板后才开始菜单 cycle；默认 `windows` 仍在清理前记录 `exitBeforeCleanup=3221226525`，窗口枚举为空，退出事实不变。
- `windows:menus=none` 对照现为同一进程内连续 3 个 cycle，不是 3 次冷启动；三轮仍分别保存 `panelAnimationStyle=2/3/0`，最终进程正常退出 0。该 QPA 级对照不能直接等同于“仅移除 `setContextMenu` 后的手动 popup”候选。
- 探针已拒绝 `GetMenuState == UINT_MAX`，因此只把 native 结果表述为“动效项导航序列中真实退出”；尚无证据精确定位到子菜单已经成功打开之后。
- 独立审查确认崩溃回执在 cleanup 前已退出，建议复用真实 `QSystemTrayIcon::activated(Context)` 作为测试接缝：Windows 不绑定 native context menu，生产回调直接 `QMenu::popup()`；测试通过 `QApplication::activePopupWidget()` 获取实际 `quickTrayMenu`，不新增 host getter 或伪造 QObject 父子关系。
- 当前仍未修改业务源码；Explorer 物理右键/悬停、真实桌面视觉与安装入口验收继续开放。

### 2026-12-19 最终托盘接缝复验

- Windows 测试不再在 `activated(Context)` 已打开实际 `quickTrayMenu` 后重复调用 `menu->popup()`；现在直接检查活动 Popup 并继续原菜单、子菜单和收起断言，避免测试重定位菜单。
- Release/Quick/Tests 最终 EXE SHA-256：`cc7000d8c993f0231793dea02ee883f1467a153c3b872632a7f4fdd138f89379`。私有 Windows desktop 的三项托盘过滤为 5 PASS / 0 FAIL / 0 SKIP，退出码 0；offscreen 同三项通过，退出码 0。Windows 运行的 profile 与运行回执保存在 `build/tray-release-20261219/private-contract-fb303628dbd849e7bb756e4cc76b44fa/`。
- 最终 CTest 聚合为 4/5 通过，退出码 1；仅 `application_contracts` 的历史四项失败重现，293 PASS / 4 FAIL / 7 SKIP：`settingsShortcutTextRemainsFullyVisible`、`settingsFitShortWorkAreaAndRevealFocus`、`quickHighContrastPaletteMapsAndRestores`、`normalPhotoCaptionAndSwatchesRemainReadable`。现有断言未放宽，失败证据在 `build/tray-release-20261219/p02-contract-profile/artifacts/application-contracts.txt`。
- 独立 Tier B Review 未发现托盘生命周期/UAF blocker；指出并已消除测试重复弹出菜单。Explorer 物理右键/悬停和桌面动效尚未验收。未启动、关闭或更新日常实例，未触碰真实剪贴板/历史/配置，也未改桌面安装或快捷方式。

### 2026-12-19 崩溃证据溯源补充

- 只读复核发现所有已记录的 `0xc000041d` 探针都使用旧 EXE（SHA 前缀 `d0775f`），且构建目录没有 `.dmp`、`.mdmp` 或 `.wer`；对应 `MPaste.log` 仅有日志打开记录，没有异常栈。
- 三份失败回执发生在观察到根菜单和动效子菜单句柄之后约 1.77 秒，但探针没有记录 `native-animation-open` 或 `native-animation-selected`，所以不能定位触发按键或断言子菜单已打开。
- 当前候选 Release EXE SHA-256 为 `CC7000D8C993F0231793DEA02EE883F1467A153C3B872632A7F4FDD138F89379`；现有 5 PASS/0 FAIL/0 SKIP 只证明定向契约通过，崩溃探针未在此 EXE 重放。Widgets/no-native 对照只能证明路径不同，不能证明 native 菜单是根因。
- 按停滞门禁暂停猜测式修补。恢复托盘切片前，需在当前构建上取得可归因的转储/调用栈，或以真实托盘生命周期复现并记录精确菜单事件；不据此更新桌面安装或快捷方式。

### 2026-12-19 当前候选 EXE 三循环复验

- 命令：`python3.12.exe build/tray-release-20261219/probe-native-tray.py --binary build/tray-release-20261219/MPaste.exe --cycles 3 --platform windows`。运行 SHA-256 为 `CC7000D8C993F0231793DEA02EE883F1467A153C3B872632A7F4FDD138F89379`，在唯一私有 Win32 desktop 与 `--test-profile` 中启动，`systemClipboard=false`。
- 三轮均观测到 Qt Widgets 根菜单和动效子菜单实际打开，分别保存 `panelAnimationStyle=2/3/0`；三个 cycle 后受测进程仍存活，正常退出码 0，无强制清理。实际加载的 `qwindows.dll` 哈希仍为 `DADB869692D77613D7575570F7886BEE39F60326508EE9A1A181B920A65CD55B`。
- 这证明当前候选版的手动 Widgets popup 路径在受控 Win32 `WM_CONTEXTMENU` 菜单事件中可用，也补上了之前“当前 EXE 未重放”的缺口；它不证明旧 native 菜单崩溃根因，也不替代 Explorer 物理右键/悬停和日常桌面验收。
- 托盘代码切片可按受控路径验证完成；快捷方式与安装版未更新。原生菜单根因与真实桌面接受仍保留为验收边界，不再进行猜测式修补。
