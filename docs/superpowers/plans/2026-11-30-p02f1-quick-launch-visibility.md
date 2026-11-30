# P02f1 Quick 日常启动可见性恢复

**状态：** 已实现并验证（2026-12-01）；方案获用户批准。

1. 本片只修 Quick 启动激活生命周期；工具栏中心位置、完整导航文字和底部提示作为 P02f2 单独跟进。
2. 在 `QuickPanelHost` 提取可单测的应用激活状态策略，绑定每次 `showPanel()` 周期。
3. 为“首次激活仍未成功”建立确定性 RED 契约，要求 `--show` 面板继续可见。
4. 为“曾经激活后失焦”建立 RED 契约，保留失焦后的自动隐藏体验。
5. 仅在当前显示周期确认面板/应用曾激活后，才把非活动状态解释为离开面板。
6. 再次唤起或激活时取消旧的延迟隐藏请求，避免过期回调关闭新面板。
7. 让 `--show`、单实例显示消息、热键与托盘显示共用相同周期状态。
8. 保留 Escape、显式隐藏与粘贴完成后的现有关闭行为。
9. 先运行新增契约确认旧实现 RED，再实现最小状态变更并确认 GREEN。
10. 重跑 Quick 应用契约、4 项 CTest、Windows `verify.ps1` 与 `git diff --check`。
11. 重建并更新日常 Release 包，逐项核对安装 EXE 与打包 EXE 的 SHA-256。
12. 原生启动后确认 Quick 窗口持续可见；不更改快捷键、剪贴板种子或日常数据。

## 完成证据

Quick 策略两项契约先于实现通过 RED 阶段的链接失败复现缺失行为；实现后Quick应用契约50/0，Widgets14/0，两配置各4/4 CTest及Windows隔离 `verify.ps1` 通过。Release安装版PID27756使用`2026-12-01-p02f2-c4113043e395`，SHA与构建包一致；窗口句柄`0xFE0EF4`、`IsWindowVisible=true`、响应正常。测试过程中焦点转到其他应用后窗口仍可见；完整包与截图证据见[验证记录](../../verification/p02f2-toolbar-centered-labels.md)。

**证据：** `quick/QuickPanelHost.cpp` 在 `applicationStateChanged` 收到 `Qt::ApplicationInactive` 后固定延迟 100ms 调用 `hidePanel()`；处理逻辑没有检查当前显示周期内是否曾成功激活。当前 PID 31268 使用已安装 P02f 包，但主窗口句柄为 0；桌面应用清单未返回 MyPaste 窗口。
