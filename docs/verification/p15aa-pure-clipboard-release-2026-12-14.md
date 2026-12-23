# P15aa 纯剪贴板 Release/Quick 交付

日期：2026-12-14。范围是当前工作树的 Windows x64 Release/Quick 打包、安装入口核对和交付目录整理；不包含启动日常实例或桌面视觉验收。

## 交付结果

- `package-result.json`：`status=completed`、`passed=true`、Release、Quick 开启、测试关闭、`sourceDirty=true`；桌面验收为 `not_run`。
- 包目录含 307 个文件。安装目录含相同的 307 个业务/运行时文件，另有安装器管理的 `.mypaste-version.json`。
- 包目录与安装目录逐项按相对路径、字节数和 SHA-256 比对，307/307 一致，0 个差异；便携 ZIP 解包内容与安装目录同样一致。
- `release-delivery.json` 的 6 项交付摘要与索引哈希重算通过。
- 包内无 MCP、Writing、LocalMcp 或 LocalWriting 实现文件。`source-files.json` 中出现的相关路径是 dirty 工作树的删除记录，不代表交付包仍包含这些实现。

## 桌面入口与图标

- `C:\Users\ADMIN\Desktop\MyPaste.lnk` 的目标为当前安装版本 `C:\Users\ADMIN\AppData\Local\Programs\MyPaste\versions\20261214-121254-7f55488849ea-1c71b8cf78ce4ab2ba7df4c61ea8ad49\MPaste.exe`。
- 参数为 `--ui=quick --show`，工作目录为同一安装目录，图标为 `MPaste.exe,0`。
- 目标 EXE SHA-256 为 `7F55488849EA347C4C0BC184F02B991A13B10A9A2B362D8CA439F687B105641D`，与包内 EXE、`current.json` 和 `install-result.json` 一致。
- `resources/mpaste.ico` SHA-256 为 `E2722555265E5D8D8FE899D3C3A7C4A0BBB0E6C1081598F74F33D5CEABCFE3CA`；ICO 含 16/20/24/32/40/48/64/128/256 九帧，均为 32bpp，且九帧均在 EXE 中逐帧匹配。

## 整理与保留

- 完成交付核对后删除 `build/p15aa-release-20261214-pure-clipboard/source`（源码快照及嵌套编译树，约 719 MiB）和外层 `CMakeCache.txt`。
- 保留 `package/MPaste`、便携 ZIP、项目源码 ZIP、Qt 源码 ZIP、绑定与清单、`package-result.json`、`release-delivery.json`，以及既有 Qt 供应链缓存和旧安装回滚版本。
- 根目录 Qt 6 运行库 `Qt6Gui.dll` 通过 Qt 公司签名核验，是安装/打包依赖，不属于测试产物，未删除。

## 未完成的验收

- 没有启动、关闭或重启日常 MyPaste，没有读取或修改真实剪贴板、历史和配置。
- 没有运行桌面目视验收；圆角、字体、图标缓存、搜索/菜单观感、显隐和交互动效仍需用户下次从桌面快捷方式打开后确认。
- Acrylic 路线按用户决定保持关闭；非 DWM 材质仍是后续评估项。
