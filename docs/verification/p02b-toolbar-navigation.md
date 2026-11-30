# P02b 工具栏与导航：三轮停止交接

2026-11-30。用户批准继续实施已展示的12行方案，并要求收尾给统一清理命令。实现基线为`79c60f4`，工作区仍为`codex/p01-windows-isolation`。

**P02b未完成。** 两配置编译通过，Quick应用契约最新为31通过/1失败；268×168、搜索已展开后的末项导航滚轮可达连续三轮未闭环，依AGENTS停止该处修改。未运行最终独立审查，也未运行/声称Quick完整默认verify通过。P02c/d未开始，P02原生桌面剩余项目仍待验。产品与测试改动保留在当前工作区，不提交为完成版本，不覆盖根运行包或上片可用构建。

## 本轮工作区实现

- QuickPanelHost新增只读navigationBoards，每项仅boardId/title/kind/color。Clipboard与Stared使用既有常量、颜色和中文显示名；未知ID原样传递，不按排序位置推断用途。
- PanelToolbar封装搜索入口、导航胶囊/色点与收起；Main只将信号接回原命令，粘贴和MIME路径未改。空搜索仍默认收键，文字/点击/预编辑展开，提示为“搜索已载入条目”。清除和导航后回到searchField。
- PanelIcon用Canvas绘制搜索、历史、清除、收起。保留苹方选择与Widgets字体边界；图标/胶囊/间距为本地对照初值，类型卡片未改。
- 增加实际QML输入、点击、滚轮与深浅色交互截图契约；不向系统发送按键或访问系统剪贴板。截图采用offscreen的软件渲染及原有msyh回退，不能称为原生苹方/材质验收。

参考仍为已核对的官方紧凑图`build/paste-ui-planning/paste-compact.png`，SHA-256为`972DADE5316D01D9EFA1EBDDE95B247B8F48D1974A7640D7F7798ABA1152F24C`。

## RED及三轮现场

| 记录（均在build/p02b-work） | 结果与处理 |
| --- | --- |
| red-profile | 27通过/5失败，来自旧实现缺navigationBoards、panelToolbar、clearSearchButton，确认行为RED后才写实现。 |
| red-build日志 | 先修测试工具误用：QWindow不接受QWidget版keyClicks；内嵌QML对象元数据令moc未生成类，改由QVariantList提供探针元数据。编译错误不计行为RED。 |
| green1-profile | ToolTip附加属性不支持font导致QML加载失败；改为实际ToolTip实例后恢复。 |
| green2-profile | 31/1，窄屏滚轮中首个点击未切到末项，实际selectedBoard仍为Clipboard。 |
| green3-profile | 等待滚动结束后首个点击通过，但后续窄屏轮末项未完整进入视口；日志实际观察到首次候选可见时moving仍为true。 |
| green4-profile | 在切板后处理排队定位、再等待滚动结束；仍31/1，明确失败于window=268，navigation width=75.12、contentWidth=234.24、contentX=31.76。达到三轮停止，不再重跑或继续改该处。 |

最新失败为`toolbarControlsRemainReachableAtNarrowSizes()`，位于实际角度滚轮`QPoint(-600,0)`之后、末项点击之前。搜索/收起及host程序化切板可见性已先通过，但这不能替代真实滚轮末项可达。300宽度轮在当前轮已越过该处；268宽度继承了上一尺寸的展开搜索状态。未确定剩余问题属于实际导航行为、Qt滚轮步幅/限幅还是测试预期，不能据此宣称产品粘贴失败，也不能放松断言记绿。

下一会话从`.agent/MEMORY.md`及本文件接管，先查看`green4-profile/artifacts/application-contracts.txt`与`tests/quick/ApplicationContracts.cpp`的窄屏测试，以及`qml/PanelToolbar.qml`的ListView宽度、排队定位与事件顺序。单次600角度是否足以越过两个窄导航项尚无证明；应先调查实际每次滚轮位移，再决定测试或实现哪方需修正。不要重新设计UI、从头实现或重复系统十轮。

## 已运行验证

| 项目 | 本轮结果 |
| --- | --- |
| Quick构建 | `build/p02b-ui-build`编译/链接通过；最新green-build-4.log。 |
| Quick应用契约 | green4-profile：31通过/1失败，23317ms；整套失败，P02b不勾选。 |
| Widgets构建与默认verify | `build/p02b-widgets-build`通过；报告`p01-verification/p01-run-ab64035283ab4fb7b11bf41ecfbc48bb/summary.json`。 |
| Widgets隔离检查 | 4/4 CTest，应用契约14/0；fixture两次119/107项均通过，20个原运行文件哈希不变。 |
| 系统与原生桌面 | 未运行；未启动新手工宿主，未停止已有应用，未触碰真实历史/配置。 |

交互状态截图位于`build/p02b-work/green4-profile/artifacts/p02b-{light,dark}-{1440,300}-{hover,focus,pressed}.png`。已实际查看本轮浅色宽屏焦点和深色窄屏按下截图；它们只辅助视觉比较，不能消除上述失败。

Qt API按AGENTS通过Context7与公开官网查询核对；Context7无6.11.2专版，提供当前文档，另由固定6.11.2编译及运行补核。公开搜索HTTP 200未提取出官方链接，不能称搜索结果完成API验证；直读官方Canvas、TextInput、ListView页返回200，正文分别包含requestPaint、inputMethodComposing和ListView.Contain/Component.onCompleted。原始记录保留于official-doc-search.json和listview-doc-check.json。

## C01a清理入口兼容

用户原执行在`Get-CimInstance`类型初始化阶段异常，删除尚未开始。本轮修复仍使用同一路径`build/cleanup-p02a-process.ps1`，改为Get-Process且不读命令行；任何MPaste/font-probe仍运行就拒绝，用户从托盘退出后再执行，脚本不会结束进程。不修系统WMI，也不通过其他接口绕过此前删除策略。

兼容测试先在旧脚本注入会抛异常的Get-CimInstance，得到预期RED；修复后在同样禁用CIM、禁止Remove-Item的测试边界中，默认预览通过，模拟运行进程时`-Apply`在删除前拒绝，PowerShell语法0错。真实默认预览也通过，前后20个原运行文件哈希不变。**本轮没有执行实际删除。**

当前统一命令：

```powershell
& 'D:\Projects\Cpp\MyPaste\build\cleanup-p02a-process.ps1' -Apply
```

预览列出928个文件、2,284,765字节：仅已完成的P02a工作目录、对应P02a审查工作目录、tools/__pycache__和21份全DONE旧CSV。保留所有构建/正式报告/官方参考/合成手工profile/根运行包，特别保留未完成的`build/p02b-work`、P02b ledger及根P02b CSV。执行前验证路径、链接及Git跟踪边界，执行后核对受保护文件哈希，成功后脚本自删；实际清理成功仍待用户回传，C01不勾选。

本轮决策：原codex分支原地继续（代价为缺少linked-worktree隔离，靠定点暂存保护）；当前客户端无可用计划工具，用根CSV与ledger同步（代价为人工维护）；按用户要求先UI后处理C01a（代价为材料暂留）。三轮停止后保留本片材料，避免清理掉唯一排障证据。
