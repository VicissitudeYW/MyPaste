# P15n Qt 完整模块源码及供应商构建配置交付

2026-12-07 在 `D:/Projects/Cpp/MyPaste` 实施，基线为 `f8a8007`。本片为 QtBase、QtDeclarative 与 QtSvg 6.11.2 提供完整官方模块源码归档及现有供应商构建记录，独立输出伴随源码 ZIP。材料收集与打包核验同时接入三模块各自的 `.opt`、`.summary` 及 `mkspecs/qconfig.pri`，共七份配置。

`collect-licenses.cmake` 的 Qt 路径映射改为仅对 `sbom/` 去除来源前缀，其余 Qt 材料保留完整相对路径。`package.ps1` 使用对应的七项白名单和既有缺项记录、原字节摘要核验。供应商配置保存至 `licenses/qt/` 下的原相对路径。

## Qt 伴随源码包

新入口 `tools/windows/collect-qt-sources.ps1` 从 bootstrap 的 `mypaste-toolchain.json` 读取 Qt kit，核对 Qt 6.11.2、保存后的 qconfig 唯一版本赋值，以及三份 SBOM 的模块名称与固定提交身份。输出须为仓库内新目录，路径与链接检查、流摘要及 ZIP 导出核验复用 `source-snapshot.ps1`。

本轮通过 `build/p15n/run-source.py` 以隐藏子进程调用正常入口，指定 `-OutputRoot build/p15n/qt-6.11.2-20261207-r1`。唯一执行 exit 0、47714 ms，PowerShell PID 38888 已退出，stdout 保存下载及产物信息，stderr 为零字节，自动重试为 false。三次归档获取均经固定 SHA-256 核验。

| 模块 | 完整归档字节数 | SHA-256 |
| --- | ---: | --- |
| QtBase | 50582668 | `5b2e00eccaf5a4d8c14134ffa0ea8dfd0a35ae1ffc7f8d87fa4305a1ed23cf22` |
| QtDeclarative | 38780392 | `215b7b70517e380123eabc6b92243f3c47b6f016a91d126057dbe53551c6b430` |
| QtSvg | 2341860 | `d594337feca84c26fb67fe87b85e6a5c12fda404b611d905f9d138210c311876` |

三个官方 URL 使用 `https://download.qt.io/archive/qt/6.11/6.11.2/submodules/` 与 `<module>-everywhere-src-6.11.2.tar.xz`。公布摘要的原始来源为对应 `.mirrorlist`，先前只读响应记录见 `build/p15-next/source-audit.md`。本轮真实下载结果、最终响应 URL 和摘要保存在 `qt-source-result.json`。

生成目录为 `build/p15n/qt-6.11.2-20261207-r1/`。`qt-source/` 含三份完整归档、七份供应商配置、三份原始 SBOM，以及 `qt-source-origins.json`，共 14 文件。来源索引记录模块版本、固定提交、官方 URL、公布摘要与供应商材料原字节摘要。外部 `qt-source-files.json` 逐项记录路径、长度和 SHA-256。ZIP 包含 `MPaste/` 下 14 项材料与根 `source-files.json`，共 15 项，导出后逐项回读长度和摘要。

`MPaste-qt-6.11.2-source.zip` 长 91901540 字节，SHA-256 为 `082bbb668a4be54bd8b8300ba0d381b16daca7498f2e67a25add2184955195ca`。外部清单 SHA-256 为 `f4dc28842374bc7d19fd2ff3fc71ef43308a5a6c6dae84646078099aeb5f243d`。运行前后的脚本、快照 helpers、toolchain manifest 与十份供应商原件摘要一致，五保护路径也保持。

## 归档内容核对

一次只读流扫描用时 12.062 秒、exit 0，结果保存在 `build/p15n/archive-audit-r1.json` 与 `.txt`。三个归档 SHA-256 与公布值相同，三份 `.cmake.conf` 均声明模块版本 6.11.2。三个归档的 `.qmake.conf` 均未发现。QtBase 与 QtSvg 的顶层 `.tag` 分别等于各自固定提交。

