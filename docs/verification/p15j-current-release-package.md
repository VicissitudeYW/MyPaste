# P15j 当前源码 Release 便携包

2026-12-06，在新的仓库内目录执行既有完整打包入口，Release 构建与 ZIP 生成一次通过，退出码 0。构建使用 Qt 6.11.2、MinGW 13.1.0 与 CMake 3.31.6，Quick 开启、测试入口关闭、Windows 部署开启。主流程未修改业务源码或打包脚本。

```powershell
./tools/windows/package.ps1 -Parallel 4 -BuildDirectory 'build/p15j-release-20261206-101411'
```

外层命令开始于 10:14:20.835，结束于 10:17:07.940，共约 167.1 秒。完整 stdout、stderr 和退出码分别保存在 `build/p15j/package.stdout.log`、`package.stderr.log` 与 `command-result.json`。新目录及 CMake 清理的四个目标在执行前均解析为该新构建目录内的绝对路径，记录见 `preflight.json`。

## 源码与产物

打包记录的源码 HEAD 为 `59eedfd735087428f33e4c924268c159a492d267`，`sourceDirty=true`。实际内容差异仅有登记本片的 `.agent/MEMORY.md`，另有根 CSV、旧计划和 Python 缓存等未跟踪文件。`qml.qrc` 在 status 中标为修改，其原始字节与 HEAD 完全一致。构建前后比较全部 623 个已跟踪文件，摘要均保持，五项保护路径也保持。源码证据见 `build/p15j/source-before.json` 和 `source-verification.json`。该包记录工作树来源，不作为干净检出产物声明。

| 项目 | 实际结果 |
| --- | --- |
| ZIP | `build/p15j-release-20261206-101411/MPaste-0.8.9-win64.zip` |
| ZIP 大小 | 27401747 字节 |
| 展开目录 | `build/p15j-release-20261206-101411/package/MPaste` |
| ZIP 文件数 | 294 |
| 材料数据行 | 126，repo 107、Qt 5、MinGW 14 |
| 载荷数据行 | 164 |
| 已知材料缺项 | `[]` |
| 材料状态 | `partial` |
| 桌面验收 | `not_run` |
| 应用执行次数 | 0 |

```text
MPaste.exe SHA256
3BE920BD77B340CE97CF5F40C36ED4BBD768542D6B8233111DF20494503383BD
MPasteMcpBridge.exe SHA256
5CDDE1A60913646358C6E1E63A8310974D4D864DB0AAB61D4A1F572929654515
ZIP SHA256
2E410C3D818B013B015E087572E1512BDC7EE3ECAEF656DDB48CEC69DBA5B5EC
materials.tsv SHA256
FDED86455DF6CCC7DA0ADA9965C11AD49C4C10BBC9BFBE37FA29B61F4C496FD1
```

本次载荷来自当前源码的新构建。完整入口完成必需应用、bridge、Qt/QML 模块、插件、翻译和材料检查，逐项核对源目标摘要、来源完整性、材料缺项及载荷覆盖。

## 文件核验与警告

复用 P15d 的 ZIP 字节核验脚本，增加归档重复路径、顶层路径、父级路径及符号链接检查后执行一次。ZIP 和展开目录的完整文件集合与 294 个文件的 SHA-256 全部一致，应用、bridge、ZIP 及材料索引摘要与打包结果一致。结果见本轮构建目录的 `p15j-zip-verification.json`，脚本位于 `build/p15j/verify-zip.py`。构建配置另从实际 `CMakeCache.txt` 核对。

stderr 记录 32 条编译警告和两条部署警告。编译警告含 15 条 API 弃用、一条 `SensitiveContent` 枚举未覆盖、13 条未使用符号，以及三条 OLE 类非虚析构诊断。两次 windeployqt 均报告未找到 `dxcompiler.dll` 与 `dxil.dll`。原始诊断和分类位于 `build/p15j/warnings.json`，本片未更改这些源路径。Direct3D 12 及相关特性的运行表现仍需单独验收。

stdout 另有一处 AutoMoc 警告，`widget/MPasteWidget.cpp` 包含 `MPasteWidget.moc`，但该文件没有相应的元对象宏。配置阶段还重复输出四条缺少 `WrapVulkanHeaders` 的提示。上述生成期与配置期诊断保存在 `package.stdout.log`，未计入 `warnings.json` 的 34 条 stderr 诊断。本次构建和打包成功，相关运行表现继续待验。

收尾观察到 MPaste 与 bridge 进程数均为零，记录见 `build/p15j/process-observation.json`。本片仅执行编译、部署工具、材料核验及归档文件核验，未运行应用。

## 独立审查与剩余边界

两组星驰 Verifier 与干净上下文 Skeptic 均规格 PASS、质量 PASS，未关闭确认缺陷 0 项。来源组发现一项 stdout 诊断披露缺口，补充后已关闭。报告分别为 `build/p15j/verifier-artifact.md`、`verifier-source.md` 和 `skeptic.md`。原冻结 14 项在披露修订后仅正式报告变化，其余 13 项保持。

本片关闭当前源码 Release、完整 package 入口与新 ZIP 的交付验证缺口。该 ZIP 保存在本机仓库构建目录。日常安装切换、实际远程 Actions、升级保数据、原生桌面、多屏/DPI、系统材质、真实目标应用及可选第三方客户端等验收继续开放。前片保留的完整许可、资源出处、SBOM 二进制摘要差异及对应源码义务仍开放，材料整体状态为 `partial`。
