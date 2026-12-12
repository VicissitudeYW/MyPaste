# P04ak｜圆角外 Acrylic 直角底层诊断

日期：2026-12-11 至 2026-12-12。状态：圆角 Acrylic 原型已构建并通过定向窗口验证；用户确认 Accent Acrylic、重提交 HRGN 后的 Accent Acrylic、DWM System Acrylic 预览均仍有直角块。用户决定暂停当前 Acrylic 材质路线；NoBackdrop 窗口保留对照已打开但没有视觉结论。日常入口仍为 r4。

用户最新截图确认 r4 圆角面板外仍有浅灰直角区域，图标则已通过用户目视验收。本轮只追踪材质边界，不继续改图标、字体或卡片。

## 已确认的证据

- QML `ApplicationWindow.color` 已为 transparent；Qt 6.11.2 Basic 的 ApplicationWindow 只设置 `color: window.palette.window`，该值被应用覆盖，没有另外一个默认 Rectangle 背景。
- Quick 的 `QWindow::setMask` 最终通过 Qt Windows QPA 的 `SetWindowRgn` 设置原生 HRGN。现有契约确实检查到了这个圆角，但它不能证明 Acrylic 最终合成会遵从同一个区域。
- r4 源码 `dbcca3d` 的 `quick/QuickPanelHost.cpp:1186` 在显示面板时对同一个 HWND 调用 `enableBlurBehind(window_, dark(), false, false)`；`widget/WindowBlurHelper.cpp:71` 向 Windows 提交整窗 `ACCENT_ENABLE_ACRYLICBLURBEHIND`。这一材质层与 `qml/Main.qml:1762` 的圆角 `panelSurface` 独立。此前关闭 DWM 扩展帧、非客户区阴影、边框和 QML 平移动画，都没有消除用户看到的直角层。整窗材质是源码可定位的首要嫌疑；源码无法读取 DWM 合成后的角外像素。
- Qt 6.11.2 `qrhid3d11.cpp` 对带 alpha 的窗口使用独立的 DirectComposition target/visual。这里只确认了 Qt 的实现，未据此认定它就是 Acrylic 角外泄漏的根因。

## 反馈探针及限制

1. 重新运行 `build/p03n/check-compositor.py`，私有桌面两标记校准结果为 `pointsOwned=true, basePainted=true, frontPainted=true, privateDesktopTwoMarkers=false`。该桌面的 DC 仍不能还原最终合成，不能用于角外像素验收。
2. 新建临时样例 `build/p04ak/corner-probe.cpp`，直接编译并调用生产 `WindowBlurHelper`，显示 384×224 的透明圆角合成窗口。样例只放在已可见的大窗口后方，设置 NOACTIVATE，前台或遮挡窗口变化即退出，最长 120 秒；无剪贴板、历史、快捷键或输入代码。
3. 启动样例时当前系统 foreground 曾是 1×1 辅助 HWND，首轮安全检查主动退出 10。后续按原生可见窗口和遮挡点选择 cover，样例启动成功，记录 `mode=baseline, stillCovered=1`。只读窗口枚举成功返回样例本身，但 Computer Use 捕获报 `foreground window did not report a process id`，未产生可用截图。
4. 样例进程均有自动退出时限；未启动、关闭或重启日常 MyPaste。没有读取或改写真实剪贴板和历史。原工作区的 54 个无关未跟踪文件保存在命名 stash，交接时按 blob 字节恢复并保留 stash 安全副本。

上述诊断没有得到可信的角外像素红绿对照。确认了窗口路径后续做了隔离原型，但没有把窗口属性读回当成实机外观验收，也没有切换日常安装。

## 后续用户决定（2026-12-12）

- 用户确认 DWM System Acrylic 预览仍有直角块，并决定不再继续考虑 Accent/System Acrylic 材质；现有 `-WithoutAcrylic` 通过隐藏整个材质 HWND 消除了可见块，但不能据此区分材质与 HWND 本身。
- `-NoBackdrop` 对照保留相同背景 HWND、圆角 HRGN、层级和捕获策略，仅关闭材质。该预览已经打开并自动关闭，但用户没有确认画面结果；根据用户方向，不再追问或将它写成视觉结论。
- P04ao Quick Debug/Tests 增量构建成功；项目私有桌面 runner `build/p04ak/run-targeted-windows.py` 运行隔离窗口及布局契约共 4 PASS / 0 FAIL / 0 SKIP，日志位于 `build/p04ak/run-8c9bd270a440443aac772111ecca59da/profile/artifacts/application-contracts.txt`。该结果验证原生窗口区域与生命周期，不代表最终桌面像素裁剪。
- 暂停当前 DWM Acrylic 调试。若后续继续磨砂观感，先另行评估应用自绘/合成方案的性能和边界；当前日常 Release、快捷方式均未变更。

