# P03p 普通浅色选中外描边与裁剪所有权

2026-12-08 续查已恢复正式 Quick Debug 构建，并完成新增宿主契约和两组相邻回归。最终第三轮构建 exit 0；精确宿主 3/0/0、行为相邻 8/0/0、视觉相邻 9/0/0。首尾截图均在布局稳定后的 900×380 离屏窗口生成，完整外描边未被裁切。两组独立 Verifier 与干净上下文 Skeptic 均规格/质量 PASS，确认新增实质缺陷、证据夸大及未关闭问题均为 0。

## 实施范围

- `qml/ClipboardCard.qml` 将根项裁切关闭，把原视觉内容归入仍负责裁切的 `cardSurface`。普通浅色 current 或 multi-selected 时增加向外扩展 2 DIP 的强调描边；原卡片内描边、状态宽度及动画目标保留。
- `qml/Main.qml` 增加布局槽 `cardListSlot` 和最终裁切项 `clipListViewport`。普通浅色 viewport 四边外扩 2 DIP，ListView 同量内缩，保持原 ListView 尺寸、直接卡片 delegate、spacing、attached scrollbar 及键盘处理路径。其他主题的外扩量为 0。
- `tests/quick/tst_cardOuterBorder.qml` 直接导入真实卡片与 tokens，覆盖浅色 current、多选及未选状态、Compact/深色/高对比门控、首尾端点几何。
- `tests/quick/ApplicationContracts.cpp` 增加 `quickSelectedCardOuterBorderKeepsViewportOwnership`，检查真实 `QuickPanelHost` 的层级、裁切所有权、scrollbar、current/multi、首尾真实方向键及焦点。完整外描边与全部裁切祖先和窗口求交后的可见矩形仍须一致，容差未放宽。
- 本次续查没有再修改生产 QML；只修正宿主夹具的布局、滚动原点、稳定 selection lead 前置条件及证据采集。

## 最终验证

证据根为 `build/p03p/resume-20261208/`。下表 QtTest 计数含初始化和清理，未运行默认全套。

| 范围与证据目录 | 结果 | 时间与告警 |
| --- | --- | --- |
| `source-outer-r1/`：`tst_cardOuterBorder.qml` | 6 PASS / 0 FAIL / 0 SKIP | 153 ms |
| `source-light-r1/`：`tst_cardLightPolish.qml` | 29/0/0 | 1362 ms |
| `source-motion-r1/`：`tst_cardMotion.qml` | 22/0/0 | 3857 ms |
| `build-r3/`：正常 Quick Debug 入口 | exit 0；五项关键输入摘要保持 | 243207 ms；有 AutoMoc、Qt 弃用及类型收窄 warning |
| `host-r3/`：新增精确宿主方法 | 3/0/0 | Qt 内 727 ms / runner 外 32926 ms；QWARN 0，stderr 另有字体目录 WARN 1 条 |
| `adjacent-behavior-r3/`：六项行为相邻方法 | 8/0/0 | Qt 内 3812 ms / 外 4964 ms；QWARN 133，stderr 另有字体目录 WARN 1 条 |
| `adjacent-visual-r3/`：七项视觉相邻方法 | 9/0/0 | Qt 内 4636 ms / 外 5890 ms；QWARN 1 条字体目录，stderr 另有字体目录 WARN 1 条 |

第三轮二进制 SHA-256：`7A0E6B7C06EE1B8645BE2E076369C28C16247144A09F1363927B76BA1DC5484D`。三次最终宿主记录的二进制摘要均与其一致。构建来源为 `codex/p01-windows-isolation`、基线 `a800ef4479fd517745aa7dc0ba1d4db91a204d05` 上包含本片未提交改动的工作树。`build-r3/source/` 保存五项关键输入原件，`source-manifest.json` 与 `build-result.json` 记录摘要、退出码、时间和新对象；这不是整个仓库全部构建输入冻结的声明。

三个最终宿主均使用 Hidden/offscreen/software、新 GUID profile、独立 TEMP、显式 Qt 插件目录。宿主及各自观察到的 conhost 均自然退出，未强制终止；没有请求系统剪贴板或物理输入。根目录 `MPaste.exe`、既有 `qml.qrc`、P15p/P17c CSV 的初始保护摘要保持。`final-protection-process-audit.json` 另记录本轮七个登记宿主的后续身份检查及四项保护文件摘要。

