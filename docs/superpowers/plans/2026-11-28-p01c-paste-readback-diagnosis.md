# P01c 偶发正文读回失败诊断实施方案（已批准，诊断完成）

> **For agentic workers:** REQUIRED SUB-SKILL: Use executing-plans to implement this plan task-by-task after user approval. Only P01c is active; P01d requires its own evidence and plan.

**Goal:** 对 `8475487b` 第三轮正文不匹配建立可关联的发布、输入、消费和读回证据，定位失败阶段，避免凭成功轮或 SendInput 入队认定已修复。

**Architecture:** 沿用独立 receiver、私有 socket 和窗口内显式开始握手。诊断限定在测试设施，按 runId/round/requestId 关联两进程的元数据与合成正文摘要；先识别故障属于产品、平台交互还是测试时序，再在P01d制定最小修复。

**Tech Stack:** 当前 C++17、Qt 6.11.2、Win32、Qt Test、PowerShell 7；复用现有工具链和隔离 profile。

**Spec:** [当前失败证据与桌面契约](../../verification/p01b-windows-paste-focus.md)、[原P01b已批准范围](2026-11-28-p01b-windows-paste-focus.md)、`.agent/MEMORY.md` Active Tasks。

## 约束

- 优先级：P01c → P01d → P02；本次仅批准/实施P01c，不并行推进其他切片。
- P01b焦点契约已有 `7e462f92` 完整通过证据；历史 `8475487b` 正文异常仍是未定位问题，不删除、不改记通过。
- 不改产品粘贴会话、快捷键发送、历史格式、敏感过滤或真实配置；若证据要求改业务，转入P01d重新给方案。
- 保留原生前台、精确正文、逐轮decoy空和ForegroundChanged/取消后两正文空的全部断言；不追加无条件粘贴重试或延长超时掩盖失败。
- 只记录受控窗口/自建合成正文；剪贴板仅采集owner/sequence元数据，不读取或备份第三方原内容。系统验证仍需显式选项与用户点击。
- 全部CSV、profile、日志、截图和报告保留；同一卡点三轮无效则停止、记录尝试并交接。当前没有update_plan工具，以根CSV同步状态。

## 当前切片方案（12行）

1. 对照 `8475487b`、`8ccf373c`、`7e462f92`，固定失败阶段、已有证据与缺失字段，不从头重跑旧入口。
2. 在 `tests/windows/PasteFocusSmoke.cpp` 给每轮合成正文加入唯一轮次标记，仍与该轮预期全文精确比较。
3. 在 `tests/windows/paste_receiver.cpp` 的prepare/read及按键观测中关联run/round/request，识别旧轮回包和迟到输入线索。
4. 在 `tests/windows/PasteFocusDiagnostics.h` 增加剪贴板sequence、owner HWND/PID/TID等元数据，不读取系统剪贴板正文。
5. 在发布返回、请求开始、控制器结束、接收按键前后、正文变化和读回结束保存阶段时间及元数据，区分入队、到达与消费。
6. 在父/接收报告中保存expected/actual长度与SHA-256、原生前台/正文焦点及IPC状态，失败后仍可还原轮次。
7. 为旧轮响应、正文不匹配、IPC退出及未消费输入建立有意义的失败回归，要求这些情况均不能获得读回成功。
8. 诊断记录设置明确容量并记录落盘耗时，在阶段边界写盘，避免诊断自身的等待被误判为产品时序。
9. 实施前经Context7与官方网页核对相关Qt/Win32语义；查不到时记录限制，结合现有官方源码证据，不猜API拒绝原因。
10. 构建 `./tools/windows/build.ps1 -WithTests -Parallel 6`，运行默认 `./tools/windows/verify.ps1` 和新增针对性回归。
11. 仅在新增证据链就绪后，用当前握手入口做有界 `./tools/windows/verify.ps1 -SystemClipboard`；异常即保存现场、先分析再决定下一次实验。
12. 将归因和未定项写入验证文档/MEMORY，运行两项Git差异检查并本地提交；P01d只按本片证据立项，不以一次成功关闭异常。

## 审查重点与对应验证

| 风险 | 所属交付与必须验证的行为 |
| --- | --- |
| 上一轮迟到按键/回包被当前轮误用 | 轮次协议：旧round响应被拒；上一轮正文与当前唯一正文不匹配时必须失败 |
| SendInput完整入队但控件没有消费 | 阶段报告：控制器结束不能设置readback=true，正文不匹配保持失败 |
| 发布后剪贴板owner/sequence发生变化 | 元数据记录：保留各检查点身份/序号；变化仅是线索，不能凭变化归因外部程序 |
| receiver断开或退出抹掉已有证据 | 报告生命周期：保留已完成轮数/事件，单列IPC状态，不伪装成正文空或握手成功 |
| 诊断I/O改变被观测的时序 | 记录边界：容量有界，保存记录/落盘耗时；不在按键处理内增加阻塞写盘或修改事件分发 |

## 实施任务及接口边界

- [x] **轮次协议与负向回归**：修改 `PasteFocusSmoke.cpp`、`paste_receiver.cpp`、`receiver_handshake_tests.cpp`。prepare/read响应携带与请求一致的run/round/requestId；父端只采纳完全匹配的响应。先验证旧receiver/旧匹配规则不能通过新增针对性用例，再实施最小协议扩展。
- [x] **发布到消费的证据链**：修改 `PasteFocusDiagnostics.h` 与上述两端；扩展现有JSON，保留旧字段语义。发送端各阶段与receiver按键/正文事件输出一致的轮次身份，正文只保留合成值的长度/摘要；所有事件仍调用原父类处理。
- [x] **有界定位与交接**：同步 `tests/windows/README.md`、`tools/windows/README.md`、对应验证文档和MEMORY，按12行方案执行构建、默认与系统验证。若需要新增测试目标，才修改 `CMakeLists.txt` 并同步根readme。

实施记录：新增两个测试共享头，现有receiver测试目标链接Widgets以覆盖真实Qt控件处理，没有新增CTest目标。独立审查1P2报告问题已RED→GREEN修正；默认隔离全部通过，系统 `e5a56d40` 的发布失败链作为诊断成果保留，产品修复移P01d，详见 [验证记录](../../verification/p01c-paste-readback-diagnosis.md)。

## 完成与移交条件

诊断协议的负向回归、默认隔离回归和报告留存必须通过；真实异常复现时，需能给出具体失败阶段及对应证据，并移交P01d。若仍未复现，明确记录未定位及已排除/未排除的假设，不勾选根因问题、不开始P01d猜测性改码或P02界面工作。P01d的完成条件将在根因明确后制定，至少包含失败先行、最小修复及原桌面契约完整通过。
