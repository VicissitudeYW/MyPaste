# P03m Compact 与深色样式验证

日期：2026-12-08 开始，2026-12-09 收尾（Asia/Shanghai，证据目录保留 20261208）。状态：r5 最终构建、组件/宿主复验及独立审查通过，本片完成。

本片承接已完成的 P03p，只收敛普通深色和 Compact 的布局与文字节奏。用户已批准[13行设计](../superpowers/specs/2026-12-08-p03m-compact-dark-style-design.md)，实施步骤见[计划](../superpowers/plans/2026-12-08-p03m-compact-dark-style.md)。开局 HEAD 为 `f965dc052135a72cd754171c83f7e38099d545f0`，分支为 `codex/p01-windows-isolation`。本片无远程推送或发布。

## 实现与参考边界

`PanelTokens.qml` 新增独立 `compactLayout` 输入和普通/Compact 展示门控，Main 以 `root.height < 320` 提供 Compact。普通布局仍要求高度至少 320 且没有筛选压缩，因此 320–359 DIP 的筛选展开布局不会误用 Compact 字阶。`lightReferenceLayout` 原表达式保持，P03p 外描边和 ListView 安全带仍只用于普通浅色。

普通浅深共享横向/顶部/底部 25/17/26 DIP 留白、24 DIP 纵距、25 DIP 卡距、56 DIP 卡头、20 DIP 圆角与 30 DIP 工具栏。普通深色正文及链接为 15 px，正文使用 FixedHeight 19 px；普通内容使用可用的 Segoe UI，否则沿宿主字体。Compact 保持 18 DIP 留白、16 DIP 间距、36 DIP 工具栏、196 方卡及 22 DIP 同行头，正文及链接为 16 px，正文使用 FixedHeight 20 px，并保留宿主字体。两者链接均为 600 字重。

卡片将半高空行、最多九行摘要与底部溢出渐隐扩展到上述文字分支。渐隐仍要求非空正文、无就绪媒体、实际溢出且未滚到底。短卡和高对比恢复原字体、字号/行距与渐隐回退。来源色、微信底色、图片完整 Fit、安全带、选中/焦点及动效入口未改。

可用官方资料缺乏可靠的全深色整屏原图；Compact 宣传素材混用衬线正文和代码字体。15/19、16/20 以及共享深色几何属于本片明确记录的工程一致性选择，不能据此声称官方深色逐像素一致。普通浅色原有字体/换行残差沿 P03o 报告保留。

## 隔离与源码对应

证据根为 `build/p03m/approved-20261208/`，所有 runner 均新建于该忽略目录；旧 P03p 四个 helper 的 SHA 保持。构建由 `run-build.ps1` 包装项目正常入口：

```powershell
pwsh -NoProfile -File tools/windows/build.ps1 -Configuration Debug -WithTests -WithQuick -Parallel 4
```

每次构建保存 696 项已跟踪源码及 CMake/资源输入闭包、manifest、构建前后摘要、完整 stdout/stderr、二进制和契约对象文件副本。九项强制输入包含三个业务 QML、三个组件夹具、ApplicationContracts.cpp、qml.qrc 与 CMakeLists.txt。构建前后冻结项和副本均核对一致；这不表示忽略目录内工具或未跟踪管理文档包含在该源码闭包内。

运行只使用合成条目、Hidden/offscreen/software、新 GUID profile 和独立 TEMP，不使用真实历史/配置、系统剪贴板或物理输入。QPA 配置为 `offscreen:configfile=build/p03m/approved-20261208/capture-offscreen.json`，虚拟屏 1600×900、DPR1；独立窗口尺寸由夹具明确设置。根 MPaste.exe、已有 qml.qrc 脏改动、P15p/P17c CSV 和两份 P07a 文档共六项保护摘要在 `initial-state.json`，不纳入本片暂存。

