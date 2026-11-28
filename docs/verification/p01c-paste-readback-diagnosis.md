# P01c 正文读回诊断

状态：诊断设施和有界复现已完成，复现轮定位为发布失败后仍继续发送；产品修复留P01d。历史 `8475487b` 不能据本轮反推具体原因。

## 既有证据与范围

`8475487b` 人工握手成功，前两轮正文成功，第三轮控制器 `Sent`、原生前台仍目标、decoy空，但精确正文失败。当时缺少按键、正文摘要及clipboard owner/sequence，无法从事后还原具体失败阶段。`8ccf373c` 正文10/10但旧decoy前提失败；`7e462f92` 完整焦点契约通过。后次成功不解释历史失败，完整历史见 [P01b验证](p01b-windows-paste-focus.md)。

本片仅扩展测试设施及验证脚本：不改产品发布/粘贴会话、不增加输入重试、不延长现有等待、不放宽精确正文/decoy空/原生前台/ForegroundChanged和取消断言。P01d须依据后续证据单独制定方案，P02仍阻断。

## 证据链

- 每轮唯一正文；协议v3的run/round/requestId/pasteRequestId/action及prepare身份严格关联。正文相同也不能让错轮回包通过，缺失正文不能变成空正文成功。
- parent保存发布前后、请求开始、控制器结束、read请求/响应及最终判定。精确全文仅用于受控IPC比较；落盘保留合成正文长度/SHA-256，不读取第三方剪贴板正文。
- receiver保存按键处理前后、`insertFromMimeData`消费前后和`textChanged`；保留父类处理。身份指到当前prepare，不能断言某个原生迟到输入究竟由哪次SendInput产生；唯一正文和时间边界提供排查线索。
- clipboard元数据保存序号前后/owner/open-window的HWND/PID/TID；这些分别采样，`stableDuringSnapshot`仅表示采样间序号相等，不是原子快照。
- parent512/receiver256/editor128事件上限，显式容量和丢弃计数。parent和receiver独立阶段落盘，receiver事件返回后的零定时器及退出时补存；按键处理内不写盘。`ioThroughPreviousSave`记录此前已完成写盘成本；parent最终报告另含最近一次成本。进程突然终止仍可能丢掉最后内存事件。
- IPC退出/超时单列状态并保留已完成和失败轮；receiver诊断复制到系统报告目录，原profile/CSV/日志全部保留。

## 官方语义核对（2026-11-28）

