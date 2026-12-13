# P15z｜桌面 Quick Release 更新与过程文件清理

日期：2026-12-13

## 交付范围

本轮使用仓库源码 HEAD `f231e1377fce123b936112290c25411ec3a89aba` 重新构建并打包 Release/Quick，随后通过安装器切换桌面入口。构建结果 `package-result.json` 为 `passed=true`，配置为 Release，Quick 已启用，测试目标未启用；安装器返回 `Status=installed` 和 `RequiresRestart=true`。

包内可执行文件 SHA-256 为 `97E9FCB6DD6F1440A72F17728E90FDFE7D3DF305BA4985AFD44CA0144569C00C`，安装后文件的 SHA-256 与包内及 `package-result.json` 的 `binarySha256` 一致。便携 ZIP 的 SHA-256 为 `0F5DD7558105329801DEA5251498FFBB2DB4D8C9D89EEEE7F1A842B56579BEBE`；许可材料状态仍为 `partial`。

## 桌面入口与运行状态

- `current.json` 指向 `C:\Users\ADMIN\AppData\Local\Programs\MyPaste\versions\20261213-064705-97e9fcb6dd6f-be2755e4b2234988a009c617b456849a\MPaste.exe`，记录的哈希为 `97E9FCB6DD6F1440A72F17728E90FDFE7D3DF305BA4985AFD44CA0144569C00C`。
- `C:\Users\ADMIN\Desktop\MyPaste.lnk` 的 `TargetPath` 与上述安装文件一致，工作目录为同一版本目录，参数逐字为 `--ui=quick --show`。
- 旧 r4 回滚目录仍保留：`C:\Users\ADMIN\AppData\Local\Programs\MyPaste\versions\20261211-130255-fd7c4060ea3c-a356a67605eb469d91d288a6a93aaab1`；其 `MPaste.exe` SHA-256 为 `FD7C4060EA3C7BFBF766A2652DDA9EB74D8E487001C16A7000F868B8E0EAED7C`。
- 安装期间没有停止、启动或重启日常 MyPaste。PID `29556` 仍运行旧目录 `20261213-031739-303b1d895837-021da53010b744deb8d8bf483cfb298a` 的 EXE；安装器要求重启，用户正常退出旧实例后，下次点击桌面快捷方式才会载入新版本。

## 过程文件清理

安装证据固化后按白名单清理：

- 删除本轮 Release/Quick staging：`build/p15z-release-20261213-f231e13-r1`。
- 删除已完成 P04aw 的 Debug/Quick/Tests 构建树：`build/p04aw`。
- 从 `build/p04av` 删除 CMake/Qt/EXE 构建树、旧 baseline profile 和 profile 日志、历史、临时结果；保留 `run-contracts.ps1`、两组报告引用的 `profile/artifacts/` 截图及 `application-contracts.txt`。
- 删除技能运行产生的未跟踪状态目录：`.codex-efficient-workflow/`。
- 未删除 `docs/verification/*.md`、用户历史/配置/凭据、安装当前版本或旧 r4 回滚版本，也未清理根目录既有运行文件。

## 验证边界

本轮完成了源码快照、Release/Quick 打包、安装切换、快捷方式核对和哈希核对。构建输出只有已有的 Qt `invalidateFilter()` 弃用警告及 windeployqt 关于可选 D3D12 `dxcompiler.dll` 的提示，没有打包错误。本轮没有启动新实例做桌面视觉验收，也没有运行自动测试；圆角、字体、图标、搜索/菜单及显隐、选择、滚动动效的真实桌面观感仍待用户下次正常重开后确认。
