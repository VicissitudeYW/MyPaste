# P15m 最新 Release 与真实包安装切换

2026-12-07，在 `D:/Projects/Cpp/MyPaste` 生成当前源码的 Windows Quick Release、对应项目源码 ZIP 和绑定文件，并在全新临时目录完成真实包 A 安装、B 升级与回退 A。完整打包入口一次 exit0，最终安装验证 72 项通过、0 项失败，三个安装进程均 exit0。应用执行 0 次。

## 产物与来源

```powershell
./tools/windows/package.ps1 -Parallel 8 -BuildDirectory build/p15m-release-20261207
```

打包宿主 PID47948 使用 Hidden、CreateNoWindow，开始于 `02:12:35.767+08:00`，结束于 `02:16:00.466+08:00`，外层用时 204692 ms，已退出。原始命令、输出与完整核对结果保存在 `build/p15m/package-process.json`、`package-stdout.log`、`package-stderr.log` 和 `package-summary.json`。

实际构建从固定快照 `build/p15m-release-20261207/source/MPaste` 执行，配置为 Release、Quick ON、tests OFF。快照记录来源 HEAD `83c29e22de61957181314da904f58b92d3ee13bd`，`sourceDirty=true`，具体工作树差异保存在 `package-result.json`。本片使用已批准保留的工作树字节，其中 `qml.qrc` 的既有差异也已按摘要冻结。正式报告和收尾提交产生于快照固定之后。

| 核对对象 | 实际结果 |
| --- | --- |
| 便携目录和 ZIP | 各 298 个文件，ZIP 另有 134 个目录条目，文件集合、长度和 SHA-256 逐项相同 |
| 项目源码快照 | 664 个文件，逐项长度及摘要与 source-files.json 相同 |
| 项目源码 ZIP | 665 个文件，包含上述 664 个文件及一份根 source-files.json，逐项摘要相同 |
| 来源绑定 | HEAD、dirty、manifest、两份 ZIP、主程序、bridge、实际 CMakeCache、源目录及构建目录全部匹配 |
| 许可材料 | materials.tsv 实际 130 项，payload-sha256.tsv 实际 164 项，与报告及实际文件匹配 |
| 新增内容 | P04t 颜色编辑器及夹具、官方 SDK helper、入口和源码快照 helper，以及 P15l 四份原件均已核对当前源码、快照与源码 ZIP；四份原件同时核对便携包副本 |

| 文件 | SHA-256 |
| --- | --- |
| MPaste-0.8.9-win64.zip | `17abd29e017725b5a70f0d930ce7ba0daf8a3c13f037858d53dc871b379ad54e` |
| MPaste-0.8.9-source.zip | `eaa8160916c549393accc535c18156545348cf9e8fec830d1b88901e332673d4` |
| MPaste-0.8.9-source-binding.json | `e898d422889fbd5e4f0e1814a3a083cc431209d1923f11049f6f7122c0c21646` |
| 新包 MPaste.exe | `13890ec73113183226205b0fbd48da90b6453daa3ff6d82d0e93277e0b336484` |
| 新包 MPasteMcpBridge.exe | `98fc0bff63b98890dafa172e1887741f9ffdbdb4687f28e58ba414261a5e03fb` |

全部产物位于 `build/p15m-release-20261207/`。原始结果为 `package-result.json`，逐文件与绑定核对为 `build/p15m/package-summary.json`，该摘要最终 SHA-256 为 `dfa62a1fb168fa533ea361b0ffdca80b19f4689cbcbf794aa94b302626175627`。

## 真实包安装、升级与回退

安装使用现有 `tools/windows/install.ps1`。A 为 `build/p15a-release-20261205/package/MPaste` 的 164 文件真实包，B 为本轮 `build/p15m-release-20261207/package/MPaste` 的 298 文件真实包。两份归档名称均标注 0.8.9，EXE FileVersion 均为空，身份使用来源包、文件清单和二进制摘要核对。A 主程序摘要为 `3a2acaa1bc8571a449b384c7cb78db202eb8c7e2f6ad695f81bf63f882616198`。

最终命令通过 `build/p15m/run-install.ps1` 显式传入 B 及全新 `build/p15m/installed-2e1a2f10965a41ff8562157247132f0f/program` 和同级 `shortcuts`。外层 PID72900 使用 Hidden、CreateNoWindow，exit0，用时 42287 ms。

