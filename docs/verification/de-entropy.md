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

## 剩余治理范围

DE03 保留为下一轮：`tests/quick/ApplicationContracts.cpp` 单翻译单元约14755行，MinGW 仍需 `-Wa,-mbig-obj`。应先按检索、发布、持久化与UI职责盘点夹具共享、测试入口和目标依赖，再拆分并逐方法核对注册/结果集合；新增目标、重编译次数和共享状态隔离需先评估。此次时间预算内闭环 DE01/DE02，不将巨型测试TU或旧原生焦点问题宣称已解决。
