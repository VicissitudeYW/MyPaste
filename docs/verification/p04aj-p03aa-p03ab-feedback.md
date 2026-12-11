# Paste 面板第三轮反馈修复

日期：2026-12-11

## 改动

- P04aj：Quick Windows 面板仍由 `panelSurface` 绘制唯一圆角外沿，且 `nativeWindowOutline=false` 时额外设置 `DWMWA_NCRENDERING_POLICY=DWMNCRP_DISABLED`，关闭角点/边线属性未覆盖的非客户区矩形阴影。Windows 入退场保留淡入淡出，停止 `panelLayer` 的 8 DIP 整体纵向位移，避免 QML 圆角表面与静态原生 Acrylic region 错位；其他平台保留原位移动效。
- P03aa：普通卡片正文和链接标题沿用宿主 `uiFontFamily`。Segoe UI 不再覆盖中文正文，避免 CJK fallback 变为衬线字体；宿主仍优先解析本机 PingFang/苹方家族并使用 Medium 根字重。
- P03ab：历史图标精确升级候选增加正在运行的 `DeepSeek Harness.exe`。与 Codex、记事本和 Edge 相同，只在旧图像与真实 EXE 低分辨率帧逐像素相同时，Quick 显示缓存改用该 EXE 的最大原生资源帧，不按应用名称猜图、不回写 `.mpaste` 历史。MyDockFinder 的 256×256 Shell 缓存仅作为输出分辨率参考；不据此推断两者的显示算法相同，也未复制其缓存。

只读资源核对补充：MyDockFinder `launchpad/cache_shell` 下的 57 张 PNG 均为 256×256；本机 `DeepSeek Harness.exe` 的一个 RT_GROUP_ICON 含 16、24、32、48、64、128、256 七种 32bpp PNG 帧，EXE SHA-256 为 `6037110dadec3a6954e36da0b67be158324d3ec546b44b64ef374d075b92ac8b`。这确认两边当前都有 256px 来源，但不证明 MyDockFinder 的显示算法等同，也不证明真实历史图标已通过精确匹配升级。

进一步只读检查中，MyDockFinder `ico.ini` 的 `[ico17]` 将 DeepSeek Harness 的真实 EXE 路径映射到 `png/DeepSeek Harness.png`；该图也是 256×256 RGBA，与 `launchpad/cache_shell/DeepSeek Harness_b95b12b5.png` 的完整文件及压缩图像数据摘要均不同。运行中的 `Dock_64.exe` 文件版本为 1.19.2.0。安装目录未见可读源码，本机原生反编译 provider 不可用；仅凭 PE 中出现的 `SHGetFileInfoW`、`LoadIconW`、`CreateDIBSection` 名称，不能确定其实际取图、帧选择或缩放调用链。未启动、结束或更改 MyDockFinder。

## 验证

- `pwsh -NoProfile -File tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/p04ad -Parallel 2`：Debug/Quick/tests 构建退出码 0；仅有既有 AutoMoc、QDateTime 弃用和 narrowing 警告。
- Windows QPA / D3D11 / NVIDIA GeForce RTX 5060，在不切换的独立 Win32 私有桌面执行 `quickPanelCapturesFixedLightDarkAndNarrowLayouts,sourceApplicationIconsRetainHighDpiPixels,cardsUseTypeSpecificLayoutsAndLiteralTitles`：`5 passed / 0 failed / 0 skipped`。新增断言覆盖 Windows 表面 `dismissedOffset=0`、`DWMWA_NCRENDERING_ENABLED=false`、Qt mask/GetWindowRgn 圆角边界；字体契约核对正文和链接的宿主字体；图标契约核对 256×256 轻载和记事本高清升级。
- `qmltestrunner.exe -input tests/quick/tst_cardLightPolish.qml`：`41 passed / 0 failed / 0 skipped`，包含卡头主题色、透明图标、来源图标恢复和字体沿用宿主的现有 QML 契约。
- `qmltestrunner.exe -input tests/quick/tst_mainMotion.qml`（Windows 11、offscreen/software）：`9 passed / 0 failed / 0 skipped`。动效断言现在按平台验证位移：Windows 为 0 DIP，其他平台保留 8 DIP；透明度的入退场动效仍分别核验。
- `cmake -P cmake/CheckApplicationBoundary.cmake`：退出码 0；`git diff --check`：通过。

