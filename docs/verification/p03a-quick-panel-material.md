# P03a Quick 主面板材质

**状态：已完成代码集成。** Quick `QWindow` 显示后调用项目 Windows DWM acrylic helper，主题变化时对可见面板刷新材质。Helper 复用原 QWidget 路径中的 tint 与 composition API，并返回 Windows composition API 是否成功。其他平台或 API 不可用时沿用 QML 当前的半透明面板底色。

Quick ON Windows 构建通过，聚焦离屏回归与 P05a/P06a 一起运行，共 5 passed / 0 failed。`git diff --check` 通过。没有打开可见窗口，故当前没有实际目视确认 DWM acrylic 效果；QML 回退路径仍可读。

构建命令为 `tools/windows/build.ps1 -WithQuick -WithTests -BuildDirectory build/p02-qml-build -Parallel 4`。未运行全量验证套件或系统剪贴板测试。
