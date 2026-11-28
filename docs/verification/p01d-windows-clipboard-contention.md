# P01d 后续调查：Windows 占用与 Qt MinGW 会话状态

2026-11-28，基线 `a1c74af`。用户要求调查是否属于系统剪贴板限制；本轮只读已有合成报告、官方文档、系统身份/状态元数据及 Qt 插件，不改业务代码，不重跑桌面粘贴，不读剪贴板正文，不停止服务或改设置。过程文件在 `build/p01d-work/occupancy-investigation/` 全部保留。

## 结论

Windows 剪贴板具有独占打开机制，其他窗口占用时发布可以失败。当前故障还有一个已核实的 **Qt 6.11.2 MinGW 兼容性缺陷**：把未锁定会话识别为锁定，导致剪贴板忙时跳过 Qt 原有内部重试。不能将问题概括成系统禁止剪贴板工具工作；本轮证据也不指向容量或每秒调用次数限制。

两轮自然失败前后都采到 Windows 剪贴板用户服务对应窗口持有剪贴板，是目前最强占用线索；没有连续捕获每次 OLE 调用，不能断言所有历史失败均同因。P01d 原修复的失败返回与阻止发送有效，完整当前版本十轮验收仍未通过。

## Windows 机制与现场

[OpenClipboard](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-openclipboard) 明确说明：另一个窗口已经打开剪贴板时，本次打开失败。[OleSetClipboard](https://learn.microsoft.com/en-us/windows/win32/api/ole2/nf-ole2-olesetclipboard) 将 `CLIPBRD_E_CANT_OPEN` 定义为内部 OpenClipboard 失败。当前 `0x800401d0` 正是这个阶段，样本预期仅76字符，发生在发送之前。

| 报告 | 失败轮 | 发布前后openWindow | 其他证据 |
| --- | --- | --- | --- |
| `17fc51adb91645c2832dd0e11c2a2efc` | 3 | PID9148 / HWND591582 | sequence731不变，返回false，整体2/10 |
| `eac93ca1771c434b889cfde9e177e7ce` | 2 | 同PID/窗口 | sequence754不变，前后tick11787500相同，整体1/10 |

进程PID9148于17:03:43启动，早于两次失败；当前只读映射显示其承载 `cbdhsvc_84a2f`。微软[每用户服务说明](https://learn.microsoft.com/en-us/windows/application-management/per-user-services-in-windows) 将 `cbdhsvc` 用途列为剪贴板历史、跨设备同步等场景。本机注册表 `EnableClipboardHistory=1`，云剪贴板相关缺失值不解释为开或关。此信息支持占用解释，但没有证明历史功能的具体内部操作，也没有证明跨进程采样间锁连续持有。

本轮另外100次、间隔约20ms的 `GetOpenClipboardWindow` 被动采样均为0；它说明当前样本中未看到窗口占用，不能排除瞬时占用或以NULL窗口打开的情况。没有调用 OpenClipboard 去抢占，也没有读取原内容。完整时间线、服务/进程起始信息和当前设置均保存为JSON/CSV。

## Qt MinGW 缺陷：已由源码、DLL 与本机状态交叉核实

Qt [v6.11.2 qwindowscontext.cpp](https://github.com/qt/qtbase/blob/v6.11.2/src/plugins/platforms/windows/qwindowscontext.cpp#L639) 的 `isSessionLocked()`：MSVC分支比较 `WTS_SESSIONSTATE_LOCK`，MinGW分支手工读取缓冲区偏移16的SessionFlags，写成 `level == 1 && sessionFlags == 1`。

微软 [WTSINFOEX_LEVEL1_W](https://learn.microsoft.com/en-us/windows/win32/api/wtsapi32/ns-wtsapi32-wtsinfoex_level1_w) 明确定义 `WTS_SESSIONSTATE_LOCK=0`、`WTS_SESSIONSTATE_UNLOCK=1`；文档提及的反转是Windows 7/Server 2008 R2缺陷，不适用于本机当前build26300.10075。不能据Qt返回值将当前桌面称作锁屏。

20:28的本机WTS只读探针返回：active console/session=1，Level=1，SessionFlags=1，连接状态Active(0)，输入桌面可读。微软语义是未锁定，而Qt该MinGW表达式为true。探针只保留这些数值，不保存WTS结构中的账号等字段。

同时检查实际工具链插件 `Qt/6.11.2/mingw_64/plugins/platforms/qwindows.dll`（FileVersion6.11.2.0，SHA-256 `dadb869692d77613d7575570f7886bee39f60326508ee9a1a181b920a65cd55b`）：

- PE导入表定位 WTSQuerySessionInformationW，静态指令在首选映像VA `0x350985d40` 的函数中查询infoClass25，检查Level1及 `[data+0x10]==1`，返回两者AND，确实包含错误判断。
- `0x3509fdc93` 的调用点位于 `HRESULT==0x800401d0` 分支；该判断返回非零就转失败处理，跳过后续100ms等待和重试循环。与 [qwindowsclipboard.cpp v6.11.2](https://github.com/qt/qtbase/blob/v6.11.2/src/plugins/platforms/windows/qwindowsclipboard.cpp#L291) 一致。
- 原DLL有ASLR且无符号，上述是文件的首选映像地址，函数名称由导入/指令流与官方源码对应推导；没有注入、修改DLL或执行私有函数。REA成功确认文件身份，但无可用深度分析provider，已关闭会话；使用现有MinGW objdump离线保存导入表、反汇编及两个小段摘录，未安装新工具。

因此可以确认工具链包含该兼容缺陷，它会将正常未锁定状态下的瞬时忙放大为直接失败。`eac93ca1` 的发布前后同tick与该机制吻合；旧运行没有记录WTS值或每次内部调用次数，不能把静态分支当作旧运行已经被逐调用追踪的证据。`17fc51ad` 的469ms总体阶段时间包含其他开销，也不能单独据此计算Qt尝试次数。

## 对后续工作的影响

1. 保留P01d的失败即false、清状态、恢复monitor、无发送和无历史重排；这解决了误贴内容的风险。
2. 新兼容/恢复切片应评估修正的Qt构建或程序侧有界异步占用处理。不能假定升级任意Qt版本就会修复；候选工具链须重新核实源码和二进制。
3. 涉及重试须重新确认目标/取消/请求身份，等待应有界，耗尽仍失败且不发送；原十轮精确正文与ForegroundChanged断言保持，不以重跑测试代替产品处理。
4. 本轮只登记缺陷和下一步，不改第三方SDK、切换工具链、关闭剪贴板历史或追加自动重试。P01d仍未勾选，P02未开始；旧8475487b根因保持未知。

## 检索与验证边界

Context7本轮三次解析均 `fetch failed`，未取得成功文档结果；按规则改用官方Qt/Microsoft页面并保存副本。Google搜索返回enable-JavaScript页面，Bing RSS返回无关Minecraft结果，均不能作为上游已修复或最新版本的证据。

本轮验证为官方定义、源码/DLL静态交叉核对、WTS元数据与被动窗口采样。业务源码未改，无需重建；文档引用、Git差异与暂存差异检查后独立提交。没有宣称新的系统十轮通过。
