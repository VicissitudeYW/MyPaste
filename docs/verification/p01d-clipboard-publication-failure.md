# P01d Windows 剪贴板发布失败返回与阻止发送

**当前更新（2026-11-30）：联合轮`e1e7837c`全部通过，P01d/P01e按既定范围完成。** 本次同轮包含原生持锁拒绝、三恢复场景、十轮精确正文和末尾切窗拒绝，详见[联合验收记录](p01de-joint-acceptance.md)。以下保留实施阶段及历次失败的原始结论，不改写旧报告。

后续调查已核实 Windows 独占打开机制，以及 Qt 6.11.2 MinGW 将未锁定状态误判为锁定、进而跳过忙重试的兼容缺陷；源码、实际DLL和本机WTS证据见[占用与Qt状态调查](p01d-windows-clipboard-contention.md)。此结论补充以下原始记录，不将失败改记为通过。

2026-11-28，基线 `1fd405d`，用户已批准[本片方案](../superpowers/plans/2026-11-28-p01d-clipboard-publication-failure.md)。只修复发布失败被误报成功并继续发送的机制，P02未开始。全部过程文件、CSV、profile、原失败报告保留。

## 问题与改动

[P01c系统轮e5a56d40](p01c-paste-readback-diagnosis.md)第2轮的Qt日志明确报 `OleSetClipboard 0x800401d0`，旧 `setClipboard` 仍返回true、记录wrote，随后控制器Sent、接收区消费非预期正文。原生拒绝打开的瞬时原因未定位；不能反推旧 `8475487b` 同因。

Windows默认发布仍使用 `QClipboard::setMimeData`，随后要求本次MIME的 `QPointer` 仍存活、`ownsClipboard()` 为true，且 `mimeData()` 仍为同一对象。Qt接管后可能删除MIME，失败路径不解引用已转交的对象；不是用owner PID或sequence替代发布结果。失败清 `lastPastedFingerprint` 和self-paste guard，立即恢复monitor并返回false；成功才保存指纹。粘贴UI原有bool门禁可阻止后续hideAndPaste/发送；独立审查发现双击列表仍在信号返回后无条件更新时间/历史重排，本片将移动放入应用控制器发布成功分支。双击发出条目快照并提前复制名称，避免成功时模型重载使引用失效。仅复制的入口不发送按键。

窄 `PublicationBackend` 使默认fixture能够通过真实控制器/导出服务测试发布拒绝；三个既有monitor方法允许替换生命周期观察。正常构造函数仍受RuntimeProfile许可约束。Linux发布、原始MIME导出、历史格式和敏感过滤逻辑不变，无自动重发或超时放宽。发布成功后到实际输入前的所有权变化仍不具备全局原子保证。

## 针对性与默认验证

默认fixture不访问系统剪贴板：内存Publisher接管MIME，拒绝时立即删除它，monitor double只观察断开/重连/guard；真实控制器的 `clipboard-write-blocked` 检查仍保留。11项新增检查覆盖成功、HTML与自定义原始MIME、成功指纹/guard、拒绝返回/清状态/立即重连/无会话、拒绝后再次成功、纯文本、延迟重连及禁用不发布。

- RED `3658d37697ff422f8a89884d311e4042`：发布边界仍忽略失败结果时，`refused-returned-false`、`refused-state-cleared`、`refused-monitor-restored` 三项失败。
- GREEN `4a117975eaac4603acc21b32704369e0`：最小修复后全部通过。
- 原生锁设施构建/默认 `5b3b4838cc0041e38d148b46bc0090d8` 通过。
- MIME拒绝即删除及脚本最终门禁更新后，Debug构建和默认 `764851fd809846fbadcf190bc67f15bd` 通过：三项CTest、首次82/重启70项fixture、20个根运行文件SHA-256不变。
- 审查P2修复后最终 `eccb6219ba294c11b25a294465a1f3f3`：Debug构建、三项CTest、86/74项fixture、20个根运行文件哈希通过；新增真实双击失败路由覆盖无pasteRequested、顺序与选中文件完整字节不变。系统验证脚本亦重新运行默认检查，通过后才进入桌面阶段。

命令为 `./tools/windows/build.ps1 -WithTests -Parallel 6`、`./tools/windows/verify.ps1`。完整日志在 `build/p01d-work/` 和 `build/p01-verification/p01-run-<id>/`；已有AutoMoc警告不视为业务验证失败。新增握手前禁止持锁用例只报告当前通过，不声称它独立经历RED。

## 原生锁拒绝与桌面验收

保留窗口内显式点击握手、十轮唯一正文精确相等、逐轮decoy空、原生前台以及真实 `ForegroundChanged` 取消后双正文空的全部断言。第1轮发送前先清受控正文并确认target前台，由同一receiver GUI线程 `OpenClipboard(target HWND)` 持锁，最长3000ms租约，不读、不清空、不改变原内容；命令要求同父PID/nonce/run/round和已完成握手，退出或租约到期关闭锁。

真实Qt发布必须返回false、fingerprint为空、无会话开始/完成、双正文精确为空，并显式释放锁。脚本汇总和最终成功门禁均要求 `publicationRefusalVerified=true`。如果十轮中的自然发布失败，整体验证仍失败，不能用后面的预期拒绝或重试替代。