QtDeclarative 的 `.tag` 实际内容为 `40f29cb023c69ba60fee18c320b18bfd79a200d9`。该值与先前官方 commit 响应记录中 `4e3399c26ec57246c08de019cfcbda8d23604cfa` 的 tree SHA 相同。供应商 SBOM 的 `downloadLocation` 继续指向后者 commit。来源索引保留 SBOM 对应 commit 身份，审计单列归档 `.tag` 的 tree 值与该差异。

从三个归档流读取三张既有来源表对应的 108 份原件，其中 QtBase 94、QtDeclarative 11、QtSvg 3，全部与仓库原件逐字节相同，长度和摘要也与来源表相同，EOL-only 差异为零。另核对外部 14 项文件清单、ZIP 内 15 项、七份配置及三份 SBOM 原字节，全部通过。该核对范围包括指定材料样本和归档完整性，未执行完整源码树到官方 Git tree 的逐文件比较。

## 有限材料核验

材料回归复用 `build/p15l/fixture.py` 的既有 helper，使用逐字节相同的 AST 提取 wrapper 读取当前 `package.ps1` 的实际验证段。新 runner 为 `build/p15n/material-fixture.py`。本轮在 P15m Release 展开包的新复制目录中验证材料，既有载荷来源 HEAD 为 `83c29e22de61957181314da904f58b92d3ee13bd`、sourceDirty 为 true。

实际只执行三个场景，全部通过。正常场景 collector 与 validator 均 exit 0，得到 137 项材料与 164 项载荷，材料由 repo 111、qt 12、mingw 14 组成，Missing 为 `[]`。七份配置的目标路径和原始字节一致，materials.tsv SHA-256 为 `2cc4db05a9209615f0e63b7f73ecc7f70f0fd7929f6a3426fd9667b07e4afb51`。

qconfig 来源缺失场景得到 136 项材料与相同 164 项载荷，collector 和 validator 按既有 partial 约定接受，精确记录唯一缺项 `qt mkspecs/qconfig.pri`。目标篡改场景的 validator exit 1，报告 `Licensing material SHA-256 mismatch: licenses/qt/mkspecs/qconfig.pri`。

隐藏宿主 PID 80792，exit 0、32593 ms，已退出。五次同步子调用的退出码依次为 0、0、0、0、1，均未超时，最后一项是预期拒绝。逐调用结果与原始日志保存在 `build/p15n/material-results-41488810b3ea490cacaf8483f502e5f7/`。证据粒度包含宿主 PID 和逐子调用退出日志，未登记各次短命子调用的历史 PID。

三份来源表与 108 份原件核对通过，当前两脚本、三文档及相关材料共 152 输入、五保护路径、P15m 旧展开包 298 文件及五项外部交付工件，运行前后均保持。应用与完整构建执行均为零。

## 交付范围

当前仓库保存源码收集入口，实际完整归档及伴随 ZIP 保留于本轮 build 输出。调用方发行对应二进制时可将该 Qt 源码 ZIP 一并交付。既有 P15m 便携包仍对应其原冻结项目源，尚未纳入 P17d 提示修正或本片七配置收集。当前入口单独交付 Qt 依赖源码材料，完整 Release 更新另按实际需要执行。

供应商 `.opt` 和 `.summary` 记录原构建环境、选项及其绝对工具路径，本片未重建 Qt 或验证相同二进制。MinGW 历史 checkout 身份、资源外部出处、其他适用许可与实际发布配置仍按既有记录开放，材料整体保持 partial。P02 与 P17c 的三轮暂停维持，物理快捷键、EmEditor 和原生桌面验收仍按用户当前要求暂停。

## 独立审查

两组独立 Verifier 分别核对路径、原字节、失败状态及材料双映射，以及来源身份、运行证据与交付文档。干净上下文 Skeptic 随后复核实际差异、共用 helper 和两组结论。三组均为规格 PASS、质量 PASS，确认新增问题及未关闭问题均为零。归档位于 `build/p15n/verifier-paths.md`、`verifier-evidence.md` 和 `skeptic.md`。

独立源码入口的路径拒绝与失败分支采用静态审查，动态证据范围为一次正常源码归档与三个材料场景。复核保留 QtDeclarative tree/tag 区别、108 份样本及完整树对应关系、旧载荷来源、短命子调用历史 PID 粒度和相同二进制重建边界。定向差异空白检查及新 PowerShell 入口 Parser 检查通过，Parser 错误为零。
