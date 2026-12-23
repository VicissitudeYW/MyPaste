# MyPaste 项目文件夹整理记录

日期：2026-12-14，2026-12-15 追加复核  
范围：整理仓库根目录和 `build/` 中已确认的过程文件；保留当前开发构建、发布包、回滚包、Qt 供应链材料、用户数据和历史验证证据。

本机入口以 [P15ae 桌面交付](p15ae-quick-desktop-2026-12-15.md) 为准，回滚版为 [P15ad](p15ad-quick-desktop-2026-12-15.md)。下文按整理时间保留各次的安装记录和检查结果。

## 已清理

- 删除失败的 `build/p15x-release-20261211-p04aj-p03aa-p03ab`，目录约 0.85 GiB、1949 个文件。删除前读取 `package-result.json`，确认 `status=failed`、`passed=false`，失败原因为 SSL 连接建立失败，且没有文档或 `.agent/MEMORY.md` 引用。
- 删除仓库根目录旧部署副本：`MPaste.exe`、MinGW 运行库三个 DLL、`Qt6Core.dll`、`Qt6Network.dll`、`Qt6Svg.dll`、`Qt6Widgets.dll`、`Qt6Xml.dll`。这些文件被 `.gitignore` 忽略，时间停留在 2026-08/11 月，不属于当前构建目录。
- 删除仓库根目录过期的 `MyPaste.lnk`。它指向 2026-12-04 的旧安装版本；桌面实际快捷方式单独保留并未修改，仍由安装器维护。
- 删除根目录未被报告或源码引用的 8 张合成验收截图（`hc-*.png`、`normal-*.png`），它们是可再生成的过程输出。
- 删除已完成的根目录清单 `P02f4 Alt V TO DO list.csv`；保留仍有未完成验收的 `P02 桌面验收 TO DO list.csv`，以及当前字体传播切片清单。
- 删除 7 个旧 `build/dec04-*` 隔离构建/profile 目录和 9 个同批次日志，共 255,434,733 字节（约 0.238 GiB、63 个文件）；删除前确认没有工作区内 `MPaste` 进程运行，且当前报告未引用这些路径。
- 追加删除 `build/` 根目录 5 个旧探针 EXE 与 7 个空语法日志，共 12 个文件、538,495 字节；删除前确认没有对应进程，且没有 `docs/` 或 `.agent/` 引用：
  - `build/p02f5-clipboard-history-probe.exe`
  - `build/p02f5-history-cleanup.exe`
  - `build/p02f5-history-exact-cleanup.exe`
  - `build/p02f5-winrt-probe.exe`
  - `build/p18a-image-probe.exe`
  - `build/p05f-card-parse.log`
  - `build/p05f-ClipboardCard-syntax.log`
  - `build/p05f-command-probe-syntax.log`
  - `build/p05f-main-parse.log`
  - `build/p05f-Main-syntax.log`
  - `build/p05f-PanelToolbar-syntax.log`
  - `build/p05f-toolbar-parse.log`
- 删除两个未被 `docs/` 或 `.agent/` 引用的旧根日志：`build/clipboard-delivery-1213.log`（87,598 字节，SHA-256 `CE60E4ABA03FDF26729472D3D6E976CE65B4548DB61119CCFC2052B780036ACE`）和 `build/clipboard-dev-1213.log`（19,457 字节，SHA-256 `DA6D577FCB78C2256902042E56FE18012CE49E5E47172267CD0E8E8D98D6B222`）。删除前确认两个目标均解析到仓库内，删除后均已核对不存在。
- 删除 `build/p15aa-release-20261214-pure-clipboard/source`（源码快照及其嵌套 Release 编译树，约 719 MiB）和该交付目录的外层 `CMakeCache.txt`。源码归档、逐文件清单、包目录、便携 ZIP、Qt 源码归档和交付索引已独立核验后保留；快照不再作为后续运行输入。
- 追加清理 `build/` 根目录中已确认无报告引用的合成过程输出：92 个条目、3,708 个文件、149,031,482 字节。包括带 `.mypaste-test-profile` 标记的 `p01-run-*`/`p01-manual-*` 隔离 profile、一个空的 p01 运行残留、旧 `MPaste-before-shortcut-icon-5d74b2f.exe`、可重建的 `profile_tests.exe`/`paste_receiver.exe`、5 个旧构建日志和 30 个 Qt/Windows 文档搜索 HTML。删除前确认这些路径均在 `build/` 内、没有 `MPaste` 进程；未删除任何 `*before*`/`*merge-resolved*`/冲突快照目录或报告引用的证据。
- 追加清理 `build/` 根目录 61 个未被 `docs/`、`.agent/` 或仓库根文本引用的过程文件（`*build*.txt` 与 `*.diff`），共 2,483,836 字节。删除前按严格名单核对路径全部位于 `build/` 根目录、没有运行中的 `MPaste`，并排除 `before`、`merge-resolved`、`conflict`、`premerge` 快照；删除后 61 个目标均不存在。`build/p17-runtime`、`p03m`、`p04ad`、`p04ak` 等大目录仍未删除，待逐项确认是否为唯一证据。
- 追加清理 `build/` 根目录旧 CMake/Qt 生成树：`CMakeFiles`、6 个已失效目标的 `*_autogen` 目录、`Testing`、`.qt` 和生成的 `translations`，共 10 个目录、635 个文件、811,109,386 字节。逐项检查确认它们没有被当前交付记录直接引用，当前开发构建仍在 `build/dev`；删除前确认没有运行中的 `MPaste`、CTest 或构建进程，删除后逐路径核对不存在。根目录历史 EXE、测试 EXE、`qt.conf`、CMake 元数据及报告引用的历史材料仍保留。

