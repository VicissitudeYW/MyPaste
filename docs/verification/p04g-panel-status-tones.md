# P04g 主面板状态提示色

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施。

## 改动

`QuickPanelHost` 为状态文本增加 `Error`、`Success`、`Info` 语义。现有单参数写入默认使用 `Error`，空文本统一恢复 `Info`。文本或语义任一变化均发出 `statusChanged`，两个值都相同时才省略通知。QML 通过只读 `statusIsError` 属性选择颜色。

主面板错误继续使用现有 `tokens.error`，成功和中性反馈使用现有 `tokens.muted`。这一配色复用既有浅深主题。状态文案、布局与显示周期沿用原实现。

逐项标注九处非空成功写入，包括图片处理完成、三类撤销、加入看板、两类加入 Paste Stack、复制下一项和保存文件。图片处理中及重复加入看板两处使用 `Info`。其他拒绝或失败状态沿用默认 `Error`。

## 验证

Quick Debug 构建 exit0，命令为 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，日志在 `build/p04g/build-round1.log`。复用 `liveThemeAndErrorRecoveryRefreshPresentation` 与 `quickPanelAddsCardToActiveCustomBoard`，连同初始化和清理共 4 PASS / 0 FAIL，349 ms。新 GUID profile 为 `build/p04g/profile-e0ed6a43c1604c25a14d729ff72c86c3`，结果在 `build/p04g/test-result.json`，PID 48616 已退出。

契约核对浅深主题的实际表面、Success/muted、Error/error 和搜索清空后的 Info/隐藏，以及真实右键菜单关闭后的成功、重复加入中性提示和无效目标失败。父流程实看三张 `p04g` 合成结果帧，主面板提示完整可读。截图用于状态提示检查，浅色首帧的工具栏尚未稳定，不作为工具栏完整呈现验收。构建保留既有 AutoMoc、QDateTime 弃用及工具链字体目录警告。

## 审查与边界

状态契约组、QML 呈现组及独立干净上下文 Skeptic 均 PASS，确认缺陷 0 项。报告在 `build/p04g/state-verifier.md`、`visual-verifier.md` 与 `skeptic.md`。`git diff --check` 通过，九份源码及目录说明的验证后哈希一致，保护文件哈希匹配。

测试使用合成数据、新 GUID profile、offscreen/software 和隐藏进程。相同文案切换语义的通知条件按实现静态审查，未新增公开测试入口。图片处理、文件保存及其余成功调用点按清单静态核对。复制 Paste Stack 下一项的正常流程先隐藏宿主，不能据此宣称其状态在当前主面板持续可见。原生窗口、物理快捷键与真实桌面焦点仍按既有开放项保留。
