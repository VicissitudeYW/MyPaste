# Windows 开发与验证工具

Windows `package` 目标在写许可清单前检查旧版 `MPasteMcpBridge.exe` 是否残留。发现时请用全新构建目录重新打包。`package.ps1` 也检查成品目录，不删除已安装的旧版本。

`preview-panel-material.ps1 -ShowNative` 默认显示无 Acrylic 的 Quick 面板；脚本先离屏准备合成历史，再在鼠标所在屏幕显示约十秒的明暗测试背景和面板，随后关闭本次实例。用当前源码的 `-WithTests -WithQuick` 构建（默认 `build/p04ak/repair-build`），可加 `-Theme Dark` 检视 QML 表面；`-WithAcrylic` 显式打开旧材质诊断，`-WithoutAcrylic` 保持无材质对照，`-NoBackdrop` 保留背景 HWND、圆角区域和层级并停用 Accent，`-ReapplyRegionAfterAcrylic` 在 Accent 初始化后重提交同一圆角区域，`-SystemBackdrop` 则关闭 Accent 并请求 DWM System Acrylic。诊断开关互斥，且仅测试构建与隔离 profile 可用。当前 DWM Acrylic 探索已暂停；`-NoBackdrop` 等入口只用于历史对照，不代表默认产品路径，其窗口区域契约也不证明最终桌面像素。P04al 之前的二进制不支持这些对照。只用新建测试目录，不截图、不注册全局快捷键。不带 `-ShowNative` 只打印用法。

P02d前端整合与P02e日常交付：日常版使用`build.ps1 -WithQuick -Configuration Release -BuildDirectory 'build/p02-daily-release'`（不传WithTests），独立windeployqt运行包及明确`--ui=quick --show`快捷方式；保留根旧便携包回退。安装位置、原数据备份和启动证据见[日常交付](../../docs/verification/p02e-daily-app.md)。合成入口p02.ps1仍仅用于隔离手测，不再作为日常启动入口。

P02a Quick美化构建使用`-BuildDirectory 'build/p02a-ui-build'`，不要启动默认旧目录。`p02.ps1 -BuildDirectory 'build/p02a-ui-build' -Ui quick -PrepareOnly`只准备合成profile；打印的Quick/Widgets后续命令均保留解析后的绝对构建目录并转义路径单引号。实际启动还须先从托盘退出冲突实例，不由脚本自动结束；详见[P02a](../../docs/verification/p02a-panel-typography.md)。

P02：bootstrap.ps1 -WithQuick 补齐并校验同版本 QML/Quick；build.ps1 -WithTests -WithQuick -BuildDirectory 'build/p02-qml-build' 构建可选宿主，默认不传 -WithQuick 仍独立构建 Widgets。p02.ps1 -PrepareOnly 只准备双宿主合成 profile；后续 -Ui quick/widgets -ProfileDirectory '<准备所得绝对目录>' 使用同一历史对照，并从 profile 的 settings.ini 显示实际唤起快捷键（将 Meta 显示为 Win）。实际启动会替换系统剪贴板为合成种子，须先退出冲突实例；脚本不结束现有进程。详见 [P02记录](../../docs/verification/p02-qml-adapter.md)。

P02f5 Windows History 反向发布使用Quick宿主与格式为 `P02f5-MYPASTE-TO-WIN-<32位十六进制>` 的唯一标记。`NativeClipboardSmoke` 跳过启动种子、暂停系统剪贴板采集并仅经Quick宿主发布一次，关闭自动键盘发送。先用Windows PowerShell 5.1运行 `powershell.exe -NoProfile -ExecutionPolicy Bypass -File ./tools/windows/p02f5-history.ps1 -Action Snapshot -BaselinePath '<新基线路径>'`，再启动该标记模式，最后将宿主报告中的 `historyMarkerSha256` 传给 `-Action VerifyMarker`。探针使用 WinRT `Clipboard.GetHistoryItemsAsync` 比较匿名化条目 ID，仅在单个新增文本项的 SHA-256 与标记一致时删除该项并验证基线恢复。条目数变化、History 状态异常或摘要不匹配时不读取正文或执行删除。当前系统剪贴板会保留本轮合成标记。

