# P15g libjpeg-turbo 许可原件

2026-12-06，仓库补齐 QtBase 6.11.2 内 libjpeg-turbo 3.2.0 的五份原件，并接入现有离线材料收集与包内核验。包内保留 `licenses/qt/qtbase-6.11.2/src/3rdparty/libjpeg/` 上游目录，来源表扩展为八条唯一记录，原三条记录的完整字节前缀保持。五个新路径逐一设置 `-text`，保留下载响应原始字节。

固定官方提交为 `ef55f427f2c8b410d34f8a7681020a3000cf6866`，与 P15f 使用同一来源。五次 HTTP 响应均为 200，请求指定 `Accept-Encoding: identity`，响应无 Content-Encoding，响应与落盘字节一致。`qt_attribution.json` 声明版本 3.2.0、许可表达式 `IJG AND BSD-3-Clause`、两份 LicenseFiles 和 COPYRIGHT.txt。README.ijg 要求的 Independent JPEG Group 署名已加入根 notices。获取证据见 `build/p15g/materials-acquisition.json`。Context7 月额度仍已耗尽，来源采用官方固定提交与既有 tag、本机 SBOM 交叉核对。

| 原件 | 字节数 | SHA-256 |
| --- | --- | --- |
| LICENSE | 6077 | `ba6bceebcba0fdd35488477c2cca8c4632ce82c74dbfbc87d886ce6fc4433579` |
| ijg-license.txt | 1815 | `1cb448f5e2e6d3aca60943f4eee1a04675628dc0266a074a42bc1560ebc28d61` |
| README.ijg | 12799 | `75815e3bf6484201a3c3d17a1bbf10f2e8e3237f84df10a2357ea896db2a81d6` |
| COPYRIGHT.txt | 606 | `e5b349c6a98d997a8d0f5fcfe5cc900b1f76bbc32743674c52a70981498748c0` |
| qt_attribution.json | 859 | `ed7cb7abdd9124f664acd26cf552ba821c8cf236c4cd34a6737f202215bd41bc` |

## 定向验证

`build/p15g/fixture.py` 复用既有材料夹具，按八份原件与九项 repo 材料扩展。`build/p15g/validation.ps1` 从当前 `package.ps1` 的 AST 导入真实辅助函数及材料核验段。全部十三项检查通过，Python exit 0，应用执行次数为零。结果位于 `build/p15g/materials-20261206-093007-457970/summary.json`。

- 完整的 17 项合成材料及重复收集通过，逐项核对原字节，三份生成索引保持一致。
- 单个 JPEG 许可、来源表、全部九项 repo 材料及所有预期来源缺失，均准确记录缺项集合并保持 `partial`。
- 未索引旧副本与被修改的包内原件均被真实核验段拒绝。
- 重复来源路径、错误提交、错误 URL、错误长度与被修改的源正文均被实际收集器与核验段拒绝。

## 真实工具链材料

复用 P15d 旧包到独立目录，以当前仓库材料、Qt 6.11.2 与 MinGW 13.1.0 安装目录执行收集和核验。实际材料 28 项，预期来源缺项为 `[]`，原 164 项载荷路径集合及逐文件摘要一致。材料索引 SHA-256 为 `6EF38CD830B2203822C638ABBD1BB6BC38EB497C50740A4DD687C7E40835ED8F`。结果见 `build/p15g/materials-20261206-093007-457970/actual-material-result.json`。

载荷来源为 `build/p15d-release-20261205-1723/package/MPaste`，其记录源码 HEAD 为 `9865d5f29d1b76abe0f2c1d9e10a2d2799e75ccc`，当次工作区含未提交修改。本片材料验证复用该包，当前源码 Release、完整 `package.ps1` 构建入口、新 ZIP 及桌面验收均未执行。

本机 SBOM 记录 `QJpegPlugin DEPENDS_ON BundledLibjpeg`，旧包包含 `imageformats/qjpeg.dll`，其摘要与本机安装副本一致。SBOM 所列插件摘要与实际 DLL 的差异仍未解释。实际文件摘要用于当前载荷清单，原始 SBOM 记录予以保留。其他 Qt 嵌入材料、资源来源和对应源码义务继续开放，整体材料状态为 `partial`。

## 审查

材料组与包内核验组星驰 Verifier 均为规格 PASS、质量 PASS，干净上下文 Skeptic 同样为规格 PASS、质量 PASS，确认新增缺陷零项。报告见 `build/p15g/verifier-materials.md`、`verifier-package.md` 和 `skeptic.md`。七个暂存路径的 blob 与落盘字节一致，独立 Skeptic 另核对全部八份原件及包内副本。检查与保护摘要见 `build/p15g/indexed-material-hashes.json` 和 `protected-after.json`。本片 `git diff --check`、暂存检查和 PowerShell AST 解析通过。审查采用已有执行证据，应用与测试重跑次数均为零。