## 原构建阻塞的证据修正

原交接把后期 exit 1 无诊断记录概括为整个编译过程。续查保留全部日志和 `initial-source/` 后，区分了不同阶段：`build/p03p/direct-compile.txt:38` 曾真实报错，将 `QQuickItem` 当作 ListView 调用 `itemAtIndex()`；后续 `direct-compile-r2.txt`、`exact-compile-r3.txt` 只含 warning，且曾生成对象。`link-verbose-r1.txt` 曾在链接处 silent exit 1。“无诊断”不能概括所有历史调用。

沙箱内最小 `ProcessStartInfo` 编译探针明确遇到 `\\.\pipe\LOCAL\dotnet_*` 访问被拒；同一脚本在获准的外部执行环境中，两组最小编译均 exit 0。继承 PATH 与显式 manifest PATH 的对象 SHA 相同，因此不能认定 PATH 是旧阻塞的唯一根因，也没有依据要求重装 MinGW。旧二进制和对象早于最终源码，本次没有拿它们充作新验证。

正式 `tools/windows/build.ps1` 读取既有工具链 manifest 并注入环境。续查三轮均正常完成编译和链接：build-r1 exit 0 / 315420 ms，build-r2 exit 0 / 254931 ms，build-r3 exit 0 / 243207 ms。已证明当前正式执行路径可用；不能反推每次旧失败的唯一原因。

## 宿主首红、布局收敛与最小修正

1. `host-r1/` 精确筛选真实结果 2/1/0，19395 ms，首红为 `contentX == 0`。Qt ListView 允许 delegate 尺寸变化后保留非零 origin；R2 与 R3 的实际首端都是 `contentX=originX=-596`、`atXBeginning=true`。夹具改为 `forceLayout()`、`positionViewAtBeginning()` 和实际端点状态，不修改生产滚动逻辑。
2. 末端准备原先仅改 `currentIndex`，没有同步稳定 selection lead。现在通过生产 `chooseSelectionItem` 选择倒数第二项，再真实派发 Right，核对末项身份、`atXEnd` 与键盘焦点。
3. `host-r2/` 为 3/0/0，但首帧窗口虽为 900×380，viewport/list 仍为 1506/1502 宽；后续帧才收敛为 838/834。R2 首帧不计为固定窗口验证。`QTRY_VERIFY(captureEndpoint(...))` 还会重复求值，导致重复端点记录。R3 对 root→list 祖先执行 `ensurePolished()`，等待 viewport 完整位于实际窗口中，并把等待非空帧与单次持久化分开。
4. `adjacent-visual-r2/` 为 8/1/0、21753 ms，旧 `cardsMatchLightReferenceGeometryAndContent` 在最终 resize 后仍硬写 `contentX=0`，完整可见断言失败。独立只读复核确认其前置条件有缺陷，但当时日志不足以完全证明该次断言失败的具体几何。R3 对该夹具同样补祖先 polish、布局完成和实际首端定位，原完整可见、媒体、字体与 MIME 断言均未放宽；最终同组为 9/0/0。

