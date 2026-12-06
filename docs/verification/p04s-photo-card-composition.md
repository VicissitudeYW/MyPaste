# P04s 图片卡叠层标题与扩大缩略图

2026-12-07 在 `D:/Projects/Cpp/MyPaste` 实施，基线 `d81169f`。冻结 Paste Compact 参考图中的照片以图片为主，本片扩大已有缩略图，并把类型、相对时间、置顶与来源图标放到同一个固定标题叠层。保留 P04b 对已塑形缩略图完整四边的要求。

图片 Ready 后使用 8 DIP 内边距，以缓存图的 `implicitWidth/implicitHeight` 比例分配自然高度，继续使用 `Image.PreserveAspectFit`。内容按实际隐式高度滚动，普通图片标题为白字与 `#bf000000` 背板，高对比配对 `tokens.card`、`tokens.ink` 与 `tokens.muted`。原唯一 `cardDragHandle` 移到根层，普通卡片通过原位置占位保持布局。图片就绪后隐藏分隔线，说明文字使用原正文色并随内容滚动，来源文字固定在底部。

8 DIP 留边、标题的 6/12 DIP 偏移、背板外扩 4 DIP 及 6 DIP 圆角均为工程选择。缓存图与卡片比例不同会留下底部空间，固定标题覆盖图片的部分内部像素。短卡的图片和说明通过滚动分别查看。

## 实际构建与运行

两轮均执行 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 2 -BuildDirectory build`，Quick Debug 均 exit 0。第一轮约 184.8 秒，第二轮约 174.4 秒。日志均含 5 条既有 QDateTime 弃用和 2 条既有计数窄化警告。第一轮日志及输入清单保存在 `build/p04s/round1/`，第二轮保存在 `build/p04s/`。

统一使用 Hidden/CreateNoWindow、offscreen/software、全新 GUID `--test-profile`，系统剪贴板与桌面集成关闭。精确 FILTER 复用五个既有方法。

```text
cardsUseTypeSpecificLayoutsAndLiteralTitles,
photoCardsKeepThumbnailEdgesAtDifferentHeights,
normalPhotoCaptionAndSwatchesRemainReadable,
shortCardsKeepHeaderTimeAndBodyVisible,
quickHighContrastPaletteMapsAndRestores
```

实际环境值为上述名字以逗号连接成一行。第一轮为 6 PASS / 1 FAIL / 0 SKIP、30813 ms，高对比合并像素检查在首个组合失败，其他四方法通过。首轮未保存失败高对比帧，也没有逐项探针计数，原日志无法单独归因失败探针。

宿主在 `visibleChanged` 后排队校正窗口矩形。第二轮在图片 Ready 后记录实际尺寸，再恢复并确认夹具预设尺寸及末卡完整横向可见。日志记录校正后的窗口为 768×360，列表宽 716，内容宽 854.16，末卡宽 203.04、可见宽 64.88。恢复 1100×360 后列表宽 1048，末卡可见宽 203.04。原高对比像素探针、阈值与断言继续执行。若像素检查再次失败，guard 会保存已抓取的帧及几何。

最终五方法含初始化和清理共 **7 PASS / 0 FAIL / 0 SKIP、11663 ms**。最终 profile 为 `build/p04s/contracts-3d9be416b7ac407684c448a2ac95d6e6`，二进制 SHA-256 为 `42D62C7BE7537FB3C682B219034EE19CED6B56E324F55354DE808E510C97BB20`。两轮 stderr 均记录工具链 `lib/fonts` 目录缺失提示，实际画面使用宿主已注册字体。

## 已核对的行为与画面

- 浅深主题类型卡检查图片左、顶 8 DIP、图宽为卡宽减 16 DIP、唯一标题位于图像范围、背板可见与分隔线隐藏。其他类型继续检查标题基线、间距、来源图标与元信息。
- 238 DIP 卡宽下，图宽为 222 DIP，高度按 256×180 缓存图比例计算。常规图逐边检查四种颜色，长图检查上下两条实际颜色边缘，保留 RGB 每通道差小于 20 的原条件。浅深主题与 240/104 DIP 高度均覆盖，采样通过滚动揭示到视口约 85% 处，标题位置与时间宽高保持固定。
- 图片说明保留 PlainText 和完整可见条件，类型、时间及回退图标使用白色。原颜色卡对比度与键盘焦点内圈像素继续检查。
- 高对比复用两套系统色板与浅深主题矩阵，图片背板、正文、类型、时间及来源均检查实际像素和属性，关闭高对比后核对普通叠层色恢复。原始 MIME 精确断言保留。
- 文本短卡继续执行原正文、滚动、共享时间与重显相邻断言。

最终 artifacts 有 16 张 PNG 和 1 份 QtTest 文本。主流程查看了类型卡浅深色、高对比浅深色，以及普通浅色104/深色240、长图深色104/浅色240，共 8 张最终 PNG。四边像素通过分边滚动取样，短卡保存帧对应最后一次滚动位置。

两轮宿主 PID 17136、26192，以及观测到的 conhost PID 74908、73824 均已退出，runner 的剩余观测子进程与临时目录列表为空。322 个构建输入在各轮构建前后摘要一致。五条原有保护路径摘要一致，记录见 `inputs-before.json`、`inputs-after.json`、`protected-after.json` 和 `process-check.json`。首轮 profile、二进制摘要、运行日志和 322 路径摘要保留在原 profile 及 `round1/`，首轮二进制本体由后续构建替换。

## 独立审查

两组独立 Verifier 与干净上下文 Skeptic 均为规格 PASS、质量 PASS，P0–P3 确认新增缺陷和未关闭问题均为 0 项。三份审查均未重建或运行应用，独立重算最终 322 个输入与五条保护摘要，并核对原像素阈值和运行日志。Skeptic 另查看四张最终 PNG，报告分别见 `build/p04s/verifier-layout.md`、`verifier-evidence.md` 与 `skeptic.md`。

长图的透明留边断言精确覆盖生成夹具左侧单点 alpha，实际帧覆盖上下颜色边缘。两侧透明留边的对称关系另由缓存图居中逻辑静态核对。首轮具体失败探针、固定叠层上的实际选择与拖动及下述原生边界继续保留。

## 文档依据与验收范围

Context7 查询当前 Qt Image 与 Layout 文档，6.11.2 没有独立索引。工具环境未提供独立 Web Search 工具，随后直接读取 Qt 6.11 官方两页，均 HTTP 200，当前页标题为 6.11.3。本机工具链保持 6.11.2，记录见 `build/p04s/official-docs.json`。[Image](https://doc.qt.io/qt-6.11/qml-qtquick-image.html) · [Qt Quick Layouts](https://doc.qt.io/qt-6.11/qtquicklayouts-overview.html)

本片覆盖单机合成内容与离屏软件渲染。加载失败或异步 Ready 切换、来源图标从 Error 切回 Ready、强制长文本省略及真实外部拖放没有新增动态注入。原生 DWM、多显示器、系统 DPI、高对比系统切换及桌面焦点仍按 P03/P04 总项保留。
