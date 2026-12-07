# P03o Light Card Polish Implementation Plan

> **For agentic workers:** Use executing-plans for the coherent local implementation; root owns production changes and independent agents inspect evidence.

**Goal:** 收敛普通浅色文字度量、横向留白与正文底部渐隐。
**Architecture:** 在现有tokens和卡片内做局部变更；正文仍PlainText，渐隐为固定视口叠层，不移动模型或交互代码。测试对新增字体实行局部加载/释放，显式记录候选与回退。
**Tech Stack:** C++17、Qt 6.11.2 Quick/Widgets、MinGW、CMake、PowerShell。
**Spec:** `docs/superpowers/specs/2026-12-07-p03o-light-card-polish-design.md`。

## Global Constraints
- 普通浅色独占；Compact/深色/高对比/短卡保留旧文字和视口路径。
- 原MIME、稳定ID、懒加载、选择/焦点、图片完整Fit及UTF-16计数不变。
- 同一输入跨区域只用一个等比尺度，不以全屏相似度掩盖字体/素材差异。
- 不分发字体，不修改真实profile，禁止可见桌面和物理输入。

## Review Focus
- Segoe UI缺失时回退原宿主字体；测试注册不能污染后续方法。
- 空白行压缩不得删除原文或改变PlainText；连续空行及CJK仍需可读。
- 渐隐固定在视口且滚到底隐藏；不能遮住计数或吞掉滚动/选择输入。
- 宽窄/动态高度、媒体Ready、短卡及高对比切换后门禁须恢复。
- 不声称外描边、全模式像素一致或原生DPI已完成。

## Execution
- [x] 冻结提交与源/字体/官方条件；保存测量与12行方案。
- [x] 增加真实源组件回归和宿主v3观察器，保存完整before源并运行预期失败。
- [x] 修改必要QML的局部留白、字体、空行高度及渐隐，源回归转绿。
- [x] 正常Quick Debug构建，定向宿主回归并查看after和同尺度图。R2 source 29/0/0；构建 exit0；宿主 10/0/0；R2 同尺度首行 top 残差 −0.2357。
- [x] 两组Verifier和干净Skeptic审查，报告/MEMORY收尾及本地提交。R2 Verifier A/B 与独立 Skeptic 均规格/质量 PASS，确认新增 P0–P2 和实质遗漏为 0；报告、MEMORY 已回填，待本地提交。

验证命令：`pwsh -NoProfile -File tools/windows/build.ps1 -Configuration Debug -WithTests -WithQuick -Parallel 4`；实际受控包装器及filter保存在`build/p03o/`。源码检查：`git diff --check`、`git diff --cached --check`。客户端`update_plan`未提供，根CSV保持恰好一项IN_PROGRESS。
