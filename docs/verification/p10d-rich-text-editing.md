# P10d Quick 富文本编辑

Quick 卡片菜单的“编辑正文”支持受支持的 HTML 条目，复用原有编辑弹层。正文编辑保留 Qt 支持的粗体、颜色、链接等格式，保存时从同一个 QTextDocument 生成 HTML 和纯文本，沿用原条目 ID、复制时间、别名、置顶、来源和图标。保存失败时保留编辑草稿。

打开编辑器时记录完整 MIME 集合的 SHA-256 版本。提交前同时核对模型和磁盘，包含仅样式变化的外部修改。旧文件的 CF_HTML 头、尾部数据及格式名通过 LocalSaver 的可选原始字节读取保留。已经采用既有显示加载器清洗过的模型，只接受与原始载荷或其既有显示表示精确相同的内容。

未修改保存与取消保留原文件字节。实际保存使用 QSaveFile 原子提交，每个看板沿用最近一次成功内容编辑的单步撤销。撤销恢复完整原始 MIME，同时保留撤销时磁盘最新元信息。纯文本与富文本共用保存及撤销路径，撤销保存后以原始 MIME 回填模型。

## 验证记录

2026-12-05 执行 `tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build` 成功，日志为 `build/p10d-build.txt`。工具链为 Qt 6.11.2、MinGW 13.1、Windows 11。

同一隔离 profile 离屏执行两个定向契约，包含初始化和清理共 4 passed、0 failed。

- `quickRichTextEditorPreservesMimeAndRejectsStaleRevision` 通过真实 Main.qml 菜单打开编辑器，覆盖 CF_HTML 头尾原字节、无修改保存、取消、中文输入法组合与 Ctrl+Enter 提交，核对 HTML 和纯文本一致、粗体颜色链接语义、最新别名与置顶保留、完整原 MIME 撤销、样式冲突及不支持格式拒绝。
- `quickTextEditUndoRestoresMimeAndKeepsLaterMetadata` 验证共享撤销路径的既有行为，包含 Windows 文件句柄阻止原子提交后的保留与重试、外部变化和同指纹空白变化。

报告位于 `build/p10d-final-3925fa80fb98438b8ac86bcbd9ab5713/artifacts/application-contracts.txt`。提交失败警告来自预期的 Windows 文件锁场景。离屏进程执行后已退出。

星驰子代理只读审查的规格符合与质量结论均通过，记录为 `build/p10d-review.md`。旧已物化模型的兼容分支经源码核对，当前契约初始使用轻量加载，尚未单独强制覆盖该分支。差异检查通过。

## 支持范围

编辑器接受一致的 UTF-8 HTML 和纯文本 MIME 表示。未知私有正文格式、无效 UTF-8、同格式的冲突表示及含嵌入或外部资源的 HTML 会显示具体错误。

实际修改后由 Qt 重新序列化 HTML，保存语义以 Qt 富文本支持范围为准。当前弹层用于保留已有格式的正文编辑。撤销快照在当前进程内每看板保留一份。真实桌面的键盘焦点和目标应用接收仍待桌面验收。
