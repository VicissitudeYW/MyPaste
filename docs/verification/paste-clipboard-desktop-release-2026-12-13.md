# MyPaste 剪贴板精简版与新图标交付

2026-12-13，Windows x64，Quick Release 0.8.9。安装器已更新桌面快捷方式。核验时旧版 PID `28836` 仍在运行。请从托盘正常退出旧版后再双击桌面的 `MyPaste.lnk`，让新版本接管日常会话。

## 产品与界面

- 移除本地写作、依赖写作服务的相关条目查找、本地 MCP 服务和桥接程序。同步移除 Quick、Widgets、设置、托盘、翻译、专用测试和构建依赖。普通搜索、原始 MIME、历史、编辑、撤销、看板和敏感内容过滤保留。
- 旧配置和凭据留在原处。新版不启动上述服务。旧参数由启动参数解析器提前拒绝，防止旧脚本唤起日常实例。Windows 打包遇到残留桥接程序时会中止，旧安装的占用保护继续生效。
- [编辑正文](p04ax-editor-body-surface.md)改为暖白底和浅暖边线，[文字选区与光标](p04ay-editor-selection.md)采用参考图的浅蓝底、深色字和蓝色插入光标。适用范围为普通浅色布局下的新建、纯文本和富文本编辑。深色、高对比、紧凑布局及重命名保持原样。Acrylic 继续默认关闭。
- [原创图标](../../resources/mpaste.svg)使用蓝紫渐变、圆角、叠页与夹扣。Qt SVG 以透明底渲染后生成 [512 像素 PNG](../../resources/mpaste.png) 和 [Windows ICO](../../resources/mpaste.ico)。分别解析打包与已安装 EXE 的 `RT_GROUP_ICON` 和 `RT_ICON`，16、20、24、32、40、48、64、128、256 像素九帧均与 ICO 逐字节相同。

## 构建和校验

以 `54a6aa1dbc775dd914753b21cf989dcf00049f06` 为基线，打包本轮未提交的工作区快照，`sourceDirty=true`。使用 Qt 6.11.2、MinGW 13.1、CMake 3.31.6。最终 `package.ps1` 结果为 `passed=true`、`Release`、`quickEnabled=true`、`testsEnabled=false`。首轮试包未安装。

| 检查 | 结果 |
| --- | --- |
| Debug Quick 与测试构建、应用依赖边界 | 通过。Windows 测试构建并行度为 2 |
| CTest | `application_boundary`、`runtime_profile`、`windows_receiver_handshake`、`windows_paste_focus` 全部通过。单跑 profile 组为 29/0/0，含保留四个历史设置键及拒绝退役参数 |
| QML 离屏测试 | 编辑器 18/0/0，面板动效 9/0/0 |
| 合成 Quick 宿主 | 离屏软件渲染下 9 个业务场景通过，含初始化和清理为 11/0/0。覆盖大 MIME 和 HTML 搜索、编辑保存与撤销、滚动、浮层、历史保留、设置键盘操作和输入焦点 |
| 私有 Windows 桌面 | 两项菜单契约通过，含初始化和清理为 4/0/0。核对明暗菜单图标列、Space、F2、Ctrl+E、Ctrl+Z、目标身份和焦点恢复。未切换用户桌面 |
| 安装器 | 合成测试 33/0/0，覆盖升级、回滚及旧版桥接程序被占用时拒绝卸载。另以空的旧程序文件确认 CMake 会在生成许可清单前拒绝打包 |
| 成品运行 | 独立 `--test-profile`、offscreen、software 运行 7 秒，19 个 Qt 模块全来自包内，未见 QML 加载错误。仅结束隔离进程 `72936`。四个退役参数配合独立路径均返回 `2` 且未创建目录 |
| 包和安装目录 | 核对交付索引 6 项的文件大小和 SHA-256，项目源码 ZIP 中 741 个输入匹配清单，22 个删除项未打入。便携 ZIP 仅有 `MPaste.exe` 一个可执行文件，解压内容与已安装的 307 个文件逐一核对一致 |

离屏环境提示字体目录、窗口遮罩及捕获排除能力受限。未操作真实剪贴板或用户历史。当前许可材料状态仍为 `partial`，本轮只做本地安装。

| 文件 | SHA-256 |
| --- | --- |
| 安装与打包 EXE | `A0679B7BEF79AC4B8D05A5DD8ECA27362B90E2248C24013104B31964CA90F2E6` |
| 便携 ZIP | `34BEAE1A69A8FA9F42A9131216E067B2B801A15EF73D465A62E703319657040A` |
| 源码清单 | `0EE5FB6DFEBFB222A80F16C46CDAA90BD2CED237E164D5E1D2E7C5FD27704CC4` |
| SVG | `964325D1CEBF8681D4F611C2FF1EE438913E448D465802B7982769CDE82F0962` |
| PNG | `24DDC9AB90008DBAE8C46FB00449700B52182EA67B2177F5EE47DB45AA4B7EA6` |
| ICO | `12594145BAD29E5E055FBABD0212C618697CE25D357F61BB43BE35FB14C21EDD` |

## 桌面入口和回滚

- `C:\Users\ADMIN\Desktop\MyPaste.lnk` 指向 `C:\Users\ADMIN\AppData\Local\Programs\MyPaste\versions\20261213-102019-a0679b7bef79-789fd1856d5a40f1bf2732279c8b4d78\MPaste.exe`。工作目录为该版本目录，参数逐字为 `--ui=quick --show`，图标为同一 EXE 的第 0 项。`current.json`、`install-result.json` 和程序摘要一致。
- 安装器返回 `installed` 和 `RequiresRestart=true`。前一版 P15z `20261213-064705-97e9fcb6dd6f-be2755e4b2234988a009c617b456849a` 仍由上一状态指针引用。P15z 与旧 r4 `20261211-130255-fd7c4060ea3c-a356a67605eb469d91d288a6a93aaab1` 哈希均已核对。没有启动、退出或重启日常实例。

## 过程文件清理

按清单删除本轮 `build/p04ax`、`build/paste-qa-1213`、`build/paste-reduce-release`、`build/paste-clipboard-final`、`build/p15b-contract-20261213-092759-6e1cbae8daa847d1a27ee4f0851877bb`、`.codex-efficient-workflow` 和根目录临时日志 `$result`，共 4,817 个文件，2,692,667,970 字节（约 2.51 GiB）。保留当前安装、P15z、旧 r4、历史报告、参考图、P17c 独立工作树和用户数据。

清理后再次核对桌面目标、工作目录、参数、图标、两份安装记录和 EXE 摘要，结果一致。此时 PID `28836` 仍在运行 P15z，需从托盘完全退出再双击桌面 MyPaste 才会载入精简版。

## 后续前端工作

普通浅色编辑器和菜单已查看合成画面。预览、编辑、菜单和设置的整页布局仍有差异，窄窗设置页可见横向滚动。自定义看板的卡头配色和别名仍需兼顾真实来源图标。显隐、选择和滚动动效需要实机对照。真实桌面上的圆角、字体、不同 DPI、图标缓存和光标闪烁尚未验收。
