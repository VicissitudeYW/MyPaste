# MyPaste 架构降熵

## DE01：共享层单向依赖

基线为 `88252a9`。`ClipboardBoardModel`、`ClipboardBoardActionService`、`ClipboardPasteController` 从 widget/ 迁至 app/；`CopySoundPlayer`、`SyncWatcher` 迁至 utils/。所有生产及测试调用方迁移，旧文件删除，不保留转发头。发布控制器移除 QApplication/QWidget include，事件过滤仍由同一应用对象安装和移除。checked 删除、MIME 恢复、粘贴状态机及对象所有权不改。

构建守卫见 `cmake/README.md`，配置和每次构建都检查共享层的直接宿主依赖。`docs/verification/` 内旧切片及已完成方案中的旧路径属于当时证据，按历史保留；当前 owner README、AGENTS 与测试 include 已同步。

验证日志：隔离 worktree 的 `build/de01-evidence/`。基线完整 Debug + Quick + tests 编译通过，36 个定向方法共 75 passed / 2 failed；失败为 `quickLocatedResultKeepsIdentityAcrossDeferredChanges` 的 `menu-board`、`menu-history` 在 `window->activeFocusItem()` 返回 null（原行 12980），发生在任何业务修改前。两项保留作重构后的同参数对照，不扩展到已暂停的焦点排查。迁移后的验证与审查见下文。所有测试用合成数据和独立 profile/TEMP、offscreen/software；无系统剪贴板、物理输入或日常程序操作。

迁移后 Debug + Quick + tests 构建 exit0，当前二进制 SHA-256 `A99AC81B6143A449C6FACD3D6622D5F8AAB693A4DC13D0D76CBF2D8D4DAB2980`，MZ/PE/x64 核验通过。同参数 36 方法的 77 条结果顺序和集合与基线完全相同（75/2/0）；另运行去除完整定位方法的 35 方法，59 passed / 0 failed / 0 skipped，退出0，二进制摘要一致。该 focused 轮不包含定位方法的其他数据行，不能称为完整套件全绿。

`application_boundary`、`runtime_profile`、`windows_paste_focus` CTest 3/3；receiver 测试可能走实际系统前台/剪贴板分支，本轮未执行。守卫正反探针共14条通过，包括三种大小写别名；独立迁移审查发现的 Windows 大小写漏报已修复并增加探针。守卫只检查 .h/.cpp 的直接字面 include，不分析传递依赖、宏或完整预处理语义，也不穷举所有裸 QtWidgets 头文件。迁移/依赖与行为契约两组 Verifier 审查完成，干净上下文 Skeptic PASS，未关闭实质问题0。所有本轮登记测试进程均已退出。

## DE02：Quick 检索状态与窗口分离

基线为 DE01 提交 `6479c68`。从 `QuickPanelHost.cpp` 删除整段内嵌 `QuickBoardSearchFilter`，提取为独立头/源文件，26个方法保留原缓存、连接、回调、取消及调度逻辑。搜索模型不再引用 `QuickPanelHost::SearchPeriod`，枚举由模型唯一持有，宿主保留原类型/常量的编译期别名；QML 方法与整数语义不变。新源由现有 `quick/*.h`、`quick/*.cpp` 的 CONFIGURE_DEPENDS 收集，无包装类或并行旧实现。

Debug + Quick + tests 构建 exit0，`de02-build.log`/`.exit.txt` 保存原输出；x64 MZ/PE 核验通过。当前二进制 SHA-256 为 `426B5196C4C35597E8C03F530DE6B72C718DFD22D5C6C2AA1A8463FB853D6763`。35方法 focused 为 **59 passed / 0 failed / 0 skipped，12984ms，exit0**；36方法 comparison 为 **75 passed / 2 failed / 0 skipped，14685ms，exit2**。两轮二进制摘要一致，comparison 的77条 PASS/FAIL名称与顺序和原始88252a9基线完全相同；失败仍为 `menu-board`、`menu-history` 在原12980行的空焦点。focused 删除了整个定位方法，不能称为完整套件全绿。取消/替换查询/切板/刷新/销毁、跨板重ID、磁盘长文与日期过滤均在实际执行范围中。

`de02-ctest.log` 记录 `application_boundary`、`runtime_profile`、`windows_paste_focus` **3/3**，架构正反探针仍14条。receiver 与完整 application CTest 未执行；无真实桌面、物理输入、Release包或日常程序验收。状态生命周期与接口迁移两组 Verifier 均 PASS；干净上下文 Skeptic 独立核对26个方法、成员顺序、元对象接口和原始证据后 PASS，未关闭实质问题0。登记的两轮测试进程均已退出。