- `bootstrap.ps1`：下载并校验发布工作流同源的 Qt 6.11.2、MinGW 13.1，以及官方便携版 CMake 3.31.6。默认安装到 `%LOCALAPPDATA%\MyPasteDev\toolchains`，不修改系统 PATH、不覆盖仓库根运行包；需要已有的 `7z` 兼容解压器（如 NanaZip）。Qt 归档按官方 `.sha1` 校验，并在本地 manifest 记录 SHA-256；CMake 使用固定 SHA-256。
- `build.ps1`：读取工具链 manifest，只给当前进程配置 Qt/MinGW PATH，在仓库 `build/` 生成独立 Debug 构建；默认关闭自动部署。默认 4 个编译任务，可用 `-Parallel` 调整；`-ConfigureOnly` 只配置，`-WithTests` 开启可选 Qt Test 和 fixture 入口，普通构建关闭测试入口。`-BuildDirectory` 可指定仓库内其他构建目录，默认仍为 `build`。
- `package.ps1` 先通过 `source-snapshot.ps1` 捕获当前项目源文件，再复用快照内 `build.ps1` 的配置入口和工具链 manifest，以 Release、Quick 开启、测试关闭和 Windows 部署开启调用 CMake `package` 目标。默认联网调用快照内的 `collect-qt-sources.ps1`，将 Qt 伴随源码收集到本轮 `source/MPaste/build/qt-source-collection`，生成便携、项目源码和 Qt 源码三个 ZIP。默认每次新建唯一的 `build/p15a-release-<时间>-<随机值>` 目录，`-BuildDirectory` 可指定仓库内的新目录，已有目录及带链接的路径会被拒绝。末尾可选参数 `-QtSourceRoot` 可指定已完成的 Qt 收集根。`-ToolchainRoot`、`-Parallel` 与构建入口含义相同。
- `source-snapshot.ps1` 提供 `New-MyPasteSourceSnapshot` 和 `Export-MyPasteSourceArchive`。Git 提供跟踪路径及来源记录，文件内容取本次捕获时工作树的实际字节，支持 staged、unstaged 与已删除跟踪文件。未跟踪输入按当前 CMake 源文件规则、Windows 工具脚本和 QRC/RC 显式资源引用收集，引用的资源即使命中 ignore 也按清单纳入。构建产物、任务 CSV 和 IDE 用户配置从源码集合中排除，链接、子模块、逃逸路径与大小写重名会被拒绝。
- `test-source-snapshot.ps1` 在唯一的合成 Git 仓库中检查快照和 ZIP 导出，结果与夹具保留在本轮输出目录。运行命令为 `./tools/windows/test-source-snapshot.ps1`，此入口只操作合成源文件。
- `collect-qt-sources.ps1` 读取同一工具链 manifest，为 Qt 6.11.2 下载三个官方完整模块源码归档，核对脚本固定的公布 SHA-256，并保存七份供应商构建配置及三份原始 SBOM。`-OutputRoot` 必填且须为仓库内的新目录，已有输出和带链接的路径会被拒绝。
- `qt-source-delivery.ps1` 提供 `Export-MyPasteQtSourceDelivery`，复用源码快照校验与 ZIP 导出，核对三个固定模块来源、收集清单、归档和当前 Qt kit 及便携包内的七份供应商配置、三份 SBOM，生成 Qt 交付文件及供应商材料关联。

在 PowerShell 7 执行 `./tools/windows/collect-qt-sources.ps1 -OutputRoot 'build/qt-source-6.11.2'` 可生成 `MPaste-qt-6.11.2-source.zip`。`-ToolchainRoot` 与打包入口使用相同默认值。展开的 `qt-source/` 保存 `sources/` 下的三个 `.tar.xz`、`supplier-config/` 下的七份配置、`sbom/` 下的三份记录及 `qt-source-origins.json`。外部 `qt-source-files.json` 逐项记录路径、长度与摘要，ZIP 复用现有逐项回读核验，内部路径为 `MPaste/<相对路径>` 及根 `source-files.json`。`qt-source-result.json` 保存 running/completed/failed 状态与归档摘要，失败保留当次材料，重试使用新目录。该入口单独生成 Qt 伴随源码包。供应商配置记录了原构建环境和选项，相同二进制的重建结果仍待验证。

准备好带 Quick 的工具链后，在 PowerShell 7 执行便携打包。

```powershell
./tools/windows/package.ps1
```

已有收集目录可通过末尾可选参数显式复用。

```powershell
./tools/windows/package.ps1 -QtSourceRoot 'build/qt-source-6.11.2'
```

复用目录须包含完成且通过的 `qt-source-result.json`、完整 `qt-source/` 和 `qt-source-files.json`。打包逐项校验固定模块来源、完整文件集合与摘要，并核对供应商配置及 SBOM 与当前选定 kit 和包内材料一致，再从展开目录重新导出 Qt 源码 ZIP 并回读核验输出。输入由收集结果、展开目录和清单组成。收集或校验失败会保留本轮目录及 `package-result.json` 的失败状态，再次打包使用新的 `-BuildDirectory`。默认收集需要网络，已有完整收集根可在校验后复用。

产物位于本轮构建目录的 `MPaste-<版本>-win64.zip`，展开内容也保留在 `package/MPaste`。包内包含 MPaste 应用、Qt/QML 依赖、Windows 与离屏平台插件、图像插件、匹配的 MinGW runtime、应用翻译、GPL `LICENSE`、原有 Credits 及启动说明。每次执行 CMake `package` 目标都会在创建 ZIP 前调用 `tools/windows/collect-licenses.cmake`，收集本机工具链可用的原始许可材料，并加入 `THIRD_PARTY_NOTICES.md`。Qt 6.11.2 的三个原始 JSON SBOM 位于 `licenses/qt/`，三模块各自的 `config_qt*.opt`、`config_qt*.summary` 与 `mkspecs/qconfig.pri` 共七份供应商配置也保存在 `licenses/qt/`，保留其原相对路径，完整原始头文件 `include/QtZlib/zlib.h` 和 `include/QtPng/png.h` 分别位于 `licenses/qt/include/QtZlib/zlib.h` 和 `licenses/qt/include/QtPng/png.h`，保留直接观察到的 zlib 1.3.2 与 libpng 1.6.58 版本、版权及许可全文。MinGW 13.1.0 的 gcc、winpthreads、mingw-w64 许可目录位于 `licenses/mingw/`。相对 `qt.conf` 从包内查找插件、QML 和翻译。Quick 启动命令为 `MPaste.exe --ui=quick --show`，`MPaste.exe --show` 使用默认 Widgets 宿主。`qoffscreen.dll` 供无窗口验证使用。历史 MCP bridge 打包记录保留在对应 verification 文档，不再属于当前发布包。

