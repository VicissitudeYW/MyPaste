# P15ac 桌面 Quick 交付

2026-12-15，Windows 当前用户安装，版本 0.8.9。桌面 `MyPaste.lnk` 已指向第二次构建的 Release Quick。首包未安装。上一版 [P15ab](p15ab-quick-desktop-2026-12-15.md) 保留用于回滚。

## 看得见的变化

- 设置、关于、预览、详情和 Widgets OCR 共用矢量关闭键，避免缺字时显示方框。剪贴板设置和清除确认框统一按钮圆角、按压反馈和高对比描边。确认默认聚焦取消。窄窗及短屏的验证见[窗口记录](motion-desktop-release-2026-12-13.md)。
- 队列入口悬停 550 毫秒后显示实时数量，条目拖柄悬停 600 毫秒后显示帮助，按下时收起。富文本的粗体、斜体、下划线和删除线按钮立即显示提示，保留正文选区和焦点。
- 沿用九档暖橙夹板图标、面板动效和单机剪贴板范围。清空历史仍需二次确认且不可撤销。队列的撤销只恢复已消费条目，见 [Stack 记录](paste-stack-focus-2026-12-14.md)。

## 安装和回滚

| 检查项 | 结果 |
| --- | --- |
| 桌面入口 | `C:\Users\ADMIN\Desktop\MyPaste.lnk`，参数 `--ui=quick --show`，工作目录为 EXE 所在目录，图标取 EXE 的索引 0 |
| 安装文件 | `C:\Users\ADMIN\AppData\Local\Programs\MyPaste\versions\20261215-002202-46b16510cb8a-f2c9bbd4e5224ae680c9fd682d5f2581\MPaste.exe` |
| 当前 EXE SHA-256 | `46B16510CB8A227E5B0D621B19CCD33DAFB721D52FBA136035C7F952EF3A97D0` |
| 当前状态 | `9b493d8d08e3445180989ddcfc10452b` |
| 上一状态 | `f6edcc18383f42628f33eab908fa833f`，旧 EXE SHA-256 为 `C505A72F618F62048BC57E39A155CE2F60D179F06C0845C62CC7C69ACD69B446` |
| 已安装图标 | `resources/mpaste.ico` 的 SHA-256 为 `E2722555265E5D8D8FE899D3C3A7C4A0BBB0E6C1081598F74F33D5CEABCFE3CA`，16、20、24、32、40、48、64、128、256 像素九帧均为 32 bpp，逐帧匹配 EXE 内嵌载荷 |

使用现有 `tools/windows/install.ps1` 安装。当前版和回滚版各 307 个运行文件按路径、长度和 SHA-256 核对，两个安装目录各另有 `.mypaste-version.json`。安装器的前后两份指针与快捷方式快照均与对应磁盘文件一致。已核对回滚状态，未执行回滚。安装前后无日常 MyPaste 进程。没有打开日常快捷方式、修改个人配置或使用系统剪贴板。

## 包内悬浮提示

P15ab 和 P15ac 首包启动时都记录了六次 `QQmlComponent: Component is not ready`。Qt 6.11.2 的 `QQuickToolTipAttached` 会在获取共享提示框时动态导入 `QtQuick.Controls`，窗口调色板更新也可触发此路径。首包仅部署固定样式所需的模块。只为临时对照进程提供通用 Controls 模块并指定 Basic 样式，告警归零。对照日志位于 `build/contracts-20261215/p15ac-compare-2c1f692ab24443d9bf6843834ba9f907/`。

`Main.qml` 和 `PanelItemEditor.qml` 改用独立 Basic `ToolTip`，沿用现有工具栏模式。打包和安装脚本没有因本次修复而修改。r2 清除开发机插件、样式和 QML 环境变量后，以空 `--test-profile` 观察 5.5 秒。六个抽查的 Qt 模块均在包内，主面板与编辑器直接解析到 Basic，通用 Controls 动态导入与组件未就绪告警均为零。离屏插件仍提示原生窗口捕获保护和遮罩不可用。日志在 `p15ac-r2-startup-abbfb8173f8d41ba9e0ba7fabeecb063/`。