## 删除前根目录副本摘要

| 文件 | SHA-256 |
| --- | --- |
| `MPaste.exe` | `A6132F07D4AF9BA3FA10A6628CFEB18DD7EE1F88125443D79FC7DF107F803927` |
| `libgcc_s_seh-1.dll` | `5AD8C65D65315871B36801E456946587C68F6A7DE6AAF1629EE5322EDB8499F9` |
| `libstdc++-6.dll` | `1588D9676E355ACA8B42BC3598372C82F65824B6D68FC8DD7EBFDC446DF7560E` |
| `libwinpthread-1.dll` | `2CB25A2F0BED848885C6193989FDA0CA0AE06F5B5CCDEB0DA83199C431127EC2` |
| `Qt6Core.dll` | `A0BF79817C19768C4B2BD01258D7D8D15818C0D3A56F86DD65D80354E749CC16` |
| `Qt6Network.dll` | `AA2322A989A52D205CFF4DA2B455962FC54373AE4DBD756EC8EB6FBB3D56CCE8` |
| `Qt6Svg.dll` | `4452C8C2BC0BB011E90A9F7D4736B1AAB1DEC05210613F1C031E9F3A1C9AE90A` |
| `Qt6Widgets.dll` | `48D47D048217DA9F6BD787E368CE71C041BC9A9FEBA3DC9C094FC794955E4DB2` |
| `Qt6Xml.dll` | `7A7E630C525879656DF6B23D5CBD512D30D709EDB4430F5B14C10B708DC87F19` |

## 保留

- `build/dev`：当前开发构建；仅删除下文逐项确认无引用的退役子产物，不删除共享生成目录或测试证据。
- `build/p15y-release-20261213-r2`：P15y 交付报告引用的历史 Release/Quick 包。
- `build/p15x-release-20261211-p04aj-p03aa-p03ab-r2` 和 `...-r4`：交付报告、回滚和 Qt 源码收集链引用的版本。
- `build/p15x-qt-source-cache-20261211`：Qt 源码、SBOM 和供应链材料；即使存在重复归档，本轮也不删除。
- `build/p15aa-release-20261214-pure-clipboard` 内的 `package/MPaste`、三个 ZIP、两个清单、源码绑定、`package-result.json` 与 `release-delivery.json`：用于核对当时的纯剪贴板版本及回滚记录。
- `build/cleanup-20261211`、`build/p17-runtime`、仍被报告引用的历史隔离构建和 `docs/verification/`：已有报告、回滚、诊断或用户数据引用，继续保留。
- 根目录 Qt 6 运行库 `Qt6Gui.dll`：由 Qt 公司签名且被安装/打包脚本作为供应链依赖使用，不是过程文件，继续保留。
- 根目录保留 `CMakeLists.txt.user`、未完成的 `P02 桌面验收 TO DO list.csv` 和已有源码改动。`P04as Overlay 字体传播 TO DO list.csv` 已在后续完成后清理。

## P15aa 清理后安装入口复核（2026-12-14）

