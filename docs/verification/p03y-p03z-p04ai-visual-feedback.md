# Paste 面板透明图标、主题色与单一圆角外沿

日期：2026-12-11

## 改动

- P03y 删除卡片来源图标槽内额外绘制的暖白底衬，真实来源图与记事本替代图直接保留原图 alpha。保留现有 6 DIP 圆角避让及高清图请求，不修改历史图标、来源名称或 MIME。
- P03z 卡头直接使用实际就绪图标的提取主色，移除旧 22% 混色。真实来源图 Ready 时使用模型缓存的 `iconAccentColor`；文本/富文本显示记事本替代图时使用其自身主色。记事本 PNG 与主色由同一图像一次准备并共用静态缓存，经 QuickPanelHost → Main → ClipboardCard 透传。无有效彩色、图标未就绪、Compact、高对比与颜色卡仍使用既有回退；有主色时按亮度选择黑/白文字。
- P04ai Windows `panelSurface` 不再保留原生窗口内 8 DIP 外围留边，唯一圆角表面铺满 HWND；前片已有的窗口遮罩与这条边界共用轮廓。非 Windows 保留原留边与投影。Quick 的私有 AccentPolicy 字段 `AccentFlags` 设为 0，Widgets 仍为 2；不推断该未公开字段的具体语义。

## 验证

- Debug/Quick + tests 增量构建：`pwsh -NoProfile -File tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/p04ad -Parallel 2`，最终退出码 0。构建仍有既有 AutoMoc、QDateTime 弃用和 narrowing 提示。
- offscreen/software 组件三个定向方法：`test_iconAccentInfluencesHeaderAndPreservesContrastGates`、`test_sourceIconPrecedenceAndRecovery`、`test_transparentAppIconShowsHeaderThroughItsEmptyPixels`，**5 passed / 0 failed / 0 skipped**（包含 init/cleanup）。覆盖真实图与替代图透明中心露出卡头、直接主色、替代图不误用来源色、无彩色真实图不串用替代色、黑白文字对比及原语义门控。日志：`build/p04ad/card-visual-feedback-ready-icons.txt`。
- Windows QPA / D3D11 / NVIDIA GeForce RTX 5060，在不切换到的独立 Win32 私有桌面运行 `quickPanelCapturesFixedLightDarkAndNarrowLayouts` 与 `cardsMatchLightReferenceGeometryAndContent`：**4 passed / 0 failed / 0 skipped**（包含 init/cleanup），退出码 0。核对 Qt mask、原生 GetWindowRgn 的边界和圆角内外探针，并核对主题色及记事本 URL/颜色注入。日志和合成截图：`build/p04ad/run-a469be4df33142c193aa98b72bba5ed4/profile/artifacts/`。
- 宿主卡片方法沿用 `MPASTE_P03L_CAPTURE_BASELINE=1`，跳过旧字阶/底部几何目标；主题色和宿主注入断言仍执行。此前一次组合运行在旧字体基线预期失败（实际 Segoe UI、预期 PingFang SC），修正测试的字体可用性预期后重新构建、整组通过；没有修改字体实现。
- 相邻几何契约里原固定扣除 16 DIP 的 surface 预期同步为 Windows 0、其他平台 8 DIP；仅上述两宿主方法为本轮已运行范围，不声称全套契约通过。
- 图标与外框两个独立只读 Verifier、干净上下文 Skeptic 均未发现新增 P1/P2。`cmake -P cmake/CheckApplicationBoundary.cmake` 与 `git diff --check` 通过。

## Release 与桌面入口

- 使用既有 Windows 打包和当前用户安装入口，复用已核验的本地 Qt 源码材料；未修改安装器、打包器或 CI。包目录为 `build/p15w-release-20261211-p03y-p03z-p04ai/package/MPaste`，`package-result.json` 为 `status=completed`、`passed=true`、Release、Quick 开启、测试关闭、`error=null`。源码快照对应 `9d71144`，当时唯一未提交文件为本轮临时 TODO CSV；后续 amend 仅补交付记录。许可材料状态仍为既有 `partial`，本次本地安装不等同完整发布验收。
- Release 包在不切换的私有 Win32 桌面使用独立 `--test-profile` 启动，8 秒后仍运行，19 个 Qt 模块全部来自包内，必需模块无缺失；结果保存在 `build/p15w-release-20261211-p03y-p03z-p04ai/release-quick-smoke-result.json`。测试线程退出请求未结束应用，随后仅终止本轮登记 PID 40012；未启动或关闭日常实例。
- 当前安装版本为 `20261211-081532-023cb1c3ed47-a4fe1743afce4d468b0e6e0302df9ee9`。安装目录位于 `%LOCALAPPDATA%/Programs/MyPaste/versions/`；安装 EXE 与包内 EXE 的实际 SHA-256 均为 `023CB1C3ED47B59674E6C42F664772EF379C05FC381DB6FD4B2A8BF8BAF2CB10`，与 `current.json` 和 `install-result.json` 中记录的 EXE 哈希一致。
- 桌面 `MyPaste.lnk` 的目标 EXE 与 `current.json` 一致，参数为 `--ui=quick --show`，工作目录为新版本目录。安装记录为 `passed=true`、`Status=installed`、`RequiresRestart=true`、`DesktopAcceptance=not_run`；最终只读核对时无运行中的 MPaste，因此下次打开快捷方式会启动新版本。
- 上一版本 `20261211-050912-65403d2fb351-e418b77e8acf4176af2b671e5f4216f9` 保留回滚，实际 EXE SHA-256 仍为 `65403D2FB351F8D9F002E2907D3671DA3EE3141A0B364FE80CA6E2E3BA10B433`。最终独立交付核对覆盖入口、配置、版本目录和文件字节，未代替日常桌面目视验收。

## 验收边界

区域契约确认原生窗口与 QML 面板共用圆角边界，不等同日常桌面 DWM Acrylic 最终合成或物理 DPI 目视验收。前片已有的入退场平移动画与静态原生遮罩不同步限制仍在。所有测试使用合成内容、独立 profile/TEMP；不启动或关闭日常 MyPaste，不触碰真实剪贴板、历史和配置。
