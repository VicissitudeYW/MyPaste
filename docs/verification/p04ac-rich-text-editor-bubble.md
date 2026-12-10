# P04ac 富文本编辑气泡整体样式

2026-12-10 对照 Paste 编辑器参考 `build/p03j/references/official-preview.png` 与 P04z 的浅色编辑截图，将非 Compact 普通浅色富文本编辑表面收敛为单个暖色半透明外壳、共色箭头、暖白正文区和浅暖色边线。格式按钮取消常驻灰色方块，悬停、按下和键盘焦点反馈以正圆显示；暗色、Compact 与高对比继续沿用原浮层表面、按钮选中底色和圆角。改动不触及普通文本编辑、预览及编辑提交逻辑。

| 验证 | 结果 |
| --- | --- |
| Windows Quick Debug + Tests 构建 | `tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/p04ac`，通过；首次沙箱内编译子进程被拒，获准路径重跑成功 |
| 编辑器焦点与输入用例 | `qmltestrunner.exe -input tests/quick/tst_itemEditorFocus.qml`，10 PASS / 0 FAIL / 0 SKIP |
| 独立浮层宿主契约 | `quickFloatingSurfacesFitWorkAreaAndCloseWithPanel`，3 PASS / 0 FAIL / 0 SKIP；包含四种格式命令、IME 禁用、工作区夹限、面板隐藏清理与原始内容保留 |
| 浅色/深色/短窗渲染帧 | `build/p04ac/profile-review-r2/artifacts/p04z-editor-panel-light.png`、`p04z-editor-panel-dark.png`、`p04z-editor-short-light.png` 与 `p04z-editor-short-dark.png`；常规浅色整体暖色、暗色方形选中底、短窗旧表面均目视核对。按钮门控和窄宽正圆反馈按独立复核修正 |

截图使用独立合成 profile 和 offscreen/software 后端。该路径不证明 Windows DWM Acrylic 模糊、GPU 阴影、实体 DPI 或逐像素官方等价，仍需对应桌面环境验收。
