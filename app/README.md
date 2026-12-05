<!--
input: 各宿主共享的看板、应用服务和本地持久化状态。
output: 共享编排、checked 删除与取消收藏、历史过期清理、本地相关查找及签名与接收者配对事务说明。
pos: application 目录职责与接口维护入口。
update: 修改共享应用接口时同步本目录 README。
-->

# 共享应用层

P12d 将 `ClipboardBoardSession::removeItemByContent` 和 presentation 的 remove 回调改为返回 bool 并传递错误，standalone 与 Widgets 都消费实际删除结果。Application 接受取消收藏请求的条目值副本，先删除 Favorites 的实际同内容副本，成功后清除来源、历史和 Favorites 会话的星标集合，失败或保存/读取暂缓时保留原状态供正常命令重试。

P02抽出板块数据所有权和业务编排，不创建或持有QWidget。

P12c 的 `ClipboardBoardSession::trimExpiredItemsChecked` 将服务的实际删除、失败、暂缓及 OCR 侧车清理失败结果传给调用者。服务通知可能同步触发 Widgets 分页模型重建，因此 session 在通知完成后重新按稳定条目名称查找并移除成功项。失败和暂缓只记录数量诊断，保留下一次正常采集清理的重试机会。置顶、收藏板与 `retainAfterHistoryExpiry` 继续由共享规则保护，旧 `trimExpiredItems` 返回实际删除路径。普通显式删除和取消收藏的删除失败一致性见上述 P12d 实施说明。

- UiHostSelection：GUI/设置/IPC前校验--ui=widgets|quick，默认Widgets，缺Quick时明确拒绝。
- ClipboardBoardSession：category的service/model所有者，共同去重、内容升级、回补、收藏集合、重排、过期历史清理和延迟MIME合并。`combinedPlainTextForItems`按当前model顺序合并至少两条文本/链接/富文本内容。Quick自定义看板可跳过过期清理以保留已归类内容，并保留置顶与收藏板保护。
- `ClipboardBoardSession` 的 `createTextItem`、`renameItem` 与 `updateItemText` 提供稳定条目 ID 的新建、独立别名和正文编辑。持久化成功后发布模型及 `itemEdited`，正文更新保留条目身份、复制时间、别名、置顶和来源应用。`itemEditDetails` 返回 `title`、`text` 和 `canEditText`，无法读取正文时附带 `error`。纯文本编辑直接读取完整原始 MIME 正文，保留首尾空白、换行和长文本，保存比较也使用原文。格式门槛接受 `text/plain` 与明确声明 UTF-8 charset 的变体，并严格校验 UTF-8 往返及多份文本的一致性。新建或改写后的内容命中同板其他指纹时拒绝保存，以保持现有内容去重语义。
- `renameItem` 先精确命中完整索引并加载最新磁盘轻量元信息，支持尚未分页到模型的条目，保留最新 pinned/时间和原 MIME。checked 元信息 commit 成功后才更新存在的模型行并通知编辑。索引未完成、正在保存或来源变更时允许稍后重试，元信息重写仍沿既有同步磁盘路径。
- `updateItemRichText` 编辑 Qt 富文本引擎支持的 HTML 语义，包括基础格式、段落、链接和表格。原条目须仅含 UTF-8 的 `text/html` 和可选 `text/plain`，同类格式的多份表示须一致。带私有正文 MIME、资源标签或资源 CSS 的条目返回拒绝原因。`itemEditDetails` 为符合条件的条目增加 `canEditRichText`、Qt 规范化后的 `html` 和十六进制 `editRevision`。提交接口接收原始 32 字节 SHA-256，版本来自磁盘中未经清理的完整 MIME 格式集合与载荷，覆盖样式、空白及 CF_HTML 头尾变化的冲突。当前模型须与磁盘原文或既有显示构造器产生的 CF_HTML 清理结果精确一致，以兼容已经物化的历史条目。
- 富文本的 HTML 与纯文本由同一无资源 `QTextDocument` 生成，HTML 标记由 Qt 重新序列化。QML 未改草稿直接关闭，后端也比较规范化 HTML，相同内容保留原始文件字节及已有撤销。实际改写采用磁盘中的最新条目元数据，显式准备新 HTML 的缩略图，保存成功后强制刷新模型正文、预览和搜索通知。文档解析、缩略图及模型操作留在 GUI 主线程，磁盘保存复用板服务。
- `ClipboardBoardImageEdit.cpp` 提供 `requestItemImageTransform` 和每看板 `imageTransformBusy`。四种旋转/翻转操作通过原图像素后台处理，完成后分别核对请求时的模型 MIME 版本和磁盘 raw MIME 版本，采用磁盘最新元信息原位原子保存。目标条目有待保存任务时可稍后重试，其他条目的待保存不影响请求。工作线程只接收字节和 detached QImage，session 销毁后丢弃回调并独立释放线程。
- 图片变换输出同一份静态 PNG 的三种标准表示，并替换卡片缩略图。动图输入采用现有原图预览解码的静态帧，原全部 MIME 保存在共享单步撤销中。像素无变化及失败保留原文件和此前有效撤销。成功保存沿用 `itemEdited` 更新卡片、搜索、原图预览及导出，结束通过 `itemImageTransformFinished` 返回来源条目与结果。
- `ClipboardBoardColorEdit.cpp` 提供 `itemColorEditDetails` 与 `updateItemColor`，接受原生颜色及通过现有六位 HEX 分类的纯文本颜色。详情返回 RGB、Alpha、来源类别及完整原始 MIME 的 SHA-256，提交校验 32 字节版本和模型来源，沿用同板去重、最新磁盘元信息、原子保存及完整 MIME 单步撤销。原生色实际修改后输出一致的颜色与大写 HEX 文本，含透明度时使用 Qt `#AARRGGBB`。纯文本色输出六位 `#RRGGBB` 且 Alpha 固定为 255。按编辑器可见的 8 位 RGBA 比较，无变化保留原文件字节与已有撤销。
- ClipboardApplication：非拥有式引用sessions；持有monitor、既有paste controller、运行期PasteStackSession、声音、OCR、同步服务，提供稳定board/item ID命令。