- 清理后安装器将 `C:\Users\ADMIN\Desktop\MyPaste.lnk` 更新为当时的 Quick 版本，参数仍为 `--ui=quick --show`。
- 当时目标为 `C:\Users\ADMIN\AppData\Local\Programs\MyPaste\versions\20261214-121254-7f55488849ea-1c71b8cf78ce4ab2ba7df4c61ea8ad49\MPaste.exe`，SHA-256 为 `7F55488849EA347C4C0BC184F02B991A13B10A9A2B362D8CA439F687B105641D`。上一版 `303B1D...` 与更早的纯剪贴板版留在当时的安装器状态链中。
- 安装器返回 `passed=true`、`RequiresRestart=true`；本轮未启动、关闭或重启日常实例，桌面视觉验收仍待用户下次点击后确认。

## 验证边界

### 2026-12-15 收尾

- 根目录的 `iconengines/`、`imageformats/`、`platforms/`、`styles/`、`tls/` 是旧部署副本，合计 9 个 DLL、2,798,248 字节，均不受 Git 跟踪。构建与打包从 Qt 工具链独立部署插件，未找到使用这些根层副本的输入依赖；删除前确认没有 MyPaste 或构建进程，目标均为仓库根的普通目录，无重解析点。已逐个删除并核对不存在，仅清理根层副本，不涉及包内同名目录。
- `screenshot/` 的 10 个项目截图/说明文件受 Git 跟踪，继续保留；根层 Qt DLL 仍是打包供应链输入，继续保留。
- 删除四项全为 `DONE` 的 `Frontend Motion Slice TO DO list.csv`；剩余动效边界与真实桌面验收继续由动效报告和 P14n 追踪。`P02 桌面验收 TO DO list.csv` 与 `P04as Overlay 字体传播 TO DO list.csv` 含未完成事项，继续保留。
- 移除本轮产生的 `.codex-efficient-workflow/` 默认配置及临时状态，3 个文件、3,761 字节。只读审计凭据和精确文件摘要放在已忽略的 `build/cleanup-20261215/`，不进入源码目录；未自动升级模型或修改全局配置。
- 清理前后核对 779 个受保护项目路径：757 个现存文件的大小和 SHA-256 全部一致，22 个既有删除路径保持原状。检查排除本报告、项目记忆、临时清单及临时技能状态；没有重置、暂存、提交或推送现有工作。
- 再次读回桌面快捷方式、`current.json` 和实际 EXE 摘要，仍为 `7F55488849EA347C4C0BC184F02B991A13B10A9A2B362D8CA439F687B105641D`，参数 `--ui=quick --show`，图标取同一 EXE 索引 0。当前开发构建、纯剪贴板交付包、旧回滚、Qt 缓存及未完成任务证据均在原路径。
- 根层副本清理阶段未运行额外构建或自动测试，未启动、关闭或重启日常应用。随后动效切片的完整 CTest 为 4/5 通过，应用契约仍有失败；较早一轮的三项失败和后续复跑证据均保留，不因文件清理而删除，也不计作全量验收通过。最新组件检查与未完成边界见动效报告。
- 收尾检查：`git diff --check` 和 `git diff --cached --check` 通过，779 个受保护路径无变化；15 项保留材料存在，17 个已清理路径不存在。重新递归统计时 `build/` 为 121,400 个文件、26,262,111,669 字节（约 24.46 GiB），包括最新开发构建及本次本地审计材料；统计后保存了大小快照，后续文件数会随构建变化。

### 退役构建目标精确清理（2026-12-15）

- 删除 `build/dev/MPasteMcpBridge.exe`、桥接专属 autogen 目录和三个专属 `CMakeFiles/` 目录；另逐文件删除已移除 MCP/本地写作源码对应的 26 个旧对象、依赖和 moc 文件。共 31 个删除目标、69 个文件、38,792,032 字节（约 37.0 MiB）。没有删除当前 `MPaste_autogen/` 或 `CMakeFiles/MPaste.dir/` 共享目录。
- 删除前独立只读核验当前 CMake、Makefile、AutogenInfo 和 CTest 配置对这些退役目标引用为 0；确认无相关构建/测试进程，所有目标均解析到仓库内的 `build/dev/`，且无重解析点。先保存逐文件大小和 SHA-256，再按精确名单删除。
- 清理后及记录收尾时再次检查：31 个目标均不存在，10 个受保护的当前二进制、生成配置及测试证据文件的大小和 SHA-256 均无变化。清单见 `build/cleanup-20261215/retired-build-manifest.json`，删除回执见 `build/cleanup-20261215/retired-build-removed.json`。
- 补核既有动效源码的三组独立 QML 测试：主面板 24/0/0、浮动 Stack 8/0/0、卡片反馈 22/0/0，均使用 Hidden/offscreen/software 和合成数据。日志保留在 `build/motion-boundaries-20261215/cleanup-confirm-387360e8900245948419df60339919a7/`；没有为此次清理重建或替换桌面应用，也没有把组件通过扩写为整体验收通过。
- 文件整理时保留待复现的卡片动效清单。随后在独立动效回归中复现并修复缓存卡片半透明问题，重建开发版并核对宿主后移除已完成的 `Motion Boundaries TO DO list.csv`。两份未完成的桌面验收和字体传播清单仍保留。开发版重建会更新 `build/dev` 的文件，前述保护摘要描述清理前后的比对。桌面快捷方式的目标摘要、参数和图标索引保持本报告记录的版本。

