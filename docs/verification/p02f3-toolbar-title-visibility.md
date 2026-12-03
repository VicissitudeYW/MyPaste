# P02f3 工具栏板块标题完整显示

## 结果

修复了紧凑 Quick 工具栏中板块标题被省略的问题。根因是导航委托宽度上限等于导航视口宽度；搜索展开时当前选中项被压窄，内部 `Text.ElideRight` 随后把标题替换为省略号。旧布局下新增契约复现为 `titleWidth=19.28`、`contentWidth=11`、`availableNavigation=68.28`，正好对应截图中的截断症状。

现在按钮自然宽度取自实际渲染标题，布局按当前选中板块标题保留导航空间；没有搜索文字时，窄窗口会先收缩搜索框，保证“剪贴板”或“收藏”按钮完整可见。导航、搜索与收起仍组成居中组；其他超长自定义标题继续受视口约束，可滚动并保留完整无障碍名称与提示。

新增的 Quick 契约覆盖 426×200 窗口（工具栏 390 DIP，搜索收起）和 240×200 窗口（工具栏 204 DIP，搜索展开），逐一选择“剪贴板”和“收藏”，断言标题没有 `Text.truncated`、选中按钮完全位于导航视口内，并检查组合中心。旧布局下紧凑展开状态先红；修复后应用契约 **51/0**。截图保存在 [390 DIP 工具栏](../../build/p02f-ui-build/p02-contract-profile/artifacts/p02f3-toolbar-wide-labels.png) 与 [204 DIP 工具栏](../../build/p02f-ui-build/p02-contract-profile/artifacts/p02f3-toolbar-compact-search.png)。

Quick 与 Widgets 各 **4/4 CTest**；Windows 隔离回归均通过，分别为 [Quick 报告](../../build/p02f-ui-build/p01-verification/p01-run-9432cfdfac664d7c85b97f772852aaef/summary.json) 和 [Widgets 报告](../../build/p02f-widgets-build/p01-verification/p01-run-a166b658cbfc495196be813e02f66901/summary.json)。两次均 `systemClipboardRequested=false`，未替换或读取系统剪贴板作为验收输入。

## 日常 Quick 版本（2026-12-01 历史状态）

以下安装目录、快捷方式与进程信息只描述2026-12-01当时的状态，不能作为当前部署或当前 Release 内容的证据。当前 Release 与安装目录状态以后续2026-12-04复核为准。

Release 构建使用独立 `build/p02f3-daily-release`，部署目录通过 Qt 6.11.2 `windeployqt` 从新程序重新生成，并包含项目的 `MPaste_zh_CN.qm`、GPL `LICENSE` 与相对路径 `qt.conf`。安装至 `%LOCALAPPDATA%/Programs/MyPaste/versions/2026-12-01-p02f3-d57b2d39f5a7`；EXE SHA-256 为 `D57B2D39F5A7319580E6ACFF37B377900E1A940B0259787F492FD0DBD9EA546D`。桌面及仓库快捷方式均指向该 Quick 版本，原入口备份在 `build/p02f3-daily-release/daily-backup-p02f3-aed3f451873842e68bb5b85c3827f29f`。

旧 PID 27756 的路径及 SHA-256 已核实后，通过向其主线程发送 `WM_QUIT` 正常退出，没有结束其他进程。新 PID 40932 使用上述安装目录启动，窗口标题为 `MyPaste — Qt Quick`；启动核对时窗口可见且响应正常，19 个 Qt 模块全部从新版本目录加载。没有发布合成种子、改快捷键或触碰历史/设置数据。桌面进程按既有行为可能在失焦后隐藏；可双击桌面 `MyPaste.lnk` 或按已配置的 Win+Alt+V 再次唤起。

P02f3 仅关闭本次导航标题缺陷。P02g 动效与 P02 前端整体验收继续未完成；C01 统一过程材料清理保留到前端切片完成后。

## P02f3r 后续复验（2026-12-01）

针对用户随后提供的约 391×61 px 桌面截图，补充了 359 DIP 工具栏下“剪贴板”和“收藏”两个选中标题的完整显示契约。它还覆盖 204 DIP 搜索展开时的同样标题、按钮可见性和工具栏组合居中。截图分别保存在 [391 px 对应宽度](../../build/p02f-ui-build/p02-contract-profile/artifacts/p02f3-toolbar-user-width.png) 与 [紧凑搜索展开](../../build/p02f-ui-build/p02-contract-profile/artifacts/p02f3-toolbar-compact-search.png)；契约对两种宽度分别选择两个内置板并断言 `Text.truncated == false`。

