# P01e1 联合桌面验收设施修复（2026-11-30）

**后续当前状态：联合轮`e1e7837c`已完整通过，P01d/P01e收尾。** 详见[联合验收记录](p01de-joint-acceptance.md)；下文保留本片实施时的验收边界和旧轮`416e8897`失败记录。

后续联合桌面轮`416e8897`确认同轮reset已被接受，但receiver激活失败，原生前台仍属于父测试面板，十轮尚未开始。本报告的默认通过不代表该次桌面通过；后续定向再授权及独立reset回复校验见[P01e2](p01e2-foreground-restore.md)。

本片继续已批准的P01e测试设施，修复一个确定的协议阻断并补强等待切窗的证据。产品发布/粘贴实现没有修改。P01d/P01e完整桌面验收仍未完成，P02继续等待。

## 原因与修复

原`PasteFocusSmoke.cpp`在外层第1轮的恢复场景之后调用`restorePanel()`，又发送`prepare(round=1)`；receiver只接受`round=activeRound+1`，所以即便持续锁场景正确完成，`recovery-persistent-restore`也必然失败。

现在使用`reset-round`复位同轮编辑区。真实receiver与离屏回归共用测试专用`ReceiverRoundControl.h`：必须原父PID/nonce/run有效、握手完成、同当前非零round/pasteRequestId且没有持锁；复位两受控正文和输入事件，保留`activeRound`身份。原`prepare`继续只接受下一轮，重放、跳轮或未授权请求不得清正文。没有增加绕过鼠标握手的运行时许可。协议提升至v4，父端在等待开始前拒绝旧receiver。

等待切窗场景先等待当前请求的实际拒绝，再确认未完成和原生前台仍为测试面板。独立审查指出`Cancelled`请求会先终结、再零延迟投递完成通知，因此仅看`done=false`仍可能伪证明等待。修复使用测试专用`PublicationRecoveryEvidence.h`：先以`QCoreApplication::sendPostedEvents(context,QEvent::MetaCall)`只送达该完成context已排队的通知，再检查拒绝与未完成；不分发系统窗口或输入事件。`beforeSwitch`保存当时attempts、完成状态、实际前台与预期面板，前提失败直接结束本次运行。

build/verify增加可选`-BuildDirectory`，默认仍为`build`。两脚本规范化仓库内路径，拒绝仓库根/外部/空白/文件/reparse祖先；CMake、EXE、CTest、profile、报告和原清理范围跟随同一选定目录。本次使用`build/p01e-reset-build`，保留正在运行的原手工实例。

## RED与GREEN

| 阶段 | 证据与结果 |
|---|---|
| 同轮reset RED | `red-receiver-qt.txt`：2通过/1失败，reset未被接受；失败来自真实receiver共用编辑区路径。最初重定向控制台未输出QtTest文本，不把空日志当成定因证据。 |
| reset GREEN | `green-receiver-qt.txt`：17通过/0失败；有效三次同轮复位、严格下一轮、未握手/错误身份/持锁/零轮/旧轮拒绝及拒绝不清正文。 |
| 审查延期终结RED | `review-red-profile/artifacts/fixture-report.json`：唯一失败`p01d-recovery-evidence-rejects-already-terminal-cancel`。使用真实控制器和内存发布边界，构造拒绝期间前台变化及完成通知延后；不写系统剪贴板。 |
| 最终构建与默认验证 | **`p01-run-9523a56972af4f708af2b27bf9c1091a`**：3项CTest、119/119及107/107 fixture通过，原运行包20文件哈希不变。新增四个evidence检查全部通过。 |

执行命令：

```powershell
./tools/windows/build.ps1 -WithTests -Parallel 6 -BuildDirectory 'build/p01e-reset-build'
./tools/windows/verify.ps1 -BuildDirectory 'build/p01e-reset-build'
```

最终报告位于`build/p01e-reset-build/p01-verification/p01-run-9523a56972af4f708af2b27bf9c1091a/`，`systemClipboardRequested=false`、`manualDesktopAcceptance=not_run`。中间默认`e1f4e360`在审查修复前通过，仅保留作过程，不替代最终结果。构建保留既有未使用变量及可选Vulkan头提示；离屏QtTest提示字体目录缺失，未影响17项结果。

一次最终独立审查发现上述P2，主代理以真实控制器RED→GREEN修正后运行完整默认suite，没有启动第二次审查循环。Git差异与暂存检查通过后本地提交，所有CSV、构建、日志和RED/GREEN文件保留。

## 当前状态与下一步

2026-11-30最终验证时原手工PID46096仍指向`build/MPaste.exe`，二进制哈希与P01f/g启动凭据一致，未结束、改名或覆盖。`verify.ps1`的真实管理器守卫已单独调用并确认会拒绝当前MPaste；此预检只读取进程元数据，不触碰系统剪贴板。

本轮只收尾测试设施。真实短锁恢复、持续持锁耗尽、等待切窗取消、原十轮精确正文/decoy和末尾ForegroundChanged仍需一次当前版本联合运行，不能与旧报告或用户Enter反馈拼接成通过。用户准备好并从托盘退出手工实例后，在仓库根PowerShell7运行：

```powershell
./tools/windows/verify.ps1 -BuildDirectory 'build/p01e-reset-build' -SystemClipboard
```

等待`P01B_WAIT_START`后，在“MyPaste P01b synthetic paste target”中点击一次“开始验证”，然后保持桌面空闲直到报告结束。脚本不自动重跑，失败保留完整及部分证据；会用合成样本替换系统剪贴板，不读取或备份原内容。当前没有启动此命令，P01d/P01e保持未完成。

Qt文档通过Context7检索并交叉网页搜索，确认`sendPostedEvents`只派发指定接收者/事件类型的已投递事件，且必须在接收者线程调用；本机使用同一主线程context。Context7没有6.11.2专版覆盖，返回当前文档；网页搜索及[官方QCoreApplication页面](https://doc.qt.io/qt-6/qcoreapplication.html)HTTP200，本机真实延期终结RED→GREEN验证实际工具链行为，不推断所有Qt版本实现相同。证据与脚本在`build/p01e-reset-work/`，执行记录在`.superpowers/sdd/2026-11-30-p01e-receiver-reset/progress.md`。
