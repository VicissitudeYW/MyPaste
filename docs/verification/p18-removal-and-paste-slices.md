# P18 移除与 Paste 切片整理

日期为 2026-12-06。用户已授权取消跨设备同步与共享，并要求后续先做样式，再做功能。本轮对应 S00。

## 变更范围

- 同步覆盖 P05g 隔离树与 `D:/Projects/Cpp/MyPaste` 主目录。主目录已有的 P18d1 接收者身份实现一并删除。
- 删除 P18 专用共享服务、快照包、身份模块、共享对话框及契约源码，共 11 个文件。
- 删除 application 持有对象、会话专用导入与关联更新接口、Quick 卡片和托盘菜单、Widgets 设置入口、构建与测试 CLI 接线、专用配置读写及翻译。
- 设置页使用“存储”和“历史保存目录”，本机保存目录及文件变更监听继续承担历史刷新职责。既有 profile、历史文件和旧共享资料保留在原位置。
- 普通编辑与撤销所用的 MIME 版本摘要迁回 `ClipboardBoardSession`。格式名按 QMap 顺序编码，继续使用 `QDataStream::Qt_6_0`、相同的键与载荷序列及 SHA-256。
- 用[中文功能清单](../superpowers/plans/2026-12-06-paste-remaining-slices.md)说明每组切片对应的 Paste 操作、实现状态与剩余边界。P16/P17 排在核心体验之后，P18 全部后续项取消。

## 构建与静态检查

主目录执行下列已有构建入口，结果 exit 0。缓存确认 Debug、Quick 开启、测试开启，构建包含 MPaste、MCP bridge 与 profile_tests。

```powershell
./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build
```

两树的 `git diff --check` 与 `git diff --cached --check` 通过。翻译 XML 解析成功，保留的 LocalWritingService 加载提示已核对。目标生产目录的 FolderShare 符号、共享测试 CLI 和专用 bcrypt 链接均已移除，crypt32/advapi32 继续用于既有本地服务。

功能清单与冻结设计中的新增本地链接均存在。两树保留的产品源码一致。隔离树 `qml/Main.qml` 的预存 P05g 改动单独保留在工作区，暂存版本只包含本轮删除及文件头同步。

## 定向离屏契约

使用独立合成 profile、`QT_QPA_PLATFORM=offscreen`、显式平台插件路径和软件 Quick 后端运行一次既有 application 契约筛选。测试未获得系统剪贴板许可，进程已退出并释放。

| 契约 | 结果 |
| --- | --- |
| applicationUsesStableIdsAndRetainsMimeWithoutAWindow | 通过 |
| quickTextEditUndoRestoresMimeAndKeepsLaterMetadata | 重命名检查失败，提示历史仍在加载 |
| quickRichTextEditorPreservesMimeAndRejectsStaleRevision | 重命名检查失败，同上 |
| quickColorEditorKeepsSourceAlphaAndExactMimeUndo | 重命名检查失败，同上 |
| quickImageTransformsKeepOriginalPixelsMetadataAndExactUndo | 重命名检查失败，同上 |

QtTest 汇总为 3 passed、4 failed，包含 init/cleanup，耗时 1200ms，退出码 4。详细输出保存在本轮 `build/remove-p18-contracts.json` 指向的隔离 profile 中。

失败位置均进入未修改的 `renameItem()`，由未就绪的服务索引拒绝。对应夹具直接写合成文件并 appendLoaded，缺少其他新夹具已使用的索引加载与等待步骤。文本契约在失败前已完成第一次编辑、撤销及原始双 MIME 字节核对。其余契约也已到达各自后续重命名检查。

静态比对确认本轮未修改四个夹具、索引服务、重命名方法或数据格式。删除前共享服务的构造也没有启动历史索引的副作用。未运行删除前二进制作动态对照，四项契约整体继续记录为失败，完整后半段覆盖留待索引夹具修复后复验。

## 独立审查

按数据兼容与生命周期、范围与文档两组进行星驰只读审查，再以独立干净上下文执行 Skeptic 复核。审查报告保存在本轮 build 目录。

范围审查发现并修复了三处文档同步问题，分别为 QML README 的旧共享入口、误删的 utils P17b 与 widget P13d1 说明，以及 LocalWritingService 同源加载提示被误删的翻译。数据组确认 MIME 摘要算法等价，未发现此次删除引入的核心缺陷。

独立干净上下文 Skeptic 已复核两组发现及修复，未关闭确认问题为 0，同意在明确记录验证边界后提交本轮范围。报告分别为 `build/p18-core-verifier.md`、`build/p18-scope-verifier.md` 与 `build/p18-clean-skeptic.md`。提交指针由项目记忆记录。

## 验证边界与后续

S00 当次完成源码移除、构建与静态核对，四项编辑契约的完整通过状态在当次仍开放。日常运行包仍需走后续交付流程，当前报告记录本轮源码与 Debug 构建。

后续首先对照主面板样式，再处理类型卡片、现有控件与窗口、动效。P05g 已完成并提交，P17c 的未完成源码及原有暂停边界继续由[项目记忆](../../.agent/MEMORY.md)指向交接树。

2026-12-06 的 S00a 已补齐四项编辑夹具的索引准备，以及颜色和图片菜单撤销的异步与可见性前提。文本和富文本在首轮完整通过，颜色和图片在修正后的两组复验完整通过。两轮原始结果、不同二进制和环境边界见[编辑契约前置条件报告](s00a-edit-contract-preconditions.md)。