同目录生成 `MPaste-<版本>-source.zip`、`MPaste-qt-6.11.2-source.zip`、`MPaste-<版本>-source-binding.json`、`source-files.json`、`qt-source-files.json` 和 `release-delivery.json`。项目源码 ZIP 内含 `MPaste/` 项目快照及根 `source-files.json`，逐项记录相对路径、长度、SHA-256 和来源。实际编译目录为本轮目录下 `source/MPaste/build`，原始快照保留在 `source/MPaste`，构建后导出源码前再次核对固定文件集合和摘要。外层保留 `package/MPaste`、三个 ZIP 及实际 `CMakeCache.txt` 的原字节副本，供调用方核对。

绑定 JSON 关联项目源码清单、项目源码 ZIP、Qt 源码 ZIP、便携 ZIP、应用和 bridge 的 SHA-256，同时记录构建选项、实际构建路径、CMakeCache 摘要及工具链版本。`qtSourceArchive` 记录 Qt 归档名、摘要、文件数及清单摘要，`qtSupplierAssociation` 记录三个固定模块和与当前 kit、便携包一致的十份供应商材料。`release-delivery.json` 的 `files` 逐项记录三份 ZIP、项目绑定及两份源码清单的角色、同目录相对路径、长度和 SHA-256，`zipRoles` 标明三种 ZIP 角色，整组交付可一同搬移后按索引核对。项目源码 ZIP 使用固定快照，原工作树随后编辑不会改变本次编译输入。许可开放项继续在 notices 中记录，材料状态保持 `partial`。
仓库 `third_party/licenses/qtbase-6.11.2/` 保存 QtBase 官方提交 `ef55f427f2c8b410d34f8a7681020a3000cf6866` 的三份 GPLv2、GPLv3、LGPLv3 原件，以及 `src/3rdparty/libjpeg/` 下 libjpeg-turbo 3.2.0 的 `LICENSE`、`ijg-license.txt`、`README.ijg`、`COPYRIGHT.txt` 和 `qt_attribution.json`。P15h 另外接入 83 份 Core/Gui/Network 与 Windows 插件相关许可、attribution、作者及版权承载原件，P15l 又补充 HarfBuzz 的 `config.h`、`src/OT/Color/COLR/colrv1-depend.hh` 及 `src/gui/painting/qimagescale.cpp` 三份版权承载原件，合计 94 份原件按下载字节保存，Git 属性禁用换行转换。`SOURCES.tsv` 记录上游路径、完整提交、官方 URL、字节数和 SHA-256，收集与打包核验均检查 94 条唯一记录与可用原件一致。包内路径为 `licenses/qt/qtbase-6.11.2/`，保留上游相对目录，离线收集使用仓库副本。

P15i 保存的 10 份 QtDeclarative 原件经 P15l 补入 `src/3rdparty/masm/yarr/YarrErrorCode.cpp`，合计 11 份 QtDeclarative 与三份 QtSvg 原件，分别位于 `third_party/licenses/qtdeclarative-6.11.2/` 和 `third_party/licenses/qtsvg-6.11.2/`，覆盖 masm、Yoga 与 XSVG 的许可、attribution、REUSE 映射和选定版权承载头文件。两个模块使用各自的 `SOURCES.tsv`，固定提交分别为 `4e3399c26ec57246c08de019cfcbda8d23604cfa` 和 `17ca512f903f935282ebeca496aac5d11ba4199a`。原件禁用 Git 换行转换，包内对应目录位于 `licenses/qt/`，保留源相对路径。

`licenses/materials.tsv` 逐项记录材料种类、源相对路径、包内相对路径和原始字节 SHA-256。`qt`、`mingw` 来源使用对应工具链根，`repo` 来源使用仓库根，后者精确限定为 94 份 QtBase、11 份 QtDeclarative、三份 QtSvg 原件与各自来源表，共 111 项。每个模块独立核对固定白名单、来源表记录数、唯一性、提交、URL、长度及摘要。`licenses/payload-sha256.tsv` 记录实际载荷的相对路径和 SHA-256，范围排除 `licenses/` 与根目录 `THIRD_PARTY_NOTICES.md`。`package.ps1` 检查精确表头、安全相对路径、重复项、源与目标摘要、可用源材料完整收集及缺项记录，同时拒绝材料目录内未索引文件、载荷遗漏和输入输出链接。根目录 notices 也须与项目原件摘要相同。缺少已知材料时，`licenses/STATUS.md` 在文本围栏内记录 `MaterialsStatus=partial`，每个缺项使用 TAB 分隔的 `MissingMaterial`、`qt|mingw|repo` 和源相对路径。

