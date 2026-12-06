# P15k 项目源码快照交付

2026-12-06，Windows 打包入口完成固定项目源码捕获、从快照构建 Release、源码伴随 ZIP 和二进制绑定 JSON。支持当前 dirty 工作树，便携输出保留在原有外层目录。Qt 6.11.2、MinGW 13.1.0、CMake 3.31.6，Quick 开启、测试关闭、Windows 部署开启。依赖完整源码、资源出处及完整许可范围继续为 `partial`。

## 固定输入与产物

实际执行命令如下。

```powershell
./tools/windows/package.ps1 -Parallel 2 -BuildDirectory 'build/p15k-release-20261206-2350'
```

完整入口一次通过，退出码 0。Hidden runner PID 11936 于 23:49:37.283 开始，23:56:16.128 退出，共 398842 ms。日志和退出记录位于 `build/p15k/package.stdout.log`、`package.stderr.log` 与 `command-result.json`。应用执行 0 次，收尾观察 MPaste 和 bridge 进程均为零，见 `process-observation.json`。

| 产物 | 位置 | 核验结果 |
| --- | --- | --- |
| 便携 ZIP | `build/p15k-release-20261206-2350/MPaste-0.8.9-win64.zip` | 27410725 字节，294 个文件与展开目录逐项一致 |
| 源码 ZIP | `build/p15k-release-20261206-2350/MPaste-0.8.9-source.zip` | 8169121 字节，651 个源文件及根清单，共 652 项 |
| 绑定 JSON | `build/p15k-release-20261206-2350/MPaste-0.8.9-source-binding.json` | 源码清单、两个 ZIP、app、bridge 与实际构建配置摘要一致 |
| 固定快照 | `build/p15k-release-20261206-2350/source/MPaste` | 649 个 tracked 文件和两个未跟踪 Windows 脚本 |
| 实际构建目录 | `build/p15k-release-20261206-2350/source/MPaste/build` | Release、Quick ON、Tests OFF、Deploy ON |
| 外层配置证据 | `build/p15k-release-20261206-2350/CMakeCache.txt` | 与实际构建目录中的 Cache 原始字节一致 |

清单记录 source HEAD `aad836d4f807d6b211b6d962ff5a1ca034e808d5` 和 `dirty=true`，捕获起止时间为 UTC 15:49:37.860–15:49:53.544。Git 提供路径和来源，内容按捕获时工作树实际字节保存。每个文件复制与摘要来自同一只读共享句柄，随后构建使用固定快照。收尾报告和 MEMORY 状态在捕获之后更新，源码 ZIP 对应这次实际编译输入。

源码选择覆盖现有 CMake glob、Quick/MCP/TS 与 QRC/RC 显式资源。任务 CSV、IDE 用户配置及构建缓存被排除，命中 ignore 的显式资源仍按引用纳入。跟踪删除保留在 omittedTracked。所选链接、gitlink、路径逃逸和大小写重名会被拒绝。构建后按清单核对完整源文件集合和摘要，再生成 ZIP 并逐项重开读回。

绑定摘要如下。

```text
portable ZIP  054402139a149b411c836da2b5b21af11ea909902b18af47c6cfad1c142fe8e0
source ZIP    72c5659dba34afe34045a567a15fb011991d6850013ec27d190ce8b64dda475d
source files  40ba2f68dd2083346694ac6340a6438e9290094e68ac8418b77f19455e2db096
binding JSON  fc6140c978dcfebfd9889c164f833816d1c8ca4a84cd740ad4d2a8a4f226430c
MPaste.exe    95ddd6b9a47537951a05742658bb74efeefffe88ef587e42d973120e234833bf
MCP bridge    e52772efea30e0e2f67fb4778ec7e256ba4ce411c776eb35f30c0f07a8725a16
CMakeCache    e7f29f0420e941deb68949229be1935355865f8a2a9da606ff8190760afbec7c
```

