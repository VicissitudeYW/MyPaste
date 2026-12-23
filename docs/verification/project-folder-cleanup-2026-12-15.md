# 项目文件夹整理（2026-12-15）

## 范围

只清理三份旧 Quick/Release 交付中与便携 ZIP 完全重复的解包目录。执行前按相对路径、文件长度和 SHA-256 逐项核对，每份 307 个文件，均无缺失或哈希差异。

| 已删除目录 | ZIP SHA-256 | 文件数 |
| --- | --- | ---: |
| build/p15aa-release-20261214-pure-clipboard/package/MPaste | 762E01F31F89F638E4ADF595593B5736A3B3041559CD5592F931F7B845C30771 | 307 |
| build/p15ab-release-20261215-quick/package/MPaste | 2941C245AA99B84AC78E63515A8898DEEA7251450FFF6755562CD70CEF39A7D5 | 307 |
| build/p15ac-release-20261215-settings-r2/package/MPaste | 9680EA74AEBFD35ED8E63836277EA7AF4A83B345D9B2D4341B018DC97FAF694F | 307 |

合计删除 921 个文件、220,429,284 字节。逐文件删除前清单、按目录汇总和删除回执保存在被 Git 忽略的 build/cleanup-20261215/。

## 保留边界与验证

- 保留三份 ZIP、各自的八项交付/清单文件，以及 P15ae 当前交付树和 P15ad 回滚交付树。
- 保留报告、失败现场、Qt 供应链材料、用户数据及未完成任务；没有清理 build/ 顶层旧 Markdown 工作稿，因为部分有仓库外引用且工作稿之间存在交叉引用。
- 将本轮初始化的根目录 .codex-efficient-workflow/ 中 config.json 与 state.json 按 SHA-256 核对后归档到 build/cleanup-20261215/workflow-root-state-20261215/，随后移除根目录副本。
- 没有启动或关闭 MyPaste，没有构建、安装或变更桌面快捷方式，也没有访问剪贴板、历史或配置。
- 删除后确认三个 package/MPaste 目录均不存在。桌面 MyPaste.lnk 仍指向 P15ae，参数为 --ui=quick --show；当前 EXE SHA-256 为 D21E8C8B8DDE2AF205F26A8F52BEBF5717E46DEA837307330624EA3F778C9A02，P15ad 回滚 EXE SHA-256 为 7AA337CC5D71FDC503C3F89318C438E5765A99848FCCF6BA02258A77781410AC。

本记录不代表应用运行或桌面视觉验收。

## 本轮根目录过程文件归位（FOLDER-13）

- 仅把仓库根下 `.codex-efficient-workflow/` 临时状态（`config.json` 2,375 字节、`state.json` 246 字节）归档到 `build/cleanup-20261215/folder-13/workflow-state/`，逐项 SHA-256 校验后删除生成目录。两份原件及摘要记录均保留。
- 把未完成的 `.quick-locate-motion.patch` 原样归档至 `build/motion-boundaries-20261215/quick-locate-motion.patch`，2,466 字节，SHA-256 `15517DC4ACD48433A650FC05A69669DE20F053F46EDF3CE5895682C75CB1863E`；根目录副本只在核对一致后移除。未完成任务清单保留在根目录并注明归档位置。
- 整理前对除本轮指定记忆、报告和临时状态之外的 821 个项目文件保存路径、字节数及 SHA-256 清单，另记录 `build/` 顶层 428 个文件。与后态比对时，除本轮归档的补丁及更新位置备注的未完成清单外，其余 819 项路径、字节数和 SHA-256 全部一致；意外差异为 0。不读取 `build/` 深层历史证据或任何用户配置。清单与回执保存在被 Git 忽略的 `build/cleanup-20261215/folder-13/`。
- 保留全部未提交产品改动、失败现场、桌面验收清单、当前 P15ae 与回滚 P15ad；没有操作 stash、源码、图标、安装记录或桌面快捷方式。未运行应用、构建及自动测试，也未读取或修改真实剪贴板、历史和设置。
- `git diff --check` 用于本轮文档收尾；本记录不扩写为桌面或应用验收结论。

## 空探针目录收尾（FOLDER-14）

- 删除上一轮为 Quick 定位滚动研究创建、尚未写入内容的空目录 `build/motion-boundaries-20261215/highlight-scroll-probe/`；删除前确认它位于仓库内且没有子项，删除后确认路径不存在。
- 复查根目录临时命名文件与源码目录常见工具缓存，没有发现可清理项。`build/` 其余忽略材料涉及历史包、构建元数据或报告/失败证据；没有更充分的逐项摘要与引用核验，因此保留。
- 相对 FOLDER-13 的保护基线再次核对 819 个路径的大小和 SHA-256，均未出现新差异；此前已明确的补丁归档及任务清单位置备注仍是唯二例外。保留当前 P15ae、回滚 P15ad、未提交源码和未完成任务。
- 未运行应用、构建或测试，没有更改桌面快捷方式，也未接触真实剪贴板、历史、设置或用户数据。

## 旧 Release 源码快照副本整理（FOLDER-15，2026-12-16）

- 在 10 个历史交付的 `source/MPaste/build/` 中，只清理与各自外层发布包重复的 `package/MPaste/` 和 `MPaste-0.8.9-win64.zip`：P15k、P15m、P15o、P15r、P15s、P15v、P15w、P15x r2/r4 与 P15y。删除前逐项比对内层解包、各自外层包及便携 ZIP，并复核 `package-result.json` 中的 EXE/ZIP 摘要；全部 3,047 个包文件和 10 个 ZIP 完全一致。
- 共删除 3,057 个重复文件、1,042,403,394 字节及其 1,353 个空目录。每个版本的项目源码归档与来源清单都不含生成的 `build/` 子树。逐项候选、释放量及 SHA-256 回执保存在 `build/cleanup-20261215/folder-15/`。
- 另删除 `build/style-followup-scope/docs-result.json` 和 `windows-docs.json` 两份旧索引副本（1,478 字节）；分别与 `build/p03f/qt-docs.json` 和 `windows-docs.json` 的文件长度、SHA-256 一致。被检文本中没有旧路径引用，`p03f` 中的副本仍完整。
- 合计删除 3,059 个文件、1,042,404,872 字节（约 994 MiB）。外层发布包、便携 ZIP、源码包、Qt 供应链材料、源码快照、历史验证/失败材料及 7 份未去重 HTML 都保留；当前 `P15ae` 和回滚 `P15ad` 的 630 个交付文件包含在保护清单内，全部 3,774 个受保护文件的大小与 SHA-256 未变。
- 桌面快捷方式和安装状态链未改：仍指向 `P15ae` Release/Quick，参数为 `--ui=quick --show`；当前与回滚 EXE 哈希分别为 `D21E8C8B8DDE2AF205F26A8F52BEBF5717E46DEA837307330624EA3F778C9A02`、`7AA337CC5D71FDC503C3F89318C438E5765A99848FCCF6BA02258A77781410AC`。根目录 `CMakeLists.txt.user`、`Qt6Gui.dll`、未完成任务、现有源码改动和失败证据均保留。根 DLL 的旧留存说明与当前打包脚本的 Qt SDK 输入路径并不一致，本次不擅自删除。
- 未运行构建、自动测试或应用；未更改安装版本/快捷方式，也未读取或修改真实剪贴板、历史或配置。
