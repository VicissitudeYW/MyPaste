# P01e2 恢复场景前台再授权（2026-11-30）

**后续当前状态：2026-11-30 12:14联合轮`e1e7837c`完整通过。** 三次前台恢复和原十轮/末尾拒绝均获得同轮真实证据，P01d/P01e完成，详见[联合验收记录](p01de-joint-acceptance.md)。下文保留修复阶段记录，“未重跑”“待验收”只描述当时状态；旧`416e8897`失败未改写。

本片仅修测试设施。真实联合轮`416e8897c939437aaff349aa0b97c1e7`未通过，十轮正文`pasteRounds=0`尚未开始；不把该次前台恢复失败记作产品正文粘贴失败。P01d/P01e继续未完成，P02未开始。

## 原始证据与原因

原报告保留于`build/p01e-reset-build/p01-verification/p01-run-416e8897c939437aaff349aa0b97c1e7/`：

- `summary.json`：握手、系统合成采集、原生发布拒绝通过，唯一失败检查`recovery-persistent-restore`。
- `system-clipboard.txt`：持续占用下有界尝试失败、零会话发送及双正文空通过，显式释放原生锁后才恢复窗口。
- `system-clipboard/paste-focus-diagnostics.json`的`receiver-reset-round`：`commandAccepted=true`、`activationAccepted=false`；实际前台HWND15076682/PID68924仍是父测试面板，receiver target为HWND17697426/PID19692，`clipboardLockHeld=false`。

`restorePanel()`原先从父面板直接请求receiver复位/激活，没有先重新定向授权receiver。reset接受只证明同轮命令有效，不能证明原生激活成功。独立只读审查对照末尾decoy的已有定向授权路径，确认这是测试恢复编排的缺口，无须改产品发布恢复或放宽正文断言。

## 实现边界

新增测试专用`tests/windows/ReceiverForegroundRestore.h`，由系统smoke与默认离屏回归共用恢复顺序：

1. 每次恢复核对存活QProcess、target/decoy的HWND/PID/TID。
2. 实际前台为父panel时，先`AllowSetForegroundWindow(receiver PID)`，只向已核验的具体进程授权。
3. 已是受控receiver target或decoy前台时，不要求背景parent做不必要的反向授权。
4. 外部前台、身份失效、零PID或全局授权哨兵立即停止。
5. 发送原有同轮`reset-round`；保留v4握手、nonce/run/round和无锁限制。
6. 独立核对reset回复的连接、动作、精确相关身份、非零当前轮、握手、锁释放和双编辑区确实为空。
7. 父端继续等待receiver target成为实际原生前台并复核PID/TID。
8. receiver再授权parent，父panel激活后仍须实际原生前台匹配。

`publicationRecovery-<scenario>-restore`记录来源、授权必要性/尝试/结果、reset与parent授权响应、首个失败阶段及最终原生快照。原生恢复失败设`prerequisite_failed`和具体`prerequisite`，外层脚本仍记整体失败并汇总`systemPrerequisite`；reset回复拒绝单列`receiver-command`。不将授权返回值或Qt内部焦点当成原生前台成功。

没有新增人工握手绕过入口、系统设置修改或自动重跑。产品控制器、真实历史、生产配置及根运行包不在本片修改范围。

## RED、审查及最终默认验证

全部过程在`build/p01e2-foreground-work/`保留：

