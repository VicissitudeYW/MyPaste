# P01d/P01e Windows 联合验收（2026-11-30）

**当前结论：本次同一构建、同一次运行的全部联合契约通过，P01d/P01e可按既定切片范围收尾。** 用户于北京时间2026-11-30执行系统验证，开始12:13:51、完成12:14:35；没有补跑、放宽断言或拼接旧报告。P02尚未开始。

## 运行与产物

- 执行：`./tools/windows/verify.ps1 -BuildDirectory 'build/p01e-reset-build' -SystemClipboard`。
- 完整报告：`build/p01e-reset-build/p01-verification/p01-run-e1e7837c490b4134b93b45daa4d0e255/`。
- `summary.json`为`status=passed`、`passed=true`、`systemClipboardRequested=true`、`failedSystemChecks=[]`、`systemPrerequisite=null`。
- 代码提交为`a2c6298`。本次只读复核确认当前MPaste.exe和receiver_handshake_tests.exe的SHA-256与P01e2最终产物快照完全一致；受控失败轮`416e8897`的原summary哈希也保持一致。
- 本次验收期间原运行包20个文件SHA-256未变，所有历史失败、profile、过程CSV及新报告保留。

## 当前同轮证据

| 项目 | 本次结果 |
|---|---|
| 人工点击握手及原生前台核验 | 通过；`startHandshakeVerified=true`。 |
| 系统剪贴板合成采集及落盘 | 通过；`systemCaptureVerified=true`。 |
| 真实原生持锁单次发布拒绝 | 返回false、零会话、双正文空、锁期间读回与释放锁均通过；`publicationRefusalVerified=true`。 |
| 持续占用耗尽 | 四次未确认发布，结果Failed，零发送，释放锁成功。 |
| 发布等待期间切窗取消 | 第一次实际拒绝后请求仍待完成、父panel仍是前台；切到实际decoy后Cancelled，零发送，释放锁成功。 |
| 短锁恢复 | 第1/2次未确认发布，第3次成功；恰好一次发送并精确读回，释放锁成功。 |
| 三次恢复前台 | 全部通过。persistent来源为panel，具体receiver授权已尝试且接受；focus-cancel/short来源为receiver，按设计无需背景parent再授权。 |
| 原十轮正文 | 10/10精确读回通过；逐轮run/round请求、回复及active round匹配，长度/摘要均一致，逐轮decoy长度0。前9轮76字符，第10轮77字符。 |
| 末尾真实切窗拒绝 | 同线程同步激活成功，实际与预期decoy均为HWND13571602，真实ForegroundChanged拒绝通过，随后两正文空。 |

系统fixture共124项检查全通过；同次默认两次fixture为119/119、107/107，三项CTest为`runtime_profile`、`windows_receiver_handshake`、`windows_paste_focus`，全部通过。

父端诊断`diagnosticIo`容量512、`dropped=0`、`writeFailures=0`；已逐项复核场景、恢复、十轮摘要和末尾前台证据，而非仅依据终端PASS文本或控制器Sent。

独立只读核验也确认同次124项系统检查及十轮身份/摘要/decoy全部通过，系统报告内88处诊断统计快照与receiver独立落盘均为零丢弃/零写失败，receiver退出码0；未发现阻断P01d/P01e收尾的剩余项。主代理没有据此重复执行桌面测试。

## 完成边界

- P01d已同时具有发布失败保护的默认回归及当前真实持锁拒绝证据；P01e已同时具有有界失败、等待取消、短锁恢复和正常十轮的同次真实联合证据，均可勾选完成。
- `manualDesktopAcceptance=not_run`指单独的interactive手工验收表没有执行；它不否定本次`systemClipboardRequested=true`的系统联合验收。该字段继续保持原值，没有为了收尾改写报告。
- 本次覆盖受控Windows接收窗口及合成文本；不扩展为任意编辑器/管理员窗口、所有MIME格式、全部交互入口或长期稳定性验收。此前用户Enter粘贴图片/文本的手工观察仍单列。
- 旧`416e8897`仍是十轮开始前的测试设施前台恢复失败；旧自然发布失败与更早未定因正文异常各自保留，不以本次通过反推旧失败同因或改写旧结果。
- 本轮只读取用户已生成的报告、核对产物并更新验收记录，没有重复启动应用或系统剪贴板测试。文档收尾只执行差异及引用检查，不重新构建。

下一切片为P02的C++应用接口与QML适配；仍须先提交10–15行当前切片方案并获得批准，再修改业务代码。本片收尾不自动开始QML迁移。
