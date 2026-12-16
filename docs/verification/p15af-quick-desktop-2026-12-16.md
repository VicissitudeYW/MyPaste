# P15af Quick 桌面交付（2026-12-16）

P15af Release/Quick 已安装为当前用户的桌面版本，快捷方式 `MyPaste.lnk` 指向本次版本。此前交付与整理的完整材料保存在 `build/p15af-release-20261216-quick/` 和 `build/cleanup-20261216/folder-16/`。本记录区分已安装、打包检查、自动测试和真实桌面验收；不把它们合并成一个“全部通过”结论。

## 安装状态

| 项目 | 实测/记录 |
| --- | --- |
| 快捷方式 | `C:\Users\ADMIN\Desktop\MyPaste.lnk` |
| 启动目标 | `C:\Users\ADMIN\AppData\Local\Programs\MyPaste\versions\20261215-190712-0bc056507248-c5cff29468aa44eaa5e4ce5ff119d8b9\MPaste.exe` |
| 参数 | `--ui=quick --show` |
| 工作目录 / 图标 | 该版本目录；图标来源为 EXE 内嵌图标，索引 0 |
| 当前安装状态 | `0d03855e5a304cc38b993c4a47caf69d` |
| 上一状态 / 回滚版 | `1f2fbcb2a94541febf3ceb7c43dd671b`，P15ae，EXE SHA-256 `D21E8C8B8DDE2AF205F26A8F52BEBF5717E46DEA837307330624EA3F778C9A02` |
| 当前 EXE SHA-256 | `0BC056507248EF41A2B74FA74D1EE1A8C470498697720240E12E06375E50A8B2` |

只读核对了 `current.json`、安装结果和桌面快捷方式：目标、`--ui=quick --show` 参数、工作目录及 `MPaste.exe,0` 图标位置相符；快捷方式目标文件 SHA-256 与候选包 EXE 相同。`RequiresRestart=true`。没有启动、关闭或重启桌面日常实例。`DesktopAcceptance=not_run`：快捷方式静态属性核对不代表用户点击后的真实窗口、图标呈现、热键、托盘或视觉验收。

## 包与验证

| 项目 | 结果 |
| --- | --- |
| 构建配置 | Release，Quick 开启，Windows 部署开启，测试关闭 |
| 便携包 | 308 个文件；`MPaste-0.8.9-win64.zip` 为 36,889,347 字节，SHA-256 `C953D645F40E00BCE342EFA7174FB4DF7B05574CC9F938B83B28696855A8989C` |
| 便携包 EXE | SHA-256 `0BC056507248EF41A2B74FA74D1EE1A8C470498697720240E12E06375E50A8B2` |
| 项目源码包 | SHA-256 `e20da6d2c3f2043694266b3b676b81b482bfd850e8c8ba2eb46cc0b3ea2ab72d`；源码清单记录 748 个项目文件，ZIP 共 749 项（含清单），不包含构建目录 |
| 安装器契约 | 合成包验证 33 / 0 / 0；只证明安装器文件属性与状态契约，不代表真实启动 |
| 开发版 CTest | 4/5 测试通过；`application_contracts` 为 288 通过、3 失败、7 跳过，失败详情见下文 |
| 许可材料 / 源码状态 | `licensingMaterialsStatus=partial`，`sourceDirty=true`；虽报告未列出缺失材料项，仍不能据此宣称许可材料完整或源码是干净提交 |

打包索引的 `passed=true` 表示打包流程完成，不等价于自动测试全绿或真实桌面接受。`testsEnabled=false`，故 Release 包构建没有运行自动测试。独立开发版 CTest 的 `application_contracts` 有三项失败：`settingsShortcutTextRemainsFullyVisible` 与 `settingsFitShortWorkAreaAndRevealFocus` 的水平滚动最大值均实际为 94（预期 0）；`quickHighContrastPaletteMapsAndRestores` 的末卡可见宽度断言失败。失败现场保存在 `build/dev/p02-contract-profile/artifacts/application-contracts.txt` 与 `build/dev/Testing/Temporary/LastTest.log`。当前没有证据确认根因，不把它们归因于某个字体/环境因素，也不将其删除或改写成通过。

## 保留与收尾

`build/p15af-release-20261216-quick/source/MPaste/build/` 是本次源码快照里的实际 CMake/Qt 构建部署树，520 个文件、650,738,148 字节（约 620.4 MiB）。CMake 配置为 Release、Quick 开启、测试关闭、Windows 部署开启。其 `MPaste.exe` SHA-256 为 `39777B62197CDE45DBA281853F19C83E3556400117BBA14CD328AA0D1677DB0B`，与已部署/便携包中的剥离版 EXE 不同；外层包与构建树有 164 个相对路径交集，其中 160 项完全相同、4 项不同（EXE 和三个 MinGW 运行库）。这是打包流程对包内 EXE 与运行库做 `strip` 的预期结果，不是可逐项删除的重复副本。

源码归档与清单都排除了构建目录，说明它可在日后重新生成；但本轮仍保留该构建树作为活动交付诊断材料。逐文件路径、字节数和 SHA-256 清单为 `build/cleanup-20261216/folder-16/p15af-source-build-before.json`。待自动测试失败得到处理、交付现场封存后，再单独评估是否移除整个树；不要只删其中与外层相同的 160 项。

没有在本轮整理中启动应用、运行新测试、改动桌面安装入口或用户数据。日常桌面目视验收、实际热键/托盘路径、`application_contracts` 三项失败的根因、许可材料 `partial` 的收口仍未完成。

## 2026-12-16 复核补充

- 字体目录单变量复核使用同一开发 EXE（SHA-256 `E2D3484CB97973BB24E3DCC27AEF60C3BE5E5E1E0285816006EEE9CD57E3FE71`），为三项方法分别新建隔离 profile，并把 `QT_QPA_FONTDIR` 设为存在的 `C:\Windows\Fonts`。三项仍失败：两个设置契约的水平滚动最大值为 94，高对比契约在 768×360 离屏窗口中末卡可见宽度为 0；这说明换字体目录没有消除失败，但根因仍未闭环。详细条件和报告见 `build/goal-verify-20261216/contracts/fontdir-rerun-summary-20261216.md` 与同目录各方法日志。
- 条件矩阵的 1200×1000 与 1200×480 均通过，普通 768 宽配置仍失败，不得用宽屏/短屏合成通过替代标准 CTest。只读几何审查指出，设置窄宽溢出具有产品侧证据，不能仅放宽断言；高对比末卡契约在首次显示后没有显式滚动到末卡，当前不足以判定产品缺陷。原始全套 CTest 与三个失败现场均保留。
- 后续用精确窗口身份复核安装版：仅将标题为 `MyPaste — Qt Quick`、尺寸至少 200×100 的窗口作为面板，使用新隔离 profile 和私有桌面；同一个 HWND 显示→隐藏→重显，两个独立 `--toggle` 进程均 exit 0，主进程正常退出、无强制结束且日志无错误。证据在 `build/goal-verify-20261216/startup-native-window-identity/result.json`。旧 `after-integrity.json` 的布尔汇总曾被 PowerShell 变量作用域写成 false，已根据实际安装文件重算为 true；安装 EXE、包内 EXE、`current.json` 与快捷方式四项 SHA-256 均与探针摘要一致，修正回执见同目录 `after-integrity.json`。这四项不等于完整安装目录校验；测试期间主进程存活与收尾时主进程已退出是两个时点的观察。
- 该复核只证明安装版私有桌面的目标面板显隐与二级 IPC，不覆盖日常桌面视觉、真实热键/托盘、跨应用粘贴、原生 DWM 观感或用户接受。