### 本机复现与证据入口

隔离树：`C:/Users/ADMIN/.codex/worktrees/mypaste-de-entropy/MyPaste`；证据根：该树 `build/de01-evidence/`。构建在隔离树根执行：

```powershell
pwsh -NoProfile -File tools/windows/build.ps1 -Configuration Debug -WithTests -WithQuick -Parallel 4 -BuildDirectory build/de01
```

契约使用本轮本机 runner `D:/Projects/Cpp/MyPaste/build/de-entropy-tools/run-contracts.ps1`；它注入匹配 Qt/MinGW PATH、offscreen/software、显式插件路径、独立 TEMP/profile，Hidden 启动并限时240秒。精确方法列表分别保留在 `de01-focused/functions.txt`（35）和 `baseline/functions.txt`（36），均相对证据根；重跑用新 Label 保留原输出：

```powershell
$methods = (Get-Content build/de01-evidence/de01-focused/functions.txt -Raw).Trim()
& D:/Projects/Cpp/MyPaste/build/de-entropy-tools/run-contracts.ps1 -SourceRoot (Get-Location).Path -Label de02-focused-rerun -Functions $methods
```

comparison 将列表改为 `baseline/functions.txt` 并使用另一 Label；非零退出保留 `result.json`、`binary.sha256`、独立 profile 下 `artifacts/application-contracts.txt`，需核对实际失败集合。CTest 使用同一工具链与 offscreen/software 环境，仅选择 `^(application_boundary|runtime_profile|windows_paste_focus)$`，不运行 receiver。构建中的 Qt 弃用和窄化告警仍可见，本次没有将警告数量当作验收通过依据。

## DE03：Quick application contracts 翻译单元拆分

基线为 Dream 提交 `f8b5c0f`。当时 `tests/quick/ApplicationContracts.cpp` 共 15,424 行；逐项盘点实际有 172 个槽，其中 17 个 `_data` 数据提供器。保留唯一 `ApplicationContracts : QObject`、元对象声明顺序、平台宏、一个 `QTest::qExec()`、原逗号筛选和 `application-contracts.txt` 输出，将槽实现按模型/OCR、Widgets/持久化、会话/发布、卡片、Quick 面板、交互/预览、搜索/编辑拆到七个翻译单元。共享 helper 集中于测试专用 `ApplicationContractsSupport.h`；局部历史夹具仍随相关槽使用。CMake 不再对巨型 TU 设置 `-Wa,-mbig-obj`。

Windows Debug + Quick + tests 构建通过，包含 AUTOMOC、七个实现文件编译和最终链接，证明 MinGW 不再需要 big-obj。结构对照脚本临时比对基线和现状：172 个槽名及顺序相同、17 个数据提供器未变，所有实现唯一；脚本未入库。七个跨分区定向契约最终 9 passed / 0 failed / 0 skipped（含 init/cleanup），1,381 ms，结果位于 `build/dev/de03-contract-2990a1cd926c416a88841650343db343/artifacts/application-contracts.txt`。早一轮筛选中，`settingsShortcutTextRemainsFullyVisible` 因 Qt 6.11.2 Windows offscreen 下水平滚动条最大值为 94、而断言期望 0 而失败；替换该借测方法后目标分区全部通过。该单项当前环境差异未归因于本次拆分，也不宣称已有基线复现。仅构建 `application_boundary` 目标，未运行完整 CTest 或日常桌面验收。

复核边界：同一 QTest 元对象使测试名称、发现顺序、精确筛选与结果文件保持原接口；不同 TU 的 helper 为匿名命名空间内联实现，避免跨文件共享可变状态。AUTOMOC 和 MinGW 构建均通过。测试输出仍含预期 offscreen 窗口 mask 警告；构建中有既存项目警告，本轮未扩展处理。

## DE04：ClipboardBoardSession 唯一 service 访问器

基线为 DE03 提交 `44c3a71`。`ClipboardBoardSession::service()` 与旧 `boardServiceRef()` 返回同一 `service_`，全库调用确认旧别名的实际调用方只有 `ClipboardApplication`；将其6处调用迁至 `service()` 后删除会话层别名。`ScrollItemsWidget::boardServiceRef()` 属于仍在使用的 Widgets 适配接口，保留其声明和调用方。`app/README.md` 同步记录会话层唯一访问器。

