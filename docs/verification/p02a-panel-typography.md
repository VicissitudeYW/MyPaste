# P02a 底部面板与苹方排版

2026-11-30清理入口后续：用户执行下述脚本在CIM初始化阶段失败、未删除。本轮已在同一路径移除CIM依赖，预览/运行进程拒绝验证通过，实际清理仍待用户执行；当前保留在制P02b现场，最新范围与命令见[P02b交接的C01a节](p02b-toolbar-navigation.md)。下文927文件等为原轮历史值。

2026-11-30，基于 `d6130e4` 的已批准12行方案，仅实现P02a。代码和默认隔离结果在下方分别记录；P02b/c/d及原生桌面矩阵不因本片通过而自动完成。

## 实现范围

- `QuickPanelPresentation`纯函数用Qt DIP计算窗口矩形：通常四周16边距、首选高360、无1280宽度上限；狭小工作区缩小边距/高度，不混用原生物理像素。负坐标1920×1040工作区得到 `(-1904,664,1888,360)`，空工作区返回空矩形。
- Quick保留光标所在屏幕的唤起选择和显示前外部目标快照；当前窗口屏幕/可用工作区变化及显示后校正仅更新几何，不重抓粘贴目标。
- `Main.qml`透明无边框Tool顶层，大圆角半透明底层和轻描边；8 DIP阴影留边位于宿主矩形内。GPU路径使用QtQuick.Effects的软阴影，software路径不加载阴影。没有实时背景模糊，也未使用桌面截图模拟。
- `PanelTokens.qml`统一半径、留白、12/14/16/18字阶、行距和深浅基础色。极窄工具栏可横向滚动；短卡片的正文和时间通过内部纵向Flickable查看，内边距/底部预留随高度收缩；本片保留已有导航与类型卡片主体，完整细节分别属P02b/c。
- Qt字体库优先实际安装的`PingFang SC`/`苹方-简`等别名，再选实际可用回退；宿主只将`uiFontFamily`传播到Quick Controls。未改Widgets全局字体、历史格式、MIME、采集/发布/取消或前台恢复业务。

## RED → GREEN

下列为当时过程记录，原材料位于 `build/p02a-work/`；ledger 为 `.superpowers/sdd/2026-11-30-paste-ui-first/`。用户现要求每次更新后清理过程文件；这些临时材料已列入本次清理，但删除被自动策略拒绝，目前仍在。正式结论保留于本报告，详见文末清理交接。

| 记录 | 结果 |
| --- | --- |
| `red-profile` | 编译成功，21通过/3预期行为失败：未设置无边框、独立字体属性缺失、唤起后仍480高 |
| `helper-red-profile` | 21通过/5预期行为失败；纯函数先等价承载旧定位/回退策略，实测负坐标矩形宽仍1280、别名被Segoe UI覆盖，不将编译缺符号算RED |
| `green-profile` | 首次候选暴露tokens仅导入QtQml导致`color is not a type`；改为QtQuick导入，不放宽宿主加载断言 |
| `green-import-profile` | 几何/字体/原P02契约通过；新截图测试在Quick内容完成resize前捕获旧布局，保留失败截图 |
| `green-layout-profile` | 27通过/0失败；截图条件随后进一步收紧为实际surface精确尺寸和已绘出的合成图片像素，再生成最终证据 |
| `review-red-profile` | 独立审查P2的真实短窗口滚轮用例27通过/1失败：正文/时间无法滚入视口 |
| `review-wheel-profile` | 纵向Flickable、短卡片内边距及底部预留修正后28通过/0失败；用QtTest窗口滚轮入口，不向OS注入输入 |
| `scroll-mutation-profile` | 禁用滚动的反向验证编译成功，27通过/1失败；最终断言同时检查所有裁切祖先、正文可见区域和完整时间，证明确实捕获无法滚动 |

新增覆盖：负坐标/大工作区/极小和空区域、字体别名/可用回退、透明无边框/低最小尺寸、根与搜索字体传播且Widgets字体不变、显示后底部360高，以及固定合成深浅色1440×360和300×200布局。268×168窗口另验证正文/时间能经真实Quick滚轮事件进入有效裁切区，并保存顶部/正文/底部状态。P02预编辑保护、真实QML Shift+Enter、失败保留、稳定ID/MIME和CLI独立宿主回归保留。

