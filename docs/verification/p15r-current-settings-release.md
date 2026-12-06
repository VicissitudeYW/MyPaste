# P15r 最新设置样式 Windows Release 交付

2026-12-07 在 `D:/Projects/Cpp/MyPaste` 通过正常入口生成包含 P04u 设置工作区适配与 P04v 快捷键完整显示的新 Windows Quick Release。交付根为 `build/p15r-release-20261207-r1/`，便携包、项目源码包和 Qt 模块源码包由 `release-delivery.json` 关联。

## 构建与固定来源

```powershell
./tools/windows/package.ps1 -ToolchainRoot C:/Users/ADMIN/AppData/Local/MyPasteDev/toolchains -Parallel 8 -BuildDirectory build/p15r-release-20261207-r1
```

唯一正常打包入口 exit 0，用时 214094 ms，起止为 `2026-12-06T22:36:23.601630+00:00` 至 `2026-12-06T22:39:57.690987+00:00`。隐藏 Python runner PID 74720、正常入口 PowerShell PID 69168 均已退出。runner 使用 Hidden、CreateNoWindow、先挂入所属 job 再恢复执行，900 秒超时，automaticRetry 为 false。原始命令、进程及清理记录见 `build/p15r/package-process.json` 和 `runner-host-result.json`。

固定 HEAD 为 `e7f3bd2ed02aa792e13ae9f86c55c5d3531c5ffb`，sourceDirty 为 true。sourceChanges 同时保存在源码清单、打包结果和交付索引中，包括既有 `qml.qrc` 修改、三份根 CSV、两份既有未跟踪看板文档及两个 pycache 目录。打包使用固定快照 `source/MPaste` 的实际字节，报告、状态收尾及本片提交产生于该快照之后。两个 helper 使用相同完整 HEAD 参数，构建开始、结束的 HEAD、dirty 和完整 porcelain 变化条目一致。

实际 Cache 与交付副本字节一致，SHA-256 为 `c05bceca54c941c68ffd1d2d4e1141b66653e04cc009ba4a6b8a9072f50810f6`。实际配置为 Release、Quick ON、tests OFF、Windows deploy ON，使用 Qt 6.11.2、MinGW 13.1.0 与 CMake 3.31.6。来源绑定中的实际源/构建目录、编译器与选定 Cache 条目均已匹配。

## 交付文件

| 文件 | 字节数 | SHA-256 |
| --- | ---: | --- |
| MPaste-0.8.9-win64.zip | 27435985 | `ab7e263e1ee9aaa7f2c278d86fe66c37ec13915d05ca64ad6324316cd317ca8c` |
| MPaste-0.8.9-source.zip | 8286411 | `b71a3e53a286c57dccbb226f0d29894cd7ab82fba90d2d72dc2eec9cf312eb2f` |
| MPaste-qt-6.11.2-source.zip | 91901540 | `082bbb668a4be54bd8b8300ba0d381b16daca7498f2e67a25add2184955195ca` |
| MPaste-0.8.9-source-binding.json | 2746 | `7eb2a792a7d8195b84ea24d13fa5efcc913e6672710f387d9f5d4ee1fe41fd4c` |
| source-files.json | 140731 | `0753cdbed53cc0c0a1392c88b9147cc8739eac2d8c3d1e8f92205dc299dfbc3f` |
| release-delivery.json | 11554 | `725199a93bed3cbbe136af8c59d7d6f87871bd1ae9ea4051bdc3d9d5e4550bb7` |

交付名义版本继续为 0.8.9，两个 EXE 的 PE FileVersion 与 ProductVersion 字段为空。交付身份依据完整来源提交、固定源码清单、实际 Cache 与摘要绑定。主程序长 4139023 字节，SHA-256 为 `0b0d2836a4f05ab529db11ac1c452eb3ef718051f00c4ec7fc3b347883e87e7f`。bridge 长 3009608 字节，SHA-256 为 `8f484ae70f00c553605f91cdbc53c430f78f62006a1c719ac31d47fb67de3481`。

## 逐文件核对

隐藏文件核对 helper 执行一次，PID 29652，exit 0，用时 9000 ms，宿主记录 HasExited 为 true，stdout/stderr 分别为 132/0 字节。原始观测见 `build/p15r/verification-process-observation.json`，结果见 `build/p15r/package-summary.json`。

| 核对对象 | 结果 |
| --- | --- |
| 便携目录及 ZIP | 305 文件逐项长度和摘要相等，ZIP 另含 135 个目录条目 |
| 项目源码快照及清单 | 674 源文件的集合、长度和摘要相等 |
| 项目源码 ZIP | 675 文件项，包含 674 源文件及根 source-files.json，无目录项，摘要逐项一致 |
| 来源绑定 | 完整 HEAD、dirty、两份项目 ZIP、清单、主程序、bridge、实际 Cache 和工具链版本匹配 |
| P04u/P04v 与入口 | 六项设置源码/契约/README 和五项打包脚本在当前文件、冻结记录、固定快照与源码 ZIP 中字节一致 |
| 许可材料与载荷 | 137 材料及 164 载荷逐项核对，材料源/目标和包内集合一致，Missing 为 `[]`，状态为 partial |
| Qt 四副本 | ZIP、清单、原始结果及来源索引逐字节复制一致 |
| Qt 供应商关联 | 七配置与三模块 SBOM 在 kit、Qt 既有材料及新便携包中的相应摘要匹配 |