四模式类型夹具局部注册本机 Segoe UI 字体并记录 SHA，宿主销毁后释放。保留真实共享 Timer 触发断言后停止 Timer，将复制/展示时间固定为 2026-12-07 08:00/09:00 UTC；六卡时间均为“1 小时”。root→list 依次 polish、forceLayout，最后通过正常选择入口固定首卡及稳定 lead，再定位首端。六卡完整可见阈值仍为卡宽/高减 0.5 DIP，普通浅色外描边同样要求完整可见。

## 构建与组件结果

| 阶段 | 实际结果 | 时间与证据 |
| --- | --- | --- |
| `before-build-r1` | 正常 Debug Quick exit0；696 输入保持 | 286596 ms；旧业务 QML、新类型观察器初版；二进制 SHA `8C4418F38BD2436DB5BE690A283EDB04C1DC35A2DCF98CD5F4B26209C7ECBD67` |
| `before-types-r1` | 单类型方法含初始化/清理 3/0/0 | runner 6928 ms；baseline 仅跳过新增数值目标 |
| `source-light-red-r1` | QPA 启动异常，无 Qt totals | exit −1073740286，1310 ms；绝对 D: 配置路径被 QPA 冒号选项分割；原日志保留 |
| `source-light-red-r2` | 25 PASS / 8 FAIL / 0 SKIP | Qt 内 19830 ms / runner 21503 ms；新增深色/Compact 目标及缺失模式输入产生红测 |
| `source-light-green-r1` | 32/1/0 | Qt 内 7456 ms / runner 9241 ms；Compact 误用 255 方卡、不发生溢出，原渐隐失败保留 |
| `source-light-green-r2` | 子进程启动前被沙箱本地管道拒绝 | 15 ms；process=null、counts=null，不计为业务测试结果 |
| `source-light-green-r3` | 33/0/0，QWARN0 | 改为实际 196 方卡后，Qt 内 1262 ms / runner 2899 ms；获准执行路径，输入保持、自然退出 |
| `source-outer-green-r1` | 6/0/0，QWARN0 | Qt 内 148 ms / runner 851 ms；外描边门控与视口保护 |
| `source-motion-green-r1` | 22/0/0，QWARN0 | Qt 内 3893 ms / runner 5781 ms；浅深选中、悬停终态与减少动画保护 |
| `after-build-r1` | 正常 Debug Quick exit0；696 输入保持 | 285688 ms；SHA `51087B0B762890E55D2603C38AD6CD8CC4C56E20F86B934473697B49DA34F890`，含链接标题观察器修正 |
| `after-build-r2` | 观察器捕获“内存不足”后中断构建，不能验收 | 194892 ms；根进程 exit−1、forcedTermination=true；696 输入及副本保持，生成的 EXE 无有效 MZ/PE 头 |
| `after-build-r3` | 正常入口自然 exit0，但增量跳过链接，产物仍无效 | 27556 ms；坏 EXE SHA 与 r2 相同，宿主随后无法启动；该 exit0 不计作最终有效构建 |
| `after-build-r4` | 正常入口实际重链接、自然 exit0；696 输入及副本保持 | 204485 ms；SHA `B48D9980EFA9279FB3192E86AA2FB4228D0A3BA89F70717FA7A00922E67EC5DB`，MZ/PE、offset128、20段有效，恢复后的宿主运行通过；尚不含随后审查发现的短图片标题修复 |
| `source-photo-short-red-r1` | 34/3/0，准确复现短图片标题字号遗漏回退 | Qt 内1496 ms / runner2987 ms，QWARN0；普通深色与 Compact 浅深三行失败 |
| `source-photo-short-green-r1` | 同夹具37/0/0，QWARN0，自然exit0 | Qt 内1614 ms / runner3075 ms；仅修正图片标题字号绑定 |
| `source-outer-final-r2` | 沙箱在启动 Qt 前拒绝本地进程管道 | 15 ms；process=null、counts=null，原件保留 |
| `source-outer-final-r3` | 6/0/0，QWARN0，自然exit0 | Qt 内164 ms / runner860 ms；输入保持 |
| `source-motion-final-r2` | 22/0/0，QWARN0，自然exit0 | Qt 内3874 ms / runner5527 ms；输入保持 |
| `after-build-r5` | 最终正常入口生成RCC、重编资源对象并实际链接，自然exit0 | 252768 ms；696输入及副本保持，SHA `DC0B223DE52ED783E3D825C4E994FEB0D2A11D12CD18566AB851058C134469AA`；164965215字节、x64 MZ/PE、offset128、20段 |