首个滚动候选仍失败：实际卡片仅12 DIP，viewport为9 DIP，小于15 DIP时间文字；同时原测试使用无phase的pixel-only事件未驱动滚动。根据几何/事件诊断改为QtTest窗口滚轮入口，并缩减短卡片内边距、取消短高度的10 DIP底部预留。没有放宽时间完整可见的断言。

## 原生字体证据

`build/p02a-work/font-probe.ps1`使用固定Qt6.11.2编译纯字体探针，无窗口、无clipboard对象、无热键或原生按键。Windows平台Qt数据库枚举到27个相关族名（包含别名），最终选中`PingFang SC`。

`native-font-report.json`：QFontInfo与QRawFont均匹配`PingFang SC`；请求/实际字重分别400/400、500/500、600/600，中英文字、数字及`，。？！—（）`均存在于所选raw font。400/500的rawStyle元数据均显示Medium，但rawWeight实际不同，未把style字符串当字重。`native-pingfang-specimen.png`已检查字形与三档重量。

字体证据来自Windows Qt的QImage绘制，不是原生面板/DPI截图。离屏平台没有系统字体数据库，沿用现有`msyh.ttc`测试兜底；所有offscreen面板截图须标为回退字体布局证据，不能称为原生苹方面板验收。未复制或打包本机字体文件。

## 隔离验证

使用新目录，未触碰仍运行的 `build/p02-qml-build/MPaste.exe`。命令不含`-SystemClipboard`：

```powershell
./tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory 'build/p02a-ui-build'
./tools/windows/verify.ps1 -BuildDirectory 'build/p02a-ui-build'
./tools/windows/build.ps1 -WithTests -BuildDirectory 'build/p02a-widgets-build'
./tools/windows/verify.ps1 -BuildDirectory 'build/p02a-widgets-build'
git diff --check
git diff --cached --check
```

最终默认报告位于各构建目录的`p01-verification/`：

| 配置 | 最终run | ApplicationContracts | CTest | fixture两启动 | 根运行文件 |
| --- | --- | --- | --- | --- | --- |
| Quick | `p01-run-3f7d8fcb38384f91a4cb16dcbb1bc7f8` | 28通过/0失败 | 4/4 | 119/107项，全部通过 | 20个哈希不变 |
| Widgets | `p01-run-6a1641c81a05432493a8ad81de503783` | 14通过/0失败 | 4/4 | 119/107项，全部通过 | 20个哈希不变 |

两者均`passed=true`、`systemClipboardRequested=false`、`manualDesktopAcceptance=not_run`、`profileRetained=true`。此前首轮`d818910a/480f8e4b`、截图同步轮`c963345e/146fb6c1`保留，不代替审查修复后的结果。

恢复反向验证文件时，Copy-Item连同旧mtime一并还原，增量RCC保留了禁用滚动资源，导致`dfe7b2848b984ad4bbcbe363d9a50e5f`的相同断言失败。源文件字节已正确还原；更新mtime后构建日志明确重新执行RCC，得到上述最终全绿轮。旧失败报告不删除，也不把该构建缓存问题算作正文粘贴失败。

最终布局及滚动状态图、两配置契约日志、原生字体报告与字形图当时另存`build/p02a-work/closed-evidence/`，均已读图检查；SHA-256清单为同目录`hashes.json`。该临时目录随本片过程材料列入清理，最终结果已汇总在本报告；离屏布局图使用msyh回退字体、software路径，不代表原生苹方面板/阴影。

## 独立审查与手工入口

唯一最终只读审查发现1项P2短卡片内容不可达，已在同一修复批次RED→GREEN并跑完整suite；未发现P0/P1。P3报告占位属本片交付证据收尾，已补齐。未再派第二轮审查。审查报告当时保存在`.superpowers/sdd/2026-11-30-paste-ui-first/review-final.md`，其结论保留于本节，临时审查包列入后续清理。

PrepareOnly的后续命令原先遗漏`-BuildDirectory`，会误导用户回到旧默认构建。仅修正两条显示提示并转义单引号，实际启动逻辑未变；`launch-hint-red.log`实际输出检查失败，`manual-prepare-green.log`与`closed-manual-prepare.log`两条提示均通过新构建参数检查。

P02a收尾时仅执行PrepareOnly，session为`build/p02a-ui-build/p02-manual-385aa9ac9e594ff38110d47db044c549/session.json`；prepared/prepareOnly、无PID。当时Widgets PID42952仍运行于旧`build/p02-qml-build/MPaste.exe`，该轮未停止或替换。后续入口已迁至`build/p02a-ui-build/prepared-profile.txt`，避免清理工作目录后启动提示失效；原合成profile不移动。

