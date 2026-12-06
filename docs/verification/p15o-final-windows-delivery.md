# P15o 最新 Windows Release 及伴随源码交付

2026-12-07 在 `D:/Projects/Cpp/MyPaste` 通过既有入口生成包含 P17d 推荐提示修正与 P15n 供应商配置的新 Windows Quick Release。交付目录为 `build/p15o-release-20261207-r1/`，包含便携 ZIP、项目源码 ZIP、Qt 模块源码 ZIP，以及关联三包与来源身份的 `release-delivery.json`。

## 正常构建与来源

```powershell
./tools/windows/package.ps1 -ToolchainRoot C:/Users/ADMIN/AppData/Local/MyPasteDev/toolchains -Parallel 8 -BuildDirectory build/p15o-release-20261207-r1
```

唯一正常入口 exit 0，用时 186297 ms。隐藏宿主 PID 51736 以 Hidden、CreateNoWindow 启动，起止记录为 `2026-12-06T19:40:50.082336+00:00` 至 `19:43:56.385535+00:00`，已退出。`build/p15o/package-process.json` 保存原始命令、退出状态和超时设置，automaticRetry 为 false。

构建从本轮固定快照 `source/MPaste` 执行。来源 HEAD 为 `9a7dff057141f303a7ab9d4d53ca0fc7be69c491`，sourceDirty 为 true。具体 sourceChanges 同时保存在源码清单、打包结果与交付索引中，包含本片登记的项目记忆、既有 `qml.qrc` 差异及保留的未跟踪材料。源码快照实际含清单列出的 668 个受版本控制文件，清单记录各文件的实际工作树字节。报告、状态更新与本片收尾提交产生于快照捕获之后。

实际 CMake Cache 与副本字节一致，SHA-256 为 `fe7c37c5dc0d74ae8350c7e4eed2c9c263f8594570dd583b76a8495f5a773b31`。配置为 Release、Quick ON、tests OFF、Windows deploy ON，使用 Qt 6.11.2、MinGW 13.1.0 与 CMake 3.31.6。绑定中的源目录、构建目录及选定 Cache 条目均与实际值匹配。

## 交付文件

| 文件 | 字节数 | SHA-256 |
| --- | ---: | --- |
| MPaste-0.8.9-win64.zip | 27433233 | `7897fc60a03aca7c4e6874c488241737cf3b335cbce3fea395d7f8736ed15e0c` |
| MPaste-0.8.9-source.zip | 8252820 | `7e56bf271b0b3383dfa277d1d7085c2427b2bf5db1b52e2c922528eb66d92dee` |
| MPaste-qt-6.11.2-source.zip | 91901540 | `082bbb668a4be54bd8b8300ba0d381b16daca7498f2e67a25add2184955195ca` |
| MPaste-0.8.9-source-binding.json | 2746 | `f26abd2f14343bbe4bf71073212160406ce3c40bdcaa528c747b335fe455968e` |
| source-files.json | 139400 | `bb9acfe081019732bc199b9915bfabe6fa22c4d711573644cd4698912291bccf` |
| release-delivery.json | 11526 | `a95e8e4f05c70ee0afca2af5f100743e69fff3e92a09afc1c49d9968882514e4` |

交付版本继续为 0.8.9，两个 EXE 的 PE FileVersion 与 ProductVersion 字段均为空。本轮身份依据来源提交、固定源码、实际 Cache 和摘要绑定记录。

`MPaste.exe` 长 4132367 字节，SHA-256 为 `f149e3ec34ca7ee7547b6ba84c8a8817cbdb30d7b913ea78d5ffd0b49fcbf7e5`。`MPasteMcpBridge.exe` 长 3009608 字节，SHA-256 为 `1541277ea4430663ac9c929b99d0168e9670d368a20845b1c0ec3621b651c4d9`。

## 文件核对与 Qt 关联

本轮文件核对执行一次，Python PID 24752，exit 0，脚本用时 13110 ms，宿主观测 HasExited 为 true，既有执行输出已归档至 `build/p15o/verification-process-observation.json`。结果为 `build/p15o/package-summary.json`，SHA-256 为 `baec2b1b15660ea6b6a474a2af58165b53affa33a468a2299ea011a4189593e5`。