before-r1 与 after-r1 保留编译诊断。after-r1 的 stderr 有 7 条 compiler warning：五条旧日期 API 弃用、两条旧测试计数的 narrowing；stdout 有 1 条 MPasteWidget AutoMoc warning。after-r2 重编 ApplicationContracts.cpp 时出现同七条 warning，源码行号随夹具增加移动；r4 复用该对象完成实际链接，stderr 为 2 字节空行、无非空诊断，stdout 仍有一个 AutoMoc warning 块与两条可选 Vulkan 头文件缺失提示。r4 没有重新编译对象，不能用当轮 compiler warning0 抹去 r2 的七条编译告警。组件 QWARN0 也不能代替宿主 stderr 检查。

### 中断链接与增量构建恢复

after-build-r2 的异常发生于外层观察器主 try 内；它只保存 Exception.Message，缺少类型/堆栈，finally 随后强制结束仍活跃的根进程及本轮后代。原日志停于 Linking，没有捕获编译器/链接器 error；因此无法确定链接器原本会如何自然结束。事后系统只读查询显示可用虚拟内存 1,561,652 KB，但不是异常瞬间的采样。高频 CIM 枚举是候选压力来源，缺少实测计数和堆栈，不能认定为唯一原因。完整诊断见 `evidence/diagnostics/build-r2-observer-analysis.json`。

相同入口 r3 未修改源码或参数，自然 exit0，却将中断留下的较新 EXE 当作已完成目标；没有实际重链接。`after-visual-r2` 在 Process.Start 处以“文件或目录损坏且无法读取”失败，19 ms、process=null、counts=null，没有执行 Qt 测试。只读 PE 解析证实 r2/r3 的 144,014,456 字节文件开头及 PE 签名全零；该次构建入口通过不代表产物有效。

已核对源/目标绝对路径均在仓库内，以无覆盖 Move-Item 将坏文件原字节保存在 `incomplete-link-r2/MPaste.exe`，SHA `17399CA10837ABFC8ADF0E625FA0D0443A456AB768E7D8C122A9A9DE954A3B73` 保持。随后 r4 由相同正常入口补回缺失目标，日志实际出现 Linking、MPaste 完成和最终 100% 行。独立保全审计确认 r2/r3/r4 各 696 项 path+SHA 完全相同，r4 对象 SHA `12C5877432576D72668B2A507A353354E3C9694988DB6185ED50CBF87C675E5A` 与 r2 保持。本轮没有修改业务/夹具以绕过构建问题，也没有改动观察器。r2 的17个登记后代中2个被清理终止，r3的9个及r4的15个登记后代自然退出；均无登记残留。根日常 MPaste.exe 保持原摘要。

精确组件命令：

```powershell
pwsh -NoProfile -File build/p03m/approved-20261208/run-source.ps1 -Label source-light-green-r3 -Fixture tst_cardLightPolish.qml
pwsh -NoProfile -File build/p03m/approved-20261208/run-source.ps1 -Label source-outer-green-r1 -Fixture tst_cardOuterBorder.qml
pwsh -NoProfile -File build/p03m/approved-20261208/run-source.ps1 -Label source-motion-green-r1 -Fixture tst_cardMotion.qml
```

## 宿主精确筛选与首轮结果

视觉组九方法：

