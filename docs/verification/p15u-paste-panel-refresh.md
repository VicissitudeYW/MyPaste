# P15u｜Paste 面板七项改进与桌面部署

日期：2026-12-11

## 已完成的界面切片

1. Quick 面板收敛为单一外沿；横向滚动条移到卡片下方并预留空间，避免覆盖卡片。
2. 工具栏移除“新建文本”和“Paste Stack”按钮，相关管理入口保留在看板菜单中。
3. 普通浅色面板降低前景色层不透明度，以增强 Acrylic 观感；DWM 实机效果仍需桌面验收。
4. 卡片优先使用分辨率最高的真实来源应用图标，并改善按显示器 DPR 请求图标的清晰度。
5. 卡片头将真实应用图标强调色轻度混入原配色；无图标时保留原配色，色值卡、高对比和 Compact 走原有路径。
6. Quick 主窗口使用 Medium 字重，延续本机苹方优先及系统字体回退，不随应用分发字体。
7. Windows 默认全局快捷键设为 Win+Alt+V；只迁移旧默认 Ctrl+Win+Shift+V，用户自定义值保持不变。

## 构建与定向验证

- Windows Release/Quick 打包成功，测试入口关闭；`package-result.json` 为 `status=completed`、`passed=true`，桌面验收字段为 `not_run`。
- 卡头强调色 QML 定向契约 40 PASS / 0 FAIL / 0 SKIP；C++ 模型/通知定向契约 55 PASS。
- 字体定向契约 3 PASS / 0 FAIL / 0 SKIP。
- 热键隔离 profile 验证覆盖默认值、旧默认迁移及自定义快捷键保存，命令退出码为 0。
- Release 包中 `MPaste.exe` SHA-256：`5169153743FF3ED838267DB7D89675353261A4B2BF182E91E2777DB3950693A2`。
- 本地打包记录的许可材料状态为 `partial`；不影响应用文件哈希与桌面入口核对。

## 桌面安装核对

- 当前安装目录：`C:\Users\ADMIN\AppData\Local\Programs\MyPaste\versions\20261210-220156-5169153743ff-d45107125f894f4a8c4fc7f5b4fc1bba`。
- `current.json` 中的程序路径与桌面 `MyPaste.lnk` 目标一致，快捷方式参数仍为 `--ui=quick --show`；安装文件 SHA-256 与打包记录相同。
- 上一可用版本仍保留：`C:\Users\ADMIN\AppData\Local\Programs\MyPaste\versions\20261210-160004-e4a322e00b80-a5eebd12498e405e9ec8ba17a198495f\MPaste.exe`，SHA-256 `E4A322E00B80FBB228DBD91312573907742256F3FD1A8FB60729DBC792EB7E34`。
- 安装器返回 `passed=true`、`RequiresRestart=true`。本轮未启动或关闭日常实例；用户退出旧实例后再从桌面快捷方式打开即可运行新版本。

## 尚待实机确认

没有通过本次安装报告确认原生 DWM Acrylic 模糊、物理 DPI 下图标观感或实际 Win+Alt+V 按键唤起。相关视觉与输入验收需在桌面上确认；离屏契约和 Release 打包不能替代这一步。