用户查看本片时，先从托盘退出旧实例，再执行Quick美化版：

```powershell
$profile = (Get-Content -LiteralPath 'D:\Projects\Cpp\MyPaste\build\p02a-ui-build\prepared-profile.txt' -Raw).Trim()
& 'D:\Projects\Cpp\MyPaste\tools\windows\p02.ps1' -BuildDirectory 'build/p02a-ui-build' -Ui quick -ProfileDirectory $profile
```

实际启动会把系统剪贴板替换为合成种子，Win+Alt+V唤起、Esc隐藏、托盘退出；Agent本轮未执行这条桌面启动命令。`-Ui widgets`是功能对照宿主，不是本片美化界面。

## 原生待验与下片边界

- 100/125/150/200% DPI、负坐标多屏与任务栏变化：几何纯函数通过，不等于真实Windows窗口通过。
- 透明Tool窗口原生GPU软阴影、激活/自动隐藏、IME选词、外部目标恢复、原格式/纯文本/图片实际读回和等待取消仍需用户桌面观察；本轮未自动启动系统联合验收。
- Emoji及系统补字行为未作专门验证；原生字体探针仅覆盖已列的中英文、数字和标点。
- 这是P02a外壳/排版基座，不能声称整个UI已几乎1∶1。P02b工具栏、P02c类型卡片、P02d状态/材质/整屏矩阵依次推进；原P02/P03/P04的未验范围保留。

参考为官方Paste on Mac紧凑图，见已批准方案的来源/哈希；16/360 DIP与本片圆角均为本地实现初值，不是从官方配图量得的精确参数。API使用Context7当前Qt文档（无6.11.2专版）及固定本地头文件/编译核对；公开搜索返回200但本次未提取到官方链接，不据此声称原文复核成功。

## 2026-11-30 过程清理交接

用户新增“每次更新之后删掉过程性文件”，覆盖此前全部暂留约定。已分类：20份全DONE历史清单、`build/p02a-work/`的899个临时工作文件、上述7个审查工作文件、`tools/__pycache__/`的1个缓存文件；本轮跟踪CSV完成后也纳入清理。正式文档、既有验证报告、两套可用构建、官方参考及手工profile继续保留，不扩大到清空历史build。

已完成入口复制和读回核对：新指针为`build/p02a-ui-build/prepared-profile.txt`，内容仍指向`build/p02a-ui-build/p02-manual-c66c2c476dd54d14bffd493ef5012e36/synthetic-profile`。当前只读进程核对为Quick PID60704，EXE位于`build/p02a-ui-build/MPaste.exe`；本轮未启动、结束或替换实例，未重跑剪贴板测试。

**删除尚未完成。** 带路径/链接/进程保护的递归清理，以及进一步缩小到仅全DONE CSV的非递归清理，均在执行前被自动策略拒绝；工具只返回`blocked by policy`。没有尝试其他接口绕过删除限制，原材料仍在。

已准备本机一次性脚本`build/cleanup-p02a-process.ps1`：默认仅预览；`-Apply`才删除已列明的工作目录和根目录全DONE CSV，执行前检查仓库范围、链接、Git跟踪和相关进程占用，执行后核对原运行文件、两构建EXE、手工profile静态文件、入口、官方参考与最终summary的哈希；成功后脚本自删。运行中的日志被独占写入，明确排除哈希读取，但不在删除范围；不为检查日志而停进程。脚本不属于产品源码，不提交到Git；如在另一台机器上继续，应按本节范围重新盘点。

```powershell
# 先预览；已在本轮执行，未删除文件
& 'D:\Projects\Cpp\MyPaste\build\cleanup-p02a-process.ps1'
# 用户本机执行实际清理；Agent未执行此命令
& 'D:\Projects\Cpp\MyPaste\build\cleanup-p02a-process.ps1' -Apply
```

本次仅改文档及迁移本机入口，按AGENTS不重跑构建。新脚本语法0错，默认预览列出927个待清理文件（20份旧清单在内，本轮CSV当时尚未完成）；预览前后20个原运行文件/共33个保护文件哈希不变，原/新入口哈希一致，4个相对文档链接有效，具体方案恰为12行，`git diff --check`通过。首次校验尝试读取运行日志时遇独占锁，已明确排除运行中日志，无须结束应用。P02b具体方案另见`docs/superpowers/plans/2026-11-30-paste-toolbar-navigation.md`，业务实现等待本片方案批准。
