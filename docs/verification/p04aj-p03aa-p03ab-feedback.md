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

- Release r4 包位于 `build/p15x-release-20261211-p04aj-p03aa-p03ab-r4/package/MPaste`，`package-result.json` 为 `status=completed`、`passed=true`、Quick 开启、测试关闭、`error=null`；源码快照 HEAD 为 `dbcca3d`。r2 首次交付的源码 ZIP 暴露出 `quick/README.md` 仍写普通卡片 Segoe UI 的旧说明，虽然源码中的 `Main.qml`、`PanelTokens.qml`、图标和窗口 C++ 已与工作区一致；为让随包说明也一致，最终以已提交修正重新构建和安装 r4。源码快照中现已记录 P03aa 苹方优先策略。
- r4 包内 EXE SHA-256 为 `FD7C4060EA3C7BFBF766A2652DDA9EB74D8E487001C16A7000F868B8E0EAED7C`，便携 ZIP 为 `80738B788D83528442E5D66CECD25C6F964ED196E599F768A2F722AE1622444F`，项目源码 ZIP 为 `C2B4D5ECB3EE09D7DBBE1C86DED3265C4036C7AF31148F20676728B2FC605B8D`，Qt 伴随源码 ZIP 为 `8944ef76abe24c31fe585be613eb21cceda72ac283b8913950b955b7dd5b5694`。最终包许可材料状态仍为 `partial`；这次本地交付不等同完整发布许可验收。
- r4 使用独立 `--test-profile` 在不切换的私有 Win32 桌面启动，8 秒后仍运行，19 个 Qt 模块全部来自包内，必需模块无缺失。结果见同目录 `release-quick-smoke-result.json`；退出线程请求未结束进程，随后仅终止本轮登记的 PID 15276。未操作日常实例。
- 最终安装版本为 `20261211-130255-fd7c4060ea3c-a356a67605eb469d91d288a6a93aaab1`，安装器返回 `Status=installed`、`passed=true`、`RequiresRestart=true`、`DesktopAcceptance=not_run`。包内 EXE、安装 EXE、current.json 与 install-result.json 摘要相符；桌面 `MyPaste.lnk` 的目标/工作目录指向该版本，参数为 `--ui=quick --show`。只读最终核对无运行中的 MPaste；日常实例未启动、退出或重启。
- 新版直接回滚链为 r4 → 已安装 r2 (`20261211-124618-dfda4239972c-800d2a87ae7444f1adf9e133598316c9`) → P15w (`20261211-081532-023cb1c3ed47-a4fe1743afce4d468b0e6e0302df9ee9`) → P15v (`20261211-050912-65403d2fb351-e418b77e8acf4176af2b671e5f4216f9`)；四版目录仍在，r2、P15w、P15v 的 EXE 摘要已核对匹配既有记录。DWM 最终合成、桌面双框是否彻底消失及物理 DPI 仍须用户下次正常打开后目视验收。

## 验收边界

测试使用合成条目、独立 profile/TEMP 和不切换的私有桌面，不接触真实剪贴板、历史或日常配置。图标专项契约覆盖 256×256 轻载与记事本升级，未直接覆盖 DeepSeek 候选；仍需在用户重开桌面后目视确认实际历史卡片。QML 截图、Qt region 与 DWM 属性读回也不能替代对最终 Acrylic 合成和物理 DPI 的目视确认；日常运行实例未启动、退出或重启。
