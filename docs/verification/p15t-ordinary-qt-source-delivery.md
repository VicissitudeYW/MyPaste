# P15t 普通 Windows 打包与 Actions 的 Qt 源码交付

普通 `tools/windows/package.ps1` 已接通 Qt 伴随源码交付。默认调用固定项目快照内的收集器，显式 `-QtSourceRoot` 可复用已完成的展开材料。新 helper 核对三个官方模块的固定提交、URL 与归档摘要，核对完整 14 文件清单，并确认七份供应商配置及三份 SBOM 与当前 Qt kit、便携包副本一致，再导出并回读 Qt ZIP。

`package-result.json` 保持 schemaVersion 1，增加 Qt 收集目录、Qt ZIP、Qt 清单及交付索引的路径和摘要。原项目源码绑定增加 Qt 归档与供应商关系。`release-delivery.json` 使用同目录相对路径，关联三份 ZIP、项目源码绑定及两份源码清单，七个交付文件可整组搬移后核对。

Windows Actions job 沿用普通默认入口，检查七文件摘要、六项唯一交付角色、三种 ZIP 角色、绑定关系及 Release/Quick/测试关闭的 CMake 配置，明确上传全部七文件。发布条件继续使用现有 push/tag 门禁。工具入口说明已同步。

## 实际验证

- Helper 定向检查为 7 PASS / 0 FAIL，共 48 条断言，耗时约 12 秒。正常重定位收集根成功，未完成结果、模块摘要、模块来源、异 kit 配置、异 kit SBOM、包内副本不符六种输入按预期拒绝，拒绝场景输出工件均为零。原收集根、kit 及旧包的 38 个输入摘要保持。证据在 `build/p15t/checks-20261207-r1/summary.json` 与 `run.log`。
- 唯一一次普通默认入口隐藏 Release 打包 exit 0，耗时 248391 ms。实际命令由 `build/p15t/run-package.py` 登记，使用 `-Parallel 8 -ToolchainRoot C:\Users\ADMIN\AppData\Local\MyPasteDev\toolchains -BuildDirectory build/p15t-release-20261207-r1`。本次覆盖默认联网收集路径，三份官方归档均命中固定 SHA-256，Qt 收集结果位于本轮 `source/MPaste/build/qt-source-collection`。证据在 `package-process.json`、`package-stdout.log` 与 `package-stderr.log`。
- 文件核对 r2 exit 0，内部 5906 ms，隐藏宿主 6087 ms。便携包 305 文件及 135 目录、项目源码 682 文件加根清单、Qt 源码 14 文件加根清单，全部文件的长度与 SHA-256 一致。两源码 ZIP 的根清单、七工件摘要、十份供应商材料、三个固定模块，以及交付索引与绑定关系均通过。材料清单为 137 项，载荷为 164 项。证据在 `delivery-verification-r2.json` 与 `verification-r2-host-result.json`。
- 工作流两个实际 PowerShell 块解析错误均为零，七条上传路径唯一，ZIP 为三项，发布门禁检查通过。原样抽取的工作流校验尾段在本地新包执行 exit 0，耗时 744 ms。抽取时省略 package 调用，本轮正常打包总次数为一次。证据在 `workflow-validation.json`、`workflow-tail-extraction.json` 与 `workflow-tail-host-result.json`。
- 1035 个冻结输入在构建和最终文件核对截止点均保持一致，基线 SHA-256 为 `552dc0ec2295c31434d4ee8716e674d8c9c1d9662b49d54fe1aa1c3377f1fe33`。范围包括跟踪源码、五项既有保护、新 helper、冻结脚本、原 Qt 收集根、旧 P15s 包与 kit 供应商材料。证据在 `frozen-before.json`、`frozen-after.json` 和 `frozen-after-verification.json`。
- 构建 job 观察到的 484 个进程身份全部退出，job 关闭前为空。外层宿主 72200、打包 PowerShell 43604、工作流尾段 38064、文件核对首轮 7916 与 r2 的 11036 均已退出。证据在 `package-process.json` 与 `host-exit-verification.json`。本片应用、安装和产品测试执行次数均为零，桌面验收状态为 `not_run`。

## 交付

交付根为 `build/p15t-release-20261207-r1`。来源 HEAD 为 `3196861ab2315a1a7fbfc924213f09f5a522e169`，`sourceDirty=true`，固定项目清单与对应 ZIP 记录实际参与编译的工作树字节。本报告及收尾状态更新发生在冻结核对之后，当前交付保留该次固定输入。