此前“MinGW/QtTest 静默退出”的环境根因已定位：编译器子进程启动时找不到运行库 `libwinpthread-1.dll`（原始退出码 `0xC0000135` / `STATUS_DLL_NOT_FOUND`）。现有 `tools/windows/build.ps1` 已从工具链 manifest 将 MinGW 与 Qt `bin` 放入进程级 `PATH`；本轮通过它恢复构建，不改系统 PATH 或仓库构建入口。

当前 Quick Debug 目标重新构建成功；CTest **4/4**，应用契约 **51/0**（其中新增窄工具栏用例通过）。Quick Windows 隔离 `verify.ps1` 报告通过，`systemClipboardRequested=false`、原有运行文件 **20** 个未变；Widgets Debug 构建及隔离验证也通过，应用契约 **14/0**，原运行文件 **20** 个未变。隔离 `quick-host-smoke` 在 Windows 原生平台报告 `passed=true`、`originalMime=true`、`clipboardEnabled=false`，窗口快照位于 [quick-startup.png](../../build/p02f-ui-build/p02f3r-native-smoke-a5579c0868474ba3a40ff38b2939dd58/artifacts/quick-startup.png)。所有测试均使用隔离 profile，未替换或读取系统剪贴板。

**范围边界：** 现有非测试 Quick Release 的完整 SHA-256 为 `D57B2D39F5A7319580E6ACFF37B377900E1A940B0259787F492FD0DBD9EA546D`；安装目录 EXE 与当时运行中 PID `55548` 的路径及哈希均一致。2026-12-01报告曾依据 QML 资源生成时间推断 Release 包含当前源码；该推断已由下文的重新核对撤回。只读桌面窗口枚举当时未发现可见/可捕获的 MyPaste 窗口，因此没有取得日常窗口截图，标题视觉复验保持待完成。

## 2026-12-02 当前桌面复核

Quick ON 当前构建的 `application_contracts` 为 **1/1** 通过，其中包括359 DIP收起搜索、204 DIP展开搜索时剪贴板/收藏标题完整、按钮可见与工具栏居中断言。隔离布局图保留在上述 `p02f3-toolbar-user-width.png` 和 `p02f3-toolbar-compact-search.png`。

通过 `p02.ps1` 启动隔离profile中的实际Windows Quick宿主并保存原生窗口图 [quick-visible-desktop.png](../../build/p02-qml-build/p02-manual-22ea65e207454cc0889f69e6c5502b3d/quick-visible-desktop.png)。窗口尺寸为2528×360 DIP，标题可见；该图只覆盖全宽状态。Sky无法绑定这个独立Quick HWND，原生打印窗口无法将宿主宽度保持在359/204 DIP。对应测试进程已关闭。

P02f3r 的代码和窄屏契约已验证，**日常窗口窄屏截图仍待完成**，本切片保持未完成。

## 2026-12-04 紧凑工具栏回归修复与 Release 资源复核

P09 增加 Paste Stack 尾部按钮后，原 204 DIP 紧凑工具栏仍按两枚尾部按钮和8 DIP间距计算空间，导致搜索、导航和尾部操作超出组合可用宽度。当前 Debug 构建定向复验重现为 `search=0`，且剪贴板标题 `truncated=true`。工具栏在不超过240 DIP时改用4 DIP间距和8 DIP导航内边距，并按3个尾部按钮计算导航空间；搜索收起/展开、居中与两个内置标题完整性定向契约 **5/0** 通过。

复验使用 `build/p02-qml-build/MPaste.exe`，SHA-256 为 `ECD8BA3B4FE7DFB0FED0783C3B682693A853A7D3A503235FBFE8D37C2AC6FE15`。隔离报告和截图位于 `build/p02-qml-build/p02f3r-layout-<runId>/artifacts/`。本次没有打开日常窗口，也没有部署安装包。此前 Release 资源字节与当前源码不同；日常窄屏截图和 Release 更新后视觉复核仍待完成。

