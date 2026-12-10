# P04ac 富文本编辑气泡整体样式

2026-12-10 对照 Paste 编辑器参考 `build/p03j/references/official-preview.png` 与 P04z 的浅色编辑截图，将非 Compact 普通浅色富文本编辑表面收敛为单个暖色半透明外壳、共色箭头、暖白正文区和浅暖色边线。格式按钮取消常驻灰色方块，悬停、按下和键盘焦点反馈以正圆显示；暗色、Compact 与高对比继续沿用原浮层表面、按钮选中底色和圆角。改动不触及普通文本编辑、预览及编辑提交逻辑。

| 验证 | 结果 |
| --- | --- |
| Windows Quick Debug + Tests 构建 | `tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/p04ac`，通过；首次沙箱内编译子进程被拒，获准路径重跑成功 |
| 编辑器焦点与输入用例 | `qmltestrunner.exe -input tests/quick/tst_itemEditorFocus.qml`，10 PASS / 0 FAIL / 0 SKIP |
| 独立浮层宿主契约 | `quickFloatingSurfacesFitWorkAreaAndCloseWithPanel`，3 PASS / 0 FAIL / 0 SKIP；包含四种格式命令、IME 禁用、工作区夹限、面板隐藏清理与原始内容保留 |
| 浅色/深色/短窗渲染帧 | `p04ac-rich-text-editor-bubble-evidence/p04z-editor-panel-light.png`、`p04z-editor-panel-dark.png`、`p04z-editor-short-light.png` 与 `p04z-editor-short-dark.png`；常规浅色整体暖色、暗色方形选中底、短窗旧表面均目视核对。按钮门控和窄宽正圆反馈按独立复核修正 |
| Daily Release 包 | 从已提交源码 `0090066` 构建 Release Quick，`MPASTE_BUILD_TESTS=OFF`、Windows deploy 开启；便携目录 164 个文件，必需 Qt/QML 插件、翻译、许可证和 MinGW runtime 均齐全。`MPaste.exe` SHA-256：`E4A322E00B80FBB228DBD91312573907742256F3FD1A8FB60729DBC792EB7E34` |
| 隔离 Release 启动探针 | 新包以 `--test-profile`、offscreen/software 启动并保持 7 秒；19 个 Qt 模块全部从包内加载，然后关闭本轮测试进程。没有读取日常历史、系统剪贴板或快捷键 |
| 日常安装与桌面入口 | `tools/windows/install.ps1` 返回 `passed=true`；当前版本目录为 `C:/Users/ADMIN/AppData/Local/Programs/MyPaste/versions/20261210-160004-e4a322e00b80-a5eebd12498e405e9ec8ba17a198495f`。`current.json`、桌面 `MyPaste.lnk` 和二进制摘要相符，参数为 `--ui=quick --show`；上一版 `2026-12-04-p02f3r-309f20a43bec` 保留。切换前后均无 MyPaste 进程；没有启动日常实例，`DesktopAcceptance=not_run` |

截图使用独立合成 profile 和 offscreen/software 后端。该路径不证明 Windows DWM Acrylic 模糊、GPU 阴影、实体 DPI 或逐像素官方等价，仍需对应桌面环境验收。

完成安装核对后删除了本切片的 `build/p04ac`、`build/p04ac-daily-snapshot` 和 `build/p04ac-daily-source.zip`，合计约 1.59 GB（1.48 GiB）；保留上述四张截图作为长期证据，测试源码没有删除。其他任务的工作区文件未清理。
