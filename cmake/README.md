# 构建检查

`CheckApplicationBoundary.cmake` 在配置和每次 MPaste 构建前检查 `app/` 的直接 include。共享层不能反向引用 `widget/`、`quick/`、`qml/`（包括相对路径及 Windows 大小写别名）；已移除的 QApplication/QWidget/QDialog 引入也会被拦截。它检查直接依赖，不替代编译器或完整的传递依赖分析。

可独立执行 `cmake -P cmake/CheckApplicationBoundary.cmake`。拒绝信息附来源文件、目标和迁移建议；合成探针可用 `-DMPASTE_SOURCE_ROOT=<fixture-root>` 指定仅含 `app/` 的隔离目录。