当前源码另在 `build/p02f3r-review-release` 完成 Quick Release 构建，`MPASTE_BUILD_TESTS=OFF`、`MPASTE_ENABLE_QUICK_UI=ON`，生成程序 SHA-256 为 `A0275C66720D6F72A8BC14E10EAAB8A27F2027B0278AEE461AF2E737FD990843`。该构建使用当前仓库 QML 资源，未部署或启动；安装目录仍保留旧版，是否更新与日常窄屏显示仍待完成。

2026-12-04 完整 Quick 回归现为 **4/4 CTest**。`sourceApplicationCardsUseStableAccessibleBrandTint` 的直接 QML 夹具补齐必需的 `sourceBoardId` 初始属性；短卡片契约改为验证相对时间固定在头部、正文经视口滚动可见。该契约还发现 P04a 短卡片头部和底部元信息把内容视口挤为 0 DIP；短卡片现在使用 5 DIP 内边距与 2 DIP 区块间距，恢复正文视口。定向两个契约通过。Quick 构建保留既有 QML moc 警告与缺少 Vulkan 开发头的可选提示。日常窗口窄屏截图和 Release 更新判断仍待完成。

### 对 2026-12-01 Release 资源结论的更正

2026-12-02重新读取文件时间后，发现上述“Release 已包含当前 `PanelToolbar.qml`”结论缺少支持。源码修改时间为 2026-12-01 22:18，`build/p02f3-daily-release/MPaste_autogen/EWIEGA46WW/qrc_qml.cpp` 生成时间为 2026-12-01 10:16；安装程序 SHA-256 仍为 `D57B2D39F5A7319580E6ACFF37B377900E1A940B0259787F492FD0DBD9EA546D`。因此 Release 与当前窄屏实现一致尚未验证，先前根据不相关资源时间得出的结论作废。后续完整资源核对得到旧 Release `PanelToolbar.qml` SHA-256 `9B53AC2C60003DCEB6BD841AF160F468F0B34AEA685044B96A7B208434FABBE3`，当前源码/Debug资源 SHA-256 `B4F03EEDAB491A158A47B11A8506F0B87D050B8598C323C31A76DEB71239A0FD`。旧资源已包含 `TextMetrics`、`selectedBoardButtonWidth` 与 `boardTitle.implicitWidth` 核心布局；哈希不同本身不能证明旧版缺少当前紧凑间距修复。此次没有替换安装程序或启动日常配置。P02f3r 继续待完成 Release 更新判断与日常窄屏视图复验。

## 2026-12-04 Release 更新与窄屏启动探针

本轮重新构建的 Quick Release 程序 SHA-256 为 `309F20A43BECD4A7FF71713BE95521B101E782D8D08289E016BA8B755DC1A79A`，此前记录的 `A0275C...` 已被这次重建结果取代。构建配置为 Release、`MPASTE_BUILD_TESTS=OFF`、`MPASTE_ENABLE_QUICK_UI=ON`，使用 Qt 6.11.2。`daily-package` 共 196 个文件，构建目录与部署包内 `MPaste.exe` 哈希一致。

部署到 `%LOCALAPPDATA%/Programs/MyPaste/versions/2026-12-04-p02f3r-309f20a43bec`，逐文件 SHA-256 与 `daily-package` 对照一致。独立启动使用 `--ui=quick --show`，窗口标题为 `MyPaste — Qt Quick`，进程响应正常；19 个 Qt DLL 全部从新版本目录加载。将本轮窗口几何调整为 395×204 DIP 后确认窗口可见，随后关闭了本轮进程。没有触发快捷键或写入系统剪贴板合成标记。

桌面与仓库根目录的 `MyPaste.lnk` 已切到新版本，参数仍为 `--ui=quick --show`，`current.json` 已同步为新 SHA。旧版 `2026-12-01-p02f3-d57b2d39f5a7` 与入口备份保留在 `build/p02f3r-review-release/daily-backup-p02f3r-20261204-065559`。

窄布局内容证据来自隔离 Quick 契约截图，其中 359 DIP 收起搜索与 204 DIP 展开搜索状态下“剪贴板”和“收藏”标题均完整显示：[收起搜索截图](../../build/p02-qml-build/p02-contract-profile/artifacts/p02f3-toolbar-user-width.png) 与 [展开搜索截图](../../build/p02-qml-build/p02-contract-profile/artifacts/p02f3-toolbar-compact-search.png)。Codex 桌面控件未枚举无边框 `Qt.Tool` 测试窗口，因此没有保存日常 Release 窗口截图。Release 启动使用常规日常设置与历史路径，截图仍只使用隔离测试 profile。