全库 `rg boardServiceRef(` 复核后仅剩 `ScrollItemsWidget` 的声明及其宿主/测试调用；没有会话层别名引用。Windows Debug + Quick + tests 构建命令 `pwsh -NoProfile -File tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/dev` exit0，`MPaste` 与 `profile_tests` 均完成构建。该切片仅统一访问器名称，没有运行行为测试；`git diff --check` 通过。未运行完整 CTest、桌面验收或 Release 打包。

## DE05：搜索周期枚举的唯一来源

基线为 DE04 提交 `6a87501`。`QuickBoardSearchFilter::SearchPeriod` 已是搜索周期的权威定义；删除 `QuickPanelHost` 重复暴露的类型别名和三个枚举常量转发，并将宿主实现及四个 Quick 契约文件迁移到搜索模型枚举。周期值仍为 `AnyTime/Today/LastSevenDays` 对应的 `0/1/2`；QuickPanelHost 继续用 `int` 属性、`int` getter 和 `setSearchFilters(..., int)` 与 QML 交互，整数边界验证和选项值保持不变。`quick/README.md` 同步为当前接口说明。

全库搜索确认当前 Quick/测试/应用代码不再引用 `QuickPanelHost::SearchPeriod` 或其周期常量。Windows Debug + Quick + tests 构建命令 `pwsh -NoProfile -File tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/dev` exit0，`MPaste` 与 `profile_tests` 均完成构建；本片未运行行为测试、完整 CTest、桌面验收或 Release 打包。首次沙箱构建因系统拒绝 `moc.exe` 子进程而失败；在获准环境重跑通过。`git diff --check` 通过。

## 后续治理范围

DE01–DE05 已闭环。下一处观察到的差异是 Paste Stack 只将十六进制文本识别为颜色，而普通卡片的 `ColorCardBody` 还接受 `rgb()/rgba()`；统一展示解析会改变 Stack 对这类文本的显示，需要产品决定后再动。`ContentClassifier` 的持久化/类型分类语义不同，保持独立。大型生产源文件约 1,000–2,250 行且职责基本清晰，不能单凭长度继续拆分；不把 `.superpowers` 中的手工 moc 输出及历史审查材料当成自动清理对象。

## DE06：退役 MCP/本地写作入口的单一拒绝边界

基线为当前工作区功能减法改动（源码快照 `sourceHead=f3e954d8e8a6601a146ebb3442853a9950cab64a`，`sourceDirty=true`）。生产代码、CMake/CPack 接线、Quick/Widgets 运行时界面和测试入口已删除 `LocalMcp*`、`LocalWriting*`、结果面板及 `MPasteMcpBridge` 目标；旧配置键和安装升级检查仍作为兼容/回滚边界保留。

唯一保留的旧模式行为是启动参数拒绝：`utils/RuntimeProfile.cpp:RuntimeProfile::configure` 在创建 profile、初始化日志或选择宿主前拒绝 `--writing-contracts`、`--mcp-contracts`、`--mcp-contract-host`、`--mcp-sdk-host`，错误包含具体参数。`tests/windows/profile_tests.cpp:retiredModesNeverStartAHost` 覆盖无 `--test-profile` 和带独立 profile 两条路径，并确认目录不会被创建。旧 bridge 字符串仅出现在 `tools/windows` 的升级防回归夹具中，不是生产入口。

迁移/删除后的静态复审：限定源码和构建路径未发现旧服务、结果面板或生产 bridge 引用；`git diff --check` 通过。定向 `build/dev/profile_tests.exe` 使用匹配 Qt/MinGW PATH 执行并 exit 0；切片提交为 `4795020`。当前命令环境没有 `cmake`，未重复运行完整 CMake/CTest；本轮不把定向回归扩写为完整构建通过。P15ag Release/Quick 包已独立证明 `package-result.json` 与 `release-delivery.json` 通过，包和 ZIP 均不含 `MPasteMcpBridge.exe`。

本轮没有继续拆分 Stack 颜色识别、视觉动效或其它产品决策切面；这些仍留在后续范围盘点。

## DE06 收尾

本轮审查、验证与记录已完成：`profile_tests.exe` 定向 exit 0；完整 CMake/CTest 因本会话 `cmake` 不在 `PATH` 而未运行。受限业务切片无需再改代码；交付包和安装记录见 `p15ag-quick-desktop-2026-12-17.md`。