- [Qt QTextEdit](https://doc.qt.io/qt-6/qtextedit.html#insertFromMimeData)：paste操作插入数据时调用该虚方法；只在前后观察，再调用原处理，不主动额外读取source。
- [QElapsedTimer](https://doc.qt.io/qt-6/qelapsedtimer.html)：Qt6.6起使用steady_clock，本片用其衡量单次写盘耗时；本机跨进程观测排序用Win32 tick，UTC辅助阅读。
- [GetClipboardSequenceNumber](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getclipboardsequencenumber)：内容改变或清空会影响序号，延迟渲染可推迟变化；0还可能表示无访问权限。
- [GetClipboardOwner](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getclipboardowner)：owner为空不等于正文必定不可用；身份变化不能单独证明第三方抢占。
- [GetOpenClipboardWindow](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getopenclipboardwindow)：以NULL窗口调用OpenClipboard时，该查询也返回NULL，不能据NULL排除打开状态。

Context7首次Qt/Win32解析fetch failed；用官方Qt URL重试解析后成功，`/websites/doc_qt_io_qt-6`查询确认消费钩子语义。Win32无成功Context7结果，按官方网页继续。Bing官方限定搜索实际执行但结果不相关，未作为官方时效性交叉证据；没有声称检索成功。网页/文本副本、失败和通过日志均在`build/p01c-work/`。

## 验证结果

- 旧receiver新增契约RED：5 passed / 2 failed，缺轮次身份及错误父PID读请求未拒绝；实现后扩展用例12/0。
- 故意移除身份/连接校验时2项回归失败；移除精确正文比较、观察和容量限制时3项回归失败；全部还原后构建和默认验证通过，过程日志保留。这些是检测能力验证，不冒充历史正文异常的确定性复现。
- 独立只读审查发现1个P2：缺失decoy正文时报告会记为空。抽出原计算后 `missingDecoyIsNotObservedEmpty` RED（2/1），改为明确字符串字段后修复；最终现有receiver目标13/0，三项CTest全部通过。无其他P0–P2。
- Debug构建通过；默认 `4b63188bc5b148c9be463d039596aae4` 和审查修正后 `e4ebcd5882c045c7bc128b3b254fb7b6` 均三项CTest、首次71/重启59项fixture及20个原运行文件哈希通过。已有AutoMoc警告保留；单独offscreen运行曾有字体目录警告，默认原生运行无该警告。

## 当前复现：e5a56d40（19:42）

用户明确准备好并在receiver点击一次开始。系统报告 `build/p01-verification/p01-run-e5a56d40a4bc48c49e481130ca76f474/` 整体失败，`failedSystemChecks=[round-2-target-readback]`、握手通过、已完成1/10；末尾decoy取消用例未执行，不能把本轮称为完整焦点验收。系统fixture共59项检查中58通过、1失败，失败保留。

| 证据 | 第1轮 | 第2轮 |
| --- | --- | --- |
| 控制器完成 | Sent | Sent |
| 预期正文 | 76字符，SHA-256 `b8b31411ab90f024bc8056e23f07d14fd8da8dd5dded74f1eb0b53b6b294bfd8` | 76字符，`1fa2a02b595a4fd750d44247efa65f6eb3906fbdf3a888c57066054385e0cbac` |
| 实际正文 | 76字符，摘要精确相等 | 81字符，`20f314f699df6fd9948db6cb92acf31304d2fd188f9d1c0cb60bc39f7118b38c` |
| receiver事件 | 完整Ctrl/V、MIME消费与正文变化 | 同样到达并消费；MIME前正文0，消费后81 |
| decoy | 已确认空 | 已确认空 |
| IPC轮次 | 匹配 | 匹配，最终read request/reply=75；active prepare request=6 |

关键日志：`system-clipboard.txt:115` 在19:42:32.515明确出现 `OleSetClipboard: Failed to set mime data ... COM error 0x800401d0`（`CLIPBRD_E_CANT_OPEN`）；下一行产品却记录 `setClipboard wrote system clipboard`，随后 `round-2-export PASS`、控制器 `Sent`。源码 `ClipboardPasteController::setClipboard` 对Qt void调用之后无条件返回true，与此一致。

第2轮元数据序号674保持不变，owner始终parent PID45384；receiver PID55008的真实foreground=target=12390594，正文Qt焦点及原生GUI focus均在受控目标。按键和MIME消费在tick9541250开始，正文到81字符在9541375；不存在仅用Qt focus代替原生前台的推断。已缩小到**发布失败被误判成功，随后仍发送并消费了非预期内容**，不是“按键从未到达”或“接收区没有消费”的本轮故障。

原生拒绝打开的具体原因仍未知：没有捕获瞬时持有者，不归因锁屏、输入法或第三方争用；元数据不能证明没有争用。实际81字符只保存长度/摘要，不能断言它一定是旧轮正文。该机制足以立项P01d修复失败返回与停止发送，但不证明旧 `8475487b` 是同一根因。

parent保存169事件、0丢弃/0写失败，最大已完成写盘27,903µs；receiver独立报告此前79次保存、最大3,389µs、0丢弃/0写失败。记录成本可见，不将这些成本直接解释成OLE拒绝原因。两端独立报告及失败轮均保存并复制；调查摘要/时间线见 `build/p01c-work/reproduced-failure.json` 和 `failed-round-timeline.csv`。无测试进程残留，未继续系统重跑。

本次系统轮在修正上述P2报告字段前执行；P2只影响缺失decoy字段的显示，本次两端都有真实空正文摘要，因此不影响该证据。修正后的默认回归已通过，未声称修正后二进制完成十轮系统验收。

## 移交P01d

Qt6.11.2官方Windows源码的 `setMimeData` 在OLE失败后 `releaseIData()` 并返回，`ownsClipboard()` 通过 `m_data && OleIsCurrentClipboard(m_data)==S_OK` 判定；可采用公开 `QClipboard::ownsClipboard()` 校验本进程发布结果，不能凭void返回、owner PID或sequence认定成功。具体产品改动须按[P01d方案](../superpowers/plans/2026-11-28-p01d-clipboard-publication-failure.md)批准后实施。

官方QClipboard页面已直接核对；追加Context7查询失败、官方限定搜索不相关，限制如实保留。独立审查未判定的原生输入来源、旧异常根因、产品修复及Linux行为均维持未验证/本片范围外；没有将其默认为通过。

后续用户已批准并实施P01d：Windows发布失败现在返回false并停止发送，真实受控锁拒绝已通过；当前版本完整十轮仍因自然发布拒绝未通过。详见[P01d验证与最新交接](p01d-clipboard-publication-failure.md)，本页原失败证据保留。
