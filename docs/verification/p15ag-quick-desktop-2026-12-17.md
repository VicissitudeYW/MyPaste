# P15ag Quick 桌面交付（2026-12-17）

本轮 Release/Quick 包已安装为当前用户的桌面版本。安装脚本未启动应用；桌面真实视觉验收仍标记为 `not_run`。本记录把打包、安装、静态入口核对和桌面接受分开。

## 交付包

| 项目 | 实测/记录 |
| --- | --- |
| 构建配置 | Release；Quick 开启；测试关闭；Windows deploy 开启 |
| 包目录 | `build/p15ag-release-20261217-quick/package/MPaste` |
| 便携 ZIP | 36,890,481 字节；SHA-256 `40402EC87F2B837CF444B325DC4CDB550ADFC7DBC1CF77BF515DC3430722A5FE` |
| 包内文件 | 308 个、99,621,429 字节；没有 `MPasteMcpBridge.exe` |
| 包内 EXE | 3,892,239 字节；SHA-256 `858F8FB1851BD5B2E1C1368775815F6ABB289C9D042FCE008329F7910DE8BC6D` |
| 项目源码包 | SHA-256 `7F024E40432C0CEC13753A4E320187F3146D89B3077A05938EA10B17DEC0D70B` |
| Qt 源码包 | Qt 6.11.2；SHA-256 `03B89BF730320A7C8C29C218629F65500EC82740D1B073688098B692B01EEB4E` |
| 交付索引 | SHA-256 `2EBA29E9B5AB151C2403D605EE24FF1712F15A622737DD9712BB4F26F197ABA6`；六个角色 |
| 交付状态 | `package-result.json` 与 `release-delivery.json` 均 `completed/passed=true` |
| 源码状态 | `sourceDirty=true`；`sourceHead=f3e954d8e8a6601a146ebb3442853a9950cab64a` |
| 许可状态 | `licensingMaterialsStatus=partial`；本轮不扩写为完整许可覆盖 |

交付索引中的六个角色、长度与 SHA-256 已核对；便携 ZIP 中也没有退役 MCP bridge。源码快照记录了当前工作树的变更，不能把该包当成干净提交产物。

## 安装状态

| 项目 | 实测/记录 |
| --- | --- |
| 安装回执 | `C:\Users\ADMIN\AppData\Local\Programs\MyPaste\install-result.json`；`Status=installed`、`passed=true` |
| 当前版本目录 | `C:\Users\ADMIN\AppData\Local\Programs\MyPaste\versions\20261217-064808-858f8fb1851b-6ea6e2ebf9ce467e993303113dcec6a1` |
| 当前 EXE | SHA-256 `858F8FB1851BD5B2E1C1368775815F6ABB289C9D042FCE008329F7910DE8BC6D` |
| 快捷方式 | `C:\Users\ADMIN\Desktop\MyPaste.lnk` |
| 快捷方式哈希 | SHA-256 `6005045BB1565F6CB4A03D27B73DA425D8F27667EDF7B4EBFD54877B03229C9B` |
| 快捷方式参数 | `--ui=quick --show` |
| 工作目录 / 图标 | 新版本目录；`MPaste.exe,0` |
| 当前状态 | `current.json` 的 `Ui=quick`、参数、Binary 与哈希均匹配 |
| 回滚版本 | `20261215-190712-0bc056507248-c5cff29468aa44eaa5e4ce5ff119d8b9`；EXE SHA-256 `0BC056507248EF41A2B74FA74D1EE1A8C470498697720240E12E06375E50A8B2` |

安装目录含 309 个文件、99,688,644 字节；其中 308 个载荷文件与包目录逐文件比较，缺失 0、额外 0、哈希不一致 0，唯一额外文件是安装器生成的 `.mypaste-version.json`。当前状态 ID 为 `dbc29f21240b462ab8ef6a216baa4be0`，上一状态 ID 为 `0d03855e5a304cc38b993c4a47caf69d`。安装期间未发现 `MPaste.exe` 运行进程，旧版本目录保持存在。安装回执位于安装管理目录，不写回只读包目录。

## 前端范围

本版包含此前的圆角面板、苹方优先字重、Apple 风格应用图标、默认关闭 Acrylic、编辑气泡头栏、卡片菜单图标与操作名称、菜单快捷键目标与 Space 激活、搜索筛选、窄窗标签适配，以及 Quick 定位过渡。MCP 与本地写作入口已从当前构建接线和运行时界面移除；旧配置、凭据和历史数据保留兼容边界。

当前仍未完成真实桌面层面的整屏视觉验收：显隐与卡片转场的 DWM/物理 DPI 观感、菜单与设置独立面板的圆角和焦点、搜索窄窗实际观感、托盘/快捷键淡入淡出仍需人工验收。Acrylic 保持关闭，非 DWM 磨砂只是后续评估项。

## 验收边界

- 本轮完成了 Release/Quick 打包、交付索引核对、安装、快捷方式静态核对、回滚目录保留和逐文件载荷比对。
- 没有启动、关闭或重启日常 MyPaste，也没有访问真实剪贴板、历史或配置。
- `DesktopAcceptance=not_run`；安装成功不代表用户点击后的窗口、图标、热键、托盘或动画已接受。
