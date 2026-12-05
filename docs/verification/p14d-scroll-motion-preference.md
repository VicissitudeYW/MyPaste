# P14d 滚动条与指示器动效偏好

2026-12-05。Quick 卡片、主列表、正文滚动区和筛选下拉中的滚动条与指示器统一遵循共享动效偏好。新增 Basic 派生的 `PanelScrollBar`、`PanelScrollIndicator` 和 `PanelScrollView`，组件默认关闭动效。

开启动效时沿用本机 Qt Basic 的 450 ms 暂停和 200 ms 淡出。关闭时停止现有动画并写入当前终态，覆盖暂停中及淡出中的偏好切换。重新激活恢复可见状态。组件继续继承 Basic 内容项、几何、配色、按下状态和高对比显示，双向滚动区保留现有附加几何和交叉 active 关系。

## 实际验证

执行 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build` 成功，MPaste 和 profile_tests 目标构建通过。最终联合构建日志为 `build/p14d-p18b-build-2.txt`。环境为 Qt 6.11.2、MinGW GCC 13.1.0，保留既有 `invalidateFilter()` 弃用及未使用函数警告。

以独立合成 profile、显式 offscreen 平台插件路径和软件 Quick 后端运行 `quickScrollFadesFollowMotionPreference`，结果 3 passed、0 failed、0 skipped，含初始化和清理，用时 4798 ms。进程退出码 0，外部超时未触发。证据为 `build/p14d-final-20261205-181549-642515/run-result.json` 及 `artifacts/application-contracts.txt`。

- 实际 contentItem.opacity 覆盖默认关闭、开启后暂停/中间透明度/最终隐藏、暂停和淡出中关闭、重新开启及中途激活。
- 核对 AlwaysOn、AsNeeded、size、interactive 和指示器内容可见性。
- 实例化真实 Main.qml，核对卡片纵条、主列表横条、五处 ScrollView 双向条和三个筛选 ComboBox 指示器的偏好传播。
- 五处正文滚动区继续使用水平 AlwaysOff，枚举直接取自 Qt fixture。

首轮构建成功，首轮契约在真实调用方断言中将 AlwaysOff 错误硬编码为 0。本机值为 1，已只修正契约，使其读取 `ScrollBar.AlwaysOff`，最终重跑通过。业务组件未因该失败改变。

## 审查与边界

星驰动效实现组和调用方契约组均通过静态审查，独立干净上下文 Skeptic 的规格和质量结论均为 PASS，确认缺陷 0 条。Skeptic 已核对当前源码、本机 Basic 模板及最终成功日志，较早两份分组报告中的运行 PENDING 已补齐。报告保留在 `build/p14d-motion-review.md`、`build/p14d-callers-review.md` 和 `build/p14d-skeptic-review.md`。

本片验证没有启动可见窗口或操作系统剪贴板。运行后查询未发现 MPaste 进程。真实桌面滚轮与拖动、系统高对比主题视觉及物理 DPI 仍待桌面验收。

Qt 文档已通过 Context7 与官方网页交叉核对。Context7 未提供 6.11.2 独立索引，返回当前文档。保留的模板几何和时间参数以本机 Qt 6.11.2 Basic 源码为依据，共享 ScrollView 保留原版权与 SPDX 署名。
