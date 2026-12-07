# P03l Reference Alignment Implementation Plan

> **For agentic workers:** Use executing-plans to implement the approved scope; independent agents own measurement evidence and test fixtures.

**Goal:** 根据固定官方参考收敛普通浅色面板与类型卡片，保留既有交互和图片完整性。
**Architecture:** root仅修改QML及正式交接；测量工具与测试夹具分区并行。几何和纯色可量化，字体、内容和原生材质分别记录剩余差异。
**Tech Stack:** C++17、Qt 6.11.2 Quick/Widgets、CMake、MinGW、PowerShell。
**Spec:** `docs/superpowers/specs/2026-12-07-p03l-reference-alignment-design.md`（用户已批准）。

## Global Constraints
- 单一等比尺度将完整官方普通卡宽归一到256 DIP；256为工程锚点。
- 不改变原始MIME、稳定ID、懒加载、选择/焦点和完整图片Fit。
- 只用合成数据、独立profile、Hidden/offscreen/software；确认所属进程退出。
- Compact/深色精确收敛P03m、原生材质/DPI P03n、其他窗口P04aa保持后续。

## Review Focus
- 短高度：卡头、时间及正文可达，运行shortCardsKeepHeaderTimeAndBodyVisible。
- 极端图片：完整Fit和四边滚动可达，运行photoCardsKeepThumbnailEdgesAtDifferentHeights。
- 高对比：系统色映射与恢复，运行quickHighContrastPaletteMapsAndRestores。
- 窄视口：工具栏长标题和筛选键盘可达，运行既有两项窄窗契约。
- 内容差异：保留PlainText和无媒体链接夹具，新增同内容英文及合成媒体参考夹具，不伪造素材一致性。

## Execution
- [x] 固定参考身份、批准方案；记录源码及旧binary，保存本轮before。
- [x] 在build/p03l固定ROI/统一尺度；ApplicationContracts增加受控视觉夹具和几何记录。
- [x] PanelTokens拆分普通布局token；Main和ClipboardCard局部应用，README同步。
- [x] 执行正常Quick Debug构建及定向离屏契约；查看after及同尺度对照图。
- [x] 两组独立Verifier及干净Skeptic审查，更新报告/MEMORY，只提交当前切片并回填L1。

构建：`pwsh -NoProfile -File tools/windows/build.ps1 -Configuration Debug -WithTests -WithQuick -Parallel 4`。
检查：`git diff --check`、提交前`git diff --cached --check`。原始失败与未执行项保留，最多三轮自愈。
