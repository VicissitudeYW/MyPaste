# P03d 工具栏组词期间的禁用反馈

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施，接续用户批准的样式优先切片。

## 改动与视觉选择

`PanelTokens.disabledOpacity` 使用本地选择的 0.4。清除搜索、看板导航及新建文本三个现有组词门禁入口，在禁用时降低各自自定义 contentItem 的透明度。导航内容包含图标、标题及色点，选中胶囊继续提示所在看板。

该数值依据现有浅深主题的本地视觉选择，官方缓存没有组词禁用状态的精确透明度证据。生产改动仅为一个 token 及三处内容透明度绑定。

## 实际验证

Quick Debug 构建 exit0，完整日志位于 `build/p03d/build.log`。

```powershell
./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build
```

定向运行增强后的 `toolbarCapturesLightDarkAndInteractionStates`，437 ms，3 passed / 0 failed，计数包含 QtTest 初始化与清理。入口使用 `--ui=quick --test-profile <新建空目录> --application-contracts`，环境使用 offscreen、software backend 及显式平台插件目录。

合成覆盖浅深主题、1440×360 及 300×200。先填入已提交搜索文字，使清除入口可见，再发送非空 preedit。断言清除、两个导航按钮及新建文本的 disabled 状态和内容透明度，点击当前尺寸可见区域内的禁用入口，确认切看板和新建文本信号数为零、搜索正文及被测几何稳定。结束预编辑后四个按钮恢复 enabled 和 1.0 内容透明度，并成功清除搜索。

导航正文在合成帧中先出现完整墨色，禁用后墨色像素消失，等待该实际帧后保存四张 `p03d-*-disabled.png`。检查了深色宽窗和浅色窄窗，组词期间导航、清除及宽窗的新建文本图标变淡，当前看板胶囊仍可辨认。

证据目录为 `build/p03d/profile-377dc13eb0b4483a9203a81ab684661f/artifacts/`，含 QtTest 报告及原悬停/焦点/按下截图。`build/p03d/test-result.json` 确认 PID 65976 已正常退出，stdout/stderr 均置于 profile 外。保留既有 Qt 弃用 API 与离屏字体目录警告。

## 审查与边界

两组星驰 Verifier 及独立干净上下文 Skeptic 均 PASS，确认缺陷 0 项、剩余确认问题 0 项。记录分别为 `build/p03d/visual-verifier.md`、`contract-verifier.md` 和 `skeptic.md`。审查复核了生产差异、契约与执行记录，并实际查看深色宽窗及浅色窄窗截图。

实际像素断言针对导航内容。清除和新建文本通过原生 Quick 属性与可见入口点击断言覆盖，新建文本在 300 宽布局中隐藏，窄窗不对其执行点击。合成预编辑没有证明 Windows 原生 IME 的完整交互。原生 DWM、DPI、物理快捷键和 EmEditor 验收继续列在相应开放总项中。
