<!--
input: 依赖所属目录的真实结构、职责与文件变化。
output: 提供翻译目录说明，记录批量看板复制、checked 删除反馈、空看板提示及共享设置的翻译同步规则。
pos: 目录级维护文档与变更约束入口。
update: 一旦我被更新，务必更新我的开头注释，以及所属的文件夹的 README.md。
-->

# translations

P07i 定点补充 Main 的批量加入看板数量标题，以及 QuickPanelHost 的批次处理中和新增、跳过、失败汇总反馈。

P07h 定点补充 ClipboardBoardSession 的索引载入与异步复制保存失败重试提示。

P04f 定点同步 `PanelEmptyState` 的自定义空看板提示，说明当前可用的右键“加入到看板”入口。

2026-12-06 定点移除 P18 四个专用翻译 context，以及保留 context 内已删除菜单和共享专用会话错误。其余条目沿用已有状态与位置。

P12d 在 ClipboardBoardService 上下文定点补充条目忙碌和删除失败两条重试提示的简体中文译文。

> 一旦我所属的文件夹有所变化，请更新我。
- 定位：translations 目录承载国际化源翻译文件。
- 依赖：Qt Linguist 与源码中的可翻译字符串。
- 输出：运行时可编译的语言资源源文件。

## Files
- `MPaste_zh_CN.ts`: 地位=翻译源；功能=维护 MPaste_zh_CN 的可翻译文本条目。
- `README.md`: 地位=目录说明；功能=总结本目录职责、约束与文件清单。

P07a只补充lupdate从Main/PanelToolbar/PanelEmptyState检出的本切片新文案：新建看板、看板名称、看板颜色、取消、创建及自定义空态；未批量更新旧条目、源位置或标记其他历史翻译。提取证据保留在build/p07a-task4/added-qml-strings.ts。

P09为Widgets Paste Stack的新增窗口、菜单及状态文本补充简体中文翻译；未批量更新其他未完成条目。

P09b 增加 Widgets 粘贴队列的开始收集、停止收集及托盘提示译文。

P09c 增加 Widgets 粘贴队列的跨应用拖动提示译文。

条目编辑器的按钮和会话、存储错误分别使用 PanelItemEditor、ClipboardBoardSession 和 ClipboardBoardService 翻译上下文。

P10d 补充共享会话的富文本格式限制、内容版本冲突、保存与通用撤销错误译文。

P10e 补充原图变换的读取、解码、资源边界、忙碌与版本冲突错误译文。

P10f 补充颜色编辑的 HEX、Alpha、保存与撤销界面文案，以及来源、色值有效性与纯文本透明度错误译文。

P10g 补充链接派生复制与粘贴菜单，以及来源校验、发布失败和取消重试提示译文。

P11d 补充图片词框与底图失配提示、重新识别入口和紧凑结果页切换文案。

P16a 补充共享本地 MCP 管理窗口、隐私页入口、Quick 托盘入口，以及凭据保存、客户端授权和监听状态的中文译文。协议与工具返回保持协议用英文文案。

P17a 补充 Main、QuickPanelHost、MPasteSettingsWidget、LocalWritingSettingsDialog、PanelWritingResultDialog 和 LocalWritingService 六个上下文的本地润色入口、配置、等待、来源校验与确认复制译文。中文 QML 源文案使用相同中文译文，新增条目按所属上下文插入。




P17b 在 Main、QuickPanelHost、LocalWritingSettingsDialog、PanelRelatedItemsDialog、LocalWritingService 和 MPasteSettings 六个上下文增补 37 条相关条目查找译文，覆盖菜单、独立授权、候选范围、来源保护、等待/取消、结果/空态、导航和配置保存反馈。仅插入本片新增或变更的源字符串，中文 QML 源文案使用相同中文译文，保留原有条目和位置。

## P13d1 历史保留设置

在 `HistoryRetentionSettingsWidget` 独立 context 定向新增共享内容、单位、明确保存、缩短确认、延后生效与保存反馈译文，在 `MPasteSettings` 新增输入/日期/配置异常/checked 保存错误，在 `QuickPanelHost` 新增托盘标题。新字符串清单由 `build/p13d1-new-strings.json` 提供，保留原条目状态与位置。
