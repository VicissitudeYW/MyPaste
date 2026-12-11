# P04ak｜圆角外 Acrylic 直角底层诊断

日期：2026-12-11。状态：诊断未完成，尚未修改业务代码或更新日常安装。

用户最新截图确认 r4 圆角面板外仍有浅灰直角区域，图标则已通过用户目视验收。本轮只追踪材质边界，不继续改图标、字体或卡片。

## 已确认的证据

- QML `ApplicationWindow.color` 已为 transparent；Qt 6.11.2 Basic 的 ApplicationWindow 只设置 `color: window.palette.window`，该值被应用覆盖，没有另外一个默认 Rectangle 背景。
- Quick 的 `QWindow::setMask` 最终通过 Qt Windows QPA 的 `SetWindowRgn` 设置原生 HRGN。现有契约确实检查到了这个圆角，但它不能证明 Acrylic 最终合成会遵从同一个区域。
- `WindowBlurHelper::enableWindowsAcrylic` 仍在 Quick HWND 上启用整窗 `ACCENT_ENABLE_ACRYLICBLURBEHIND`。此前关闭 DWM 扩展帧、非客户区阴影、边框和 QML 平移动画，都没有得到最终合成像素验收。用户截图已证伪“这些属性足以解决问题”。
- Qt 6.11.2 `qrhid3d11.cpp` 对带 alpha 的窗口使用独立的 DirectComposition target/visual。这里只确认了 Qt 的实现，未据此认定它就是 Acrylic 角外泄漏的根因。

## 反馈探针及限制

1. 重新运行 `build/p03n/check-compositor.py`，私有桌面两标记校准结果为 `pointsOwned=true, basePainted=true, frontPainted=true, privateDesktopTwoMarkers=false`。该桌面的 DC 仍不能还原最终合成，不能用于角外像素验收。
2. 新建临时样例 `build/p04ak/corner-probe.cpp`，直接编译并调用生产 `WindowBlurHelper`，显示 384×224 的透明圆角合成窗口。样例只放在已可见的大窗口后方，设置 NOACTIVATE，前台或遮挡窗口变化即退出，最长 120 秒；无剪贴板、历史、快捷键或输入代码。
3. 启动样例时当前系统 foreground 曾是 1×1 辅助 HWND，首轮安全检查主动退出 10。后续按原生可见窗口和遮挡点选择 cover，样例启动成功，记录 `mode=baseline, stillCovered=1`。只读窗口枚举成功返回样例本身，但 Computer Use 捕获报 `foreground window did not report a process id`，未产生可用截图。
4. 样例进程均有自动退出时限；未启动、关闭或重启日常 MyPaste。没有读取或改写真实剪贴板和历史。原工作区的 54 个无关未跟踪文件保存在命名 stash，交接时按 blob 字节恢复并保留 stash 安全副本。

本轮没有一条能够对最终 Acrylic 角外像素作出可信红/绿判定的命令，因此按 diagnosing-bugs 的反馈循环要求停在诊断阶段。不能把新一组属性断言当成修复，也不交付未经该症状验证的第五版。

## 下一步最小实验

需要在可见桌面短暂显示仅含合成背景、无真实历史的样例，核对带校准标记的原生合成角点；不操作日常实例、不发送键鼠输入。一次仅改变一个变量，对照整窗 Accent、显式 blur region 或独立材质承载方式。只有样例能在基线上检出矩形、候选上消失后，才接入 QuickPanelHost，运行原有定向布局契约并打包更新桌面入口，保留 r4 回滚。

已编译好待授权的 `build/p04ak/start-probe.ps1 -Mode visible-baseline` / `visible-region`：384×224 DIP 合成圆角块置于绿色校准背景上，无输入和激活操作，10 秒自动退出。可见模式尚未运行。`build/p04ak/restore-originals.py` 已恢复并逐字节核对 54 个原文件，stash 安全副本保留。

## 官方资料

- [Qt QWindow::setMask](https://doc.qt.io/qt-6/qwindow.html#setMask)：窗口系统 hint，不能单独当作最终像素裁剪证明。
- [DwmEnableBlurBehindWindow](https://learn.microsoft.com/en-us/windows/win32/api/dwmapi/nf-dwmapi-dwmenableblurbehindwindow)：Win8 起该函数自身不再产生 blur；没有证据证明其 hRgnBlur 能约束独立的 Acrylic Accent。
- [Windows 圆角指南](https://learn.microsoft.com/en-us/windows/apps/desktop/modernize/apply-rounded-corners)：per-pixel alpha 和带 window region 的窗口不能依赖系统自动圆角。不能保留当前两者、仅改 DWMWCP_ROUND 就宣布解决。

资料经 Context7、官方页面与本机 Qt 6.11.2 原始源码交叉核对；本次可用工具未提供通用网页搜索，不声称完成了额外的联网搜索验证。