### 历史 Debug 编译中间文件（2026-12-15）

`build/dev` 已接替过去用于调试的三个目录。项目文档仍引用历史程序和测试日志，材质预览脚本也使用 `repair-build` 中的程序。此次仅移除六个 CMake 目标目录里的 `.obj`、`.obj.d` 和 `objects.a`，保留可执行程序、CMake 配置、诊断脚本、截图及日志。下次在这些目录构建时，编译器会重新生成对象文件。

| 目录 | 文件数 | 删除字节数 |
| --- | ---: | ---: |
| `build/p04ad` | 255 | 612,163,581 |
| `build/p04ak/repair-build` | 255 | 614,114,171 |
| `build/p04aa-editor-header` | 255 | 613,885,183 |
| 合计 | 765 | 1,840,162,935 |

三个目录均为本仓库的 Debug 构建。删除前已核验路径、非重解析点、无 Git 跟踪、无构建或测试进程、文件大小与 SHA-256。删除后 765 个候选均不存在，其余 1,253 个文件的大小与 SHA-256 全部一致。逐文件清单与回执保存在 `build/cleanup-20261215/legacy-debug-objects-manifest.json` 和 `build/cleanup-20261215/legacy-debug-objects-removed.json`。

2026-12-15 02:02 复算 `build/` 普通文件为 121,266 个，共 24,387,177,113 字节，约 22.71 GiB。统计跳过 5 个重解析点。保留既有 P14 性能基准的隔离样本和原始数据，以便复核性能报告。未读取 P17 运行目录内的条目内容。

### 历史 Release 留档对象文件（2026-12-15）

- 根层复核未发现新的明确安全删除项：上一轮已删除的 Qt 插件副本不在，受 Git 跟踪的 `screenshot/`、本机 `CMakeLists.txt.user`、Qt 打包输入 DLL 以及尚未完成的桌面验收/字体传播清单均保留。`P02f4 Alt V TO DO list.csv` 已由既有工作区修改移除，不由本轮处理。
- 仅整理三份已完成交付/回滚留档中的源码快照嵌套构建目录：`build/p15x-release-20261211-p04aj-p03aa-p03ab-r2/source/MPaste/build/CMakeFiles/`、同名 `r4` 和 `build/p15y-release-20261213-r2/source/MPaste/build/CMakeFiles/`。三份 `CMakeCache.txt` 均标记 `Release` / `MinGW Makefiles`。
- 删除 627 个可再生成的 `.obj`、`.obj.d` 和 `objects.a`，每份 209 个，共 1,298,110,856 字节（约 1.21 GiB）。删除前逐文件保存路径、大小和 SHA-256；删除清单见 `build/cleanup-20261215/release-objects-20261215-manifest.json`，核对回执见 `build/cleanup-20261215/release-objects-20261215-removed.json`。
- 删除前确认这三个候选目录未运行 MyPaste、CMake、CTest、MinGW make 或测试进程。只读审计未在三份源码清单、绑定、交付清单或 `docs/`、`.agent/`、`tools/` 找到具体对象路径引用。三份完整源码快照、源码 ZIP、Qt 源码 ZIP、`package/`、发行 EXE 与其它交付/回滚材料均保留。
- 对三份 Release 根目录共 5,244 个候选以外的文件，删除前后的大小和 UTC 修改时间全部相同；627 个候选路径全部确认不存在。重新递归统计时 `build/` 为 120,995 个文件、23,100,782,147 字节（约 21.51 GiB），跳过 5 个重解析点；这是当前快照，会随本地构建/验证产物变化。`build/README.md` 新增被忽略的本机导航，说明常用目录、历史材料保护边界和后续验证输出约定。
- 本轮不改应用源码、安装入口、桌面快捷方式或用户数据；未运行应用、构建或自动测试。工作区含有已有未提交改动，全部保持原样；`git diff --check` 与暂存差异检查通过，未提交或推送。

### 历史 Python 字节码缓存（2026-12-15）