137 项材料分为 repo 111、qt 12、mingw 14。包内 notices 与本轮固定项目源相同。Qt 四件来自 `build/p15n/qt-6.11.2-20261207-r1/`，交付索引中的 files[].relativePath 均相对本轮交付根，带有字节数、SHA-256 和三种 ZIP 角色。

Qt 原始结果与来源索引保留 P15n 原采集环境的绝对路径，当前交付定位按新索引相对路径。七配置的包内成员路径、三份 SBOM、三模块供应商提交和官方归档公布摘要均在索引关联。本轮核对四件副本和供应商关联，归档内部 14 文件及根清单的既有审计沿用 P15n。QtDeclarative tree-tag、108 原件样本、完整 Git tree 对应及相同二进制重建范围见既有报告。[Qt 源码及配置报告](p15n-qt-source-and-config.md)

## 诊断、输入保持与验收范围

stdout 包含一个多行 AutoMoc warning 块、两个 AutoMoc note、四条可选 Vulkan 头文件提示和一个翻译状态块。stderr 包含 32 条编译 warning，其中弃用 15、未用函数 9、未用变量 3、非虚析构 3、switch 1、未用设置变量 1，另有两条 dxcompiler/dxil 部署 warning。分类外十五条均为 Qt 头文件的 `note: declared here`。原始双流、摘要、行号及分类块见 `build/p15r/raw-diagnostics.json`，SHA-256 为 `48501a2ee674ffd244bcf56c336f4083c8186933dea6ac95f89eb06c8edbedd8`。

1048 个冻结文件在打包前后及文件核对结束时长度和摘要一致，覆盖 677 个实际存在的 tracked 文件、五保护、旧 P15o 便携目录 305 文件及十一根工件、P15n 四件和展开原件、工具链材料及两 helper。不同分组有交集，1048 为按规范绝对路径去重后的总数。五保护描述文件与冻结基线文件的摘要亦与 root 初始记录相同。CSV、报告和记忆在文件核对完成后推进，构建快照身份保存在交付中。

所属 job 观察到 489 个进程身份，全部确认退出，job 清理通过。隐藏 runner、正常打包入口及文件核对 helper 均已退出。本片应用、安装和测试执行次数均为 0，desktopAcceptance 为 not_run。P04u/P04v 的定向验证及首轮失败沿各自报告保留，P04v 首轮完整契约源码副本缺失，现有留存为摘要、说明和日志。[快捷键完整显示报告](p04v-settings-shortcut-text.md)

P15p Actions 登记三种有限恢复后的零工作流/零运行阻塞继续存在，接续依赖 owner 已登录页面提示。P02、物理快捷键、EmEditor 与 P17c 的暂停约束继续适用。不同语义版本迁移、真实目标格式接收、桌面拖放、多屏/DPI、屏幕共享、第三方产品与广泛模型质量等剩余项仍按总表保留。许可材料整体为 partial。

## 独立审查

两组独立 Verifier 和干净上下文 Skeptic 已完成第 1 轮审查，三者均为规格 PASS、质量 PASS，确认新增缺陷、证据夸大及最终未关闭问题均为 0 项。来源组的 CSV 后续推进与工件组的中间主 EXE 差异均已复核关闭。固定快照 CMakeLists.txt 第 432 至 439 行和实际 build.make 第 1873 行对最终便携主 EXE 执行 --strip-all，package.ps1 第 529 至 531 行绑定该最终文件，符合实际字节差异。

| 审查文件 | 字节数 | SHA-256 |
| --- | ---: | --- |
| build/p15r/verifier-source.md | 8935 | `967b250e267a58ff2ab4499f29d38055d7c15186cf3319258319ceb3c6353c69` |
| build/p15r/verifier-artifacts.md | 7971 | `a0c6d6f49c2c4e90a0f463ab6252e6ab97f16a82dc2a79f09a771b07fbf025e4` |
| build/p15r/skeptic.md | 7212 | `4365d53caf6096f1c6228d7471ce481c2d00977ef90eb8daedf85dc858aef6e0` |

三份审查均独立读取实际文件并核对必要字节，其构建、应用、测试、安装、网络及既有 helper 执行均为 0 次。Skeptic 复核覆盖两组结论和关闭理由，正式报告在其完成后仅补本节收尾结果。审查期间 Qt tar 内部扫描为 0 次，其既有审计和对应范围继续沿 P15n 报告保留。
