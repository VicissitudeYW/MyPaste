# P03m Compact 与深色样式收敛提案

日期：2026-12-08。状态：用户回复“批准”后已实施，2026-12-09 收尾完成；执行与工程字阶选择见[实施计划](../plans/2026-12-08-p03m-compact-dark-style.md)，真实验证及边界见[报告](../../verification/p03m-compact-dark-style.md)。

## 意图与边界

本片继续沿用 P03l/P03p 的主面板与卡片结构，收敛普通深色和 Compact 的可读布局、文字节奏及状态视觉。现有资料没有可靠的全深色官方整屏原图；Compact 官方宣传图同时混有衬线正文和等宽代码，不能把单张内容卡当成全局深色或统一正文尺寸的逐像素规范。因此本片把可测参考与工程一致性选择分开记录。

不改数据模型、MIME、懒加载、粘贴、预览交互、原生材质或真实 DPI；不扩大 `lightReferenceLayout` 的语义，不让深色或 Compact 获得 P03p 普通浅色外描边和 viewport 外扩。

## 方案取舍

扩大 `lightReferenceLayout` 会误开普通浅色外描边及固定文字路径，排除；以 `!compact` 统一所有非 Compact 模式会覆盖 320–359 高且筛选展开时的独立布局，排除。采用分层目标分支：普通深色复用 P03l 已验证的共享几何作为工程一致性目标，Compact 保留约 196 DIP 方卡、同行头和完整图片 Fit，并只按稳定 ROI 收敛其文字与状态可读性；高对比继续使用系统配对色和独立几何。

## 已批准的 13 行实施方案

1. 在 `qml/PanelTokens.qml` 增加明确的普通深色与 Compact 目标 token，保持 `lightReferenceLayout` 仅代表普通浅色。
2. 普通深色沿用 25/17/26 DIP 留白、24 DIP 纵距、25 DIP 卡距、56 DIP 卡头和 20 DIP 圆角作为工程几何候选，不启用外描边。
3. Compact 保留 18 DIP 面板留白、16 DIP 间距、36 DIP 工具栏和约 196 DIP 方卡，避免改动卡宽计算及 320/240 高度门控。
4. Compact 文字先保留当前 16 px 级别，链接标题维持 600 权重；不把宣传图混合内容推导为全局 15 px。
5. 普通深色只在非高对比分支采用与其目标几何相配的正文/链接节奏，具体字号以稳定帧测量结果决定，缺乏官方证据的值标为工程选择。
6. 将固定时间、受控字体、媒体 Ready、祖先 polish、`forceLayout()` 和首端定位抽成 P03m 稳定观察前置条件。
7. 为四模式观察补充几何 JSON 和可复核 ROI；保留原 `cardsUseTypeSpecificLayoutsAndLiteralTitles` 的浅深/Compact结构断言。
8. 在 `tests/quick/tst_cardLightPolish.qml` 增加 Compact 与普通深色的正向节奏断言，同时保留短卡、媒体、高对比排除项。
9. 完整保留 `tst_cardOuterBorder.qml` 对深色、Compact、高对比不显示 P03p 外描边的断言。
10. 完整保留 `tst_cardMotion.qml` 的浅深选中、悬停终态和主题切换检查，状态颜色沿用现有 palette。
11. 不改变 `Image.PreserveAspectFit`、媒体圆角安全带、微信卡色底、来源色及键盘焦点内圈。
12. 运行 Debug Quick 构建，随后分离执行三个组件夹具、视觉宿主契约和输入/选择保护契约，证据写入新 P03m 根目录。
13. 查看四模式稳定截图，记录字体、素材、DPR、原生材质和深色官方参考缺失边界，执行 `git diff --check`，再进行两组 Verifier 与干净 Skeptic 审查。

## 验证命令与停止条件

构建：`pwsh -NoProfile -File tools/windows/build.ps1 -Configuration Debug -WithTests -WithQuick -Parallel 4`。

组件：复制 P03p 隔离 runner 到新证据根后运行 `tst_cardLightPolish.qml`、`tst_cardOuterBorder.qml`、`tst_cardMotion.qml`；宿主：运行 `cardsMatchLightReferenceGeometryAndContent`、`cardsUseTypeSpecificLayoutsAndLiteralTitles` 及既有高对比、图片、短卡、来源色、外描边契约；输入：运行稳定身份、IME、预览、窄筛选和 Compact 标题可读契约。所有运行继续使用合成数据、Hidden/offscreen/software、新 GUID profile 与独立 TEMP。

若同一问题连续三轮无法收敛，保留原始日志和失败截图，停止代码修改并把现象写入项目交接；不把离屏 DPR1 结果写成原生 Windows/DPI 验收，也不把工程候选写成官方深色逐像素完成。