- 清理 `build/p15c-validation-deps`、`build/p16b` 和 `build/p16c` 中 1,189 个 `__pycache__/*.pyc`，共 14,988,398 字节。逐项核对源码映射和缓存摘要，未发现项目报告或工具直接引用候选路径。`build/p15k` 的四个无对应源码的测试夹具保留。
- 清除缓存后移除 180 个已空的 `__pycache__` 目录。三个目录中其余 1,778 个文件的大小与 SHA-256 均与清理前一致，保留依赖源码、wheel、`RECORD`、历史报告与测试数据。执行期间没有启动应用、重建或修改桌面快捷方式。
- 逐文件清单及核对结果在 `build/cleanup-20261215/` 下的 `python-cache-manifest.json`、`python-cache-removed.json`、`python-cache-retained-before.json` 和 `python-cache-verification.json`。根目录三份清单仍有待完成的事项，保留桌面验收、字体传播和独立窗口交互的记录。

### 技能临时状态与未完成清单导航（2026-12-15）

- 复查技能运行留下的 `.codex-efficient-workflow/`，确认仅含配置、状态和两个运行审计，不含产品或用户数据。移除仓库根的四个临时文件；将原样副本归档到已忽略的 `build/cleanup-20261215/workflow-skill-state-20261215/`，逐文件核对 SHA-256 后删除源目录。技能状态显示没有待处理更新、已应用配置变更或生成代理文件；没有升级模型或修改全局配置。
- 更新 `build/README.md` 的清单索引，补列仍未完成的 Quick 交互验证清单。桌面验收、Overlay 字体传播和 Quick 交互验证三份含未完成事项的 CSV 均留在根目录；`build/contracts-20261215/` 的红测、基线失败和定向通过证据也全部保留。
- 本次只清理技能临时状态并更新导航/记录，不改应用、测试代码或桌面入口，不运行测试、不启动日常实例、不触碰剪贴板与用户数据。期间其它已有源码和未提交改动保持原样。
- 收尾时逐文件复核 784 个受保护的 Git 跟踪/未跟踪项目路径：相对清理前工作区的基线，路径、大小和 SHA-256 零变化，既有缺失路径也全部保持原状。差异快照与归档摘要在已忽略的 `build/cleanup-20261215/`；`git diff --check` 和暂存差异检查通过。

### Quick 交互验证清单收尾（2026-12-15）

- 窄窗看板标题、工具栏焦点、链接可见文本及独立弹层交互契约复核后，清除全 DONE 的 `Quick interaction verification TO DO list.csv` 与 `P04as Overlay 字体传播 TO DO list.csv`。完整实现和验证边界见 `docs/verification/motion-desktop-release-2026-12-13.md`。
- 仅清理这两份完成清单并更新 `build/README.md` 导航；`P02 桌面验收 TO DO list.csv` 仍未完成，继续保留。原生菜单单击和组合卡片参考帧两项失败证据仍在 `build/contracts-20261215/`，未清除；安装版未更新，未启动或关闭日常 MyPaste，也未读取/清理真实用户数据。

### 共同保护范围

- 删除前确认仓库内没有运行中的 `MPaste` 进程；本轮没有启动、退出或重启日常应用，也没有接触剪贴板历史和配置。
- 删除目标均解析到 `D:\Projects\Cpp\MyPaste` 内；清理操作没有修改桌面快捷方式，后续安装器入口更新见“清理后安装入口复核”。
- 本轮没有修改安装版本、用户数据、日常剪贴板或运行中的进程；根目录 Qt 运行库经签名核验后明确保留。
- `build/` 仍保留当前 `dev` 构建、报告引用的历史交付/回滚材料、Qt 缓存、`p03m`/`p17-runtime` 等未完成或用户数据风险目录；未引用的 `before`、`merge-resolved` 和冲突快照也暂不删除。
- 根 `build/` 的旧生成树已移除，但历史可读文件和二进制仍保留，避免破坏旧报告中的哈希与路径证据；如需从根目录重新构建，CMake 会重新生成这些目录。
- 删除上述 10 个旧生成目录后的当时统计为 `build/` 120,740 个文件、26,256,858,353 字节；之后 `build/dev` 已重新构建，此数值不作为实时目录大小。统计包含保留的历史构建、交付包和 Qt 供应链材料。
- 字体 token 传播缺口属于前端契约覆盖问题，不在本轮文件整理范围。

### P15ab 交付后的目录复核（2026-12-15）