```powershell
pwsh -NoProfile -File build/p03m/approved-20261208/run-contracts.ps1 -Label after-visual-r1 -Filter cardsMatchLightReferenceGeometryAndContent,cardsUseTypeSpecificLayoutsAndLiteralTitles,cardDisplayMetadataDoesNotExposeUrlsOrLoadMime,quickHighContrastPaletteMapsAndRestores,photoCardsKeepThumbnailEdgesAtDifferentHeights,shortCardsKeepHeaderTimeAndBodyVisible,normalPhotoCaptionAndSwatchesRemainReadable,sourceApplicationCardsUseStableAccessibleBrandTint,quickSelectedCardOuterBorderKeepsViewportOwnership
```

输入组七方法：

```powershell
pwsh -NoProfile -File build/p03m/approved-20261208/run-contracts.ps1 -Label after-input-r1 -Filter quickSelectionRangesFollowStableDisplayedIdentities,quickSelectionKeysRespectTextFocusImeAndPopupScope,quickEditKeysUseStableItemTargets,quickEditKeysRespectFocusImeAndSelection,quickSpaceOpensReadOnlyPreviewAndRestoresCardFocus,quickNarrowSearchFiltersRemainReadableAndKeyboardReachable,toolbarSelectedBoardTitlesStayReadableInCompactSearchLayout
```

`after-visual-r1` 总计 9/2/0（含初始化/清理），Qt 内 24540 ms / runner 27694 ms，exit2；四模式新目标、普通浅色参考、元数据/MIME、高对比、完整 Fit、短卡和 P03p 均通过。QWARN2 均为字体目录警告，stderr 另有启动字体 WARN。`after-input-r1` 为 9/0/0、Qt 内 5129 ms / runner 8273 ms，exit0；记录 133 条生命周期/null 绑定类 QWARN，stderr 另有字体 WARN。这 133 条与 P03p 记录同类，但本片未逐条证明其存量归属。

两项视觉失败的根因和旧二进制对照：

1. `normalPhotoCaptionAndSwatchesRemainReadable` 在普通浅色图片的未聚焦左内边探针失败。探针位于卡片左内 5 DIP、纵向中段，全宽图片覆盖该处，原断言却把卡底 `previewWell` 当实际底色。聚焦前景像素已通过，P03p 外描边/内选中边未覆盖该探针。
2. `sourceApplicationCardsUseStableAccessibleBrandTint` 在 detach/hide 后读取 headerFill 的 effective visible，得到 false；这与普通卡头自己的绑定值不同，原夹具前提无效。

固定旧二进制运行 `before-adjacent-r2` 同两方法，准确复现两项相同失败，2/2/0、Qt 内 19270 ms / runner 20353 ms，QWARN0。首个 `before-adjacent-r1` 因复制 exe 旁缺失 Qt 路径配置、QML imports 不可用而无效，2/2/0、Qt 内108 ms，不能作为同症状对照；随后只复制原 `build/qt.conf`（绝对同 kit Prefix），旧 exe SHA 保持，记录见 `before-runtime-config.json`。本片只修正两处夹具前提，不调整业务颜色或放宽像素/可见性阈值。

### 重链接后的同二进制宿主复验

`after-visual-r3` 复用上方九方法精确 filter，包含初始化/清理共 **11/0/0**，exit0，Qt 内15881 ms / runner18640 ms。`after-input-r2` 复用上方七方法 filter，共 **9/0/0**，exit0，Qt 内3809 ms / runner5410 ms。二者 binarySha256 均为 r4 的 `B48D9980…EC5DB`、baseline=false；视觉宿主88424及conhost3076、输入宿主67024及conhost54660均自然退出。视觉 QWARN2 为字体目录告警，输入 QWARN133 为生命周期/null 绑定类告警，两组 stderr 另各有一个字体目录 WARN；不作零告警或逐条存量归属结论。原始 r1 失败与 r2 启动失败保留。