## Release 与桌面入口

- Release r2 包位于 `build/p15x-release-20261211-p04aj-p03aa-p03ab-r2/package/MPaste`，`package-result.json` 为 `status=completed`、`passed=true`、Quick 开启、测试关闭、`error=null`。编译使用固定源码快照，来源 HEAD 为 `3ba48a2` 且包含本片未提交修复；后续报告与 README 文案补充不改变已编译输入。许可材料状态仍为既有 `partial`。r1 下载阶段 TLS 失败，r2 获准联网后完成，不将失败产物用于安装。
- 包内 EXE 的 SHA-256 为 `DFDA4239972CFF6EFA605160B5366F61D4F02DA6ADFF1CC4B68B0DA5E561EF7D`；Qt 伴随源码 ZIP 的 SHA-256 为 `3465933d3eb05112babf1c1b7f860e84f008cb105f40f9a95b1990a492ad997f`。Debug 定向测试与 Release 包启动检查分开记录，不将分轮结果声称为最终二进制的全量测试。
- 新包使用独立 `--test-profile` 在不切换的私有 Win32 桌面启动，8 秒后仍在运行，19 个 Qt 模块全部来自包内，必需模块无缺失。结果见同目录 `release-quick-smoke-result.json`；正常线程退出请求未结束应用，随后仅终止本轮登记的 PID 36612。未操作日常实例。
- 首次安装因桌面快捷方式字节与托管快照不同被安装器拒绝；只读比对确认目标、参数、工作目录、图标、热键与窗口样式一致，现有快捷方式多了描述文字。将现有入口、current.json 与管理记录原字节保存到同目录 `entry-backup-800960c2971f43d2a7df7458f1625d7e/` 后，恢复上一份已核验的托管快捷方式，再调用未修改的安装器；首次拒绝未覆盖入口或版本。
- 安装版本为 `20261211-124618-dfda4239972c-800d2a87ae7444f1adf9e133598316c9`，位于 `%LOCALAPPDATA%/Programs/MyPaste/versions/`。安装器返回 `Status=installed`、`passed=true`、`RequiresRestart=true`、`DesktopAcceptance=not_run`。安装 EXE、包内 EXE、current.json 和 install-result.json 的 SHA-256 已对齐；桌面 `MyPaste.lnk` 目标为此版本，参数 `--ui=quick --show`，工作目录为此版本目录。
- 上一版 P15w `20261211-081532-023cb1c3ed47-a4fe1743afce4d468b0e6e0302df9ee9` 保留回滚，EXE SHA-256 为 `023CB1C3ED47B59674E6C42F664772EF379C05FC381DB6FD4B2A8BF8BAF2CB10`；P15v `20261211-050912-65403d2fb351-e418b77e8acf4176af2b671e5f4216f9` 仍保留，SHA-256 为 `65403D2FB351F8D9F002E2907D3671DA3EE3141A0B364FE80CA6E2E3BA10B433`。最终读回时无运行中的 MPaste；下一次通过桌面快捷方式打开即使用新版本。

## 验收边界

测试使用合成条目、独立 profile/TEMP 和不切换的私有桌面，不接触真实剪贴板、历史或日常配置。图标专项契约覆盖 256×256 轻载与记事本升级，未直接覆盖 DeepSeek 候选；仍需在用户重开桌面后目视确认实际历史卡片。QML 截图、Qt region 与 DWM 属性读回也不能替代对最终 Acrylic 合成和物理 DPI 的目视确认；日常运行实例未启动、退出或重启。