当时的安装入口、回滚和打包目录详见 [P15ab 桌面交付](p15ab-quick-desktop-2026-12-15.md)。本轮仅移除 P15ab 的重复源码快照、内嵌编译树与外层 CMake 缓存，共 737,720,994 字节。保留的 315 个文件逐项复核无变化。Quick 原生交互验证和 P15ab 打包清单已完成，P02 桌面验收继续保留，既有失败与复核证据可追溯。

### P15ac 交付与测试目录（2026-12-15）

当时的入口见 [P15ac 桌面交付](p15ac-quick-desktop-2026-12-15.md)。随后安装 P15ad 时，P15ac 成为当时的回滚版本。本次另外清理 6,191 个过程文件，合计 1,566,162,137 字节，约 1.46 GiB。该数字只统计本表所列的文件。

| 路径范围 | 文件数 | 字节数 |
| --- | ---: | ---: |
| `build/p15ac-release-20261215-settings/` 的 `source/`、嵌套编译树及外层 `CMakeCache.txt` | 1,573 | 738,377,827 |
| 首包已由便携 ZIP 完整覆盖的 `package/` | 307 | 73,479,500 |
| `build/p15ac-release-20261215-settings-r2/` 的 `source/`、嵌套编译树及外层 `CMakeCache.txt` | 1,573 | 738,402,419 |
| 对照组临时复制的 `qmldir`、`qtquickcontrols2plugin.dll` | 2 | 49,579 |
| 六次通过的全量契约中 `profile/history/` 下的合成条目及 OCR 测试数据 | 2,736 | 15,852,812 |

清理前检查解析路径、重解析点和进程，逐一比对源码快照与归档、首包运行目录与便携 ZIP、临时插件与 Qt 工具链原件。清理后复核首包八个归档及清单文件和 r2 的 315 个文件，SHA-256 全部一致。此次只清理仓库内的测试输出，未读取或修改日常历史与配置。

六个运行目录均位于 `build/contracts-20261215/`。逐个核对 `MyPaste test profile v1` 标记、全套日志零失败和文件类型，每组只移除独立 `profile/history/` 下 456 个文件。其余 1,149 个文件的 SHA-256 与清理前相同。以下目录名可用于查找保留的日志、截图和测试结果。

- `full-software-04bd4cf30e474f90a0ef34a7cf8f1af7`
- `full-stack-b2cac521e6fb45e08d8a1bc706176bdd`
- `full-stack-d890344df6924568b915414c48f7ab40`
- `full-settings-dcebd371ddd74af4aec5c0eacb1f27e7`
- `full-confirm-be65315242354b718d0a819b9e164755`
- `full-r2-8df0064fd2b24a3e8537c71143a80108`

保留了三项失败的 `full-software-b2ada3240bc1420a8d3fbdc31f5c0aed` 完整现场和未完成的 P02 桌面验收清单。一次性安装版测试脚本已移除，结果和日志另存于 `p15ac-installed-c7cbd82e93f3444fbb75de6c5489acc8/`。

### P15t 历史交付重复副本（2026-12-15）

清理旧交付 `build/p15t-release-20261207-r1/` 源码快照内的重复 Windows 运行包目录和便携 ZIP。根目录交付包保留，可逐项覆盖内层副本；项目源码 ZIP 只含 683 个文件且不包含生成树。Qt 源码收集目录与归档、来源绑定、清单及验证日志均未更改。

| 删除路径 | 文件数 | 字节数 |
| --- | ---: | ---: |
| `source/MPaste/build/package/MPaste/` | 305 | 76,739,256 |
| `source/MPaste/build/MPaste-0.8.9-win64.zip` | 1 | 27,436,004 |
| 合计 | 306 | 104,175,260 |

删除前以相对路径逐项核对根 `package/MPaste/` 与内层 305 个文件的长度及 SHA-256，全部一致；内层便携 ZIP 和根 ZIP 的长度、SHA-256 完全一致。Qt 收集目录中的同名 Qt ZIP 与根 Qt ZIP 虽然长度相同但摘要不同，继续保留。所有删除目标均位于版本控制排除的源码快照 `build/` 子树，没有重解析点；操作前没有活动的 MPaste、CMake、CTest、QML 测试或 MinGW 构建进程。核对摘要与精确删除名单保存在 `build/cleanup-20261215/folder-latest/p15t-duplicate-removal-manifest.json`。当前 Release/Quick、P15ab 回滚、失败与通过测试现场、未完成提示/预览源码均保留；未运行测试、打包或桌面应用。

