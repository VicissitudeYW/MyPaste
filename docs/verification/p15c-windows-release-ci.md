# P15c Windows Release CI

2026-12-05 将 Windows Release 工作流接入现有 Quick 工具链和便携包入口。工作流准备步骤调用 `bootstrap.ps1 -WithQuick`，打包步骤调用 `package.ps1`，两步使用 `RUNNER_TEMP/mypaste-toolchains`。工具链版本和归档校验继续由 bootstrap 的固定配置管理。

本轮构建目录为 `build/p15c-ci-windows-<run_id>-<run_attempt>`，由 package 创建。打包结果按原生 JSON 类型核对 `passed=true`、`status=completed`、`configuration=Release`、`quickEnabled=true` 和 `testsEnabled=false`，随后检查报告 ZIP 存在。构建缓存必须包含以下四项。

```text
MPASTE_ENABLE_QUICK_UI:BOOL=ON
MPASTE_BUILD_TESTS:BOOL=OFF
MPASTE_ENABLE_WINDOWS_DEPLOY:BOOL=ON
CMAKE_BUILD_TYPE:STRING=Release
```

Windows artifact 沿用 `MPaste-<version>-win64` 名称，只上传本轮目录下的精确版本 ZIP。诊断 JSON 输出到日志。release 作业继续下载 artifacts 并发布 `dist/*`，因此诊断材料没有单独加入 artifact 集合。

发布作业条件要求 `github.event_name == 'push' && github.ref_type == 'tag'`。本地条件核对结果如下。

| 事件 | ref 类型 | 发布作业条件 |
| --- | --- | --- |
| push | branch | false |
| push | tag | true |
| workflow_dispatch | branch | false |
| workflow_dispatch | tag | false |

## 本地验证

使用仓库忽略目录 `build/p15c-validation-deps` 中的 PyYAML 6.0.3 解析 YAML，并与实施前结构比较。28 项检查通过，覆盖触发器、权限、Windows 参数和目录、结果字段与缓存断言、ZIP 资产及发布条件。版本作业和 Ubuntu 作业结构比较一致，release 作业的结构差异限于条件。

Python 验证入口为 `build/p15c-validate.py`，实际运行的输出为 `passed=true, checks=28`，结果保存在 `build/p15c-static-validation.json`。首次检查器假定逐字段直接访问，实施使用完整的预期字段映射和类型比较。核对源码后修正了检查器，业务代码没有因此修改。

从解析后的 YAML 提取两段 Windows run 脚本，调用 `System.Management.Automation.Language.Parser.ParseFile`，两段均为 0 错误。结果保存在 `build/p15c-powershell-validation.json`。`git diff --check` 通过。本地没有 actionlint，本轮使用 YAML 结构、PowerShell Parser 和定向差异审查。

官方材料已通过 Context7 的 `/websites/github_en_actions` 及 GitHub 官方 contexts 文档核对事件、ref 和作业条件。当前工作流语义核对采用这些已有材料。

## 审查与运行边界

星驰 CI 入口和资产两组 Verifier 及独立干净上下文 Skeptic 均给出规格 PASS、质量 PASS，确认缺陷 0。审查记录分别为 `build/p15c-entry-review.md`、`build/p15c-assets-review.md` 和 `build/p15c-skeptic.md`。

本轮没有运行远程 Actions、下载工具链、重新构建应用、创建 tag 或发布 Release。远程 runner 的下载、编译、打包、artifact 上传和条件执行仍待实际 Actions 确认。P15a 已有本地 Release 包验证，P15c 的静态结果只确认工作流配置及其与现有脚本的衔接。真实桌面验收继续保留。