## 圆角材质原型

- Quick 内容窗关闭 Accent 及原生边线和阴影。Acrylic 由独立、无 owner、不可激活的非 layered 原生窗承载；其物理矩形与圆角区域直接从内容窗读取，并放在内容窗下方。区域未准备好时，背景窗保持隐藏。
- 启用或关闭材质不会用 `winId()` 强制创建 Quick 表面。Qt 表面销毁时释放背景窗，创建时再同步；显示、移动、缩放、DPI、层级和最小化事件更新窗口状态。Qt Windows QPA 在处理 DPI 后重新应用原生 mask，背景窗随后复制该物理区域。
- 独立材质窗显示前应用同一屏幕捕获偏好；面板已打开时也同步更新，开启排除失败便隐藏材质窗。样例配置在捕获策略等服务初始化之前准备，避免自动写入的 `settings.ini` 触发正常的防覆盖检查。
- 最终 Quick Debug/Tests 构建、`cmake -P cmake/CheckApplicationBoundary.cmake` 与差异检查通过。隔离 Windows 桌面以 Windows QPA / D3D11 运行 `quickAcrylicBackdropCopiesRoundedNativeRegion` 通过，涵盖物理矩形、圆角区域、层级、移动、缩放、显隐、最小化及销毁重建；捕获偏好开关也走过实际同步路径，原生 affinity 只在系统支持读回时核对。日志：`build/p04ak/run-2004d6ba47224b35bd65b12d575a510c/profile/artifacts/application-contracts.txt`。
- 同次私有桌面的 `quickPanelCapturesFixedLightDarkAndNarrowLayouts` 没有取得渲染帧，在 `rendered()` 失败。同一最终二进制使用 offscreen/software 重跑此方法通过，覆盖浅色、深色、宽窄窗口和滚动布局（3 passed / 0 failed / 0 skipped，含初始化和清理）。日志：`build/p04ak/run-50087f7542be4914ba4babbda85f1555/profile/artifacts/application-contracts.txt`。
- 预览分开运行两种宿主：先以 `--ui=widgets --prepare-manual-profile` 离屏写入四条合成历史，再用 Quick Windows QPA 显示。初始化入口实测退出码 0，四条历史、标记与设置均读回； PowerShell 脚本语法检查通过。可见桌面阶段待目视。

在可见桌面用合成条纹背景看角外是否透出原图、角内是否仍有模糊；也可将 `-Theme Dark` 改为 `-Theme Light`。脚本仅用独立测试配置，不采集真实剪贴板及屏幕，约十秒自动关闭预览：

```powershell
pwsh -NoProfile -File tools/windows/preview-panel-material.ps1 -BuildDirectory build/p04ak/repair-build -Theme Dark -ShowNative
```

未取得真实桌面角外合成像素和跨显示器缩放验收。桌面 `MyPaste.lnk` 仍指向 r4；P15y 待观感通过后再更换，保留 r4 回滚。旧的探针和恢复证据均留在 `build/p04ak/`，未操作日常实例。

## 官方资料

- [Qt QWindow::setMask](https://doc.qt.io/qt-6/qwindow.html#setMask)：窗口系统 hint，不能单独当作最终像素裁剪证明。
- [DwmEnableBlurBehindWindow](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/nf-dwmapi-dwmenableblurbehindwindow)：Win8 起该函数自身不再产生 blur；没有证据证明其 hRgnBlur 能约束独立的 Acrylic Accent。
- [Windows 圆角指南](https://learn.microsoft.com/en-us/windows/apps/desktop/modernize/apply-rounded-corners)：per-pixel alpha 和带 window region 的窗口不能依赖系统自动圆角。不能保留当前两者、仅改 DWMWCP_ROUND 就宣布解决。

资料经 Context7、Qt 官方页面与本机 Qt 6.11.2 原始源码交叉核对。稳定复用的 Win32 入口包括 [SetWindowPos](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowpos) 和 [SetWindowRgn](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowrgn)；它们的窗口行为可测，不能代替对 Acrylic 混合输出的观测。