`requestClipboard` 按本次请求分别派发 `onPublished`、`onCancelled` 和末尾可选的 `onFailed`。失败先调用 `onFailed`，再核对应用的 `QPointer` 并发出既有 `publicationFailed`，使回调销毁应用时安全结束。Windows 下接受独占 monitor 的构造函数还可在 `parent` 之后接收独占 `ClipboardPasteController::PublicationBackend`，隔离契约借此观察正常宿主命令生成的载荷。参数为空时创建现有默认发布后端。

每个 `ClipboardBoardSession` 为最近一次成功内容编辑保留单步撤销快照。`canUndoItemEdit` 和 `undoItemEdit` 按稳定条目 ID 核对模型与磁盘中的编辑后内容指纹及完整 MIME SHA-256，再原子恢复完整原始 MIME。恢复沿用磁盘中最新别名、置顶、来源、时间和图标。删除或正文、样式、MIME 集合变化使撤销失效，分页卸载可继续从磁盘核对，保存失败保留重试机会。成功撤销后清空快照，状态变化通过 `itemEditUndoChanged` 通知宿主。

`requestItemOcr(boardId, itemId, forceRefresh=false, viewGeneration=0)` 与 Widgets 的识别请求共用 OCR 调度。开始、完成和失败信号携带应用映射中的 board/item ID，手动与自动工作请求都保留来源内容指纹和独立代次。过期或重复回调会被忽略，来源内容变更或删除时返回失败。应用每次接受一个手动请求，图片准备阶段也占用该请求，同一条目的自动识别尚在进行时返回忙碌错误。forceRefresh 跳过侧车命中并重新识别。

