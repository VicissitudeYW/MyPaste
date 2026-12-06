# P15p GitHub Actions 工作流登记阻塞

2026-12-07 已把固定提交 `03ff112455f2b6cc2405812707961c039ec7b724` 推送到 `VicissitudeYW/MyPaste` 的 `codex/p01-windows-isolation` 分支。P15p 仍未完成，实际 Actions run 尚未创建，Windows 和 Ubuntu job 及 CI 下载产物均待验证。现有本地 Windows 交付沿 P15o 报告使用。

## 固定输入与推送

默认分支 `master` 的 HEAD 为 `2c85b1ad2d2c4403705fbfbe7abfe0c0724c4c0a`。该提交已含 `.github/workflows/release.yml`，文件 blob 为 `e0b761b8a047346048f31778dc619489d1a36a7b`、7790 字节，声明 `workflow_dispatch`。开发提交的同路径 blob 为 `811f74c051b6b9a8a41c90174f07ba78dc96c8b2`、7097 字节。

非强制分支推送 exit 0，用时 11509 ms，起止为 2026-12-07 04:17:10.406275 至 04:17:21.915763 +08:00。04:29:46 至 04:29:53 的最后一组 API 观测再次读回目标分支，HEAD 与固定提交一致。原始推送结果、stdout 与 stderr 保存在 `build/p15p/push-result.json`、`push-stdout.log` 和 `push-stderr.log`。

推送前独立审查覆盖 178 个提交、1944 个 outgoing blob 和 509 个变更路径，未确认明显凭据、私人运行数据或异常大产物。最大 blob 为 810691 字节。唯一 URL userinfo 候选是保留示例域名的合成测试输入，已关闭。当前工作流的手动触发、发布条件、三个项目交付文件路径、脚本调用、Cache 复制与资源引用已静态核对。完整范围见 `build/p15p/outgoing-workflow-audit.md`。

## 三种有限恢复尝试

| 时间，均为 +08:00 | 动作 | HTTP | 实际结果 | 原始证据 |
| --- | --- | --- | --- | --- |
| 04:18:10 | POST 工作流 dispatch，ref 为目标开发分支 | 404 | accepted 为 false，结果明确失败 | `build/p15p/dispatch-attempt-1.json` |
| 04:25:09 | PUT `actions/workflows/release.yml/enable` | 404 | 单工作流启用失败 | `build/p15p/enable-attempt-1.json` |
| 04:29:49 | PUT `actions/permissions`，仅传 enabled=true | 204 | 仓库开关请求被接受，工作流登记仍为空 | `build/p15p/repository-enable-attempt-1.json` |

各动作仅执行一次，均禁用交互与自动重试。既有 GCM 凭据仅驻内存，带凭据的请求限定到目标仓库 API 根并拒绝重定向。最后一次请求前后，仓库权限均为 enabled=true、allowed_actions=all、sha_pinning_required=false。

最后读回的工作流列表为 HTTP 200、total_count=0，按 `release.yml` 查询为 HTTP 404，目标分支运行列表为 HTTP 200、total_count=0。当前没有 run ID、job 结果或 CI artifact 可供核对。仓库是 SeptemberHX/MPaste 的公开 fork，未归档、未禁用，已认证身份的 admin/maintain/push/triage/pull 权限均为 true，OAuth scopes 为 gist、repo、workflow。

## 源码检查与原因限定

两个固定工作流均位于合法目录，类型为 100644 普通文件，内容可往返 UTF-8，无 BOM、NUL 或 Tab。人工检查顶层层级、job 与 step、needs 引用、事件和发布条件，未确认阻止登记的源码缺陷。本次环境没有 actionlint、PyYAML 或 js-yaml，未取得专用 YAML 校验器或 GitHub 服务端编译的通过记录。

普通开发分支 push 不匹配两份工作流的 push.tags 条件，因此该次推送本身不会创建 run。当前开发提交的发布 job 同时要求 push 事件与 tag，手动运行进入构建流程时会跳过发布 job。上述触发条件无法解释默认分支已有手动工作流文件但工作流列表仍为空的具体原因。

隐藏浏览器读取仓库 Actions 页面时未登录，页面显示 No workflows found 与 0 workflow runs，随后已关闭该页。当前缺少 owner 已登录页面的提示证据，fork 首次启用门禁仍为待核原因。

官方说明 fork 默认不会运行工作流，可在 fork 的 Actions 标签页启用。仓库权限 API 定义 enabled 开关，未承诺重复写入已启用值可以登记工作流。工作流 enable API 支持文件名，但同样未承诺解决列表为空的情况。Context7 与官方网页已交叉核对。[官方事件说明](https://docs.github.com/en/actions/reference/workflows-and-actions/events-that-trigger-workflows) · [仓库权限 API](https://docs.github.com/en/rest/actions/permissions#set-github-actions-permissions-for-a-repository) · [工作流 API](https://docs.github.com/en/rest/actions/workflows#enable-a-workflow)

公开讨论存在重复 PUT 有效的个人报告，也存在 enabled=true 与 owner 首次启用提示并存、重复 PUT 无效但网页恢复成功的报告。后者含已有工作流和 dispatch 422，与本仓库的列表为空及 404 表现不同，这些案例仅支持检查已登录 owner 页面。[讨论 104281](https://github.com/orgs/community/discussions/104281) · [讨论 211109](https://github.com/orgs/community/discussions/211109) · [讨论 214201](https://github.com/orgs/community/discussions/214201)

## 接续与保护

三种有限恢复动作后工作流登记仍未恢复，按切片三轮上限保留阻塞并停止当前会话的进一步恢复试探。接续需要先检查 owner 已登录的仓库 Actions 页面是否存在首次启用提示，再根据明确页面或 API 状态处理。登记恢复后，重新固定分支 HEAD，单次派发并跟踪真实 run，核对 head_sha、Windows/Ubuntu job 及下载产物，随后完成独立审查。[仓库 Actions 页面](https://github.com/VicissitudeYW/MyPaste/actions)

根 CSV 的第二步仍为 IN_PROGRESS，后续跟踪、产物核对与切片收尾保持 TODO。应用启动、安装与测试执行次数均为 0。既有 P15o 三包、绑定与主索引及五保护共 16 个冻结文件的末次核对结果保存在 `build/p15p/checkpoint-verification.json`。P02 与 P17c 既有三轮暂停和物理快捷键、EmEditor 复测限制继续有效。

本次提交记录未完成切片的阻塞交接。推送前审查和工作流人工核对的通过范围已在各自段落列明，真实 Actions 联验仍待完成。

## 独立审查

两名独立 Verifier 与一名干净上下文 Skeptic 均为规格 PASS、质量 PASS，确认缺陷与未关闭问题均为 0。B 独立重算 16 个冻结文件，16 通过、0 差异。三方结论适用于本次阻塞交接，归档见 `build/p15p/checkpoint-review.md`。
