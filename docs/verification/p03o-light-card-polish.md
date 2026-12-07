# P03o 普通浅色文字与视口精修

## 范围与结论

本片承接用户认可 P03l 后的继续授权，只处理普通浅色卡片的横向留白、正文与链接字形、段落排版、正文底部渐隐，以及由同尺度对照发现的正文顶部留白。外扩选中描边归 P03p，Compact/深色精确收敛归 P03m，Windows 原生材质和真实 DPI 归 P03n，其他窗口归 P04aa。

R2 的普通浅色无标题、无就绪媒体正文顶部留白由 14 DIP 调为 11 DIP。R2 同尺度测量显示 Notes 首行墨迹 top 从 74.2902 调到 71.2784，参考为 71.5142，残差从 +2.7760 降到 −0.2357；七个正文行簇均上移 3 个源像素。后续断行仍受字体度量影响，因此本片不能宣称整卡逐字逐像素一致。

## 实施内容

- `qml/PanelTokens.qml` 将普通浅色横向 padding 从 18 调为 25；局部正文和链接优先使用可用的 Segoe UI，缺失时回退 `uiFontFamily`。正文保持 15 px、固定 19 px 行高，空行布局框只减半，不改原文、`PlainText`、双换行、UTF-16 计数、原 MIME 或稳定 ID。
- `qml/ClipboardCard.qml` 在普通浅色、非短卡、纯/富文本、无就绪媒体且没有标题或 alias 的路径使用 11 DIP 正文顶部留白；带标题、媒体、链接、短卡、Compact、深色和高对比仍走原有留白。没有移动 `Text.y`，也没有使用 transform。
- 正文溢出渐隐是固定在 `viewport` 底部的 32 DIP `Rectangle`/`Gradient`，`enabled: false`；有实际溢出且未到 `atYEnd` 时显示，滚动条保持更高 z 序，滚到底隐藏并在回顶后恢复。Books 保留真实度量换行和最多两行回退。
- `tests/quick/tst_cardLightPolish.qml` 覆盖 padding、字体、正文节奏、原文和计数、渐隐滚动、动态高度以及九组顶部留白门禁。宿主观察器只在本方法局部注册 Segoe UI Regular/Semibold，记录输入文件摘要并在 host/engine 销毁后移除；不改变全局 offscreen 字体准备器。

## 固定输入与资料

官方参考仍为 `build/p03j/references/official-panel.png`，SHA256 `2833cd4ea080c6df3b0ed2dab0489b29f97b4ca2dc692f1da5d973e15ab4ba7b`。它是官方宣传设备合成图，不是原始应用窗口、字体文件或同一 DPI 的屏幕采样。比较脚本只把每个输入的卡宽等比归一到 256，未使用全屏相似度或分别拉伸横纵轴。

修前完整提交归档 `build/p03o/committed-before-d93569e.zip` 的 SHA256 为 `c72fe48988b6f1e4e48ce98c238058debfc49b2ef6e158d16d71eb99eca78876`；最终 v3 观察器和测试输入形成的 `build/p03o/before-source-v3.zip` SHA256 为 `6a6c6b73dbe29d6eb8a03ccb9a0a7de4e50f255e39ca1880cc4955fc91fe817a`。R1 after 源归档保留，R2 `build/p03o/after-source-r2.zip` SHA256 为 `e137e4229c5f08e4756962a42d823f28fbc86df88b2e4e685166c0861a0d169f`；八项输入清单、冻结副本、ZIP 和当前文件逐项一致。R2 相比 R1 只改变 `qml/ClipboardCard.qml`、`tests/quick/tst_cardLightPolish.qml`、`qml/README.md`、`tests/quick/README.md`。

本轮真实字体输入为 `C:/Windows/Fonts/segoeui.ttf` 和 `C:/Windows/Fonts/seguisb.ttf`，摘要分别为 `704eada12961a27fd271f7d3b09e2066520e758390c1776744eff430fee30f6e` 与 `6c3fd894b19950b10c34bf64069ef821eaf2f58f959146306fee5b367472e501`。这证明候选字体在本机夹具中可用，不证明官方参考使用同一字体；Segoe UI 中的 CJK 仍可能回退微软雅黑。

## 验证记录

### 源组件红绿回归

- R2 红轮使用 `source-top-red-r2-approved/qt-results.txt`，正常退出但两项新增纯/富正文顶部断言尚未满足，结果为 **27 passed / 2 failed / 0 skipped**，13390 ms；空的 `source-top-red-r2/` 是沙箱拒绝创建进程留下的目录，不计为测试运行。
- R2 绿轮 `source-green-r2/qt-results.txt` 为 **29 passed / 0 failed / 0 skipped**，1066 ms，QWARN0；两份源测试进程均自然退出。
- 早期 source-red-r1 是沙箱阻止进程创建，source-red-r2 的包装器错误拆分 `-o` 参数，source-red-r3 暴露无效测试 PNG；这些原始记录全部保留，不能当作有效产品回归。最终 R1 修前红轮为 5/15/0。