同目录中的临时 `.codex-efficient-workflow/` 状态（5 个文件、5,685 字节）已移入 `hints-workflow-state/` 归档，逐文件大小和 SHA-256 核对通过；活动的 `hints-20261215/` 留下源快照、测试日志和合成测试数据供 P15ad 继续使用。

本轮收尾：P15t 根运行包/ZIP 的等同副本已精确删除，逐项 SHA-256 回执见 `build/cleanup-20261215/folder-latest/p15t-duplicate-removal-manifest.json`。另核对构建树没有可按规则识别的旧 CMake 对象候选；P17 运行数据、p03m 诊断和其他历史树仍保留。本轮未继续前端或发布改动。

### 顶层工作稿归档（2026-12-15）

将 `build/` 顶层 37 份旧计划、评审与调研稿按阶段移入 `build/worknotes-20261215/`，顶层普通文件从 509 个减至 472 个。归档共 209,994 字节，没有删除内容。`index.json` 逐项列出原路径、新路径、长度及 SHA-256。移动后 37 份归档摘要与移动前相同，其余 472 份顶层文件也全部一致，随后只更新了本机导航 `build/README.md`。

检查文档与脚本引用后，又按文件名反查历史差异文件。两份被 P04c/P04d 引用的稿件和两份与 P05g 暂停交接相关的材料保留原位。没有移动运行数据、构建配置、可执行文件、交付包、验收截图或失败现场。归档时 P02 桌面验收与 Quick 提示清单均在使用。

桌面快捷方式的参数、图标索引和工作目录与 P15ac 交付记录相符。目标 EXE 与 r2 包内 EXE 的 SHA-256 相同，P15ab 回滚包的 EXE 和源码图标摘要也与记录一致。整理过程中没有重新打包或启动日常应用。

### P15ad 交付与测试目录收尾（2026-12-15）

`build/p15ad-release-20261215-hints/` 已移除 `source/` 中的打包副本与编译树（1,572 个文件，738,320,864 字节），以及外层 `CMakeCache.txt`（73,450 字节）。这两项合计 738,394,314 字节，未计入测试临时文件。保留 315 个交付文件，其中 307 个运行文件与便携 ZIP 逐一匹配，根层另有 8 个归档和清单文件。交付索引本身及所列 6 项的 SHA-256 已复核。

`build/contracts-20261215/hints-20261215/` 下 5 组 `release-startup-*` 启动测试已清理临时设置、测试标记和 20 个空目录。清理时按回执区分 P15ac 对照组与 P15ad，并检查实际路径与重解析点。5 份 `result.json` 和 5 份 `profile/logs/MPaste.log` 的 SHA-256 在收尾前后保持一致，包括早期探针未通过的记录。一次性脚本 `run-release-startup.py` 和已完成的 Quick 提示与焦点清单已删除。根目录仅保留仍有未完成步骤的 `P02 桌面验收 TO DO list.csv`。

清理后对照 [P15ad 交付记录](p15ad-quick-desktop-2026-12-15.md) 复核了桌面快捷方式的目标、参数 `--ui=quick --show`、工作目录和图标。当前安装版和 P15ac 回滚版各 307 个文件的相对路径、长度及 SHA-256 均与安装清单和对应打包目录一致。清理期间未启动日常应用，也未读写真实剪贴板、历史或配置。

### 补充归档相互引用的工作稿（2026-12-15）

将 44 份旧任务说明、评审和方案稿按阶段归入 `build/worknotes-20261215/`，合计 354,706 字节。`build/` 顶层文件从 472 份减至 428 份。此次只移动原件，没有删除内容或释放相应的磁盘空间。补充索引 `index-supplement.json` 和首批的 `index.json` 均记录原路径、归档路径、长度与 SHA-256。

从 204 份候选稿件出发，检索项目文档、脚本、差异文件和历史材料中的文件名引用。将仍被外部文件依赖的稿件及其直接和间接依赖留在原位。对已归档稿件的引用按同阶段目录查找，保留历史文本原貌。另有三份评审包包含相对路径，继续放在原目录。两批共 81 份工作稿均通过摘要核验。更新本机导航前，其余 428 份顶层文件的 SHA-256 均未变化。

两份未完成清单、保留期窗口的源码备份和失败记录、开发构建、P15ad 交付、P15ac 回滚和 Qt 材料均保留。本次整理未运行应用或更改桌面入口，未访问日常数据。

### P15ae 交付与测试目录收尾（2026-12-15）

本次删除 1,585 个过程文件，共 743,130,835 字节，约 708.7 MiB。该数字按删除前文件长度求和，不含归档的 81 份工作稿和已完成的根目录任务清单。

