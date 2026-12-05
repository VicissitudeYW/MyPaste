# P04e 设置键盘焦点

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施。

## 改动

完整设置窗口的侧栏和主题分段按钮恢复键盘焦点。Tab/Shift+Tab 进出 Qt 原生互斥组，组内方向键移动并激活按钮，Space 可激活当前按钮。焦点使用现有蓝色强调轮廓，透明边框预留空间，侧栏外尺寸为 180×40 DIP，主题按钮外高度为 28 DIP。

## 验证

Windows Quick Debug 构建 exit0，命令为 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`。最终日志为 `build/p04e/build-review1-final.log`，保留既有 AutoMoc 与 QDateTime 弃用警告。

`settingsButtonsSupportKeyboardFocus` 在显示窗口前检查九个按钮的初始 TabFocus，从组外发送真实 Tab 进入侧栏。浅深主题逐一双向访问六个页面，检查实际焦点、当前页面、Space 激活、首次 Tab 进入主题组、三个主题切换和 Shift+Tab 离开。契约在窗口显示后应用目标主题并断言实际表面明暗，比较聚焦和失焦边缘像素及按钮外尺寸，保存浅深主题的侧栏和主题焦点四张合成截图。

含初始化和清理共 3 PASS / 0 FAIL，426 ms。新 GUID 空 profile 位于 `build/p04e/profile-86395dcaa47e4e22819b95ad8ab06ef4/`，结果见 `build/p04e/test-result.json`。PID 46424 正常退出。父流程实际查看最终浅深侧栏截图，实际表面与焦点轮廓符合预期。

首轮契约误以为组内所有按钮都会保持 TabFocus，第二轮误以为首次 Tab 会进入已选主题。Qt 6.11.2 的 `QAbstractButton::focusInEvent` 会调用 `fixFocusPolicy`，组内只保留当前焦点按钮的 Tab 入口。首次进入按焦点链到达首按钮。最终契约按该原生行为检查完整可达性，业务代码未增加焦点策略覆盖或自定义按键处理。

## 审查与边界

首轮审查发现两项契约覆盖缺陷。显示窗口会覆盖先前应用的测试主题，原深色侧栏截图实际为浅色，现改为显示后应用并检查实际表面像素。原程序化侧栏聚焦会触发 Qt 自动补回 TabFocus，现先断言初始策略，再从组外真实 Tab 进入。两项修复已合并重建并通过上述最终定向执行。

两组星驰 Verifier 与独立干净上下文 Skeptic 均 PASS，确认缺陷 0 项。首轮记录与两项关闭依据保存在 `build/p04e/contract-verifier.md`、`visual-verifier.md` 和 `skeptic.md`。定向 `git diff --check` 通过，保护文件 SHA256 与片前记录匹配。

Context7 返回月度额度耗尽，直接读取 Qt 官方 QButtonGroup 文档和 Qt 6.11.2 对应 `qabstractbutton.cpp` 成功，材料在 `build/p04e/native-focus-doc-check.json`。本轮使用 offscreen/software、合成数据和独立配置，结束恢复隔离配置的原主题。offscreen 存在 `propagateSizeHints` 能力提示和工具链字体目录警告。原生窗口、系统主题跟随效果、多屏/DPI 与真实桌面焦点仍按总项保留验收边界。