修正后的焦点探针 JSON 共32项（浅深各八卡、聚焦/失焦），16项聚焦的最小前景命中9，16项失焦的前景命中均0、最小底色命中18，均超过原4像素阈值。照片探针完整落于 Ready 图片的 painted 和可见矩形内：两主题聚焦均为9前景/9图片底色，失焦均为0前景/18图片底色，预期底色 `#60a49c`。四张照片聚焦/失焦截图已实际查看；浅色外选中描边保留，内焦点线随焦点消失。品牌方法的12条 qInfo 显示两主题、普通/Compact、三种微信别名均 card=true、surface=true，headerFill 随普通true/Compact false切换。明细为 `final-host-observations-r3.json`，原件为视觉 profile 中的 `p03m-inner-ring-probes.json` 和 application-contracts.txt。

```powershell
pwsh -NoProfile -File build/p03m/approved-20261208/run-build.ps1 -Label after-build-r4
pwsh -NoProfile -File build/p03m/approved-20261208/run-contracts.ps1 -Label after-visual-r3 -Filter cardsMatchLightReferenceGeometryAndContent,cardsUseTypeSpecificLayoutsAndLiteralTitles,cardDisplayMetadataDoesNotExposeUrlsOrLoadMime,quickHighContrastPaletteMapsAndRestores,photoCardsKeepThumbnailEdgesAtDifferentHeights,shortCardsKeepHeaderTimeAndBodyVisible,normalPhotoCaptionAndSwatchesRemainReadable,sourceApplicationCardsUseStableAccessibleBrandTint,quickSelectedCardOuterBorderKeepsViewportOwnership
pwsh -NoProfile -File build/p03m/approved-20261208/run-contracts.ps1 -Label after-input-r2 -Filter quickSelectionRangesFollowStableDisplayedIdentities,quickSelectionKeysRespectTextFocusImeAndPopupScope,quickEditKeysUseStableItemTargets,quickEditKeysRespectFocusImeAndSelection,quickSpaceOpensReadOnlyPreviewAndRestoresCardFocus,quickNarrowSearchFiltersRemainReadableAndKeyboardReachable,toolbarSelectedBoardTitlesStayReadableInCompactSearchLayout
```

## 四模式帧与对比

首轮 after 原件位于：

```text
build/p03m/approved-20261208/after-visual-r1/run-f04fb8009eee4f2590a8f3e24d43fb1b/profile-78546cd43cb2457c98ea08ebdf6dbae4/artifacts/
```

四张 `p03m-types[-compact]-{light,dark}.png` 已实际查看，JSON 的捕获缩放 X/Y 均为 1，首卡 current=0、atXBeginning=true，稳定 lead 为 text。实际数值：

| 模式 | 卡片/卡头 DIP | 正文 px/行高 | 正文与链接字体 | 可见链接 px/权重 | 外描边 |
| --- | --- | --- | --- | --- | --- |
| 普通浅色 | 247方卡 / 56 | 15 / Fixed19 | Segoe UI | 15 / 600 | 第一卡开启 |
| 普通深色 | 247方卡 / 56 | 15 / Fixed19 | Segoe UI | 15 / 600 | 关闭 |
| Compact 浅色 | 196方卡 / 22 | 16 / Fixed20 | Microsoft YaHei UI | 16 / 600 | 关闭 |
| Compact 深色 | 196方卡 / 22 | 16 / Fixed20 | Microsoft YaHei UI | 16 / 600 | 关闭 |

before 实际普通深色为 256 方卡/48 卡头、正文17/比例1.3、可见链接19/700；Compact 为196/22、正文17/比例1.3、可见链接19/700。普通浅色为247/56、15/Fixed19，保持原值。

初版 before 观察器的 `linkTitle` 字段误取隐藏 caption：普通浅深及 Compact 均记录了不可见的 17/600 项。实际可见“阅读清单”已在同卡 `texts` 数组完整记录；比较工具保留 raw 差异，并独立选择非空可见且完整位于 viewport 的唯一标题。JSON v1 没有序列化 textFormat，离线工具不伪造该字段，PlainText 由冻结 QML 和修正后的宿主观察器证明。此错误只改观察器，不覆盖 before 原件。