首次系统 `17fc51adb91645c2832dd0e11c2a2efc`：用户点击握手通过，前两轮正文精确相等，第3轮自然遇到 `0x800401d0`。日志20:08:16.555明确清guard、恢复monitor、发布失败返回false，随后 `round-3-export FAIL`，未进入第3轮pasteToTarget、未报wrote或Sent；整体失败保留。受控锁原先位于十轮之后，因此未执行，不能记为通过。后将受控拒绝移到已完成第1轮prepare、首次发送之前，其余十轮/取消断言不变；不是对失败自动重试。

第3轮 `publish-before` 与 `publish-returned` 的 `openWindow` 采样均为HWND591582/PID9148，sequence731不变，owner为parent PID62568。紧接着只读进程/服务映射显示PID9148为svchost、17:03已启动，当前承载 `cbdhsvc_84a2f`（剪贴板用户服务）；证据在 `build/p01d-work/natural-refusal-round3.json` 与 `open-window-service-current.json`。这是本轮占用线索，采样没有证明锁连续覆盖失败瞬间，不能反推P01c或旧8475487b同因；未停止服务或改变OS设置。

补充系统 `eac93ca1771c434b889cfde9e177e7ce`：用户再次明确准备好并点击开始，真实锁拒绝检查全部通过，报告 `publicationRefusal={verified:true,returned:false,sessionStarts:0,bothEmpty:true,lockHeldDuringRead:true,lockReleased:true}`。锁持有者的原生HWND已核对为受控target，拒绝不是内存模拟，且关闭锁后才继续正常发布。

同一轮随后第1轮精确正文通过，第2轮20:19:58.876再次出现自然 `0x800401d0`，新控制器false/清guard/恢复monitor且没有该轮wrote、pasteToTarget或Sent，整体1/10失败（61检查中60通过、`round-2-export`失败）。发布前后同一tick的openWindow仍为PID9148/HWND591582，sequence754不变、owner为parent PID65432；摘要在 `build/p01d-work/supplemental-refusal-round2.json`。parent诊断0丢弃/0写失败；两个测试进程已退出。未执行末尾ForegroundChanged，因此不能将P01b历史成功或本片受控拒绝与本轮拼成整体验收通过。

**当前结论：发布失败保护已得到确定性与真实原生拒绝证据，完整当前版本桌面验收未通过，P01d保持未勾选、P02暂停。** 不继续盲跑十轮或自动重发；下一步应先围绕当前系统占用线索和失败反馈制定有界调查/方案，不直接停Windows服务，也不猜测历史异常原因。

独立只读审查发现1个P2双击失败仍改历史；真实UI路由回归在 `e8918302287943c6a2d2dc12c59f5214` 中RED（无请求通过，顺序/文件不变失败），修复后 `eccb6219` GREEN及完整默认回归通过。1个P3延迟重连检查可能被首次成功的定时器满足，按执行技能仅登记、暂不扩大本片；拒绝时立即重连断言仍有效。发布后所有权/既有会话竞态、旧异常与Linux实际运行维持本片范围外，不据未审判项宣称通过。

沿用现有专用codex分支/隔离构建，不另建worktree；测试复用现有fixture和receiver，代价是窄发布接口和三个可替换monitor生命周期方法。受控拒绝前移的唯一目的，是让自然发布失败不能遮蔽本片的原生拒绝检查，原完整验收要求不变。无 `update_plan` 工具，以CSV和 `build/p01d-work/progress.md` 同步跟踪；按用户要求所有过程文件保留。

## 官方依据与限制

2026-11-30后续联合轮`416e8897`再次通过原生持锁拒绝、零发送、双正文空及释放锁；持续占用的有界耗尽也通过。随后测试设施恢复前台失败，正文十轮0/10尚未开始，不能把它算作产品正文失败；P01d/P01e仍未完成，后续修正见[P01e2](p01e2-foreground-restore.md)。

[Qt QClipboard](https://doc.qt.io/qt-6/qclipboard.html#setMimeData) 的setMimeData返回void并接管对象，`ownsClipboard`报告当前Qt对象是否拥有剪贴板。Context7解析前两次fetch失败、第三次成功，`/websites/doc_qt_io_qt-6` 查询确认上述公开契约。

Qt6.11.2官方Windows源码 `QWindowsClipboard::setMimeData` 在OLE失败后释放IDataObject，`ownsClipboard` 使用 `m_data && OleIsCurrentClipboard(m_data)==S_OK`；拥有时 `mimeData()` 返回此IDataObject的MIME。源码副本位于 `build/p01b-work/failure-investigation/qwindowsclipboard-6.11.2.cpp`。

[Microsoft OpenClipboard](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-openclipboard) 和 [CloseClipboard](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-closeclipboard) 官方页面已读取并保存；真实占用只用于受控拒绝，不模拟内容变化。官方限定Bing搜索实际执行，但返回无关写作结果且含challenge标记，未作为时效性交叉证据。网页副本在 `build/p01d-work/`，此限制保留。