`package-result.json` 保持 `schemaVersion=1`，记录 running/completed/failed 状态、`passed`、源码 HEAD 和 dirty 状态、外层与实际构建目录、源码快照及清单路径，以及包内应用、bridge、便携 ZIP、项目源码清单、项目源码 ZIP 和绑定 JSON 的 SHA-256。`qtSourceArchivePath` 与 `qtSourceArchiveSha256` 记录 Qt 源码 ZIP，`qtSourceManifestPath` 与 `qtSourceManifestSha256` 记录其清单，`deliveryIndexPath` 与 `deliveryIndexSha256` 记录交付索引。材料验证完成后，`licensingMaterialsStatus` 为 `partial`，`licensingMaterialCount` 与 `licensingPayloadCount` 分别是已核验的材料行数和载荷行数，`licensingMissingMaterials` 为含 `kind`、`sourceRelativePath` 的缺项对象数组，无缺项时为 `[]`，`licensingMaterialsManifestSha256` 为 `materials.tsv` 的 SHA-256。失败时保留目录和失败结果供排查，再次打包需使用新目录。`passed=true` 表示打包命令、必需文件及上述材料和载荷检查完成，桌面验收状态单独记录为 `not_run`。

材料状态始终为 `partial`。Qt SBOM 保留上游模块范围及原始摘要，实际载荷摘要另列在索引中。Qt 完整许可正文、内嵌第三方 notices、资源来源及对应源码义务继续列为开放项，详见随包 `THIRD_PARTY_NOTICES.md` 与 `licenses/STATUS.md`。

## Windows Release 工作流

`.github/workflows/release.yml` 的 Windows job 在 PowerShell 7 中复用本地入口。准备阶段调用 `bootstrap.ps1 -WithQuick`，工具链位于 runner 临时目录下的 `mypaste-toolchains`。打包阶段将相同 `-ToolchainRoot` 传给 `package.ps1`，使用全新的 `build/p15c-ci-windows-<run_id>-<run_attempt>` 目录，由打包脚本创建。每次运行及重跑均有独立目录。

CI 沿用 `package.ps1` 的默认联网收集入口。读取本轮 `package-result.json` 后，要求 `schemaVersion=1`、`passed=true`、`status=completed`、`configuration=Release`、`quickEnabled=true`、`testsEnabled=false`，逐项检查三份 ZIP、绑定 JSON、两份源码清单和交付索引存在且 SHA-256 与报告一致。交付索引须含六项唯一角色，同目录路径、长度和摘要须与结果一致，三个 ZIP 角色及绑定中的归档名、归档摘要、两份清单摘要也须一致。同时核对外层 `CMakeCache.txt` 中 Quick 开启、测试关闭、Windows 部署开启与 Release 配置。结果 JSON 输出到步骤日志，artifact 使用明确路径上传以下七个文件，缺项或摘要不符时步骤失败。

- `MPaste-<版本>-win64.zip`
- `MPaste-<版本>-source.zip`
- `MPaste-qt-6.11.2-source.zip`
- `MPaste-<版本>-source-binding.json`
- `source-files.json`
- `qt-source-files.json`
- `release-delivery.json`

手动 `workflow_dispatch` 生成工作流产物，选择 tag ref 时也只构建。发布 job 仅在 push 事件且 ref 类型为 tag 时执行。

## 当前用户安装管理

`install.ps1` 在 PowerShell 7 中接收已解压的便携包，默认安装至 `%LOCALAPPDATA%\Programs\MyPaste`，管理当前用户桌面的单个 `MyPaste.lnk`。每次安装使用新的 `versions` 子目录，逐文件核对大小与 SHA-256 后切换 `current.json` 和快捷方式。升级时重新调用 Install。

```powershell
./tools/windows/install.ps1 -PackageDirectory 'D:\Packages\MPaste'
./tools/windows/install.ps1 -Action Rollback
./tools/windows/install.ps1 -Action Uninstall
```

