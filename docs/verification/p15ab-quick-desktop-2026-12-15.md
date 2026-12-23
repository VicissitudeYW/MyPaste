# P15ab Windows Quick 桌面交付

2026-12-15 已完成当前用户安装和桌面入口更新。此版本包含卡片插入、移除和重排过渡，悬浮队列进退场与动效关闭后的立即归位，以及窄窗看板标题修正。沿用暖橙夹板图标。写作、MCP 已移出产品，默认关闭 Acrylic。

## 安装结果

- `C:\Users\ADMIN\Desktop\MyPaste.lnk` 指向 `C:\Users\ADMIN\AppData\Local\Programs\MyPaste\versions\20261214-231037-c505a72f618f-ac06f27dbe2f47c58b909c7d36af03ae\MPaste.exe`。参数为 `--ui=quick --show`，工作目录为同一版本目录，图标取该 EXE 的索引 0。
- EXE SHA-256 为 `C505A72F618F62048BC57E39A155CE2F60D179F06C0845C62CC7C69ACD69B446`。便携 ZIP、打包目录、安装目录、安装结果和当前指针均已核对。307 个运行文件按相对路径、字节数和 SHA-256 全部匹配。安装目录另有 `.mypaste-version.json`。
- 安装状态 `f6edcc18383f42628f33eab908fa833f` 指回 P15aa 的 `8423706a8ed34da48363f8f6dc1bcfe3`。已核对安装器保存的快捷方式、当前指针和旧 EXE。旧 EXE SHA-256 为 `7F55488849EA347C4C0BC184F02B991A13B10A9A2B362D8CA439F687B105641D`。未执行实际回滚。
- `resources/mpaste.ico` 的 SHA-256 为 `E2722555265E5D8D8FE899D3C3A7C4A0BBB0E6C1081598F74F33D5CEABCFE3CA`。16、20、24、32、40、48、64、128、256 像素九帧均为 32 bpp，逐帧有效载荷均匹配已安装程序。

## 构建和隔离验证

- 使用 `tools/windows/package.ps1` 和现有 Qt 6.11.2 源码供件在 `build/p15ab-release-20261215-quick/` 构建。Release、Quick 开启、测试关闭，`sourceDirty=true`，源码基线 `54a6aa1dbc775dd914753b21cf989dcf00049f06`。归档含本地未提交修改。许可材料状态为 `partial`，此次仅作本机交付。
- 交付索引 SHA-256 为 `5274D30D27DDA4F62B5BC7A3D3F84CA73EC398D1463CC280876200CFBB8EBC22`。索引列出的六项文件核对通过。源码归档中 747 个文件的摘要均与清单、打包时工作区及临时快照一致，另含 `source-files.json`。便携 ZIP SHA-256 为 `2941C245AA99B84AC78E63515A8898DEEA7251450FFF6755562CD70CEF39A7D5`。
- 使用独立空目录 `--test-profile` 和 `--ui=quick --show` 试启动包内程序。进程加载包内 Qt Core、QML、Quick、Quick Controls、Quick Layouts 和 offscreen 插件。5.5 秒观测期内未提前退出，QML 导入记录包含主面板和动效设置。仅结束本次创建的离屏进程。日志在 `build/contracts-20261215/p15ab-startup-b2328457ebd3492bab837be399529c5c/`。
- 2026-12-15 勘误。复查上述 `stderr.txt` 发现 6 次 `QQmlComponent: Component is not ready`，首次检查漏计了附加式悬浮提示的动态导入失败。P15ac 首包复现了同一现象，只在隔离对照进程中提供通用 Controls 模块后告警归零。P15ab 保留为回滚版本，仍有此限制。
- 同次交付前的开发构建通过四项基础 CTest，软件离屏应用契约 286 通过、0 失败、7 跳过。OCR 另行通过，私有桌面渲染差异和剩余范围见[交互验证](motion-desktop-release-2026-12-13.md)。

## 整理和未验收范围

仅清理本次打包根目录下的 `source/` 重复快照及嵌套编译树、外层 `CMakeCache.txt`，共 1,573 个文件、737,720,994 字节。清理前确认路径无重解析点，并核对了源码归档。保留的 315 个文件清理前后 SHA-256 全部一致，含运行目录、便携包、项目及 Qt 源码归档、绑定和清单。

安装前后均未发现运行中的日常 MyPaste。没有启动或关闭日常实例，没有读写系统剪贴板、日常历史或设置。桌面快捷方式实际显示、托盘、外部应用接收、真实焦点切换和默认渲染动效仍待验收。
