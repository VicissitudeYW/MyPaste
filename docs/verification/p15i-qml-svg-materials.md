# P15i QtDeclarative 与 QtSvg 嵌入材料

2026-12-06，按固定官方提交加入 13 份原件，共 49605 字节。QtDeclarative 使用 `4e3399c26ec57246c08de019cfcbda8d23604cfa`，保存 10 份 masm、Yoga 2.0.1 及其引用许可材料。QtSvg 使用 `17ca512f903f935282ebeca496aac5d11ba4199a`，保存三份 XSVG 材料。两个提交沿用前片对本机 SBOM 根 package source location 与官方 v6.11.2 tag 的交叉核对。Context7 月额度已耗尽。

原件分别位于 `third_party/licenses/qtdeclarative-6.11.2/` 与 `third_party/licenses/qtsvg-6.11.2/`，保留上游相对目录，各有五列 `Path Commit Url Bytes Sha256` 的 `SOURCES.tsv`。两个来源表均为 UTF-8 无 BOM、LF，分别为 2752 和 765 字节。13 份原件和两张表共 53122 字节。

## 获取与字节保留

13 次请求首次全部返回 HTTP 200，请求指定 `Accept-Encoding: identity`，响应均未声明 Content-Encoding。响应长度、SHA-256 与冻结候选逐项一致，落盘字节与响应一致。获取证据见 `build/p15i/materials-acquisition.json`，候选及固定提交核对见 `build/p15h/next-qt-modules-candidates.json` 和 `next-qt-modules-scope.md`。

13 份原件逐路径设置 `-text`。三个上游头文件自带共 40 行尾空白，为保留原字节，仅下列精确路径追加 `-whitespace`。

- `src/3rdparty/masm/assembler/MacroAssemblerX86_64.h` 有 23 行。
- `src/3rdparty/masm/disassembler/udis86/udis86.h` 有 16 行。
- `src/3rdparty/yoga/Yoga.h` 有一行。

原件属性、过滤前后 blob 与尾空白逐项证据见 `build/p15i/materials-scratch/verification.json`。该只读核对首次因返回码集合漏计 Git no-index 的 `3` 中止，修正允许值后核对通过。三个模块的 104 份原件、三张来源表及 `.gitattributes` 的暂存 blob 与工作区逐字节核对结果见 `build/p15i/indexed-material-hashes.json`。

## 收集和核验

`collect-licenses.cmake` 与 `package.ps1` 分别定义三个模块的固定路径和提交，各模块复用既有来源校验，覆盖五列表头、完整记录数、成员路径、唯一性、完整 commit、精确 URL、长度及 SHA-256。QtBase 既有 91 条路径保持，repo 材料合计 107 项，包含 104 份原件和三张来源表。缺项记录、旧残留拒绝、链接和越界保护及整体 `partial` 状态沿用既有行为。根 notices、工具说明及根 readme 已同步。

真实执行材料收集脚本，并从当前 `package.ps1` AST 提取实际核验段。31 项检查分两轮通过，汇总见 `build/p15i/verification-summary.json`。

- 初轮 30 PASS、1 FAIL。沿用的十三项检查入口与新增模块各九项覆盖原字节、重复收集、缺失、残留、源或包副本篡改、重复路径、错误提交、错误 URL 与错误长度。完整合成来源有 115 项材料。继承的 `provenance_missing` 使用来源清单末项，本片实际覆盖 QtSvg 来源表缺失。QtBase 独立来源表缺失本片未单独复验，全部 repo 缺失与静态模块复用检查另有覆盖。
- 唯一失败为 QtBase stale 临时夹具沿用旧数量 `99`，应为 `SYNTHETIC_COUNT - 1`，即 114。初轮原始夹具保存在 `build/p15i/fixture-initial.py`。收集已成功，旧断言阻止了后续 validator 执行。修正该断言后只重跑此项，exit 0，真实 validator 按预期拒绝残留。
- 初轮证据位于 `build/p15i/materials-20261206-095727-884729/`，单项重跑证据位于 `build/p15i/materials-20261206-100041-683820/`。通过记录分属两轮，原始失败保留。

实际工具链材料为 126 项，repo 107 项、工具链 19 项，缺项 `[]`。状态保持 `partial`，材料索引 SHA-256 为 `FDED86455DF6CCC7DA0ADA9965C11AD49C4C10BBC9BFBE37FA29B61F4C496FD1`。应用执行次数为零。

## 交付与范围边界

实际材料核对使用 Qt 6.11.2 与 MinGW 13.1.0 安装材料，载荷复用 P15d 的 `build/p15d-release-20261205-1723/package/MPaste`。其记录源码 HEAD 为 `9865d5f29d1b76abe0f2c1d9e10a2d2799e75ccc`，当时工作区含未提交源码。164 项旧载荷路径与逐项摘要一致。本片未构建当前源码 Release、运行完整 package 入口、生成新 ZIP 或做桌面验收。

masm 保留 aggregate attribution 和选定版权承载头文件，完整逐文件版权、准确编译文件选择及所有许可变体仍开放。Yoga 的 Facebook、Meta 与 Qt 声明保留在各自原件中。XSVG attribution、主许可与 REUSE 原件保留其对 `qsvghandler.cpp` 的适用范围。前片记录的 SBOM 二进制摘要差异、完整 Qt 及资源出处、对应源码提供等义务继续开放，材料整体为 `partial`。

## 独立审查

两组星驰 Verifier 与干净上下文 Skeptic 均为规格 PASS、质量 PASS，确认新增缺陷 0 项，未关闭确认缺陷 0 项。独立重算涵盖 13 份原件、两份来源表、108 个暂存原始 blob、QtBase 92 项既有文件、126 项实际材料及 164 项旧载荷。22 个冻结路径在收尾文案更新前全部匹配。

上游尾空白、QtBase 属性枚举顺序及 stale 旧断言均按证据关闭。QtBase 来源表单独缺失未复验等边界保留。审查报告位于 `build/p15i/verifier-materials.md`、`verifier-package.md` 和 `skeptic.md`，应用执行、构建、联网及夹具重跑次数均为零。