参数仅有 `-Action Install|Rollback|Uninstall`、`-PackageDirectory`、`-InstallRoot` 和 `-ShortcutDirectory`。Action 默认 Install，此操作要求显式提供 PackageDirectory。自定义 InstallRoot 与 ShortcutDirectory 后，后续回退及卸载也使用相同两条路径。所有目录规范化为绝对路径，程序、包和快捷方式目录必须互不包含，路径祖先与包内容中的链接会被拒绝。支持普通盘符路径和 UNC 路径，设备路径与扩展命名空间（例如 `\\?\` 和 `\\.\`）会在访问文件前拒绝。普通已有安装根可以继续使用。

```powershell
./tools/windows/install.ps1 -PackageDirectory 'D:\Packages\MPaste' -InstallRoot 'D:\Apps\MyPaste' -ShortcutDirectory 'D:\Shortcuts'
./tools/windows/install.ps1 -Action Rollback -InstallRoot 'D:\Apps\MyPaste' -ShortcutDirectory 'D:\Shortcuts'
./tools/windows/install.ps1 -Action Uninstall -InstallRoot 'D:\Apps\MyPaste' -ShortcutDirectory 'D:\Shortcuts'
```

快捷方式直接启动该版本 `MPaste.exe`，参数为 `--ui=quick --show`。安装与回退的 `RequiresRestart=true` 表示入口已切换，使用者需要正常退出旧实例，再通过快捷方式启动目标版本。脚本只管理文件入口。

已有无 schema 的 current.json 须指向该安装根的直接 `versions` 子目录，程序 SHA-256 必须一致。首次接管保存 current.json 和指定快捷方式的原始字节，回退可恢复上一份有效程序入口。原 JSON 中其他 Shortcuts 字段保留在备份中，写入范围由本次 ShortcutDirectory 确定。

卸载前拒绝仍在运行或被占用的受管理程序。卸载先核对版本标记摘要、安装身份及双方完整文件和目录清单，再删除摘要一致的自有文件和已确认归属的空目录。标记与管理记录不一致时整版保留。新安装记录包含包内目录归属，旧记录缺少目录字段时仅认领版本根和已记录文件的祖先目录。被修改、额外新增、带链接或无所有权的路径保留，并列入 PreservedPaths，其中包括用户新增的空目录。当前入口仍与管理快照一致时，卸载恢复首次接管的原字节。工具外修改过的 current.json 或快捷方式会保留。历史、注册表设置、凭据和模型等独立应用数据继续由其原保存路径持有。

成功时 stdout 输出 JSON，包含 Action、Status、InstalledDirectory、Binary、BinarySha256、RequiresRestart、PreservedPaths、passed 与 DesktopAcceptance。安装根 install-result.json 记录取得独占锁后的本次结果，失败会抛出并记录 passed=false。路径预检或独占锁获取失败时，以调用异常判断失败。DesktopAcceptance 为 `not_run`。

新版只要求主程序及其运行资源。独立版本目录避免升级时继承旧版辅助程序。卸载仍检查旧版辅助程序是否被占用，隔离安装契约用包含旧辅助程序的 A 包和仅含剪贴板应用的 B 包验证升级与回滚。

根内 `.mypaste-install.json` 保存安装身份、原入口、状态快照和文件清单，`.mypaste-transaction.json` 保护多文件入口切换。中断后的下一次调用先恢复事务，再执行请求。`.mypaste-install.lock` 由操作全程独占持有，文件保留属于正常状态。卸载后管理记录和结果保留，供重试与核对剩余路径使用。恢复时发现入口被独立修改会抛出，保留事务供检查。

使用 PowerShell 7，在仓库根执行：

```powershell
./tools/windows/bootstrap.ps1
./tools/windows/build.ps1
```

可用 `-ToolchainRoot` 指定其他独立安装目录，两份脚本需使用相同目录。bootstrap 完成后保留可复用工具链与 `mypaste-toolchain.json`，删除本次下载缓存；下载失败时缓存保留供重试，修复后成功运行会清理。缓存带 `.mypaste-owned-cache` 标记，脚本拒绝占用没有该标记的既有 `downloads/` 目录，也不递归清理链接目录。`-KeepDownloads` 仅用于需要排障的情况。

这些脚本不启动 MPaste。Debug 运行时还需要 Qt/MinGW 的 DLL 搜索路径；使用 P01 的隔离验证入口，不直接启动根目录旧包或以默认配置启动新包。成功构建只说明源代码可编译，不能替代剪贴板、焦点、粘贴和真实桌面回归。

需要保留正在运行的 `build/MPaste.exe` 时，用新的目录构建并执行默认隔离回归：

```powershell
./tools/windows/build.ps1 -WithTests -BuildDirectory 'build/p01e-reset-build'
./tools/windows/verify.ps1 -BuildDirectory 'build/p01e-reset-build'
```

build/verify 的 `-BuildDirectory` 接受相对仓库根目录的路径或仓库内绝对路径；规范化后拒绝仓库根、仓库外、空路径及含链接目录的路径。两次调用须指定相同目录；verify 从该目录读取 EXE/CTest，并将本轮 profile 和验证报告写入该目录，原有清理标记与范围检查保持有效。默认验证不访问系统剪贴板，也不会结束已有实例。`manual.ps1` 仍使用默认 `build/MPaste.exe`；显式 `-SystemClipboard` 仍要求使用者手动退出冲突实例。

## 持久化检索与面板呈现性能基线

`measure-performance.ps1` 在 PowerShell 7 中复用 bootstrap 的工具链 manifest，读取已有的 Quick Debug 测试构建。先通过 `build.ps1 -WithTests -WithQuick -BuildDirectory 'build'` 准备二进制，再运行性能入口。`-BuildDirectory` 默认 `build`，`-ToolchainRoot` 默认 `%LOCALAPPDATA%\MyPasteDev\toolchains`，含义与构建入口相同。

`-Scenario Search|Presentation` 默认 `Search`，位于参数列表末尾。Search 运行 P14e 持久化检索，Presentation 运行 P14f 正常首卡可读与完全隐藏后重显。`-Sizes` 接受互不重复的 `100`、`1000`、`10000`，默认按此顺序运行三个规模，显式传入时按参数顺序串行执行。每规模使用一个 GUID profile，由独立的 prepare 和 measure 进程先后使用。两个进程均设置 Hidden、offscreen 平台及 `QT_QUICK_BACKEND=software`，固定调用 `--ui=quick --test-profile <profile> --application-contracts`，通过 `MPASTE_PERFORMANCE_PHASE=prepare|measure` 与 `MPASTE_PERFORMANCE_SIZE` 选择阶段及规模。prepare 始终精确使用 `MPASTE_APPLICATION_CONTRACTS_FILTER=persistedSearchPerformanceBaseline`，复用原 `p14e-v1` 数据定义。measure 在 Search 下使用同一 FILTER，在 Presentation 下精确使用 `persistedPanelPresentationBaseline`。`systemClipboardRequested=false`，数据与日志均属于本轮合成 profile。

首次核对先测 100 条，通过后仅运行余下两个规模。每条命令由脚本创建新的输出目录。

```powershell
./tools/windows/measure-performance.ps1 -Sizes 100 -BuildDirectory 'build' -OutputDirectory ('build/p14e-100-' + [Guid]::NewGuid().ToString('N'))
./tools/windows/measure-performance.ps1 -Sizes 1000,10000 -BuildDirectory 'build' -OutputDirectory ('build/p14e-remaining-' + [Guid]::NewGuid().ToString('N'))
```

Presentation 按相同顺序测量，用新输出目录保留本场景证据。

```powershell
./tools/windows/measure-performance.ps1 -Scenario Presentation -Sizes 100 -BuildDirectory 'build' -OutputDirectory ('build/p14f-100-' + [Guid]::NewGuid().ToString('N'))
./tools/windows/measure-performance.ps1 -Scenario Presentation -Sizes 1000,10000 -BuildDirectory 'build' -OutputDirectory ('build/p14f-remaining-' + [Guid]::NewGuid().ToString('N'))
```

`-OutputDirectory` 在 Search 下默认使用 `build/p14e-performance-<时间>-<随机值>`，Presentation 下默认使用 `build/p14f-presentation-<时间>-<随机值>`。BuildDirectory 和 OutputDirectory 须为仓库根下的路径，输出根必须尚不存在。路径中的链接、设备命名空间、无效 Windows 文件名及文件型祖先均会在写入前拒绝。输入 manifest、运行库、二进制及探针报告也校验链接。输出路径预检失败直接抛出，取得新输出目录后的异常写入 `result.json`，状态为 `failed`、`passed=false`、`exitCode=1`。全部请求规模通过时为 `completed`、`passed=true`、`exitCode=0`，脚本退出码与报告一致。

输出根 `result.json` 的 schemaVersion 为 1，datasetVersion 为 `p14e-v1`，保存 `scenario`、`prepareFilter`、`measureFilter`、源码 HEAD/dirty 状态、二进制 SHA-256、工具链和机器信息、逻辑处理器数量、请求规模、50 ms 目标采样间隔、文件缓存保留状态及各规模的 `runs`。每个 `size-<数量>` 目录保留 `prepare.stdout.txt`、`prepare.stderr.txt`、`measure.stdout.txt`、`measure.stderr.txt`、`measure-samples.jsonl` 和 `profile-<GUID>`，两个进程记录各自的 `scenario` 与 `contractFilter`。profile 内 `artifacts/performance-dataset.json` 由共享 prepare 探针写入。Search measure 写入 `performance-result.json`、`performance-events.jsonl`，Presentation measure 写入 `presentation-result.json`、`presentation-events.jsonl`，均完整保留。runner 核对 dataset 与 measurement 报告的共同外层字段，要求 schemaVersion=1、datasetVersion=`p14e-v1`、size 等于请求规模、phase 分别为 `prepare` 和 `measure`、passed 为布尔 true，两个子进程均须 exit 0。

`measure-samples.jsonl` 每行记录一个所属测量进程的 `processId`、`utcMs`、`elapsedMs`、累计 `totalProcessorTimeMs`、字节数 `workingSet64` 与 `privateMemorySize64`。采样目标间隔为 50 ms，实际间隔按原始时间戳核对。`runs[].phases` 在 Search 下按 `load`、`idle-before`、`search`、`idle-after` 排列，在 Presentation 下按 `initialize`、`first-show`、`load-rest`、`reshow`、`idle-after` 排列，各阶段均保存事件起止 UTC 和 `eventWallMs`，仅取事件闭区间内的样本。`cpuTimeMs` 为区间首尾采样的累计 CPU 差，`wallTimeMs` 为这两个样本的 UTC 差，`normalizedCpuPercent = 100 × cpuTimeMs ÷ wallTimeMs ÷ logicalProcessorCount`。`peakWorkingSet64` 和 `peakPrivateMemorySize64` 为阶段内采样峰值，样本总量与首尾时间同时保留。

阶段内至少两点且墙钟差为正时 coverage 为 `sampled`。样本不足时 coverage 为 `insufficient_samples`，CPU、采样墙钟和归一化百分比为 null，仍保存可得的峰值。Search 要求 idle-before、search、idle-after 均有覆盖，load 可样本不足，严格核对四阶段共八个 begin/end 事件。Presentation 只要求最终 idle-after 有覆盖，其余短阶段允许样本不足，严格核对五阶段共十个 begin/end 事件。两个场景均拒绝事件缺失、额外事件、乱序或格式异常。Search 探针的两个 idle 各等待 1000 ms，Presentation 在完全隐藏后等待约 1000 ms。搜索查询或首显/十次重显的原始耗时与分位数见各自 measurement 报告。文件缓存状态记录为 `filesystem_cache_not_cleared`。

`-PrepareTimeoutSeconds` 默认 900，`-MeasureTimeoutSeconds` 默认 300，均可在 10–7200 秒内调整。超时或运行异常通过启动时持有的 Process 对象结束本轮具体子进程，最多等待 5 秒退出，并保存 PID、退出码、timedOut、terminated、错误与已有日志/采样。所有 profile 和证据保留，再次运行使用新输出目录。桌面验收状态记录为 `not_run`，Presentation 的首卡可读计时来自软件离屏呈现并包含探针的截图检测开销，原生桌面首帧、滚动、GPU 与真实前台交互由相应验收项记录。

固定机器参数、各规模测量结果及验收边界见 [P14e 持久化检索基线](../../docs/verification/p14e-persisted-search-baseline.md)和 [P14f 首卡可读与重显基线](../../docs/verification/p14f-panel-readable-baseline.md)。

## 隔离验证

P02可用 `./tools/windows/verify.ps1 -BuildDirectory 'build/p02-qml-build' -NativeClipboard` 追加原生跨进程MIME检查。该选项会替换共享Windows剪贴板，先检查冲突实例，并通过可用的Quick/Widgets宿主发布中文、HTML、纯文本与图片，再用独立进程检查摘要，第二轮复用同一合成历史验证重启读取。面板与读回进程结束即退出，报告及profile保留。默认不带此选项时继续使用隔离回归。原生导出结果的范围见 `tests/windows/README.md`。

手动产品检查入口（PowerShell 7，仓库根目录）：

```powershell
./tools/windows/manual.ps1
```

需要先 `./tools/windows/build.ps1 -WithTests`。脚本只用 `build/MPaste.exe`，自动设置子进程DLL/插件环境，创建唯一 `build/p01-manual-<id>/手动 profile`，准备4条合成样本、独立INI/history/logs/IPC及Win+Alt+V快捷键。默认启动真实窗口，**会用合成内容替换系统剪贴板**；先手动退出其他剪贴板管理器，脚本只检测常见进程，不结束程序或系统服务。后续复制也会进入隔离历史，请只使用合成内容。它不读取/备份原剪贴板，不修改根旧运行包。

`./tools/windows/manual.ps1 -PrepareOnly` 仅离屏准备文件，不启动窗口、热键、监听或系统剪贴板发布。每次执行使用新目录，既有profile不覆盖；`session.json`保留程序SHA256、源提交、PID及prepared/started/failed状态，`manual-results.md`供用户记录结果，均不自动记为验收通过。测试托盘菜单的Quit/退出可关闭应用；Esc只隐藏面板。完整操作及失败反馈见 [P01e手工指南](../../docs/verification/p01e-publication-recovery.md)。

默认verify也覆盖非法手工参数、无测试宏时拒绝interactive、离屏准备4样本/独立快捷键以及重复准备不覆盖，汇总 `manualPreparationVerified=true`；`manualDesktopAcceptance=not_run`明确没有执行手工桌面验收。

```powershell
./tools/windows/build.ps1 -WithTests
./tools/windows/verify.ps1
```

`verify.ps1` 跑路径/INI 契约、无效启动参数与两次真实面板 fixture 回归，使用带空格及中文的隔离 profile；默认还覆盖 55 条历史的分页/连续全文搜索。每轮结果、合成截图和日志保存于 `build/p01-verification/<runId>/`，`latest.json` 指向最新一轮状态。按当前项目约定，profile 默认保留，报告以 `profileRetained=true` 和 `profilePath` 标明，`cleaned=false` 不代表失败；待项目完成后统一提供清理文件。仅显式 `-CleanupProfiles` 才按所有权标记、路径边界和无链接检查删除本轮 profile，构建、工具链和报告仍保留。每轮开始写入 running 状态，失败不会沿用旧的通过结论。

默认自动回归不访问系统剪贴板，应用采集和显式复制/粘贴入口被阻断；不注册全局热键、窗口追踪或 Alt 数字钩子，不显示托盘或首轮引导，不接外部同步。profile 是开发隔离入口，普通 Qt 文本控件仍有系统复制/粘贴能力，不能把它当作任意手动交互的剪贴板沙箱。

真实系统剪贴板回归是显式选项，会替换当前剪贴板为合成内容并在受控接收窗口内验证粘贴读回：

```powershell
./tools/windows/verify.ps1 -SystemClipboard
```

P01b 起，此模式要求独立 `paste_receiver.exe` 的 10 轮实际正文读回及前台切换拒绝均通过；同时汇总 `pasteRounds=10` 和 `foregroundChangeRejected=true`。终端实时显示 `[paste-focus-smoke]` 进度；看到 `P01B_WAIT_START` 后，在 **MyPaste P01b synthetic paste target** 窗口内点击 **开始验证**，随后等待结束且勿切换窗口。等待点击最多 120 秒，只有点击、原生前台/固定窗口身份、正文焦点及具体父 PID 授权通过才进入十轮，并记录 `startHandshakeVerified=true`；未收到点击不会自动粘贴。测试须在可交互的桌面运行，前台前提失败不会被记为成功。默认模式运行三项不注入真实按键的 CTest（profile、paste focus、receiver handshake）与历史/UI fixture；正常构建不包含接收进程或测试入口。

系统子进程超时为 210 秒，为人工握手留出时间；超时仍失败，不改变原生前台、正文精确读回、decoy 空内容和取消断言。日志在进程运行时逐行写盘，`system-clipboard/paste-focus-diagnostics.json` 记录各阶段会话/桌面/窗口元数据、激活/授权返回值，以及受控 editor 的按键、正文长度/摘要，便于区分前台前提与发送后读回失败。

P01c增加每轮唯一合成正文和协议v3身份关联；`readbackRunId`、`rounds.readRequest/readReply/activeRound` 用于核对轮次。阶段覆盖发布前后、粘贴请求、控制器结束、按键、MIME消费、正文变化和读回；`Sent`仍只表示控制器完成，不能代替正文。`receiver-diagnostics.json` 为接收进程独立保存的元数据，父进程失败也尝试复制；读回不存在、轮次不符或进程退出均失败。

P01d默认fixture额外验证真实控制器的发布拒绝/状态收尾和MIME兼容，P01e增加有界恢复、取消、替换、预算及监听定时器回归，发布边界仅用内存。显式系统模式保留第1轮前的单次真实持锁拒绝/不发送/双正文空（`publicationRefusalVerified`），并新增持锁耗尽、等待中切窗取消及180ms短锁释放后精确读回。原十轮现在通过异步发布入口，最终失败仍整体失败，外层不重跑、不放宽正文断言。

P01e实施期间用户选择桌面验收后续手动配合；本轮不自动执行 `-SystemClipboard`，也不将新增系统场景记绿。手动启动与检查边界见 [P01e验收指南](../../docs/verification/p01e-publication-recovery.md)。

P01e2修复恢复场景从父面板返回receiver时遗漏的具体PID前台授权；已在receiver target/decoy前台时不要求背景父进程反向授权，外部前台则终止。系统报告在`publicationRecovery-<scenario>-restore`保留授权/复位/原生前台各阶段和最终快照，原生前提失败通过现有`systemPrerequisite`汇总；同轮reset回复有独立严格校验。默认离屏测试只验证编排/协议，不能证明真实Windows授权已经成功。2026-11-30的`416e8897`在复位已接受后激活失败、十轮0/10，仍是失败记录，详见[P01e2](../../docs/verification/p01e2-foreground-restore.md)。

诊断容量/丢弃数与写盘耗时显式报告；按键处理内不写盘，receiver返回事件循环后和IPC边界保存。默认测试新增Qt本地控件消费/负向协议用例，只观察剪贴板owner/sequence等元数据，不读取或写入系统剪贴板正文、不注入系统按键。序号可能因延迟渲染变化，不能单凭owner/序号解释外部争用，详见[测试说明](../../tests/windows/README.md)。

末尾 decoy 干扰由本轮 receiver 的窗口线程同步执行；父进程只授予具体 receiver PID，阻塞等待有 3 秒上限且不分发粘贴定时器。receiver 与父进程两边都须读到 decoy 原生前台，再由真实控制器验证取消和两个正文为空。

即使测试进程失败，汇总也保留已完成的 `pasteRounds`、`targetReadbackVerified`、`failedSystemChecks` 及 `systemPrerequisite`，终端会显示已读回轮数和失败检查。完成 10 轮后仍须前台切换拒绝通过，才会得到整体 `passed=true`。

脚本检测常见剪贴板管理器进程并在存在时终止验证，需使用者手动处理；此检查不保证识别所有第三方监听器，也不禁用 Windows 自身的剪贴板历史。运行前应确认当前会话可供测试，不会自动退出其他程序。原系统剪贴板不会被读取或备份，测试结束保留合成内容。仅受控窗口通过不代表任意编辑器、管理员窗口、所有 MIME 格式或视觉复刻已经验收。详见 [P01 验证记录](../../docs/verification/p01-windows-isolation.md)。

P15h 材料包含 HarfBuzz、FreeType、PCRE2/SLJIT、double-conversion、TinyCBOR、MD4C、libpsl/PSL、zlib/libpng 和图形组件等。部分上游 attribution 含字符串内原始换行，收集按原字节核验。HarfBuzz、smooth scaling 与 masm 的完整版权范围、二进制与 SBOM 摘要差异，以及对应源码/资源义务仍开放，状态继续为 `partial`。