`ClipboardApplication::OcrPresentation` 通过 `ocrPresentationChanged` 发布完整 Result、QImage、图片加载/错误状态和 viewGeneration。缓存先在请求返回前同步发布正文，再异步重建底图，补图过程独立于 OCR 引擎。首次与缓存均核对来源代次、内容指纹、输入尺寸和 RGBA8888 摘要后提供词框，图片失败或绑定失配仍允许读取和复制正文。Widgets 继续接收原有纯文本完成/失败信号。

手动、自动与缓存统一采用磁盘图片、小图时更大的内存图片、空图时缩略图的准备顺序。文件字节读取和像素摘要在 worker 执行，`LocalSaver::loadFromRawData` 与完整 `getImage()` 解码留在 GUI 线程，保留 Windows MIME 优先级和原方向。工作线程仅捕获路径、字节、QImage 和请求代次。此边界仍有 GUI 解码耗时，内存回退的惰性加载也可能同步读取磁盘。

OCR 结果只向磁盘指纹仍匹配的来源或相同内容副本写入侧车，并刷新对应搜索索引。新侧车记录内容指纹，兼容旧侧车缺少该字段的缓存。Widgets 继续使用既有识别信号和 `lastOcrItem()`，被拒绝的请求不会覆盖当前手动来源。

来源或同内容副本尚未首次落盘时，应用按目标 board/item 保存完整 Result、来源指纹与请求代次，等待板服务的 `pendingItemReady` 或持久化变化后再写侧车。各目标分别完成保存，已落盘副本的成功不会取消来源的等待。写入成功、来源或目标失效、来源发起更新请求时清理对应待保存状态。完成核验允许从磁盘轻量条目找回已经移出当前分页模型的来源。

窗口或测试调用者持有sessions，每个session是service/model的QObject父级。resolveItem返回当前条目值快照，缺少身份返回空；完整MIME留在C++，发布复用ClipboardPasteController，不引入第二套恢复/Windows会话。

PasteStackSession在应用生命周期内持有临时队列。入队会物化独立MIME快照并使用独立entry ID；队列排序、消费与撤销不修改来源板块，进程退出后不恢复队列。

开启连续收集后，应用将监控器确认的实时复制顺序追加到队列。后续 MIME 补全按采集条目标识更新对应的实时快照。粘贴、清空或关闭队列会停止收集。

`isCapturePaused`、`setCapturePaused` 和 `capturePausedChanged(bool)` 向两个宿主提供同一采集开关。暂停清除等待索引的暂存采集，停止 Paste Stack 连续收集，阻断晚到的采集和 MIME 补全；恢复后不会补采暂停期间的当前内容，连续收集需主动再开启。一次暂停会作废本次启动的延迟初始采集。

拖出队列条目时，应用按独立队列 ID 保留该次操作并导出 MIME。系统接受复制投放后移除条目，并可通过队列撤销恢复原位置。拖出与队列粘贴互斥。

Widgets的ClipboardAppController只转接旧信号/可见性；ScrollItemsWidget绑定同一session，Presentation承接分页、选择、预览和装载策略。异步数据只由一条回补路径修改，主线程更新model，后台读写仍经service。复用widget/中的纯编排辅助类不会创建窗口，本片不移动其文件。验证见[P02](../docs/verification/p02-qml-adapter.md)。

application首次loadFromSaveDir在历史索引/装载完成后单次prime，重新装载不重复初始采集。索引就绪前到达的实时复制按到达顺序暂存并逐条处理，避免启动期间只留下最后一条；暂停采集会清空整批暂存内容。默认自建monitor；也可转入一个独占monitor实现，所有权归application。隔离测试只替换OS采集边界，真实应用的装载、去重和保存路径照常执行；不会开放测试profile的系统剪贴板许可。

