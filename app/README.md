# 共享应用层

P02抽出板块数据所有权和业务编排，不创建或持有QWidget。

- UiHostSelection：GUI/设置/IPC前校验--ui=widgets|quick，默认Widgets，缺Quick时明确拒绝。
- ClipboardBoardSession：category的service/model所有者，共同去重、内容升级、回补、收藏集合、重排、过期历史清理和延迟MIME合并。`combinedPlainTextForItems`按当前model顺序合并至少两条文本/链接/富文本内容。Quick自定义看板可跳过过期清理以保留已归类内容，并保留置顶与收藏板保护。
- `ClipboardBoardSession` 的 `createTextItem`、`renameItem` 与 `updateItemText` 提供稳定条目 ID 的新建、独立别名和正文编辑。持久化成功后发布模型及 `itemEdited`，正文更新保留条目身份、复制时间、别名、置顶和来源应用。`itemEditDetails` 返回 `title`、`text` 和 `canEditText`，无法读取正文时附带 `error`。编辑表单直接读取完整原始 MIME 正文，保留首尾空白、换行和长文本，保存比较也使用原文。格式门槛仅接受 `text/plain` 与明确声明 UTF-8 charset 的变体，并严格校验 UTF-8 往返及多份文本的一致性。新建或改写后的内容命中同板其他指纹时拒绝保存，以保持现有内容去重语义。
- ClipboardApplication：非拥有式引用sessions；持有monitor、既有paste controller、运行期PasteStackSession、声音、OCR、同步服务，提供稳定board/item ID命令。

窗口或测试调用者持有sessions，每个session是service/model的QObject父级。resolveItem返回当前条目值快照，缺少身份返回空；完整MIME留在C++，发布复用ClipboardPasteController，不引入第二套恢复/Windows会话。

PasteStackSession在应用生命周期内持有临时队列。入队会物化独立MIME快照并使用独立entry ID；队列排序、消费与撤销不修改来源板块，进程退出后不恢复队列。

开启连续收集后，应用将监控器确认的实时复制顺序追加到队列。后续 MIME 补全按采集条目标识更新对应的实时快照。粘贴、清空或关闭队列会停止收集。

`isCapturePaused`、`setCapturePaused` 和 `capturePausedChanged(bool)` 向两个宿主提供同一采集开关。暂停清除等待索引的暂存采集，停止 Paste Stack 连续收集，阻断晚到的采集和 MIME 补全；恢复后不会补采暂停期间的当前内容，连续收集需主动再开启。一次暂停会作废本次启动的延迟初始采集。

拖出队列条目时，应用按独立队列 ID 保留该次操作并导出 MIME。系统接受复制投放后移除条目，并可通过队列撤销恢复原位置。拖出与队列粘贴互斥。

Widgets的ClipboardAppController只转接旧信号/可见性；ScrollItemsWidget绑定同一session，Presentation承接分页、选择、预览和装载策略。异步数据只由一条回补路径修改，主线程更新model，后台读写仍经service。复用widget/中的纯编排辅助类不会创建窗口，本片不移动其文件。验证见[P02](../docs/verification/p02-qml-adapter.md)。

application首次loadFromSaveDir在历史索引/装载完成后单次prime，重新装载不重复初始采集。索引就绪前到达的实时复制按到达顺序暂存并逐条处理，避免启动期间只留下最后一条；暂停采集会清空整批暂存内容。默认自建monitor；也可转入一个独占monitor实现，所有权归application。隔离测试只替换OS采集边界，真实应用的装载、去重和保存路径照常执行；不会开放测试profile的系统剪贴板许可。
