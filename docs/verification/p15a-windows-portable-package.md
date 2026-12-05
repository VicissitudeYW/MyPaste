# P15a Windows Release 便携包

2026-12-05 完成独立 Release 构建、ZIP 打包与解压包离屏启动。此片交付可复用打包入口和本地可审查产物，P15 的安装升级与真实桌面验收仍待完成。

## 产物与来源

本轮从 `7ae6e859c510a38d8f61ce4717e41772c09a4f8b` 的工作树构建，`sourceDirty=true`。变更包括本片的脚本、CMake 和文档，以及当时存在的未跟踪文件。完整清单保留在 `build/p15a-release-20261205/package-result.json`。该源码提交号表示构建基线，产物包含本片尚未提交的打包规则。

| 项目 | 结果 |
| --- | --- |
| 构建目录 | `build/p15a-release-20261205` |
| ZIP | `build/p15a-release-20261205/MPaste-0.8.9-win64.zip` |
| ZIP 大小 | 26,854,142 字节 |
| 展开包目录 | `build/p15a-release-20261205/package/MPaste` |
| 包内文件数 | 164 |
| 配置 | Release、Quick ON、Tests OFF、Windows deploy ON |
| 打包状态 | completed，passed=true |
| 桌面验收状态 | not_run |

SHA-256 取最终包内文件，应用已经过既有 CMake strip 步骤。

```text
MPaste.exe
3A2ACAA1BC8571A449B384C7CB78DB202EB8C7E2F6AD695F81BF63F882616198

MPasteMcpBridge.exe
8AFECBC607449C52060044F5CDB00B327CB983490F7D3B42CB16893B58E816A8

MPaste-0.8.9-win64.zip
59A61E1AE2D9DCDBD73D9E8D982153FE0EA0D5B115D5A1EFBBC4EDB2C6C58BC2
```

## 打包入口

`tools/windows/package.ps1` 复用 `build.ps1` 的工具链 manifest 与配置流程，默认创建唯一的新仓库内构建目录。显式目录也必须是新的仓库内目录，路径中的既有文件或重解析点会被拒绝。脚本运行开始记录 `running` 和 `passed=false`，失败时保留证据并记录 `failed`。

本轮实际命令如下。

```powershell
./tools/windows/package.ps1 `
  -BuildDirectory D:\Projects\Cpp\MyPaste\build\p15a-release-20261205 `
  -Parallel 8 *> build/p15a-package-build.txt
```

CMake `package` 目标退出码为 0。构建日志仍包含已有的 AutoMoc、`invalidateFilter()` 弃用及未使用函数警告。

包内包含主应用、MCP bridge、Qt/QML、平台与图像插件、匹配的 MinGW runtime、应用简中翻译、项目 GPL LICENSE、保留既有 Credits 的 README.md 和启动说明。Quick 通过 `MPaste.exe --ui=quick --show` 启动，默认 Widgets 通过 `MPaste.exe --show` 启动。包内 `qt.conf` 如下。

```ini
[Paths]
Prefix=.
Plugins=.
QmlImports=qml
Translations=translations
```

Qt 部署与 qt.conf 语义经 Context7 `/websites/doc_qt_io_qt-6`、检索和 Qt 官方页面交叉核对。未取得单独的 6.11.2 文档索引，使用现行 Qt 6 官方文档，并以本机固定工具链构建验证。资料副本位于 `build/p15a-qt-windows-deployment.html`、`build/p15a-qt-qt-conf.html` 与 `build/p15a-qt-deploy-search.html`。

## 实际验证

PowerShell parser 和 `git diff --check` 通过。三种目录输入均在构建前拒绝，证据在 `build/p15a-path-refusals.json`。

| 输入 | 结果 |
| --- | --- |
| `.` | 拒绝仓库根 |
| `D:\Projects\Cpp\MyPaste-neighbor` | 拒绝仓库外目录 |
| `build` | 拒绝已有目录 |

离屏探针从 ZIP 展开到新的 `zip-probe-<GUID>`，在解压后的 MPaste 目录运行主程序。独立 profile 使用中文和空格路径。启动环境清除 Qt/QML/QSG/QPA 变量，PATH 仅含系统目录，显式选择包内 offscreen 插件与 software Quick。

```powershell
./build/p15a-probe.ps1 `
  -PackageResultPath D:\Projects\Cpp\MyPaste\build\p15a-release-20261205\package-result.json
```

最终证据为 `build/p15a-release-20261205/package-probe-result.json`。

- 解压包应用存活 2,500 ms，主窗口句柄为 0。
- 观察到的 23 个 Qt、平台插件与 MinGW runtime 模块全部来自解压包。
- 已加载 Qt6Core、Qt6Quick、Qt6Qml、qoffscreen 和三个 MinGW runtime。
- 解压后应用 SHA-256 与打包记录一致。
- 正式包执行 `--sharing-contracts` 返回 2，并提示需要 test build。
- 包内 bridge 执行 `--invalid` 返回 1，并提示使用 `--client <uuid>` 的有效参数格式。
- stderr 与独立 profile 日志未出现 QML 初始化失败、缺模块或动态库加载失败。
- 本轮自有应用和 bridge 进程已退出，`build/p15a-process-exit-check.json` 中 processCount=0。

首次探针预期 bridge 的另一条无效参数诊断，实际程序返回用法提示，导致断言失败。按源码修正断言后通过，首次结果保留在 `package-probe-first-result.json`。应用、bridge 与 ZIP 均沿用同一份构建产物。

offscreen profile 日志包含缺少 `lib/fonts` 的警告。本片按已有依赖范围打包，未加入本机字体。原生 Windows 字体渲染仍属于桌面验收。

## 审查与剩余边界

两组星驰 Verifier 与干净上下文独立 Skeptic 的规格、质量结论均为 PASS，确认缺陷和开放阻断项均为 0。报告位于 `build/p15a-paths-review.md`、`build/p15a-artifact-review.md` 与 `build/p15a-skeptic.md`。产物组复算 ZIP 全部 164 个成员与包目录对应文件的 SHA-256，差异为 0。

相对 QML 查找有清除 QML 环境后的实际加载证据。探针显式设置了平台插件路径，`Plugins=.` 的独立动态查找仍待验证。Widgets 本轮只核对默认启动语义，bridge 只核对装载和参数入口，图像插件、TLS 与 MCP 授权会话的全部运行分支仍未覆盖。路径拒绝的重解析点分支、故意构建失败和环境恢复故障注入由源码审查覆盖。

此片只将项目 GPL 与现有上游署名纳入包内。Qt 及所有第三方 runtime 的完整许可材料审计仍待完成。本地产物尚未对外发布。

离屏启动核验覆盖包内依赖来源和 Quick 初始化。真实 Windows 平台插件、系统剪贴板、快捷键、EmEditor 焦点、托盘、多显示器/DPI、原生选择器、安装升级与重启后的完整桌面行为尚未验收。此次遵循用户减少测试和避免占屏窗口的要求，验证结束后关闭本轮进程。
