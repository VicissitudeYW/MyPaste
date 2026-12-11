# Paste 面板二次实机反馈收敛

日期：2026-12-11

## 改动

- Windows 来源图标从 EXE `RT_GROUP_ICON` 资源的选定主图标组读取原生最大帧，按 `IDR_MAINFRAME`、资源 ID 1、资源 ID 2、首个有效组排序；失败时保留原系统提取回退。
- 历史中不大于 64px 的图标，只在记事本、Edge 或当前运行 Codex 的本机候选 EXE 中找到同尺寸逐像素完全相同的帧时，才在 Quick 展示缓存内升级为高清帧。冲突时保留原图，不按来源名称猜测、不写回历史。
- 历史轻载上限提升到 256×256；原有 Quick DPR 请求和展示缓存边界保留。
- Quick Windows 窗口区域同步为 `panelSurface` 的圆角形状，裁去透明 gutter 上的第二层 Acrylic；Quick 显示 QML 外沿时关闭 DWM 圆角及边线。Widgets 默认 DWM 行为保持原样，横向滚动条继续放在卡片下方。

## 验证

- Debug/Quick + Tests 增量构建：`tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/p04ad -Parallel 2`，退出码 0。输出含项目既有的 `MPasteWidget.cpp` AutoMoc 提示。
- Windows QPA 隔离私有桌面，D3D11 / NVIDIA GeForce RTX 5060，定向运行 `quickPanelCapturesFixedLightDarkAndNarrowLayouts`、`sourceApplicationIconsRetainHighDpiPixels`、`cardsUseTypeSpecificLayoutsAndLiteralTitles`：**5 passed / 0 failed / 0 skipped**。最终证据为 `build/p04ad/run-cbcfbe5f418d47f38b8e25f9eb3456b5/profile/artifacts/application-contracts.txt`。原生 HWND region、DPR 边界、圆角裁切及历史图标升级断言均执行；卡片方法使用既有基线开关，跳过不相关的旧字阶与底部几何目标断言。
- 独立图标 Verifier、面板遮罩 Verifier 与干净 Skeptic 未发现 P1/P2 阻断。实机资源探针记录在忽略目录 `build/p03x/icon-pixels-result.json`：记事本、Edge、Codex 的低分辨率资源帧分别与系统提取帧逐像素相等；从 256px 下采样的图像不相等，支持直接匹配原生低分辨率帧。
- 注释审查仅建议删除两行重复 mask 测试描述；断言自身完整保留。`git diff --check` 通过。

## Release/Quick 与桌面入口

- Release/Quick 打包目录：`build/p15v-release-20261211-r1/`。`package-result.json` 为 `status=completed`、`passed=true`、测试入口关闭；许可材料状态仍为 `partial`，缺失材料清单为空。
- 新 `MPaste.exe` SHA-256：`65403D2FB351F8D9F002E2907D3671DA3EE3141A0B364FE80CA6E2E3BA10B433`；便携 ZIP SHA-256：`91AA9685149E95BCD75AAF8EFEF15F368F4A34EDF2D36A0B3FFF4027341109BA`。
- Release 隔离 offscreen 启动 8 秒后正常退出；7 个 Qt 核心模块均从包内加载。
- 已安装版本 `20261211-050912-65403d2fb351-e418b77e8acf4176af2b671e5f4216f9`。`current.json`、桌面 `MyPaste.lnk` 与安装记录均指向此版本，参数 `--ui=quick --show`，实际文件哈希匹配。上一版本 P15u `20261210-220156-5169153743ff-d45107125f894f4a8c4fc7f5b4fc1bba` 保留，哈希 `5169153743FF3ED838267DB7D89675353261A4B2BF182E91E2777DB3950693A2`。
- 安装器结果 `passed=true`、`RequiresRestart=true`。核对时 PID 53000 仍运行旧 P15u；未关闭或重启日常实例。用户正常退出旧实例后再从桌面快捷方式启动，才会使用新版本。

## 验收边界

定向契约读回原生 HWND region，证明系统窗口区域已按 QML 面板形状裁剪；它不能证明日常桌面上的 DWM Acrylic 最终合成或物理 DPI 图标观感。面板入退场时 QML 层会平移，而原生遮罩保持在静止面板位置，期间可能短暂出现裁切或空隙。日常桌面目视仍待用户重启后确认。
