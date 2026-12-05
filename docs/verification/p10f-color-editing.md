# P10f Quick 颜色值编辑

2026-12-05。实现覆盖独立六位 HEX 纯文本和原生颜色值，使用同窗草稿、完整 MIME 来源版本与共享单步撤销。

## 数据语义

颜色编辑器接受带可选 `#` 的六位 RGB，原生颜色另有 0–255 的 Alpha 输入与实时色块。纯文本颜色保持不透明，实际修改后生成规范的 `#RRGGBB` 纯文本。原生颜色实际修改后从同一个 QColor 生成原生颜色和文本，含透明度时文本使用 Qt `#AARRGGBB` 顺序。这些输入和输出约定为本片实施选择。

打开编辑器时固定来源看板、稳定条目 ID 和磁盘完整 MIME 版本。保存前核对版本，使用最新元信息并复用原子保存、去重与完整 MIME 单步撤销。取消及可见 8 位 RGBA 无变化保存保留原文件字节及此前有效撤销，原生高精度通道不会因未改草稿被重新量化。

旧 color-only 条目需要在轻量加载时恢复可用色值，卡片角色读取继续使用内存中的显示数据。原文件版本、MIME 字节、指纹与原有文本语义保持兼容。

## 验证

`tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build` 成功，日志为 `build/p10f-build.txt`。构建中仍有既有未使用函数和忽略 `qWaitFor` 返回值的警告。

独立合成 profile 配置 `QT_QPA_PLATFORM=offscreen`、明确 Qt 平台插件路径和软件 Quick 后端，运行以下三个定向契约。含初始化和清理共 5 passed、0 failed，耗时 460 ms。

- `quickColorEditorKeepsSourceAlphaAndExactMimeUndo`
- `recognizesStandaloneHexColorsWithoutChangingTextMime`
- `quickTextEditUndoRestoresMimeAndKeepsLaterMetadata`

日志保留在 `build/p10f-final-ea634c678a8e4d4ca70366d0d4f79987/artifacts/application-contracts.txt`。颜色契约通过真实 Main 菜单打开编辑器，核对文本大写 HEX、原生半透明色保存和共享导出、同 ID 跨板来源、取消与无变化、非法输入和 IME、最新元信息、磁盘读回、精确原 MIME 撤销、轻量色值以及仅 Alpha 外改冲突。共享撤销契约的拒绝访问警告来自其故意构造的保存失败场景，最终重试断言通过。测试后无 MPaste 进程。

星驰独立规格与质量审查通过，无确定 P1/P2，记录为 `build/p10f-review.md`。高精度 QColor 的未改草稿、去重色载荷引用和损坏 hint 降级已核对源码，未单独强制运行。真实桌面交互、焦点恢复及外部应用原生色值接收仍待桌面验收。
