# P15h QtBase 嵌入组件材料

2026-12-06，按固定 QtBase 提交 `ef55f427f2c8b410d34f8a7681020a3000cf6866` 加入 83 份原件，共 489103 字节。材料保留上游相对目录，位于 `third_party/licenses/qtbase-6.11.2/`，包内对应 `licenses/qt/qtbase-6.11.2/`。来源表由八条扩为 91 条，原八条的完整 2128 字节前缀保持，SHA-256 为 `84d4a50059471bb073ba07be736cd75fbead79ef5278efe6d7b4862c98ba9649`。

新增范围包含 31 个 attribution 文件、41 个 attribution 条目、33 份主许可/附加许可/作者文件，以及 19 份共同许可、引用文件和版权承载文件。按实际 QtBase Core、Gui、Network 和 Windows 插件相关依赖选取，覆盖 HarfBuzz、FreeType、PCRE2/SLJIT、double-conversion、TinyCBOR、MD4C、libpsl/PSL、zlib/libpng、Unicode、哈希与图形组件。精确路径、固定官方 URL、字节数和摘要均保存在正式 `SOURCES.tsv`。根 notices 同步材料范围及 FreeType 署名，其 2026 年份取自该版本 attribution 的版权声明。

## 获取与字节保留

83 次 HTTP 请求首次全部成功，状态均为 200。请求明确指定 `Accept-Encoding: identity`，响应均未设置 Content-Encoding。响应长度及 SHA-256 与上一片只读审计的候选全部匹配，落盘字节与响应一致，原八份原件的摘要保持。获取证据见 `build/p15h/materials-acquisition.json`，候选元数据见 `build/p15h/candidates.json`。Context7 月额度仍已耗尽，固定提交沿用官方 tag 与本机 SBOM 的既有交叉核对。

全部 91 份原件设置逐路径 `-text`。八份上游原件自带 38 条空白警告，包括 33 条尾空白、四条 EOF 空行和一条空格位于 tab 前。为保留原字节，仅这八个精确路径设置 `-whitespace`，其余路径沿用 Git 检查。例外路径及逐项诊断记录保存在获取证据中。libpsl、SHA3 和 corelib/text 的三份 attribution 含字符串内原始换行，均保留响应字节。

91 份原件、来源表和 `.gitattributes` 共 93 个暂存 blob 已逐字节核对工作区文件，全部一致。结果见 `build/p15h/indexed-material-hashes.json`。来源表仍使用 LF，收集和 PowerShell 核验均使用各自固定的 91 路径白名单，加来源表共 92 项 repo 材料。

## 材料验证

复用既有 `fixture.py` 与从当前 `package.ps1` AST 导入的真实核验段，一次覆盖新增批次。完整合成来源为 100 项材料。十三项检查分两轮全部通过，应用执行次数为零，汇总见 `build/p15h/verification-summary.json`。

- 初轮前十二项通过，覆盖 100 项原字节及重复收集、FreeType 正文缺失、来源表缺失、全部 92 项 repo 缺失、全部 100 项来源缺失、旧残留拒绝、包副本篡改、重复来源路径、错误提交、错误 URL、错误长度及源正文篡改。
- 初轮实际材料收集与 PowerShell 核验返回 111 项材料、164 项载荷、缺项 `[]`。执行者定位为临时夹具的宽泛数字替换误将载荷预期从 164 改为 994，原始汇总未保存失败断言表达式，该原因依据执行者说明保留。修正该临时断言后，仅重跑实际材料项，exit 0，完整载荷路径和逐文件摘要比较通过。
- 初轮证据保存在 `build/p15h/materials-20261206-094215-262210/`，实际材料重跑证据保存在 `build/p15h/materials-20261206-094419-560767/`。原失败记录予以保留，前十二项通过记录来自初轮。

实际收集使用 Qt 6.11.2 与 MinGW 13.1.0 安装材料，包载荷复用 P15d 的 `build/p15d-release-20261205-1723/package/MPaste`。其记录源码 HEAD 为 `9865d5f29d1b76abe0f2c1d9e10a2d2799e75ccc`，当时工作区含未提交源码。此次 164 项载荷路径与摘要一致，材料索引 SHA-256 为 `065B8AB163962BFF6D2B597F901D24BB5E8059F8F56237B6EE006365E370526B`。当前源码 Release、完整 `package.ps1` 构建入口、新 ZIP 和桌面验收仍未执行。

## 保留边界

范围审计中的 56 项原件在本机 source SPDX 有记录，仅在内存将官方响应的 LF 转为 CRLF 后，其 SHA-1 均匹配。其余 27 项未列入 source SPDX。正式原件及来源表 SHA-256 始终使用 HTTP 原字节。十一项映射 QtBase DLL/插件的包副本、载荷索引与本机安装副本相符，但十一项实际 SHA-1 均与原始 JSON SBOM 不同，原因及完整源码与二进制对应关系继续开放。

固定提交中 PCRE2 引用的 `deps/sljit/LICENSE` 返回 404，Qt attribution 指定的根 `LICENSE-SLJIT` 已收集。Smooth scaling 引用的 `COPYING.PLAIN` 返回 404，已收集的 `LICENSE.QIMAGETRANSFORM.txt` 含 BSD-2-Clause 与 Imlib2 正文。HarfBuzz 逐文件版权与 smooth scaling 完整作者名单继续开放。FreeType gzip 头的 zlib 1.3.1 / 2024 和独立 QtBase zlib 1.3.2 分别保留。QtDeclarative、QtSvg、资源来源及完整对应源码等后续义务继续开放，材料整体状态为 `partial`。

## 审查

两组星驰 Verifier 与干净上下文 Skeptic 均为规格 PASS、质量 PASS，确认新增缺陷 0 项。独立核对包含 83 份原件响应与落盘字节、91 条来源和双白名单、原八条来源前缀、93 个暂存 blob，以及两个实际材料目录与旧包的 164 项载荷摘要。收尾前冻结的 92 路径与两项保护路径摘要保持。

审查报告位于 `build/p15h/verifier-materials.md`、`build/p15h/verifier-package.md` 和 `build/p15h/skeptic.md`。审查未新增测试、构建、联网或应用启动。有限样式核对未确认新源码缺口，见 `build/p15h/remaining-style-scope.md`，后续接续已确认的 QtDeclarative 与 QtSvg 材料批次。