| 范围 | 文件数 | 字节数 |
| --- | ---: | ---: |
| `build/p15ae-release-20261215-retention/source/` 下的源码快照和嵌套编译树 | 1,575 | 743,037,796 |
| 同一打包目录的外层 `CMakeCache.txt` | 1 | 73,474 |
| `build/contracts-20261215/retention-window/` 下的一次性几何、启动探针 | 2 | 15,069 |
| 本轮工作流的临时状态文件 | 3 | 3,396 |
| 两次私有桌面启动的隔离设置和测试标记 | 4 | 1,100 |

删除前记录逐文件路径、长度和 SHA-256，并检查目标路径和重解析点。清理后按该记录复核源码 ZIP 中 748 个项目输入及清单，逐项核对交付索引六项和便携 ZIP 的 307 个文件。打包目录保留 315 个交付文件。两次隔离启动各保留 `result.json` 和 `profile/logs/MPaste.log`，日志与原回执中的 SHA-256 一致。开发构建、失败记录、源码修改前备份、Qt 供应件以及未完成的 P02 桌面验收清单保留。

清理回执保存在 `build/cleanup-20261215/p15ae/` 的 `before.json`、`cleanup-verified.json` 和 `installation-verified.json`。桌面快捷方式目标、工作目录、参数和图标均指向 [P15ae](p15ae-quick-desktop-2026-12-15.md)。当前安装版和 P15ad 回滚版各 307 个文件与各自的安装记录及打包目录一致。

### 最后诊断与临时副本收尾（2026-12-15）

删除本轮核对安装状态时生成的冗余全量副本 `build/cleanup-20261215/p15ae/installation-before.json`，共 1 个文件、1,465,965 字节。删除前核对其 SHA-256 与既有记录一致，目标为仓库内普通文件，未经过重解析点。原始受管安装记录和精简 `installation-verified.json` 保留，没有删除安装目录中的文件。此项单独统计，不计入上表的 1,585 个文件。

原生字号诊断已收尾，保留 GDB 调用栈、单次调试失败、修复前后日志和截图，只撤去一次性调试命令并按摘要恢复测试启动器。七张保留期截图与修前完全一致，开发版原生 34/0/0、离屏 291/0/7、短屏 5/0/0、基础 CTest 4/4。完成的字号核查清单移除，未完成的 P02 桌面验收继续保留。

整理结束后再次确认桌面快捷方式仍指向 P15ae，参数为 `--ui=quick --show`，当前与 P15ad 回滚 EXE 的 SHA-256 均未变化。字号修复仅在开发版，未为无视觉差异的诊断另造安装包。已有跨切片源码改动及失败证据保留，未提交或推送，未触碰日常剪贴板、历史或设置。

### 本轮工作流状态收尾（2026-12-15）

- 只读审计没有发现新的可安全删除交付包、失败现场、源码快照或未完成清单；`build/dev/`、`build/contracts-20261215/`、`build/cleanup-20261215/` 和历史 Release/回滚材料继续保留。根目录未发现新的日志、缓存或测试副本；`P02 桌面验收 TO DO list.csv` 仍含未完成事项，不删除。
- 本轮为技能状态初始化生成的 `.codex-efficient-workflow/` 仅含 `config.json`（2,442 字节，SHA-256 `7A1F06882D60FF1801205BC9005668802CD34BCCBC87DD1485B29CFCFA52A23D`）和 `state.json`（239 字节，SHA-256 `34044629257644C36AECB4B5EC6E5A0B0A0C662C8D96A3727CD05B6818995F08`）。两文件已归档至 `build/cleanup-20261215/workflow-current-state-20261215/`，附 `manifest.json`，随后删除根目录状态目录。
- 清理前确认没有运行中的 MPaste、CTest、CMake、MinGW 或 QML 测试进程；清理后复核归档文件、工作区路径与桌面入口。桌面快捷方式仍使用 `--ui=quick --show`，目标 EXE SHA-256 为 `D21E8C8B8DDE2AF205F26A8F52BEBF5717E46DEA837307330624EA3F778C9A02`。本轮未启动应用、未修改安装版、未访问真实剪贴板/历史/配置，也未运行自动测试。
- 另发现根层 `build/MPasteMcpBridge.exe` 是 2026-12-05 的退役桥接构建，旧根 `Makefile` 仍包含已移除目标的生成规则。按既有保留边界，本轮不删除历史 EXE 或 CMake 元数据；`build/README.md` 已标明不得作为当前运行/打包输入。