| 文件 | 字节数 | SHA-256 |
| --- | --- | --- |
| MPaste-0.8.9-win64.zip | 27436004 | 05dfcfa9e3b40d502ba9913b4a3c6af6bfd4ac4fa3b5e5b02e01dfb009fce0a7 |
| MPaste-0.8.9-source.zip | 8319815 | c360070af97b6b24832db570b7ba9c62be39bc837a91919f57903ffa9c4bfc37 |
| MPaste-qt-6.11.2-source.zip | 91901542 | 5a98d73e89221d37f4d4856e3db78f49bd0b4327d3c3539048884e4c39ba2b67 |
| MPaste-0.8.9-source-binding.json | 7860 | 8591c546ba28b9367953f2c7c01fb4f319cf9b056c50643bb84f80c01eb0fd9e |
| source-files.json | 142638 | 4c59176b3ec692bc0a56db89228d7a1bf183558b235c9c270d65fd0260a53765 |
| qt-source-files.json | 3765 | c0641d209a908544b2c11d1147a6e6442f997f8f79848b5759a5f82a749a02cf |
| release-delivery.json | 6583 | d3743bffeef920629db2f3aede1c754c06a9ce2965e0217c35ab48e5d6b7f691 |

## 修正记录与边界

首轮冻结准备器传入的根路径使用未规范化的正斜杠，既有路径门禁在启动打包前拒绝该输入。修正为本机完整路径后成功冻结，首轮源码及错误保存在 `freeze-inputs.r1.ps1` 与 `freeze-preparation-r1.json`。

首轮文件 verifier 对便携 ZIP 的目录加上了必须存在文件后代的过严条件，遇到真实空目录 `MPaste/qml/QtQml/XmlListModel/` 后 exit 1。只读诊断确认该目录为空，r2 副本恢复 `MPaste/` 目录范围校验并保留路径安全及全部文件摘要核对，最终通过。首轮源码、结果和日志均保留。冻结原脚本 SHA-256 为 `5aa50f63450291f981b044ed7870b5325a8f4e90fb767aed70b0f938cd604d9a`，r2 为 `60d6a5e90f395bf17581b055cd0f84022dd74db731e6894629f9d7bfbbb7e714`。

默认打包增加联网获取固定 Qt 源码的步骤，这是本片实施选择。调用方可显式传入已完成收集根，helper 会重新核对并从展开材料导出。ZIP 元数据可能使重新导出的摘要与原收集 ZIP 不同。

完整 YAML 解析与远程 runner 仍待验，当前环境的 YAML 解析器缺失已记录在 `workflow-validation.json`。实际 Actions run 由 P15p 跟踪，工作流登记三轮暂停依赖继续开放。版本仍为 0.8.9，PE 版本字段沿现有空值记录。构建 stdout 有 AutoMoc 与 WrapVulkanHeaders 提示，stderr 保留现有未处理枚举、弃用、未使用声明、OLE 析构及两条 dxcompiler/dxil 部署诊断，完整原日志供追溯。

许可材料整体保持 `partial`。资源出处、相同二进制重建、不同语义版本迁移、日常安装切换及原生桌面验收继续沿既有交接。`update_plan` 工具不可用，本片使用根目录五步 CSV 跟踪，收尾归档后删除。

## 独立审查与剩余接续

两组独立 Verifier 与干净上下文 Skeptic 均为规格 PASS、质量 PASS，确认新增缺陷、证据夸大及未关闭问题均为零。A 核验对应源码、kit/包内材料绑定及失败传播，B 核验 CI 交付契约、发布门禁和证据限定，Skeptic 独立核对当前差异与实际记录。六类 helper 拒绝有实测，完整 package 失败状态的传播由源码审查覆盖。结论保存在 `build/p15t/reviews.json`。

本次有限剩余范围复核确认普通入口 Qt 源码缺口已覆盖，当前未确认另一项可独立实施的现有源码缺口。整体样式、多屏/DPI、真实接收端与拖放、其他图片/客户端/系统环境、资源原始来源及实际 Actions 等接续条件见功能总表，复核记录在 `build/p15t/remaining-scope.json`。P02、EmEditor、P17c 及 P15p 的三轮暂停交接继续保留，父级未完成项按原状态记录。