### 正常构建与宿主契约

`build/p03o/after-build-r2/build-result.json` 记录正常 Debug Quick 构建 exitCode 0、202217 ms，二进制 SHA256 `ccabef01c03c5c7fcdb5fbf4c8696b179976340acd547dfa74ae124a89bf1dd7`。构建日志显示重新生成 QML RCC、编译资源并链接；没有把旧二进制当作 R2 结果。

`build/p03o/after-r2/run-168b0c33bf0844d4b393875c59c09030/` 的八项宿主方法为 **10 passed / 0 failed / 0 skipped**，QtTest 内 5376 ms，runner 外 8489 ms；运行二进制摘要与构建摘要一致，`forcedTermination` 为 false。登记的 app、conhost、runner、build 和两轮 source 进程在收尾核对时均已不存在，剩余观察子进程为空。宿主保留 **1 条 QWARN**（Qt 字体目录缺失），stderr 另有 **1 条同源字体 WARN**，不能写成零告警。

真实宿主还核对了原 MIME、稳定 ID、懒加载、完整 Fit 图片、计数、选择内描边、短卡、图片边缘、高对比、窄搜索和工具栏相邻保护。渐隐原图 opacity 0/1 独立重算为 1171 个变化像素、底部深色文字变亮 305 个、渐隐区域外 0 个，bounds 为 `(607,264,214,32)`；合成滚轮的 `contentY` 为 8.3046713533，直接设置到底后隐藏，回顶后恢复。终点证据是显式设置 contentY，未扩写为真实用户连续滚轮自然到底。

### 同尺度图像测量

R2 产物和可复算脚本位于 `build/p03o/comparison/results-r2/`。R2 Notes、overlay、panel 并排和整图均已查看。统一卡宽尺度下：

| 指标 | 参考 | R2 | R2−参考 |
| --- | ---: | ---: | ---: |
| Safari 相对 panel left | 305.7490 | 306.1961 | +0.4471 |
| Safari / Books footer 高度 | 55.9676 | 57.2235 | +1.2559 |
| Safari media 高度 | 144.0648 | 142.5569 | −1.5079 |
| Notes 首行墨迹 left | 14.5101 | 15.0588 | +0.5487 |
| Notes 首行墨迹宽 | 204.1781 | 205.8039 | +1.6258 |
| Notes 首行墨迹高 | 12.4372 | 14.0549 | +1.6177 |
| Notes 首行墨迹 top | 71.5142 | 71.2784 | −0.2357 |
| 常规 glyph-top median 步长 | 19.6923 | 19.0745 | −0.6178 |
| 段间 glyph-top 步长 | 26.9474 | 29.1137 | +2.1664 |
| Safari / Books 标题行数 | 1 / 1 | 1 / 1 | 0 / 0 |

R1→R2 同尺寸 ARGB 对照共有 9409 个变化像素，全部位于 Notes 卡内，卡外为 0；变化 bounds 为 `(607,150,217,146)`。这项检查证明本次顶部 margin 的影响范围，没有证明官方图整体像素相等。Notes 完整正文仍为 248 个 UTF-16 代码单元且摘要不变；首行仍为 `Paste extends system clipboard`，后续换行与官方参考不同。glyph-top 是阈值轮廓统计，不等同 baseline 或 line box。

## 独立审查与边界

R1 与 R2 均有独立 Verifier A/B 报告，R2 报告分别为 `build/p03o/reviews/verifier-a-r2.md` 和 `verifier-b-r2.md`；规格和质量均 PASS，确认新增 P0/P1/P2 及实质遗漏为 0。R1 报告保留，新增干净上下文 Skeptic 在提交前复核。

本片证据只覆盖 Windows offscreen/software、DPR1、Qt 6.11.2、合成内容与当前本机字体。官方字体、字体栅格化、原生 Windows 材质、实际显示 DPI、真实桌面焦点和真实剪贴板均未验。P03p 外扩选中描边、P03m 深色/Compact 精确收敛、P03n 原生/DPI 和 P04aa 其他表面仍是后续切片。上述边界不影响本片已验证的普通浅色局部改动，但也不应被写成全前端一比一完成。

官方资料证据更正仍见 `docs/verification/p03l-light-reference-alignment.md` 与 `build/p03o/docs/approved/official-web-crosscheck.json`；本报告没有把历史手写 JSON 当作真实 web.run 证明。
