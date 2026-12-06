# P04m 设置开关键盘焦点

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施。

## 改动

完整设置的六个自绘开关共用 `ToggleSwitch`。控件显式使用 `Qt::TabFocus`，焦点进出调用 `QAbstractButton` 基类并请求重绘，焦点内轮廓绘制在轨道与圆钮之后。

本片选择 44×22 DIP 原外尺寸内的 2 DIP 轮廓，中心线内缩 1 DIP，圆角半径 10 DIP。开启时使用白色，关闭时使用 `#26262c`，与现有蓝色及灰色轨道形成对比。这些尺寸与颜色是工程选择。

## 验证

Quick Debug 构建通过，命令为 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`。记录见 `build/p04m/build.log` 与 `build-result.json`，保留既有 AutoMoc、QDateTime 弃用及其他契约中的 narrowing 警告。

只运行既有 `settingsButtonsSupportKeyboardFocus` 一个扩展组，含初始化与清理共 3 PASS / 0 FAIL / 0 SKIP，1160 ms。该组保留 P04e 的页面、主题、侧栏及分段按钮断言和四张截图，并增加开关覆盖。

浅深主题分别检查六个开关的初始 TabFocus 和 44×22 DIP 尺寸。独立 Windows 测试 profile 的自启动开关禁用且关闭，通用、隐私和 OCR 页共五个启用开关均通过实际 Tab、Shift+Tab 可达检查。在 checked 和 hover 相同的前提下，比较轨道顶部中央 8 DIP 的失焦轨道色与入焦点轮廓色。提示音还检查原状态及一次 Space 后的另一状态、动画终点、一次 toggled、设置对象及 `main/playSound` 落盘值一致，结束恢复原提示音及主题。

主流程查看新增浅深两张完整设置合成截图，均可见提示音关闭状态的焦点内轮廓。截图位于 `build/p04m/contracts-2231025e49d74df78acee5b235711281/artifacts/p04m-light-switch.png` 和同目录 `p04m-dark-switch.png`。开启状态由局部像素断言覆盖。

所属 PID 67604 正常退出，记录见 `build/p04m/process-check.json`。旧树 `qml/Main.qml` 与主树无关 `qml.qrc` 的 SHA256 均与片前匹配，见 `protected-after.json`。

## 审查与边界

控件行为与契约证据两组星驰 Verifier、独立干净上下文 Skeptic 均为规格 PASS、质量 PASS，确认新增缺陷 0 项。报告见 `build/p04m/verifier-control.md`、`verifier-contract.md` 和 `skeptic.md`，八项冻结路径摘要均匹配。定向 `git diff --check` 已通过。

本轮采用合成数据、新 GUID 空 profile、Hidden/offscreen/software。offscreen 提示 `propagateSizeHints` 能力限制及工具链字体目录缺失。非 Windows 分支的五个开关、四个启用项仅有源码断言，尚无该平台动态证据。实际系统主题、多屏/DPI、原生焦点与真实桌面手感继续按总项保留验收边界。P02、P17c 的既有暂停仍执行。