`ClipboardApplication` 持有 `LocalMcpService`，在其他应用服务退出前关闭私有监听和外部请求。服务默认关闭，按客户端、工具及精确看板 ID 校验每次请求，授权变更会关闭受影响连接并取消后台读取。`server/discover`、`ping`、`tools/list` 和 `tools/call` 使用 2026-07-28 协议，工具输入 schema 枚举当前客户端获准的看板 ID，三项工具复用板服务的全文搜索、有界正文与 checked 别名提交。凭据原子保存成功后才发布权限状态，客户端名称仅用于管理显示。详细配置见 `../mcp/README.md`。

`ClipboardApplication` 持有默认关闭的 `LocalWritingService`，退出时先停止其自建的 llama-server 进程。润色从指定看板读取一条已保存纯文本，通过板服务的异步正文读取限制输入为 24 KiB，并在推理请求、结果和确认复制时核对来源快照。来源核验沿用索引、内容指纹和磁盘 stat 快照，外部写入若保留相同 stat 信息仍受既有有界核验限制。

`LocalWritingService` 校验用户选择的本地可执行文件和最大 3.5 GiB 的 GGUF 模型，以私有密钥通过本机回环地址访问自建引擎。实际提示上限为 2560 token，输出上限为 512 token，读取正文、应用模板、分词和生成共用 60 秒预算，模型启动另有独立的 45 秒预算。取消、清理和配置变更使旧回调失效并停止自建引擎。结果通过 `stateChanged` 提供纯文本、截断提示和复制状态，`copyResult` 复用共享发布确认路径，复制成功后保留结果供核对。

P17b 在 `LocalWritingService` 中共用一个互斥的 rewrite/related 生命周期。相关条目查找独立默认关闭，主动读取来源看板内来源已知且未排除的已保存纯文本。来源最多 2048 UTF-8 字节，按最近时间筛选至多 8 个不同指纹候选，每项摘要最多 512 UTF-8 字节，结果最多 3 项。提示只提供编号候选，完整返回值必须是无重复的本地编号 JSON 数组，允许空数组，标题和摘要从本地快照映射。

related 使用专用 worker reader 检查完整有界 MIME 目录及当前仍保留的敏感标记。发送、完成与跳转均复核设置、来源和候选快照，未知或排除应用、待保存和同指纹条目跳过。关闭、取消、替换请求及隐私或模型配置变化会取消读取、清理摘要并拒绝晚到结果，`copyResult` 拒绝 related 模式。旧记录可能缺少来源或已丢失标记，覆盖率受限且无法核验所有敏感内容，屏幕上下文仍待后续切片。

相关查找复用自有 llama.cpp 进程、私有 key/listener 和响应边界，单请求 60000 ms 覆盖来源、候选读取及 template/tokenize/inference，模型启动另限 45000 ms，启动后恢复剩余请求预算。真实模板测量最多 2560 tokens，超限整项减少候选并重新测量，来源本身超限会报错。无合格候选直接成功返回空结果并跳过引擎。

`MPASTE_BUILD_TESTS` 下的 related 响应回调再次要求隔离 `RuntimeProfile::isTest()`，跳过真实引擎、模板与 token 测量，保留真实磁盘读取、隐私判断、来源/候选快照和 JSON 结果映射。该合成边界无法验证真实语义排序质量或模型资源性能。

`ClipboardApplication` 持有 `FolderShareService`，从所选条目的保存快照发布到独立交换目录，并将完整包显式导入已有看板。`requestPublish` 和 `requestImport` 提供独立快照发布与导入。导入账本先写入固定本地 UUID，保存及精确 MIME 回读后再更新模型，重复导入沿同一记录恢复。来源身份、取消代次和来源变化沿应用及看板服务核验。

`requestPublishLinkedRoot(boardId,itemId)` 建立来源关联，`requestImportAndLink(shareId,targetBoardId)` 为接收端预分配稳定的本地 UUID。两端随后通过 `requestPublishUpdate(boardId,itemId)` 发布以当前基线为父版本的更新，`requestApplyUpdate(shareId,boardId,itemId)` 只接受同 origin、同 lineage 的直接后继。`relations()` 返回本地关联及清单、载荷、完整 MIME 基线，刷新同时读取包元信息和账本。已完成版本先核对包的不可变身份，再保留后来发生的本地编辑或删除。