## 运行验证

下表的证据目录都在 `build/contracts-20261215/`。开发程序 SHA-256 为 `83DA8E710378153478DEE526962F7607F6550507F1F831FAF0593631AEBCFC3F`。测试使用合成内容，结果数字依次为通过、失败和跳过，含初始化和清理。

| 场景 | 结果 | 证据目录 |
| --- | --- | --- |
| 编辑器和独立浮动 Stack | 19/0/0 和 8/0/0 | `tooltip-final-21fe938d33f84a5f9af1460555f8d66b` |
| 主面板，含搜索框保焦、队列计数和拖柄按下 | 连续两轮各 27/0/0 | `tooltip-settled-8323bc8dcde641e98fbcbce171dcb926` |
| 软件离屏全套，1200×1000 | 287/0/7 | `full-r2-8df0064fd2b24a3e8537c71143a80108` |
| Windows 私有桌面，D3D11 默认渲染循环，关闭垂直同步 | 14/0/0 | `native-focus-6b82c32fc807494f92c7e0e8c34ab811` |
| 实际安装版，私有桌面，默认渲染设置 | 同一主窗口可见、隐藏、重新可见，三个进程均以 0 退出 | `p15ac-installed-c7cbd82e93f3444fbb75de6c5489acc8` |

基础 CTest 4/4 和应用边界检查通过。全套跳过四项需要专门运行的 OCR 场景、原生 Acrylic 和两个性能基准。既有选择与编辑用例仍有宿主销毁时的空引用警告。单次和连续插入卡片时，布局坐标可能先于显示变换到位。测试保留中途位移断言，并等待显示坐标精确到达终点。两名只读审查者和一次独立复核均未发现阻断项。

查看了原生测试的 `profile/artifacts/clipboard-settings.png`、`clear-history-confirmation.png` 和 `floating-stack.png`。设置内容区可滚动，清除确认文字标明保留范围，独立队列在 334×238 的窗口中显示两条合成记录。离屏插件无法模拟窗口不透明度合成。

安装版的三个进程使用同一个新建的独立配置，依次传入 `--show`、`--toggle`、`--show`。只枚举这个专用桌面上所属测试进程的主窗口。三次检查均为同一 2528×360 窗口，原生日志显示 D3D11 和线程渲染循环，未覆盖默认垂直同步参数，组件未就绪告警为零。测试结束后复核安装程序的 307 个运行文件无变化。窗口可见状态无法证明帧间流畅度。物理快捷键、托盘、点击外部、实际跨应用粘贴与拖放、桌面图标缓存和整屏观感仍待日常桌面验收。

## 构建与整理

使用 `tools/windows/package.ps1`、Qt 6.11.2 和现有源码供件在 `build/p15ac-release-20261215-settings-r2/` 构建。Quick 开启，测试关闭，基线为 `54a6aa1dbc775dd914753b21cf989dcf00049f06`，`sourceDirty=true`。交付索引中的六项全部通过。归档清单列出的 747 个文件均与当时工作区、打包快照和源码 ZIP 一致。未跟踪的测试和记录未全部纳入源码归档。许可材料状态为 `partial`，仅用于本机安装。

| 文件 | SHA-256 |
| --- | --- |
| `release-delivery.json` | `93C059DB648AD998A8166F0169CDEB2D7581B14C6D0B471E36587A7E1FE84637` |
| `source-files.json` | `AEB2E8C2F7CB3C282E8BDC70C4FF7FDBA5F0F3C118048CEEA7FF7D9ADAE8E4CF` |
| `MPaste-0.8.9-win64.zip` | `9680EA74AEBFD35ED8E63836277EA7AF4A83B345D9B2D4341B018DC97FAF694F` |

两次构建的中间文件、首包的重复解压件、临时对照插件和六套合成历史已移除。详见[项目目录整理记录](project-folder-cleanup-2026-12-14.md)。