`comparison-r1/summary.json` 比较单类型 before 与组内 after，普通浅色有5736个变化像素（0.92636%），全部位于三个44×44来源图标 ROI，每个1912，ROI外0；before 的 Safari/Photos/Explorer 为 S/P/E，after 为之前普通浅色参考方法留下的绿线/蓝环/黄线合成来源缓存。归因见同目录 `light-source-icon-diagnostics.json`。这次比较不能声称整图像素保持。

随后用保存的旧二进制按与 after 相同的前序 `cardsMatchLightReferenceGeometryAndContent,cardsUseTypeSpecificLayoutsAndLiteralTitles -Baseline` 捕获 `before-types-context-r1`，4/0/0、runner3096 ms。`comparison-context-r1/summary.json` 确认普通浅色 PNG 完全相同，changedPixels=0；11项 raw 数值差全部来自旧 linkTitle 观察器修正，除此之外数值差0，实际可见标题数值/文字差0。相同对照下，普通深色变化88154像素（14.2368%）、Compact浅色7228（1.67315%）、Compact深色9086（2.10324%）。这些像素计数描述本地改动量，不能衡量与官方深色图的相似度。

r4 二进制的四张 after 图已重新实际查看，位于：

```text
build/p03m/approved-20261208/after-visual-r3/run-c7d61490cab448b896bc6cf57884bf8a/profile-312fd6bfb52241d09fe2deca29102495/artifacts/
```

`comparison-final-r3/summary.json` 使用同一个 `before-types-context-r1`，普通浅色再次为0变化像素，排除旧 linkTitle 观察器后几何差0、实际可见标题数值/文字差0；深色与 Compact 三种变化像素计数与上段完全相同。完整比较保留 raw 差异，没有覆写 before。比较输入的路径和 SHA 保存在 summary 自身，视觉组整体11/0/0另见对应 contracts-result.json。r4 源码副本696/696、五项业务/夹具当前字节、六项保护6/6和 exe/object 副本核对结果见 `final-build-preservation-r4.json`；管理文档在构建完成后继续收尾，构建时的冻结与运行时二进制身份分别保留。

```powershell
pwsh -NoProfile -File build/p03m/approved-20261208/compare-observations.ps1 -BeforeDirectory build/p03m/approved-20261208/before-types-context-r1 -AfterDirectory build/p03m/approved-20261208/after-visual-r3 -Label comparison-final-r3
```

## 官方 API 交叉核对

已通过 Context7 `/websites/doc_qt_io_qt-6` 查询 Text.FixedHeight/lineLaidOut、ensurePolished 与 ListView.forceLayout/positionViewAtBeginning，并真实拉取 Qt 6.11 官方页面及网页搜索交叉核对。原始 HTML、HTTP200 和摘要位于证据根 `docs/`。Context7 无独立6.11索引，提供 current；官方6.11 URL 页面标题为6.11.3，本机 kit 为6.11.2，此 patch 差异已记录，没有升级依赖。