| 阶段 | 安装器 PID | 退出码与用时 | 核对结果 |
| --- | --- | --- | --- |
| 安装 A | 81208 | 0，13517 ms | A 的 164 文件、所有权标记、管理清单及实际入口一致 |
| 升级 B | 23272 | 0，24671 ms | B 的 298 文件一致，A 全量保留，B PreviousStateId 指向 A |
| 回退 A | 16796 | 0，827 ms | A current.json 和 MyPaste.lnk 恢复安装 A 时的精确原字节，两版载荷全量保持 |

三阶段均逐项检查普通文件集合、长度和 SHA-256，版本 marker 与 manager 的 InstallationId/VersionId/摘要/清单，以及真实快捷方式 TargetPath、Arguments、WorkingDirectory 和 IconLocation。快捷方式参数均为 `--ui=quick --show`，目标与当阶段 current/result 的真实 EXE 一致。三个阶段 stderr 均为 0 字节，事务文件均已正常结束。

最终证据目录为 `build/p15m/install-evidence-56dc8ed2f96742b6a429ed9d7bee3b92/`。其 `summary.json` 记录 72/0、三个阶段 passed；各子目录分别保留原始 result/current/manager、快捷方式原件与 COM 属性、完整文件清单及进程日志。`install-final-check.json` 逐项复核来源 A/B 文件、两份 package-result、B source-binding、安装器和 runner 摘要，差异 0 项。

## 首轮失败与修正

首轮外层 PID50076 exit1，安装器 PID62812 实际 exit0，随后 runner 为 16 项通过、1 项失败。比较器以 `Sort-Object RelativePath` 处理 OrderedDictionary，未取得键值排序，按位置比较时将 DLL 与 PageIndicator.qml 配对。源 DLL、已安装 DLL、marker 和 manager 的长度及 SHA-256 四处相同，按路径配对的 164 文件差异为 0。

另有 PowerShell 大小写不敏感变量问题，`foreach ($name ...)` 覆写了阶段参数 `$Name`，使断言标签显示为 `.mypaste-install.json`。runner 将三处排序改为显式键值表达式，并将循环变量改为 documentName，Parser 0 错误后在全新目录执行第二轮。首轮目录及原始失败全部保留，具体相邻项、DLL 四份摘要、排序复现和修前/修后 runner 摘要见 `build/p15m/install-evidence-0c0976bf841d473eaa345ce4074b741f/install-runner-diagnosis.json`。

修前 runner 源码未单独留存，逐行补丁范围依据作者说明及诊断记录。独立审查核对了当前 runner、两轮原始运行证据，以及首轮按路径配对后实际一致的载荷。

最终 runner SHA-256 为 `751f3192382b45a264c13a251999da14a82efa93cb693c2941e87dfa12b05bef`。产品安装器摘要始终为 `01c79085d0f6744d367f180f8d4978342ddb46dadb4c3c29988e44e92cc94984`。

## 诊断、保护与验收边界

打包 stdout 保留一条多行 AutoMoc 警告、两条 AutoMoc note、四条可选 Vulkan 头文件提示及两条翻译状态。stderr 保留 32 条编译警告，分为非虚析构 3、弃用 15、switch 1、未用设置变量 1、未用函数 9、未用变量 3，另有两条 dxcompiler/dxil 部署警告。日志及摘要记录了输出流、类别和原始行号，这些诊断的历史出现情况未在本片逐项比较。

五项保护路径的摘要在打包及安装后保持，见 `build/p15m/protected-before.json` 与 `protected-after.json`。打包宿主和两轮安装的六个登记进程均已退出。应用执行 0 次，桌面验收和应用级跨版本数据读回均为 `not_run`。本片的程序与快捷方式路径均位于上述临时 scenario。

应用实际启动后的升级保数据、正常退出后版本切换、正式包普通入口的 MCP 客户端联验、原生桌面、多屏/DPI、远程 Actions、完整依赖对应源码和资源出处仍有待验边界。现有 Release 普通隔离模式可复用测试 profile，但正常启动、授权和退出串联需要产品 GUI 路径。本片三阶段文件切换证据覆盖安装管理行为。许可材料状态保持 `partial`，声明的缺失列表为空按该材料清单的范围解释。

独立包 Verifier、安装 Verifier 与干净上下文 Skeptic 的审查记录分别保存在 `build/p15m/verifier-package.md`、`verifier-install.md` 和 `skeptic.md`。三份审查均为 Spec PASS、Quality PASS，确认新增产品缺陷及新增证据夸大均为 0 项。安装 Verifier 提出的 1 项证据限定提示已补入首轮说明，未关闭确认问题 0 项。检查按真实打包与安装证据进行，结果已登记于项目记忆。
