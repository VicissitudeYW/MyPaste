# P02f4：日常快捷键改为 Alt+V

日期：2026-12-01

## 结果

日常 Quick 的全局快捷键已从 `Meta+Alt+V`（Win+Alt+V）改为 `Alt+V`。此次只调整当前 Windows 用户设置，没有重建或替换应用二进制。

- 修改前运行实例：PID `40932`，`C:\Users\ADMIN\AppData\Local\Programs\MyPaste\versions\2026-12-01-p02f3-d57b2d39f5a7\MPaste.exe`，SHA-256 `D57B2D39F5A7319580E6ACFF37B377900E1A940B0259787F492FD0DBD9EA546D`。
- 修改前设置：`HKCU\Software\MPaste\MPaste\main\shortcut = Meta+Alt+V`。原值、值类型、PID、路径和哈希保存在 `build/p02f4-hotkey/shortcut-before-change.json`。
- 修改前 Win32 `RegisterHotKey(MOD_ALT, 'V')` 探测成功，且立即注销。
- 结束旧实例后将注册表值设为 `Alt+V`，再从同一目录以 `--ui=quick --show` 启动；新 PID `55372`，二进制路径与 SHA-256 未变。
- 新实例启动后，同一 Alt+V 探针返回 Windows 错误 `1409`（已注册），实际 Alt+V 输入完成“唤起→隐藏→再次唤起”；唤起后前台 PID 为 `55372`。逐阶段结果见 `build/p02f4-hotkey/` 下的 JSON。

启动参数 `--show` 在验证进程切换期间没有保持可见；随后实际 Alt+V 输入成功显示面板，面板可见性按快捷键切换通过。最终验证窗口为 `MyPaste — Qt Quick`。

## 回滚

如需恢复旧快捷键，在 PowerShell 中执行以下命令，然后退出并重新启动 MyPaste：

```powershell
Set-ItemProperty -LiteralPath 'HKCU:\Software\MPaste\MPaste\main' -Name shortcut -Value 'Meta+Alt+V' -Type String
```

`Alt+V` 是系统级快捷键，应用运行时可能截获其他软件的 `Alt+V` 菜单操作。系统剪贴板与 Windows 剪贴板历史在本切片中未读取或修改；P02f5 的测试样本清理与 Win+V 同步验证尚未开始。

## 检查

这是当前用户设置切换，不包含业务代码改动，因此没有重建应用。以真实 Win32 快捷键输入、窗口可见性、前台 PID、注册冲突码和运行二进制身份完成验证；文档与任务记录通过 `git diff --check` 检查。
