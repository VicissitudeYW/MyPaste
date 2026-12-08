# MyPaste 架构降熵

## DE01：共享层单向依赖

基线为 `88252a9`。`ClipboardBoardModel`、`ClipboardBoardActionService`、`ClipboardPasteController` 从 widget/ 迁至 app/；`CopySoundPlayer`、`SyncWatcher` 迁至 utils/。所有生产及测试调用方迁移，旧文件删除，不保留转发头。发布控制器移除 QApplication/QWidget include，事件过滤仍由同一应用对象安装和移除。checked 删除、MIME 恢复、粘贴状态机及对象所有权不改。

构建守卫见 `cmake/README.md`，配置和每次构建都检查共享层的直接宿主依赖。`docs/verification/` 内旧切片及已完成方案中的旧路径属于当时证据，按历史保留；当前 owner README、AGENTS 与测试 include 已同步。

验证日志：隔离 worktree 的 `build/de01-evidence/`。基线完整 Debug + Quick + tests 编译通过，36 个定向方法共 75 passed / 2 failed；失败为 `quickLocatedResultKeepsIdentityAcrossDeferredChanges` 的 `menu-board`、`menu-history` 在 `window->activeFocusItem()` 返回 null（原行 12980），发生在任何业务修改前。两项保留作重构后的同参数对照，不扩展到已暂停的焦点排查。迁移后的验证与审查见下文。所有测试用合成数据和独立 profile/TEMP、offscreen/software；无系统剪贴板、物理输入或日常程序操作。

迁移后 Debug + Quick + tests 构建 exit0，当前二进制 SHA-256 `A99AC81B6143A449C6FACD3D6622D5F8AAB693A4DC13D0D76CBF2D8D4DAB2980`，MZ/PE/x64 核验通过。同参数 36 方法的 77 条结果顺序和集合与基线完全相同（75/2/0）；另运行去除完整定位方法的 35 方法，59 passed / 0 failed / 0 skipped，退出0，二进制摘要一致。该 focused 轮不包含定位方法的其他数据行，不能称为完整套件全绿。

`application_boundary`、`runtime_profile`、`windows_paste_focus` CTest 3/3；receiver 测试可能走实际系统前台/剪贴板分支，本轮未执行。守卫正反探针共14条通过，包括三种大小写别名；独立迁移审查发现的 Windows 大小写漏报已修复并增加探针。守卫只检查 .h/.cpp 的直接字面 include，不分析传递依赖、宏或完整预处理语义，也不穷举所有裸 QtWidgets 头文件。迁移/依赖与行为契约两组 Verifier 审查完成，干净上下文 Skeptic PASS，未关闭实质问题0。所有本轮登记测试进程均已退出。
