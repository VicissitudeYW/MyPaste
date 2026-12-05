# P17c 当前应用文本框上下文查找

2026-12-05。此切片实现 Windows 标准 Win32 Edit 文本框的主动读取、纯文本预览及确认后本地相关条目查找。初始功能契约通过，新增窄窗几何契约在三轮修复后仍有焦点可达性断言失败，当前暂停且未完成。业务源码保存在 `C:/Users/ADMIN/.codex/worktrees/p17c-handoff/MyPaste`，主工作区继续处理独立切片。

## 范围与实现选择

本片选用标准 Win32 Edit 作为当前应用上下文的有限支持范围，并提供独立默认关闭的授权。显示 Quick 面板前只保存目标窗口、聚焦控件及进程身份。用户主动读取后预览文本，再确认查找当前看板的相关条目。候选和结果沿用 P17b 的有界本地读取与稳定 ID 导航。

读取采用独立 worker 和固定 2050 个 UTF-16 单元的缓冲，至多处理 2048 个正文单元，再按 Unicode 标量边界限制为 2048 UTF-8 bytes。跨进程消息共用 1500 ms 逻辑接受截止时间，各阶段只获得剩余时间。系统调度可能使 worker 返回时间超过该值，取消通过代次立即使旧结果失效。

采集前后检查目标身份、类名、应用排除和可观测的密码状态。标准控件的前后检查无法原子锁住第三方控件状态，控件子类行为和快速密码状态竞态仍有边界。临时正文用于当次预览及本地请求，关闭、隐藏、切板、重新显示或配置与隐私变化时清理。

## 已有平台可行性证据

独立原型在隐藏合成跨进程窗口上真实运行一次，共 8 PASS、0 FAIL，编译及运行退出码均为 0。覆盖 Unicode 精确读取、超长截取、两类密码状态拒绝、未知控件拒绝、共用预算超时、读后控件销毁和活进程身份失配。两个 CREATE_NO_WINDOW 子进程创建的 10 个 HWND 均无 WS_VISIBLE，父子三个进程退出检查通过。证据位于 `build/p17c-probe-report.md` 和 `build/p17c-probe/`。

该原型使用注入的合成 HWND 及父进程创建所得句柄。180 ms 逻辑预算实测 188 ms，超时结果被丢弃。它没有证明真实前台焦点捕获、普通应用最小权限 OpenProcess、跨用户/UIPI、实际 HWND/PID 复用或密码状态竞态。

## 实际构建、功能验证与审查

冻结源码共 24 个文件，主代理核对 SHA-256 为 24/24 匹配。正常入口 `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build` 的 Debug 构建退出 0，日志为 `build/p17c-build.txt`。编译保留既有弃用及未使用函数警告。

离屏 writing suite 仅运行 `currentApplicationContextConsentAndCancellation` 和 `relatedItemsPrivacyMappingAndCancellation` 两个业务组，含初始化及收尾共 4 passed、0 failed、0 skipped，耗时 7021 ms。独立 profile 为 `build/p17c-contract-20261205-201029-521655`，结果和日志保存在其 `run-result.json`、`process-output.txt` 及 `artifacts/writing-contracts.txt`。

新组实际覆盖独立默认关闭、非法配置、旧重载保留授权、打开不读取、预览不推理、确认后临时 context mode 与空 itemId、8 候选及 512-byte 摘要、纯文本显示、结果导航、Unicode 标量截取、平台失败、来源排除及过期预算。晚到读取和推理均覆盖关闭、隐藏、切板、隐私、配置和重显六路失效。既有 related 组验证稳定 ID、变更/移除拒绝、敏感 MIME 和来源过滤等原有行为。

契约注入合成 capture/read/current 及推理响应，保留生产候选磁盘读取、来源与敏感检查、状态清理和严格结果解析。它跳过真实模型模板、tokenize 和启动。runner 显式指定 offscreen 平台插件路径及软件 Quick，使用 CREATE_NO_WINDOW，系统剪贴板关闭。测试 PID 69616 正常退出，随后进程清单无 MPaste。

39 条新增源文案与中文 TS 精确匹配。TS/QRC XML、资源路径和差异空白检查通过，`lrelease` 退出 0，日志为 `build/p17c-lrelease.txt`。静态检查详见 `build/p17c-static-checks.json`。

隐私/平台和生命周期/模型两组独立审查均为 Spec PASS、Quality PASS。UI 组发现 UI-01 P2，204 DIP 窄面板下新增 footer 与主面板动作行的固定宽度超过内容区。干净上下文 Skeptic 确认该回归，并区分旧搜索状态下已有的布局限制。

第一轮修复将两处动作行放入受宽度约束的横向滚动区，溢出时显示可交互滚动条，聚焦后揭示对应按钮，长标签可换行。正文保留独立纵向视口，结果导航聚焦时滚入视口。原 context 组增补 204×204 和 640×480 DIP 几何断言。该轮 Debug 构建退出 0，契约为 2 passed、1 failed、0 skipped，耗时 19286 ms。两处 contentWidth 出现绑定循环，随后 secondary overflow 断言失败，证据位于 `build/p17c-fix1-contract-20261205-203830-318653`。PID 63852 已退出。

第二轮将滚动控件隐式尺寸和布局宽度提示显式设为零，外层布局分配视口，内部 Row 按按钮显式宽高计算内容尺寸。几何断言保持原字节。24 文件摘要及完整差异已核对，Debug 构建退出 0。同一 context 组仍为 2 passed、1 failed、0 skipped，耗时 18981 ms。绑定循环日志消失，secondary overflow 仍为 false。证据位于 `build/p17c-fix2-contract-20261205-204657-536541`，PID 66992 已退出且无 MPaste 残留。

第三轮仅修改 context 契约和测试 README，在首次显示的排队定位回调完成后再设置测试尺寸，并将目标窗口尺寸纳入可见性断言。24 文件摘要和完整差异核对通过，Debug 构建退出 0。同组结果为 2 passed、1 failed、0 skipped，耗时 19166 ms，证据位于 `build/p17c-fix3-contract-20261205-210107-680041`。诊断记录确认 204×204 DIP 时主动作区与弹层动作区均实际溢出，640×480 DIP 时按钮均有完整几何。后续 `LocalWritingContracts.cpp:453` 的 `button->hasActiveFocus() && usableButton(button)` 失败，失败时弹层按钮已不可见。该输出尚不足以确认是生产焦点行为还是契约操作序列导致，不能标记 UI-01 已解决。PID 56168 已退出，进程清单无 MPaste。

按项目最多三轮修复的规则暂停该问题，后续需由新会话基于完整交接重新判断。修复快照、差异、报告、精确路径与摘要保存在各轮 `build/p17c-*`。业务源码逐文件复制到独立交接工作树并校验摘要后，主工作区仅恢复这 24 个已识别路径，保留其他改动。当前功能尚未提交为完成，也未更新日常安装。

## 保留的验收边界

浏览器、现代控件、UI Automation、屏幕截图和图像理解继续留在后续 P17 范围。当前功能契约使用合成目标和推理响应，不构成真实应用覆盖、原生快捷键与焦点、真实模型语义排序或 token 性能证据。EmEditor、系统剪贴板、日常配置和历史不参与本片验证。
