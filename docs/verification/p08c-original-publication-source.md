# P08c 原格式发布的原来源恢复

2026-12-06，在 `D:/Projects/Cpp/MyPaste` 实施，基线为 `8f2e899`。

## 改动

单条原格式发布首次导出失败后，`ClipboardPasteController` 仅通过条目记录的非空 `sourceFilePath` 调用 `LocalSaver::loadFromFile`。原文件缺失或损坏时，恢复失败会进入既有失败通知，来源模型保留供后续重试。此前按裸 item ID 搜索 Stared、Clipboard 的恢复分支可能发布别板同名条目的不同正文，本片将该发布分支绑定到原路径。

有效驻留 MIME 继续优先导出。v4–v7 精确路径 loader、同文件旧 MIME offset 重定位及原来源的纯文本降级复用已有逻辑。完整来源解析、异步发布与失败处理由共享 application/controller 入口执行。

## 验证与审查

Quick Debug 构建通过，入口为 `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，exit 0，约 139.9 秒。已有 QDateTime 弃用与计数窄化警告继续保留。

独立 GUID profile 使用 Hidden/offscreen/software，精确执行 `originalPublicationKeepsExactSource`。一次构建、一次定向执行完成，结果为 10 PASS / 0 FAIL / 0 SKIP，78 ms，计数含八个数据行及初始化、清理。PID 71380 已退出。

| 数据行 | 实际核对范围 |
| --- | --- |
| missing、corrupt | 真实纯 text/plain 文件轻读入模型后删除或截断，同 ID 双诱饵保持可读。正常应用请求返回接受，失败通知恰一次、publisher 零调用、成功回调零次。恢复原字节后，同一模型条目再次请求成功且发布原正文 |
| no-origin | 真实文件字节经空来源路径轻读，双诱饵存在时拒绝发布，保留原模型与文件 |
| resident | 空原路径的驻留文本、HTML 与含 NUL 的自定义 MIME 正常发布，各原始格式字节匹配 |
| v4-offset 至 v7-offset | 保留模型中旧 offset 后重写同一来源文件，显式确认 offset 已变化，正常请求仍读取原正文与自定义 MIME。旧版本覆盖文件名与头部 name 不同 |

所有行在请求后检查来源顺序、行、稳定 ID、原路径、fingerprint、驻留状态和文件字节，两个诱饵文件保持。成功发布检查实际内存 publisher 的载荷。调用使用 `requestItemClipboard(boardId,itemId,false,0,...)`，目标为 0，身份、前台、clipboard sequence 和 ESC 均由内存后端提供。共享日志中的 `setClipboard wrote system clipboard` 来自控制器原有日志文字，本次实际载荷由注入 publisher 持有，profile 的系统剪贴板权限保持关闭。

结果与进程记录在 `build/p08c/contracts-result.json`、`process-check.json`。原始 QtTest 日志为 `build/p08c/contracts-a467e6bf80ba4402ad41f8f0618f0c93/artifacts/application-contracts.txt`。四份实施文件在构建前冻结，五项保护路径摘要保持。二进制 SHA-256 为 `9A524AD0B3BEE7E4A951BE17EFF71A92E2A88F418DB071C6258F44D56A0F6412`。

两组星驰独立规则审查及干净 Skeptic 复核均为规格 PASS、质量 PASS，确认新增缺陷 0 项。记录为 `build/p08c/verifier-source.md`、`verifier-evidence.md` 与 `skeptic.md`。原来源二级纯文本降级仅作静态核对。

## 执行边界

本片动态验证集中在共享应用请求和 Windows 内存发布边界。Quick、Widgets 的菜单和预览复用同一控制器，本片对其派发关系作静态核对。真实目标应用的格式接收、原生焦点及系统剪贴板仍按 P08 总项保留待验。有效原路径被另一写入者替换后的内容版本保护没有新增保证，精确读取与实际发布之间的外部并发仍沿用现有行为。

P08c 期间另对 Paste Stack 的现有样式、源码和两张成功提示帧做有限核对，未确认新样式源码缺口。截图未展示完整队列弹窗，其布局与真实桌面待验边界见 `build/p08c/next-style-scope.md`。