- [Qt Text](https://doc.qt.io/qt-6.11/qml-qtquick-text.html)：FixedHeight 单位为像素，PlainText/StyledText 支持 lineLaidOut，line.height 可调。
- [QQuickItem](https://doc.qt.io/qt-6.11/qquickitem.html)：ensurePolished 同步执行待处理 polish，适用于布局值读取前。
- [ListView](https://doc.qt.io/qt-6.11/qml-qtquick-listview.html)：forceLayout 应用待处理布局，positionViewAtBeginning 考虑 header/footer，不用手工凑 contentX。

## 最终复验、审查与交接

两处夹具前提修正已由 r4 及最终 r5 二进制验证。独立 Verifier A 首审指出一个本片新增 P2：就绪图片的别名标题直接使用 `tokens.cardTextSize`，遗漏短卡字体回退；普通深色短图片标题变为15，Compact短图片标题变为16，原值为17。新四模式 `test_photoCaptionPreservesShortFallbacks` 先复现34/3/0（Qt内1496ms/外2987ms，QWARN0），失败精确为上述三行；仅将图片标题绑定为已有 `card.textPixelSize` 后，同夹具37/0/0、自然exit0、Qt内1614ms/外3075ms、QWARN0，包含短卡→高对比→恢复→完整卡的过渡。普通浅色短卡维持既有15，非短普通与Compact仍为15/16，原alias与PlainText保持。首审FAIL与定向复审分别留存，不将首轮通过当作此缺口已覆盖。

最终 r5 正常构建自然exit0、252768ms，日志明确包含RCC生成、资源对象编译和实际Linking。独立保全 `final-build-preservation-r5.json` 核对冻结副本696/696、当前五项代码5/5、六保护6/6、EXE/object副本和有效PE；r4→r5恰有ClipboardCard及新增组件测试两项SHA变化，其余694项保持。16个登记构建后代全部退出，无清理终止或登记残留。stderr为2字节空行，stdout有一个AutoMoc warning块及两条Vulkan可选头提示；契约对象仍复用r2编译结果，其七条既有编译告警保留。

同一最终二进制上，`after-visual-r4` 九方法含初始化/清理共 **11/0/0**、Qt内16205ms/外18921ms；`after-input-r3` 七方法共 **9/0/0**、Qt内4163ms/外5870ms，均exit0、baseline=false。视觉宿主94452/conhost14320、输入宿主80996/conhost12136自然退出。视觉QWARN2、输入QWARN133，stderr各另有一条字体目录WARN；不声称零告警或133条均已逐条证明存量。

最终32探针保持聚焦最小9前景、失焦全部0前景且底色最小18；12条品牌日志的card/surface均有效可见，卡头普通true/Compact false。最终四模式PNG已实际查看，原件位于：

```text
build/p03m/approved-20261208/after-visual-r4/run-0564a97fea8149d7803cc74ef93f3523/profile-75fea7046e114438ad78acb0348fb43b/artifacts/
```

`comparison-final-r4/summary.json` 保存16项输入路径及SHA绑定。同前序普通浅色PNG为0变化像素，排除旧linkTitle观察器差异后几何0、实际可见标题文字/数值0；深色88154、Compact浅色7228、Compact深色9086变化像素，与r4一致。这些计数只表示本地改动量。

最终复验精确入口（视觉/输入filter沿上方完整列表，仅换Label）：

```powershell
pwsh -NoProfile -File build/p03m/approved-20261208/run-build.ps1 -Label after-build-r5
pwsh -NoProfile -File build/p03m/approved-20261208/run-source.ps1 -Label source-photo-short-green-r1 -Fixture tst_cardLightPolish.qml
pwsh -NoProfile -File build/p03m/approved-20261208/run-source.ps1 -Label source-outer-final-r3 -Fixture tst_cardOuterBorder.qml
pwsh -NoProfile -File build/p03m/approved-20261208/run-source.ps1 -Label source-motion-final-r2 -Fixture tst_cardMotion.qml
pwsh -NoProfile -File build/p03m/approved-20261208/compare-observations.ps1 -BeforeDirectory build/p03m/approved-20261208/before-types-context-r1 -AfterDirectory build/p03m/approved-20261208/after-visual-r4 -Label comparison-final-r4
```

独立 Verifier A 的首审 `reviews/verifier-a-r1.*` 保持规格/质量FAIL；修后 `verifier-a-r2.*` 为规格/质量PASS，唯一P2已关闭，新增及未关闭0项。Verifier B 的 `verifier-b-r1.*` 为规格/质量PASS、确认及未关闭0项，独立核对696份源码副本、六保护和比较16项输入绑定。干净上下文 `reviews/skeptic-r1.*` 最终规格/质量PASS，确认新增、夸大及未关闭实质问题0项。

`update_plan` 工具不可用，根 CSV 跟踪并在全DONE后移除。用户要求本片尽快收尾并决定后续重构，本轮结束切片开发，重构范围另定；P03n原生材质/物理DPI保持暂停，P04aa与P14n保留为未完成交接项。本片离屏DPR1结果不代表原生Windows或官方深色逐像素验收。
