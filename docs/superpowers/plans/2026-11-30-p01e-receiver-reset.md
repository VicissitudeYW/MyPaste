# P01e1 联合验收设施修复

继续已批准P01e的receiver/恢复场景验证工作。当前发现均在测试设施中，不修改产品粘贴实现；完整系统验收仍由用户准备桌面后启动。

1. 登记prepare(1)重放必然拒绝及等待切窗前提薄弱两项审计结果，保留当前手工实例和历史。
2. 以真实ControlledPasteEditor和QTextEdit建立离屏RED，复现同一轮恢复复位被拒绝且内容未清的失败。
3. 将现有prepare的校验与编辑区复位提取至测试专用小工具，receiver与回归共用，不增加运行时握手绕过许可。
4. 增加reset-round动作，仅接受有效父PID/nonce/run、已握手、同当前非零round/pasteRequestId且无持锁的请求。
5. reset清空两正文和本轮输入诊断但保留activeRound；原prepare仍只接受下一轮，旧轮/跳轮继续拒绝。
6. 父端恢复场景改用reset-round，保留原十轮编号、精确正文、decoy空与ForegroundChanged断言。
7. 等待切窗必须先观测至少一次明确发布拒绝、请求仍pending，再激活真实decoy；记录切窗前attempts和完成状态。
8. 离屏覆盖有效复位、重放prepare、错误身份/未握手/持锁/旧轮拒绝及空attempts或已完成不能证明等待的边界。
9. 为build/verify提供可选BuildDirectory，默认路径不变；本次使用build/p01e-reset-build，避免覆盖运行中的手工EXE。
10. 执行独立测试构建、3项CTest和默认verify；不访问系统剪贴板、不自动停止实例或重跑系统十轮。
11. 完成一次独立只读审查，运行diff/cached检查，同步测试README、P01e验证记录及MEMORY后本地提交。
12. CSV/RED/GREEN/新构建全部保留；P01e1仅收尾测试设施，P01d/P01e真实联合验收与P02门槛维持原状态。
