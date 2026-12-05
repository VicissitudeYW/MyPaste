# P04c 来源图标失效回退

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施，接续样式优先的类型卡片状态反馈。

## 改动

此前卡片只按来源 URL 非空显示来源 Image。非空失效 token 会让来源位置空白。现在 `ClipboardCard.qml` 仅在来源 Image 为 `Ready` 时显示应用图标，其余状态显示既有通用剪贴板图标，继续使用原有位置与 22/18 DIP 尺寸。

## 验证与审查

Windows Quick Debug 构建 exit0，日志为 `build/p04c/build.log`。命令为 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`。

上述两项业务契约加初始化、清理共 4 PASS / 0 FAIL，316 ms。`build/p04c/test-result.json` 确认 PID 22044 正常退出。结果目录为 `build/p04c/profile-073b0d5c7ac54da2b73c7df0b5e2985d/artifacts/`，含八张四阶段合成截图。实际查看浅色失效与深色恢复截图，来源位置分别显示通用图标和合成应用图标。

扩展 `missingProviderImageShowsUnavailableInsteadOfBlank`，保留主图片失效提示，在浅深主题覆盖来源图标空 URL、有效、失效及恢复四阶段。使用真实缓存与 provider，检查状态、互斥可见性、尺寸、右上位置及实际帧像素。相邻回归采用 `cardsUseTypeSpecificLayoutsAndLiteralTitles`。

两组星驰 Verifier 与独立干净上下文 Skeptic 均 PASS，确认问题 0 项。审查记录为 `build/p04c/visual-verifier.md`、`contract-verifier.md` 和 `skeptic.md`。

## 依据与边界

Context7 返回月度额度耗尽，直接读取 Qt 6.11 官方 Image 文档成功，核对 `Image.Null`、`Ready`、`Loading` 与 `Error` 状态，记录见 `build/p04c/qt-doc-check.json`。本轮使用同步合成 provider，Loading 分支由相同非 Ready 条件覆盖，未注入异步加载过程。

执行入口采用 offscreen/software 和新 GUID 空 profile。原生桌面图标加载与各总项的真实桌面验收继续开放。