## 定向验证

三个 PowerShell 脚本 Parser 均为 0 errors。合成入口最终 11 PASS、0 FAIL、0 SKIP，共 120 个断言，耗时约 8.46 秒。覆盖 dirty 实际字节、未跟踪构建输入、忽略资源、排除项、staged/unstaged 删除、源树后续变化、ZIP 内容与摘要、快照篡改、实际 Junction、资源逃逸及 gitlink。证据位于 `build/p15k/checks-56535f7ffbf8464a83c786974ad536c4/summary.json`、`run.log` 和 `git.log`。

前两次真实执行失败保留。第一次 `checks-3a36dc41f776421d82b76745211a16cc` 在夹具准备时将两个 Git 可执行路径误合并，测试脚本已选择首项。第二次 `checks-24dbc3ad72c746848168612f18f2850b` 发现 helper 的异步复制任务返回值污染 Git 文本输出，已抑制该返回值。最终第三次执行通过全部分组，helper 当前 SHA-256 与通过记录一致，为 `0f4d76e68c9cb23703013519745dcc12cde2c479e3d3c48154a003ceb2bd15f2`。

主流程复用既有 ZIP 核验逻辑并扩展源码与绑定检查，真实执行 `build/p15k/verify-artifacts.py` 退出码 0。651 个源文件和归档项的集合、大小及摘要一致，源清单原始字节与 ZIP 内副本一致。便携载荷 294 个文件、126 行许可材料、164 行载荷索引及材料缺项 `[]` 均核对，外层/实际 Cache 原始字节相同，五条保护路径摘要保持。完整结果见 `build/p15k/artifact-verification.json`。

Windows CI 增加三项产物的存在与 SHA-256 检查，并明确上传便携 ZIP、源码 ZIP 和绑定 JSON。本地已从工作流抽取实际结果验证代码，对上述真实产物执行通过，见 `check-workflow.ps1`、`ci-local.log` 与 `workflow-check.json`。系统 python 指向 Store 别名，内置 Python 未包含 PyYAML，因此使用内置 Python 标准库核对归档，并检查抽取的 PowerShell 代码和明确上传路径。完整 YAML 解析和远程 Actions 继续待验。Context7 查询 v4 文档后，直接读取官方 v4 README 返回 HTTP 200，核对多路径与 if-no-files-found 语义，记录见 `official-doc-result.json`。当前工具目录缺少独立 Web Search 入口。

## 诊断、审查与边界

stderr 保留 32 条编译警告及两条 windeployqt 缺少 dxcompiler.dll/dxil.dll 的部署警告。stdout 另有一条 AutoMoc 警告和四条缺少 WrapVulkanHeaders 的配置提示。诊断完整记录见 `build/p15k/warnings.json`，对应运行特性继续待验。

源码组独立 Verifier 规格和质量均 PASS，确认缺陷 0 项。独立核对合成 ZIP、实际 651 源文件及现有 265 项构建/资源输入并集，缺失 0 项。首次误传外层 source 目录导致集合拒绝，更正实际快照根后通过，已作为核验路径错误关闭，见 `build/p15k/verifier-source.md`。交付组及独立干净 Skeptic 均已完成规格与质量 PASS，确认新增及未关闭缺陷 0 项，确认交付证据夸大 0 项。两组另行逐项读回 294 个便携文件、651 个源文件与 652 项源码 ZIP、绑定与实际/外层 Cache，五条保护摘要保持，报告见 `build/p15k/verifier-delivery.md` 与 `build/p15k/skeptic.md`。审查收尾于 2026-12-07。

本片交付本地项目源码及其二进制对应证据。日常安装切换、实际 Actions、Qt/MinGW 等依赖的完整对应源码、资源出处和完整许可范围继续开放，材料状态保持 partial。原生桌面、多屏/DPI、真实目标应用和可选第三方客户端验收按既有切片保留。
