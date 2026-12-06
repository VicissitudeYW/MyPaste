# P06f 搜索跳转保持目标身份

2026-12-06，在 `D:/Projects/Cpp/MyPaste` 实施，基线为 `fec59a2`。

## 改动

来源看板、历史与相关条目定位入口继续接受宿主返回的行号。`Main.qml` 在排入延后回调前将该行转换为完整 `{boardId,itemId}`，执行时从最新安全快照重新定位。采集插入或行序改变后仍选择同一条目，目标消失则跳过。成功后复用 `setSelectionCurrent` 保存稳定 lead，使后续模型通知继续保持目标。

定位代次随新的定位、用户选择、切板、查询和筛选范围变化、面板隐藏推进。搜索框文字和组词状态变化立即使旧回调失效，改后又清空或隐藏后立即重显也不会恢复旧定位。回调同时遵循正常面板可见、输入同步及弹层门禁。

## 验证与审查

三轮 Quick Debug 构建均通过，入口为 `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，exit 0。构建保留已有 QDateTime 弃用与计数窄化警告。

全部执行均使用独立 GUID profile、Hidden/offscreen/software 和合成历史。结果分属三轮。

| 轮次 | 精确范围 | QtTest 结果 | 所属 PID |
| --- | --- | --- | --- |
| 1 | `quickLocatedResultKeepsIdentityAcrossDeferredChanges,quickJumpToHistoryRequiresMatchingContentAndKeepsFailedSearch` | 19 PASS / 2 FAIL / 0 SKIP，39124 ms | 43164，已退出 |
| 2 | 新组的 `menu-board` 与 `menu-history` 数据行 | 3 PASS / 1 FAIL / 0 SKIP，18845 ms | 40364，已退出 |
| 3 | 新组的 `menu-history` 数据行 | 3 PASS / 0 FAIL / 0 SKIP，147 ms | 8400，已退出 |

各轮计数包含初始化和清理，不能相加当作不同业务用例数。18 个新增数据行均有完整通过记录，首轮通过 16 个非菜单数据行及相邻契约，第二轮通过来源看板菜单，第三轮通过历史定位菜单。业务 QML 三轮保持一致，最终二进制仅执行了历史菜单行。

首轮鼠标点击辅助函数在处理事件与 polish 后报告动作几何变化，历史动作的可见矩形变为空。该轮没有触发 spy，无法据此判断定位回调已经执行。第二轮改为真实 Return 激活并记录一次 `triggered()`，来源看板菜单通过，历史菜单在激活前的正面积等待失败。第三轮让历史菜单通过有界真实 Down 导航滚入目标，再核对焦点、所属菜单、裁剪后正面积、导航零触发、Return 一次触发及自然关闭。日志记录 11 次 Down 到达历史动作，完整来源双键、current/lead、实际卡片正文和列表焦点全部通过。前两轮失败及具体 clipping 祖先尚未确认的边界保留在 `build/p06f/menu-failure-analysis.md` 和独立前提核对报告中。

首两轮证据分别归档于 `build/p06f/round1/`、`build/p06f/round2/`，第三轮结果、进程与保护检查保存在 `build/p06f/`。三个原始 QtTest 日志目录分别为 `contracts-f76990d1ba364382b826ec45f3224c35`、`contracts-183c74389cdb43c7aef37611b0921e3c` 和 `contracts-300496d2093e4a90afaaea5c701f8031`，均位于该证据目录内。

两组星驰独立规则审查及干净 Skeptic 复核均为规格 PASS、质量 PASS，确认缺陷 0 项。身份组另外核对相关条目只在 `onClosed` 完成清理后发出定位信号，正常关闭路径可通过弹窗门禁。报告位于 `build/p06f/verifier-identity.md`、`verifier-evidence.md` 和 `skeptic.md`。README 的第三轮结果已同步，并由 Skeptic 按单独收尾摘要核对。

## 执行边界

本片没有系统剪贴板发布、原生输入注入或真实目标应用接收。测试 IME 为合成预编辑事件。菜单最终使用 Return 激活，鼠标点击定位仍待验证。相关条目对话框复用本次修复函数，其关闭后派发顺序仅作静态核对。真实 Windows 桌面、多屏/DPI、物理快捷键和 EmEditor 焦点问题继续按既有任务保留。

每轮结束均关闭所属进程，五项保护路径摘要保持。最终二进制 SHA-256 为 `4AA261B50DF2D6361B93D6605E6BEDDFE7F5B9CC8DB5CDDF5403957775CBDB05`，构建前五份实施文件摘要保存在 `build/p06f/frozen-sources.json`。