| 检查 | 当前证据 |
|---|---|
| 原恢复顺序RED | `red-restore-qt.txt`：2通过/6失败，核心为reset接受但未授权时receiver仍未前台。最初控制台重定向为空，不把空文件当作测试证据，改用QtTest原生日志。 |
| 来源与短路扩展RED | `red-branches-qt.txt`：3通过/9失败；保留旧恢复行为，验证缺授权、外部前台、无效PID及各阶段调用顺序。 |
| 独立审查P1 | 新增的reset响应一度误用只接受`read`的正文校验器，会恒定拒绝合法reset。已先抽到共用校验路径保留旧行为，`review-red-reset-reply.txt`记录2通过/1失败，再改为严格独立`resetVerified`；原`readbackVerified`契约未变。 |
| receiver最终GREEN | `final-receiver-qt.txt`：28通过/0失败。包含父panel重复再授权、target/decoy两个receiver起点、全部失败阶段短路、reset回复正向/错身份/缺字段/脏正文/未握手/有锁/断开拒绝，以及既有握手/协议/诊断回归。 |
| 最终完整构建 | `final-build.txt`：成功。保留既有可选Vulkan头提示、AutoMoc警告；Qt离屏字体目录提示不影响上述结果。 |
| 默认完整suite | `p01-run-e04737485a8b4a6987ba705514955dc8`：3项CTest全部通过，fixture两次119/119与107/107通过，20个原运行文件SHA-256未变。 |

实际执行：

```powershell
./tools/windows/build.ps1 -WithTests -BuildDirectory 'build/p01e-reset-build'
./tools/windows/verify.ps1 -BuildDirectory 'build/p01e-reset-build'
```

最终报告为`build/p01e-reset-build/p01-verification/p01-run-e04737485a8b4a6987ba705514955dc8/summary.json`，明确`systemClipboardRequested=false`、`manualDesktopAcceptance=not_run`。默认回归以受控原生边界检查真实共用编排与本地Qt编辑区，不调用真实前台授权，不替代Windows联合桌面结果。`git diff --check`及提交前暂存差异检查执行后收尾。

`update_plan`调用返回`unsupported call`，本片使用根CSV逐项跟踪。按既有用户约定保留CSV、构建、profile、失败和成功证据，待全部需求完成后统一列清理清单，不在切片末删除。

独立审查仅发现上述新增reset校验P1；定点复核确认现已闭环，正常v4回复保留旧prepare的active identity仍能正确通过，没有放宽read契约或新增握手绕过。其余本片差异未发现确定性P0–P2。二进制及原失败报告的当前哈希快照保存在`final-artifact-hashes.json`；它用于标识产物，不代替真实桌面验收。

## 官方依据与检索限制

Context7解析到`/websites/learn_microsoft_en-us_windows_win32_api`并查询[AllowSetForegroundWindow](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-allowsetforegroundwindow)：调用者须已有前台设置资格，指定进程的资格会受后续用户输入或向其他进程的再授权影响。因此恢复需要依据实际受控前台选择授权方向，且之后仍要独立验证原生前台。

同日直接读取微软官方页面HTTP200，与Context7契约一致；页面元数据`ms.date=2025-10-06`、`updated_at=2025-10-07`。网页搜索已执行但返回无关内容，未作为有效交叉证据；限制如实保留，官方页面与搜索HTML分别在`allowsetforegroundwindow.html`、`official-web-search.html`。不依据`SetForegroundWindow`的诊断性LastError来判定成功或解释拒绝原因。

## 待完成的真实联合验收

本轮没有启动新的系统剪贴板测试，也没有终止其他应用。后续桌面准备好并退出冲突剪贴板管理器后，只运行一次：

```powershell
./tools/windows/verify.ps1 -BuildDirectory 'build/p01e-reset-build' -SystemClipboard
```

看到`P01B_WAIT_START`后，在“MyPaste P01b synthetic paste target”点击一次“开始验证”，随后保持桌面空闲。该命令会用合成样本替换系统剪贴板；不读取/备份原内容，不自动结束日常实例。

需要同一次当前构建完整通过：握手、合成采集、单次真实持锁拒绝、持续占用耗尽、等待切窗取消、短锁释放恢复、三次恢复前台、原十轮精确正文及逐轮decoy空、末尾真实ForegroundChanged与取消后双正文空。失败保留部分结果且不自动补跑；不能拼接旧报告或手工Enter反馈来勾选P01d/P01e。