| 核对对象 | 结果 |
| --- | --- |
| 便携目录及 ZIP | 305 文件逐项长度与摘要一致，ZIP 另含 135 个目录条目 |
| 项目源码快照及清单 | 668 源文件集合、长度及摘要一致 |
| 项目源码 ZIP | 669 文件项，即 668 源文件及根 source-files.json，无目录项，逐项摘要一致 |
| 来源绑定 | HEAD、dirty、两份项目 ZIP、清单、主程序、bridge、实际 Cache 和工具链版本匹配 |
| 关键输入 | P17d 两个源文件及五个构建/打包/源码/材料脚本在当前文件、冻结记录、快照与源码 ZIP 中字节一致 |
| 许可材料及载荷 | 137 材料与 164 载荷全量重算，源、目标、清单和包文件集合匹配，Missing 为 `[]`，状态为 partial |
| Qt 副本 | ZIP、清单、原始结果与来源索引四文件复制前后原字节一致 |
| Qt 供应商关联 | 七份配置、三份模块 SBOM 在当前 kit、既有 Qt 源码材料与本轮便携包中的摘要一致 |

137 项材料由 repo 111、qt 12、mingw 14 组成。包内 notices 与本轮固定项目源相同。材料索引及载荷清单的实际覆盖集合已核对。

Qt 四件复用 P15n 的既有产物，从 `build/p15n/qt-6.11.2-20261207-r1/` 复制到本轮交付根。`release-delivery.json` 的 files[].relativePath 均相对于其所在目录，同时提供长度与 SHA-256。索引明确标识便携包、项目源码包和 Qt 源码包的角色，列出三模块供应商提交、官方归档 URL、公布摘要、七配置在两个包中的成员路径及三 SBOM 在便携包中的成员路径。Qt 包 SBOM 路径见关联的 `qt-source-files.json` 与 `qt-source-origins.json`。

复制的 `qt-source-result.json` 与 `qt-source-origins.json` 内绝对路径保留 P15n 原始采集环境身份。实际交付定位依据新索引的相对路径。Qt ZIP 原有 14 材料文件及根清单共 15 项的内部核验沿 P15n 证据，本轮执行四件原字节复制及供应商关联核对。

QtDeclarative 原归档 `.tag` 值为 tree SHA `40f29cb023c69ba60fee18c320b18bfd79a200d9`，供应商 SBOM 指向 commit `4e3399c26ec57246c08de019cfcbda8d23604cfa`。P15n 的 108 份原件样本与归档完整性核对覆盖范围、完整 Git tree 对应及相同二进制重建边界继续适用。[Qt 源码与配置报告](p15n-qt-source-and-config.md)

## 原始诊断与验收边界

stdout 保留一个多行 AutoMoc warning 块、两个 AutoMoc note、四条可选 Vulkan 头文件提示及一个翻译状态块。stderr 保留 32 条编译 warning，包含弃用 15、未用函数 9、未用变量 3、非虚析构 3、switch 1、未用设置变量 1，另有两条 dxcompiler/dxil 部署 warning。分类外的十五条诊断均为 Qt 头文件的 `note: declared here`。

原始 `package-stdout.log` 与 `package-stderr.log` 及其摘要、流、行号和完整分类块保存在 `build/p15o/raw-diagnostics.json`。该文件 SHA-256 为 `181234ceab2319f4f5874c8f063430904316e819cce9548fffd845b25386110b`。本片对新构建输出逐项保留，历史诊断归属沿既有报告解释。

319 个冻结文件在打包前、打包后与本轮文件核对后长度及摘要一致，包括五保护、七关键输入、P15n 四件、P15m 便携目录 298 文件及五项外部工件。隐藏构建宿主与文件核对进程均已退出。应用、安装和测试执行次数均为 0，桌面验收为 not_run。

本片交付当前源码对应的新 Release 及三包关联索引。应用级升级保数据、日常安装切换、实际远程 Actions、原生桌面、多屏/DPI、第三方产品联验、广泛模型质量、MinGW 历史构建身份与资源出处仍按既有开放项保留。许可材料整体为 partial。P02 与 P17c 的三轮暂停、物理快捷键及 EmEditor 复测限制继续适用。

## 独立审查

独立 Verifier A 核对正常项目 Release 与冻结输入，Verifier B 核对 Qt 关联、交付索引和报告，干净上下文 Skeptic 完成两组结论及必要实物的独立复核。三组均为规格 PASS、质量 PASS，确认新增交付缺陷 0 项，确认新增证据夸大 0 项，最终未关闭问题 0 项。B 提出的 1 项 SBOM 路径证据限定提示已修复并复核关闭，Skeptic 确认关闭理由成立。归档为 `build/p15o/verifier-package.md`、`verifier-companion.md` 与 `skeptic.md`。
