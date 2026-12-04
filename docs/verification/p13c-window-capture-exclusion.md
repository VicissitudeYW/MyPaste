# P13c Windows 窗口捕获排除

## 交付

新增 `privacy/excludeFromCapture` 设置，默认关闭。Windows 设置 → 隐私可开启此项，由应用级 `WindowCaptureExclusion` 监听 Qt 顶层窗口原生 surface 创建和显示事件，并将 Windows `WDA_EXCLUDEFROMCAPTURE` 应用到 Widgets 与 Quick 窗口。关闭选项会改回 `WDA_NONE`，切换时立即更新现存窗口。

隐私页说明该能力依赖桌面合成和受支持的系统捕获路径。Windows 10 版本 2004 之前可能表现为捕获内容空白，相机拍屏不受防护。该设置不是安全边界。

## 验证

- Windows 11、Qt 6.11.2、MinGW 13.1 的 Quick+Widgets 测试构建：`./tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory 'build'`，通过。
- RED 阶段在实现前编译新增契约，按预期因 `MPasteSettings::isExcludeFromCapture` 与 `setExcludeFromCapture` 尚不存在而失败。
- Widgets/Quick 共用隔离 profile 的定向契约 `captureExclusionPreferencePersists`：3 passed、0 failed，确认新 profile 默认关闭、启用后写入 `privacy/excludeFromCapture`，并在测试结束还原设置。
- `git diff --check`：通过。
- 未启动可见桌面窗口，也未使用真实录屏或屏幕共享应用。具体捕获程序效果、Windows 10 2004 之前的行为和 Linux GNOME 桌面验收仍属于 P13 整体验收。

## 平台依据

Microsoft 说明 `SetWindowDisplayAffinity` 只接受本进程的顶层窗口，并要求 DWM 合成桌面；`WDA_EXCLUDEFROMCAPTURE` 从 Windows 10 版本 2004 起受支持，较早系统将其视作 `WDA_MONITOR`。该机制不保证防止所有截屏方式。

- [SetWindowDisplayAffinity function](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowdisplayaffinity)
