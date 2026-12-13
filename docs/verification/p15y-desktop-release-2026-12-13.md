# P15y｜Quick 前端完善更新到桌面安装版

日期：2026-12-13

## 打包来源与验证

- 源码基线：`3415ab031c33a02167878f55fb3afb90d2de66f4`（DE05），包含 P04at、P04aq、P04ar、P04as、P04au 及此前已提交内容。
- Release 输出：`build/p15y-release-20261213-r2/`；`package-result.json` 为 `status=completed`、`passed=true`、`configuration=Release`、Quick 开启、tests 关闭。
- `CMakeCache.txt` 核对 `CMAKE_BUILD_TYPE=Release`、`MPASTE_ENABLE_QUICK_UI=ON`、`MPASTE_BUILD_TESTS=OFF`、`MPASTE_ENABLE_WINDOWS_DEPLOY=ON`。
- 包内 `MPaste.exe` SHA-256：`303B1D895837D81CC81BB0F0B5711391D437E7BDCE040CCC7AB0894E840E286C`；便携 ZIP SHA-256：`DB5FAD008254622552D754DBB798B80286C6EDC23C0498EB679D8DB8A2371A86`。
- Release 交付索引中的便携 ZIP、项目源码 ZIP、Qt 源码 ZIP、绑定文件及两份清单均按记录核对长度和 SHA-256 一致。Qt 伴随源码使用此前已通过校验的 Qt 6.11.2 收集根。
- 源码快照标记 `sourceDirty=true`，唯一变更为本轮临时 `更新桌面安装版 TO DO list.csv`；快照工具明确排除根目录 TODO CSV，因此该文件未进入构建或源码归档。代码来源仍是上列已提交 HEAD。
- 未运行测试入口、Quick 启动 smoke 或桌面视觉验收。Release 构建日志有 Qt 弃用及现存 unused/switch 警告；链接、部署和最终交付校验均成功。

## 桌面安装核对

- 受管安装结果：`Status=installed`、`passed=true`、`RequiresRestart=true`。
- 安装版本目录：`C:/Users/ADMIN/AppData/Local/Programs/MyPaste/versions/20261213-031739-303b1d895837-021da53010b744deb8d8bf483cfb298a`。
- 安装 EXE、`current.json`、安装报告及 Release 包的 EXE SHA-256 均为 `303B1D895837D81CC81BB0F0B5711391D437E7BDCE040CCC7AB0894E840E286C`。
- 桌面 `C:/Users/ADMIN/Desktop/MyPaste.lnk` 的目标和工作目录均指向新版本，参数为 `--ui=quick --show`；上一版 r4 仍保留。
- 安装及核验期间没有运行中的 MPaste；没有启动或关闭日常实例，也没有触碰真实历史、配置或剪贴板。用户之后从桌面快捷方式打开即可进入新版本。

## 验收边界

P04at 默认停用 DWM Acrylic，以及 P04aq 编辑气泡头栏、P04ar 菜单列、P04as 菜单快捷键、P04au 搜索筛选布局已包含在新 Release 中。安装成功不代表真实窗口已目视验收；应用第一次打开时仍需确认圆角外沿、无磨砂背景下的视觉效果、字体/图标清晰度、菜单和窄窗搜索交互。DWM Acrylic 路线保持关闭，完整许可/资源出处状态仍为 `partial`。
