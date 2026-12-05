# P11c Quick 内容保存

Quick 卡片右键的“保存到文件”按来源看板和条目 ID 导出文本、HTML 或原图。全局搜索结果保留实际来源，即使两个看板存在同名条目也分别解析。默认文件名、目录、过滤器和后缀由 `ClipboardBoardActionService` 提供，Widgets 与 Quick 共用。

文件选择器使用保存模式，并在选择器内设置默认后缀。图片切换格式时更新默认后缀，覆盖确认使用最终目标路径。选择器打开期间暂停面板失焦隐藏，关闭后恢复仍可见面板的焦点。用户确认保存时重新核对来源内容指纹，来源已经删除或改变会返回错误。

文本和 HTML 按 UTF-8 写出，图片加载原始 MIME 后根据最终文件后缀选择编码。文件通过 `QSaveFile` 提交，编码、写入或提交失败时保留已有目标。导出错误显示在面板状态中，成功反馈在写入完成后出现。

## 验证记录

2026-12-05 执行 `tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build` 成功，构建日志为 `build/p11c-recheck-build.txt`。

离屏执行 `quickContentSaveExportsOriginalsAndPreservesFailedTargets` 通过，含初始化和清理共 3 passed、0 failed。契约核对 UTF-8 文本、原 HTML、持久化轻量图片的 640×480 原图像素、失败保留旧目标、统一命名与后缀，以及两板同 ID 和无效来源的处理。报告为 `build/p11c-final-bfe27c4966574f42873d71ba1e4faff2/artifacts/application-contracts.txt`。首次断言曾误设 LocalSaver 缩略图的固定尺寸，已改为验证缩略图存在且小于原图，再回跑通过。

`git diff --check` 通过。星驰子代理只读审查未发现确定的 P1/P2 问题。测试结束后确认无 MPaste 进程。

## 验收边界

离屏契约覆盖共享 writer 与 Quick 宿主直接导出命令。原生文件选择器、系统覆盖确认和真实桌面焦点恢复仍待桌面验收。原图载入与编码沿用共享服务的同步路径，大图片保存期间可能短暂占用 GUI 线程。

## API 依据

通过 Context7 的 `/websites/doc_qt_io_qt-6` 查询并核对 Qt 官方页面，确认保存对话框的默认后缀与覆盖确认、图片设备写入及原子提交行为。官方页面核对日期为 2026-12-05。

- [QFileDialog](https://doc.qt.io/qt-6/qfiledialog.html)
- [QPixmap](https://doc.qt.io/qt-6/qpixmap.html)
- [QSaveFile](https://doc.qt.io/qt-6/qsavefile.html)
