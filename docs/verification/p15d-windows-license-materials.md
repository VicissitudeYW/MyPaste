# P15d Windows 第三方材料收集

2026-12-05，在 Windows 便携包加入当前工具链中可核对的许可材料和实际载荷摘要。材料状态固定为 `partial`。Qt 完整许可正文、嵌入第三方 notices、资源出处及对应源码义务仍为开放项。

## 实现与材料范围

每次执行 CMake `package` 目标时，在创建 ZIP 前运行 `tools/windows/collect-licenses.cmake`。直接使用 CMake 与 `tools/windows/package.ps1` 共用这个入口。收集器采用 CMake 3.16 支持的脚本命令，实际执行使用本机固定 CMake 3.31.6。

包根增加 `THIRD_PARTY_NOTICES.md`，保留 SeptemberHX/MPaste 的 GPL 署名及已有 KDSingleApplication、Zapsplat、Pixel Perfect/Flaticon Credits。材料取自 Qt 6.11.2 的三个原始 JSON SPDX 文件及 MinGW 13.1.0 的 `licenses/gcc`、`licenses/winpthreads`、`licenses/mingw-w64` 普通文件，复制后核对源和目标的 SHA-256。原始 SPDX 的内容和摘要记录保留原样。

`licenses/materials.tsv` 的四列为 `Kind`、`SourceRelativePath`、`PackageRelativePath` 和 `Sha256`。`licenses/payload-sha256.tsv` 的两列为 `PackageRelativePath` 和 `Sha256`，覆盖包内实际载荷，排除材料目录和根 notices，避免自身摘要循环。发行索引采用正斜杠相对路径，包含材料原始字节的摘要。

`licenses/STATUS.md` 在固定文本围栏中记录 `MaterialsStatus=partial` 和实际缺少的已知来源。全部预期本地材料存在时，缺项数组为空，状态仍为 `partial`。此前审计发现 Qt 原始 SBOM DLL 摘要与工具链二进制摘要不同，原因仍未确定。本轮载荷索引记录实际字节，原始 SBOM 的摘要差异继续保留。

PowerShell 打包入口逐行核对索引、源目标摘要、完整源材料集合、实际载荷集合和缺项集合。材料目录只能包含已索引材料和三个生成文件。来源消失时，收集器保留旧输出副本，核验会拒绝该未索引副本并保留排障证据。

收集器和核验入口拒绝已观察到的链接路径。允许包位于仓库的 `build/` 下，包根不得等于或包含 source 根，也不得与 Qt/MinGW 输入根重叠。实现阶段曾提出禁止包位于 source 内，经核对正常入口后纠正，最终保留仓库内构建方式。

## 合成验证

实际运行 `build/p15d-collector-fixture.py`，5/5 通过，结果保存在 `build/p15d-collector-20261205-172247-110135/summary.json`。

- 材料存在时复制摘要和原字节一致，重复收集输出一致，源材料未改变。
- 全部预期材料缺失时生成零行材料索引，并准确列出六个缺失来源。
- Qt 来源消失后保留已有副本，同时从新索引移除该来源。
- 输出目录 junction 被拒绝，指向目录未被写入。
- 输入目录 junction 被拒绝，目标材料保留原字节。

随后运行 `build/p15d-validation-block-fixture.py`，4/4 通过，结果保存在 `build/p15d-validation-block-20261205-172429-742320/summary.json`。该验证从实际 `package.ps1` 的 AST 提取三个辅助函数和原始构建后核验段，只对合成目录执行。有效材料和全部缺失场景通过，未索引旧副本和改动后摘要不匹配材料分别被真实拒绝。正式入口的完整验证结果另列如下。

## 全新 Release 包

实际执行以下正常入口，退出码 0。构建输出保存在 `build/p15d-package-build.log`，打包结果为本轮目录的 `package-result.json`。

```powershell
./tools/windows/package.ps1 -Parallel 4 -BuildDirectory 'build/p15d-release-20261205-1723'
```

本包源基线为 `9865d5f29d1b76abe0f2c1d9e10a2d2799e75ccc` 的工作树，报告记录 `sourceDirty=true`，包含本切片尚未提交的打包改动。它不能代表该提交的干净检出产物。

| 项目 | 实际结果 |
| --- | --- |
| ZIP | `build/p15d-release-20261205-1723/MPaste-0.8.9-win64.zip` |
| ZIP 大小 | 27,088,734 字节 |
| ZIP 文件数 | 185 |
| 材料数据行 | 17 |
| 载荷数据行 | 164 |
| 已知本地来源缺项 | `[]` |
| 材料状态 | `partial` |
| 配置 | Release，Quick ON，Tests OFF |
| 桌面验收 | `not_run` |

```text
MPaste.exe SHA256
AAE2D5413D51FEE5F459509E645638C53B862317ECBA00DF56E848AF25E3EE50
MPasteMcpBridge.exe SHA256
A08725047A18C7B747BE1A55E78820A844570604F56CFFDF5BA4DE8351445773
ZIP SHA256
AE6257C41B878A25D1706D6AF0B6635E46A3C4318060BE21EF32FF88D37C1FD9
materials.tsv SHA256
B886875142E275A345B3BDE9A632AF58C59F0BC5ACFF034841CAFB162F33A11A
```

`build/p15d-verify-zip.py` 比较 ZIP 与包目录的完整文件集合及 185 个文件的 SHA-256，并核对报告计数、材料清单及应用、bridge、ZIP 摘要，全部通过。结果为 `build/p15d-release-20261205-1723/p15d-zip-verification.json`。17 份材料的源目标摘要和 164 项载荷覆盖由正式 `package.ps1` 核验通过。完成时观察到 MPaste/bridge 进程数为 0。`git diff --check` 通过。

## 审查与边界

星驰 collection/path、verification/materials 两组 Verifier 及独立干净上下文 Skeptic 均给出规格 PASS、质量 PASS，确认缺陷 0。审查记录为 `build/p15d-collection-review.md`、`build/p15d-verification-review.md` 和 `build/p15d-skeptic.md`。本片未进入修复轮次。

本轮验证仅涉及合成材料、编译、打包和文件核对。未执行应用、系统剪贴板或原生桌面测试。日常安装未切换。未运行远程 Actions 或发布。CMake 3.16 兼容性依据所用命令与文档核对，实际运行解释器为 3.31.6。文件检查与复制之间仍可能受到独立进程替换路径的竞态影响。

材料清单保留上游模块范围，可能包含本包未分发的构建工具和组件。完整 Qt 与嵌入第三方许可正文、逐资源出处和许可、项目与依赖对应源码的完整提供方式仍待核对。商业许可选项不能证明 fork 获得商业授权。
