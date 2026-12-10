# P03u：卡片来源应用图标清晰度

## 改动

Windows 采集窗口来源图标时，不再在发现第一个非空图标后立即返回；现在对 `WM_GETICON` 大/小图标、窗口类大/小图标和来源进程 EXE 图标读取实际像素，统一保留面积最大的有效候选。系统借用的 HICON 只读，不销毁，EXE 提取出的句柄仍由本进程释放。未找到任何有效图时保留空图和现有 UI 回退。

Quick 卡头按所在屏幕的 `Screen.devicePixelRatio` 请求物理像素，使图像 provider 可利用源图中已有的高分辨率细节。历史载入上限从 64×64 提高到 128×128；更大图像仍会按比例缩小。既有记事本替代图、类型图形回退、来源应用名称及原始 MIME 路径不变。

## 验证

- Windows Debug/Quick 增量构建通过（修复候选早退后）：`pwsh -NoProfile -File tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/p04ae -Parallel 2`，完整输出保留于 `build/p04ae/p03u-build-r2.txt`。
- 修复前普通契约运行在本片 DPR 断言通过后触发既有列表底部几何断言 `ApplicationContracts.cpp:5796`；修复后使用契约已有的 `MPASTE_P03M_CAPTURE_BASELINE=1`，隔离 hidden/offscreen/software 同时运行 `sourceApplicationIconsRetainHighDpiPixels,cardsUseTypeSpecificLayoutsAndLiteralTitles`，结果 4 PASS / 0 FAIL / 0 SKIP。基线模式只略过原几何/字阶目标断言，本片来源图像尺寸与 DPR 断言仍执行。最终证据：`build/p04ae/p03u-final-profile-ff8ef113c5794e77b894b7047ff7fa15/artifacts/application-contracts.txt`。
- `git diff --check`：通过；仅有 `utils/PlatformRelated.cpp` 的 CRLF→LF 提示，无空白错误。

## 边界

应用或窗口可能只暴露低分辨率图标；按物理像素请求能避免因 DIP 请求而提前降采样，但无法重建来源中不存在的细节。测试离屏 DPR 不等同目标显示器的实物 DPI 目视验收；普通模式的列表底部间距失败发生于本片 DPR 断言之后，沿用基线模式完成本片契约检查。