`ClipboardBoardSession::sharedItemMime` 通过当前索引快照读取有界原始 MIME，并核对已加载模型与原文或现有显示构造器的精确 CF_HTML 清理表示。`applySharedUpdate` 检查完整 MIME 基线，通过完整 `LocalSaver::loadFromFile` 读取最新磁盘元信息后替换所有内容格式，保留条目 UUID、别名、置顶、复制时间、来源应用、标题、URL、图标和 favicon。保存使用 checked 现有条目路径，精确回读后更新模型及通知。完整 MIME 相同的远端版本只推进关联基线。

`folder-sharing/imports.json` 在下一次账本写入时原子迁移为 v2，保留原快照 pending/complete entries，并加入 links 和 operations。账本上限为 4 MiB，entries、links、operations 总记录上限为 10000。所有写入复用读取时的 schema、唯一性和总数校验，独立快照导入同样检查三数组总量。每次关联发布先纯序列化，再持久化固定版本、目标 UUID、包摘要、原始 manifest 和 old/new MIME 意图，随后才创建交换目录与载荷，同一 `QLockFile` 覆盖 worker、GUI 内容提交和账本完成。新应用在写 pending 前先核对旧基线，恢复中的目标只允许精确旧内容或预期新内容，第三种内容会报冲突。发布恢复复用原版本 UUID，覆盖版本目录尚未创建、载荷已暂存和清单已提交三个窗口。

目录读取、摘要和常规包校验在后台执行。本地最多 16 MiB 的保存、精确回读、图片解码，以及发布最终清单的提交与读回仍有 GUI 同步段。提交前取消作废晚回调并等待 worker 结束，进入内容提交后继续完成账本或提示重试同一操作。共享目录权限决定文件可读写范围，每次更新由用户显式触发。

P18c 增加 `createIdentity`、`localIdentity`、`pairPublisher`、`trustedPublishers` 和 `revokePublisher`。配对须提供公开身份及经独立可信渠道确认的完整 SHA-256 指纹，同一发布 UUID 的不同公钥被拒绝。专用 `requestPublishAuthenticated` 与 `requestPublishLinkedRootAuthenticated` 显式发布认证版本，更新沿持久化关联的原认证模式执行。签名包在 worker 解码时验证，在正常导入、关联、应用、已完成重放与 GUI 最终提交前重新读取本地持久化信任。认证关联拒绝未签名后继，当前接受的实际签名者 UUID 和公钥随每次基线保存。

签名清单的完整字节先写入 pending 意图，发布重试与重启恢复继续使用原版本和签名。认证独立快照复用该事务路径，完成后只记录操作。撤销先原子保存，再推进请求代次并取消尚未提交的工作。内容已进入持久化收尾时等待账本完成后再变更信任。撤销作用于本接收 profile 未来接受该发布者的内容，既有副本和其他接收端的目录读取能力仍由各自权限管理。

P18d1 为 `FolderShareService` 增加显式创建本机接收身份、读取公开接收卡、配对、列出和移除接收者的接口，以及 `recipientIdentityChanged`。公开 map 仅携带 profile UUID、公钥、算法、key ID、完整指纹和公开卡片，列表追加本地备注。创建操作在后端先检查接收记录，再经正常路径创建缺失的签名身份，成功后保存 profile UUID。读失败通过 error map 或输出参数传递，变更失败走已有状态反馈，忙碌时拒绝新的身份变更。

配对与移除修改独立接收者目录，成功后递增 service 请求代次并刷新共享窗口。创建接收密钥也刷新签名身份页。移除反馈说明目录项已删除，内容加密交付和内容撤权由后续共享更新实现。两个宿主继续使用同一 application service 和共享对话框。
