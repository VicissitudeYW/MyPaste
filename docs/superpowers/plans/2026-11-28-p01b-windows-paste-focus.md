# P01b Windows 粘贴焦点可靠性方案（2026-11-28 已批准）

1. 仅修复 P01 留下的 Windows 焦点/输入不稳定；区分受控目标没有取得原生前台的测试前提失败，以及产品恢复目标/粘贴读回失败。
2. 沿 `MPasteWidget::hideAndPaste`、`ClipboardPasteController::pasteToTarget`、`PlatformRelated` 核对调用链；当前恢复后固定等 100ms，平台发送又读取全局 previousWindow，需统一目标。
3. 实施前通过 Context7 和微软官方网页交叉核对 `SetForegroundWindow`、`GetForegroundWindow`、`SendInput` 与窗口/输入权限边界，明确文档未覆盖之处。
4. 在请求开始固定目标 HWND、进程/线程身份及请求序号；整个恢复/发送过程使用该目标，不在目标失效时回退到任意当前前台窗口。
5. 在 `utils/WindowsPasteSession.{h,cpp}` 封装 Windows 目标校验、有限次异步恢复和发送结果；`PlatformRelated` 提供窄接入，Linux/X11/Wayland 保留现有路径。
6. 目标销毁、身份改变、目标不适用或恢复超时均取消；紧邻 `SendInput` 前再次核对原生前台，校验不通过时不发送按键。
7. `ClipboardPasteController` 管请求生命周期和完成/失败结果，所有结束路径恢复 `isPasting`；重复请求或取消使旧定时器失效，避免重复粘贴。
8. 核对 Alt 尚未释放及五种粘贴快捷键模式；保持用户选定模式和终端识别，避免无条件改写物理修饰键状态；不改变 MIME 导出、历史格式和敏感过滤。
9. 先在 `tests/windows/paste_focus_tests.cpp` 建立失败回归，覆盖目标失效、恢复失败、前台切换、发送失败、请求覆盖及状态收尾；验证拒绝分支没有调用发送接口。
10. 扩展 `FixtureSmoke` 的显式系统模式，以独立受控接收进程验证面板隐藏、目标恢复和正文读回，并设置另一个受控窗口检查目标变化时不会误粘贴；全程只用合成内容。
11. 执行独立 Debug 构建、默认无剪贴板回归及显式 `verify.ps1 -SystemClipboard` 的至少 10 轮完整粘贴读回；无原生前台等前提不满足时明确记录未验收，不以单次成功代替稳定性。
12. 不自动关闭日常程序，不操作真实历史/配置；同步所属 README、验证记录和 MEMORY，保留 CSV/profile/日志，整体完成后统一提供清理文件。
13. 独立审查、`git diff --check` 与 `git diff --cached --check` 通过后单独本地提交；同一问题 3 轮未修复按仓库协议停止并交接，P02 另行给方案审批。