Qt 文档经 Context7 `/websites/doc_qt_io_qt-6` 查询；6.11.2 未索引，返回当前文档。另读取 Qt 6.11 官方 [ListView](https://doc.qt.io/qt-6.11/qml-qtquick-listview.html) 与 [Flickable](https://doc.qt.io/qt-6.11/qml-qtquick-flickable.html)，均 HTTP 200，交叉核对可变 origin 和端点定位说明，见 `qt-official-crosscheck.json`。Bing 搜索尝试遇到 TLS EOF，不计作成功网页搜索。

## 最终端点证据

`host-r3/run-f652cb2338d84f24abd987ceaa9e18a0/profile-4b779b78ec694fe2939c90099f50994a/artifacts/p03p-viewport-endpoints.json` 恰好含 first、last 两条记录，均为 900×380、DPR 1。两张 PNG 已查看。

| 记录 | currentIndex / contentX / originX | ListView 场景矩形 | viewport 场景矩形 | 完整 outer / 可见 outer |
| --- | --- | --- | --- | --- |
| first | 0 / −596 / −596；atXBeginning=true | (33,79,834,267) | (31,77,838,271) | 两者均 (31,77,271,271) |
| last | 7 / 881 / −596；atXEnd=true | (33,79,834,267) | (31,77,838,271) | 两者均 (598,77,271,271) |

这证明该离屏合成宿主在首尾端点的完整外描边位于视口和窗口内。它不等于官方同内容逐像素一致或 Windows 原生/DPI 验收。

## 告警分类与剩余边界

行为相邻组 R2、R3 均有 133 条 QtTest QWARN，集中于范围选择和编辑门禁 probe：125 条 null 属性或方法访问、3 条 null 对象转换、5 条 undefined 赋值（4 个 int、1 个 QString）。既有 [P05f](p05f-quick-range-selection.md) 和 [P05g](p05g-quick-edit-shortcuts.md) 报告登记过同类呈现/销毁生命周期告警，但本轮没有作同版本逐条前后归因，不能将全部 133 条认定为已证明的存量。该生命周期问题未在 P03p 扩展修复。

R2 runner 的 `fontQwarnCount=2` 曾因宽泛 `font` 正则误命中 `uiFontFamily of null`。最终 runner 按字体数据库/目录诊断分类，R3 行为组字体 QWARN 为 0；每次启动 stderr 的 1 条字体目录 WARN 独立记账，Qt 后续说明文字不另计告警。组件通过、构建通过、真实宿主通过与桌面验收分别记录。

- 2 DIP 外描边为当前工程实现；尚未以冻结的同内容、同字体官方参考完成逐像素核验。
- Windows 原生材质、物理 DPI、显卡后端、日常 Release 包和真实用户滚动/焦点体验未在本片验收。
- 既有 `qml.qrc`、P15p/P17c CSV、P07a 文档和 Python `__pycache__` 保留并从 P03p 提交中排除。

## 精确重现入口

在仓库根、稳定的获准执行环境中运行；各 Label 使用新的目录名：

```powershell
pwsh -NoProfile -File tools/windows/build.ps1 -Configuration Debug -WithTests -WithQuick -Parallel 4
pwsh -NoProfile -File build/p03p/resume-20261208/run-contracts.ps1 -Filter quickSelectedCardOuterBorderKeepsViewportOwnership -Label new-host-check
pwsh -NoProfile -File build/p03p/resume-20261208/run-contracts.ps1 -Filter quickSelectionRangesFollowStableDisplayedIdentities,quickSelectionKeysRespectTextFocusImeAndPopupScope,quickEditKeysUseStableItemTargets,quickEditKeysRespectFocusImeAndSelection,quickSpaceOpensReadOnlyPreviewAndRestoresCardFocus,emptySearchAndLoadingStatesFollowActualHost -Label new-behavior-check
pwsh -NoProfile -File build/p03p/resume-20261208/run-contracts.ps1 -Filter cardsMatchLightReferenceGeometryAndContent,cardsUseTypeSpecificLayoutsAndLiteralTitles,quickHighContrastPaletteMapsAndRestores,photoCardsKeepThumbnailEdgesAtDifferentHeights,shortCardsKeepHeaderTimeAndBodyVisible,quickNarrowSearchFiltersRemainReadableAndKeyboardReachable,toolbarSelectedBoardTitlesStayReadableInCompactSearchLayout -Label new-visual-check
```

runner 固定 `--ui=quick --test-profile <新 GUID profile> --application-contracts` 和精确 `MPASTE_APPLICATION_CONTRACTS_FILTER`。首红及中途证据保留于 `host-r1/`、`host-r2/`、`adjacent-behavior-r2/`、`adjacent-visual-r2/`，没有覆盖或以最终结果隐藏失败。

## 审查与收尾

先完成真实构建与契约运行，再由两组只读 Verifier 分别核对生产几何/交互保真及测试/证据规则；独立干净上下文 Skeptic 随后复核。三份审查均规格/质量 PASS，确认新增实质缺陷、证据夸大和未关闭问题均为 0，记录见 `reviews/verifier-geometry.md`、`reviews/verifier-evidence.md`、`reviews/skeptic.md`。审查未重跑应用，也未把纯缩进变化列为缺陷。

项目记忆已标记 P03p 完成并保留原始失败入口；本地提交仅包含本片两份生产 QML、两份测试、三个 README、报告及项目记忆共九个文件。`git diff --check` 与 `git diff --cached --check` 均通过。`update_plan` 工具本会话不可用，根 CSV 已全 DONE 并移除，完成副本保存在 `completed-todo.csv`；本地提交指针已回填项目记忆并 amend，未执行远程推送。
