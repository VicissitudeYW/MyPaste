# P15e Qt 嵌入组件头文件许可材料

2026-12-05，收集器和 Windows 打包核验追加 Qt 安装中的完整 `include/QtZlib/zlib.h` 与 `include/QtPng/png.h` 原件。包目标保留完整 include 相对路径，分别为 `licenses/qt/include/QtZlib/zlib.h` 与 `licenses/qt/include/QtPng/png.h`。已有三个 SBOM 和 MinGW 目标路径沿用原映射。

本地头文件明确标注 zlib 1.3.2、1995–2026 Jean-loup Gailly and Mark Adler，及 libpng 1.6.58、PNG Reference Library License v1/v2 的版权、免责与许可正文。完整头文件复制保留其全部原始字节。QtBase 本地 SBOM 和安装配置建立 Core/BundledZLIB、Gui/BundledLibpng 关系，源码核对记录为 `build/p15-next-audit.md`。材料状态继续为 `partial`，完整 Qt 及其他嵌入组件材料、资源出处、对应源码义务和原始 SBOM DLL 摘要差异继续开放。

## 定向验证

运行 `build/p15e-material-fixture.py`，合成目录五项全部通过。每项均实际运行本轮 CMake 收集器，再从实际 `package.ps1` 的 AST 提取辅助函数与完整构建后材料核验段执行。该核验段包含新增 Qt 来源数组。结果为 `build/p15e-materials-20261205-174126-126315/summary.json`。

- 两个头文件均存在时，8 份合成材料的源/目标摘要、完整 include 目标路径、重复输出和原始来源字节通过核对。
- 单个 zlib 头文件缺失时，7 份材料通过，缺项数组精确记录该 Qt 相对路径。
- 全部预期来源缺失时，零行材料索引通过，准确列出 8 个缺项，状态保持 `partial`。
- 删除已收集 zlib 来源后，收集器保留旧包副本，从新索引移除该来源，PowerShell 核验真实拒绝未索引残留。
- 修改包内 png.h 后，PowerShell 核验真实拒绝源/目标摘要不匹配。

首次合成批次的夹具漏建 `mingw/bin`，验证在来源根检查阶段失败。只修正夹具后重跑以上五项，业务代码未因此修改。首次批次中的真实工具链材料核验已经通过，未重复执行。

## 真实工具链材料

以 P15d 已验证便携包目录为来源复制到本轮独立目录，运行当前收集器和实际 PowerShell 核验段。两个新头文件与其余 17 份材料均核对源/目标 SHA-256 通过，材料总数为 19、实际载荷为 164、已知本地缺项为 `[]`。164 项载荷与复制前逐文件摘要一致。结果为 `build/p15e-materials-20261205-174021-673703/actual-material-result.json`。

| 原件 | SHA-256 |
| --- | --- |
| zlib.h | `8A80D7E80FEBD7A1973B10CF7DD86F3D3F274A5CFF65A9A362C3DF84FF465BED` |
| png.h | `A2FAC9CBE13E7791091D45F4600BBF2DD52CD6CBCC53DF483D81343A21FC1226` |
| 本轮 materials.tsv | `65497915E256EA819AC501752D6478A3F58C2A8866C07ECF7F8AB360BEC511B0` |

本片验证涉及材料、索引和 PowerShell 解析，应用执行次数为 0。载荷来源仍为 `build/p15d-release-20261205-1723/package/MPaste`，其构建基线和 dirty 状态由 P15d 正式报告记录。本片没有重新编译 Release、创建新 ZIP 或切换日常安装，因此该材料目录不能称为当前源码的新发行包。

## 审查与边界

星驰原始材料组和发布核验组 Verifier 均为规格 PASS、质量 PASS、发现 0。独立干净上下文 Skeptic 复核为规格 PASS、质量 PASS、确认发现 0。完整报告分别保留在 `build/p15e-material-review.md`、`build/p15e-package-review.md` 和 `build/p15e-skeptic-review.md`。主代理已执行 `git diff --check`，提交前继续检查暂存差异。

本次新增运行覆盖限于两个头文件的存在、缺失、旧副本及摘要分支。路径链接和竞态仍沿用 P15d 实现及已披露边界，未新增独立进程替换路径的动态验证。libpng 头文件提到其他 contrib 或生成文件的版权和许可，本片收集范围为该头文件承载的原件正文，整体材料覆盖仍需后续核对。
