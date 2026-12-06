# P15f QtBase 主许可原件

2026-12-06，仓库加入 QtBase 6.11.2 的三份主许可原件及 `SOURCES.tsv`，Windows 材料收集器和打包核验同步接入。包内位置为 `licenses/qt/qtbase-6.11.2/`，材料索引种类为 `repo`，其源路径相对于仓库根目录。正文使用逐路径 `-text` 属性保留原始字节，来源表使用 UTF-8 无 BOM 与 LF。

固定来源提交为 `ef55f427f2c8b410d34f8a7681020a3000cf6866`，由本机 QtBase SBOM 与官方 v6.11.2 tag 对应。材料从 Qt 官方仓库的固定提交 URL 下载，三次响应均为 HTTP 200。来源表包含精确上游路径、完整提交、官方 URL、字节数与 SHA-256，收集和包内核验均检查三条唯一记录及每份可用原件。官方交叉核对记录保存在 `build/p03f-next-scope/p15-candidate.md`，本轮原始响应与落盘证据保存在 `build/p15f/materials-acquisition.json`。Context7 当次请求因月额度耗尽失败，来源核对使用官方固定提交、tag 页及本机 SBOM。

| 原件 | 字节数 | SHA-256 |
| --- | --- | --- |
| GPL-2.0-only.txt | 18092 | `8177f97513213526df2cf6184d8ff986c675afb514d4e68a404010521b880643` |
| GPL-3.0-only.txt | 35147 | `8ceb4b9ee5adedde47b31e975c1d90c73ad27b6b165a1dcd80c7c545eb65b903` |
| LGPL-3.0-only.txt | 7651 | `da7eabb7bafdf7d3ae5e9f223aa5bdc1eece45ac569dc21b3b037520b4464768` |
| SOURCES.tsv | 786 | `ad5b1fe0ccb8f559ed2136eb43a1b3a145d67483e50b426c536d933e8d40a5b4` |

## 定向验证

使用 `build/p15f/fixture.py` 和 `build/p15f/validation.ps1`。后者从当前 `package.ps1` 的 AST 导入真实辅助函数，并提取构建完成后到 ZIP 检查前的完整材料核验段执行。合成 Qt/MinGW、独立源码与包目录中的前十二项检查，以及实际工具链材料检查，共十三项全部通过。结果保存在 `build/p15f/materials-20261206-090631-745448/summary.json`。

- 完整来源的 12 项合成材料均按索引逐一核对源与目标摘要，四项 `repo` 材料目标准确。重复收集后，三份生成索引字节一致，来源文件摘要一致。
- 单个正文缺失、来源表缺失、四项仓库材料全部缺失及全部 12 项预期来源缺失，均通过并准确记录缺项集合，整体状态为 `partial`。
- 删除已收集正文来源后，旧包副本保留且从索引移除，包内核验拒绝未索引残留。修改包内正文也被摘要核验拒绝。
- 重复路径、错误提交、错误 URL、错误长度及同长度正文改字节，均由实际收集器与实际 PowerShell 核验段拒绝。

系统 `python` 命令指向未安装的商店别名，夹具尚未启动即返回。随后使用 Codex 自带 Python 路径执行上述完整批次，exit 0。PowerShell 解析错误数为零，`git diff --check` 通过。

## 真实工具链材料

复制 P15d 既有便携包到本轮新目录，以当前源码材料、Qt 6.11.2 与 MinGW 13.1.0 安装目录运行本轮收集器和核验段。材料共 23 项，已知预期来源缺项为 `[]`，164 项载荷的完整相对路径集合和逐文件摘要与复制前一致。材料索引 SHA-256 为 `A44E7F379452F0004B1FF4C12B430E39EB5B5DA8EE236B1395378087CAF286C7`。结果保存在 `build/p15f/materials-20261206-090631-745448/actual-material-result.json`。

载荷来源为 `build/p15d-release-20261205-1723/package/MPaste`，其记录的源码 HEAD 为 `9865d5f29d1b76abe0f2c1d9e10a2d2799e75ccc`，当次工作区含未提交改动。本片按材料范围复用该载荷，应用执行次数为零。本片没有重新编译当前源码的 Release、创建新发行 ZIP、运行完整 `package.ps1` 构建入口或切换日常安装。实际构建、ZIP 与桌面验收沿用各自开放状态。

## 审查与边界

原始材料组和发布核验组星驰 Verifier 均为规格 PASS、质量 PASS，独立干净上下文 Skeptic 同样为规格 PASS、质量 PASS，确认新增缺陷零项。报告分别保存在 `build/p15f/verifier-materials.md`、`build/p15f/verifier-package.md` 与 `build/p15f/skeptic.md`。Skeptic 独立核对五个暂存 blob，以及旧包与本轮材料目录的 164 项载荷路径和摘要，均一致。

本片的实际覆盖为三份主许可、来源表、存在/缺失/残留及指定错误分支。链接和路径替换竞态沿用现有检查，本轮未新增独立进程竞态注入。三份正文、来源表和 `.gitattributes` 共五个暂存 Git blob 已逐字节核对工作区原件，全部一致，结果保存在 `build/p15f/indexed-material-hashes.json`。其他嵌入组件许可、资源来源和对应源码义务继续开放，整体材料状态为 `partial`。
