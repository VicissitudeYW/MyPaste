# P02f2 工具栏居中与完整名称

## 结果

2026-12-01 按截图反馈恢复工具栏组合的居中位置，导航项在宽屏按完整标题自然排宽；窄屏仍限制到导航视口并允许横向滚动。无状态/错误时隐藏底部状态栏，真实状态仍使用原有状态栏呈现。

Quick 应用契约先在旧布局下得到 **48/2**：居中长名称与无快捷键底栏两项失败；完成后 **50/0**。旧版本的固定180 DIP导航标题上限已移除。已有窄尺寸矩阵继续覆盖1440、800、300、268 DIP、搜索展开、滚轮到达和实际板块点击，并新增居中几何与长标题完整绘制的行为断言。

离屏合成图已核对：

- `build/p02f-ui-build/p02-contract-profile/artifacts/p02d-light-1600x360.png`：搜索/导航组居中，导航标题完整，底部快捷键提示消失。
- `build/p02f-ui-build/p02-contract-profile/artifacts/p02d-light-800x360.png`：中等宽度下组合仍居中，卡片继续完整显示。
- `build/p02f-ui-build/p02-contract-profile/artifacts/p02d-light-300x200.png` 与 `p02d-light-268x168.png`：窄面板保持居中，导航裁切在列表视口内且控件可达，底部无说明文字。

Quick 与 Widgets 各 **4/4 CTest**。Windows 隔离验证报告分别为 `build/p02f-ui-build/p01-verification/p01-run-afb74e045bf5442088663900749bae25/summary.json` 和 `build/p02f-widgets-build/p01-verification/p01-run-53cf040b0f29428bb4305ed6a707d9c7/summary.json`；两者 `passed=true`、20个原运行文件未变、系统剪贴板未请求。

## 日常版本

用户已授权更新并启动日常应用。Release包安装到 `%LOCALAPPDATA%/Programs/MyPaste/versions/2026-12-01-p02f2-c4113043e395`，EXE SHA-256 为 `C4113043E395AEDD803C4DACC0E56A4C9F0D287AF8E6C1892A870F9F7B0CE05A`；桌面及仓库快捷方式已指向该版本，原快捷方式和 `current.json` 备份于 `build/p02f-daily-release/daily-backup-p02f2-0a13a95b0f7f4cabb0d41d8ea2e5dc8b`。

旧版 PID 31268（P02f Release）正常响应但隐藏；向该进程的主线程发送 `WM_QUIT` 后确认其退出，未结束其他进程。新版 PID 27756 使用上述安装目录运行，SHA与打包EXE一致，响应正常，窗口 `0xFE0EF4` 处于 Windows 可见状态（标题 `MyPaste — Qt Quick`）。离开 MyPaste 前台后再次读取仍可见，支持 P02f1 首次显示/失焦恢复契约。原生屏幕截图工具未能把该窗口枚举为可操作目标，故此记录不声称完成原生像素/苹方截图验收；请用户直接检查当前桌面画面。

本片未启用系统剪贴板测试，未修改快捷键注册表、日常设置或历史内容；没有触碰 P02g 动效。
