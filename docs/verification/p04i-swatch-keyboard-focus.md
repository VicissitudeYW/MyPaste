# P04i 颜色卡键盘焦点内圈

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施，源码基线为 `e96fbe3`。

## 改动

颜色卡键盘焦点内圈复用已有 `foreground`，根据合成后的不透明底色选择黑白对比色。内圈增加稳定定位名 `cardKeyboardFocusRing`。普通卡片继续使用主题 `ink`，内圈宽度仍由当前条目与列表键盘焦点共同控制。

## 实际验证

执行 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，Quick Debug 构建 exit0，证据为 `build/p04i/build.log` 与 `build-result.json`。构建保留已有计数窄化与 QDateTime 弃用提示。

一次 hidden/offscreen/software 进程仅运行既有 `normalPhotoCaptionAndSwatchesRemainReadable`，连同初始化和清理共 3 PASS / 0 FAIL，10434 ms。新 GUID profile 为 `build/p04i/contracts-2a4a630fcc2d49fb8a869654f4a55c77`，PID 24320 已退出，结果为 `contracts-result.json` 与 `process-check.json`。

- 同一 Main.qml 宿主切换浅深主题，检查一张图片卡与七个色块，包含 `#26262c`、`#f6f6f8` 及透明色。主题由 scope guard 恢复。
- 通过列表和搜索框的 `forceActiveFocus()` 进入及离开列表焦点，逐卡核对 current、keyboardFocused、内圈宽度和颜色。
- 从实际 `grabWindow()` 帧采样内圈左边中段，按窗口与帧尺寸映射像素。聚焦时要求至少四个前景像素，失焦后前景像素归零且至少四个底色像素。鼠标停在透明留边以避开悬停遮罩。
- 保留图片说明完整可见、色块不透明合成底色及正文对比度至少 4.5 的断言。普通图片卡另核对主题 ink。
- 根流程查看了 `artifacts/p04i-light-swatch-focus.png` 与 `p04i-dark-swatch-focus.png`。截图保存时当前色块位于横向视口边缘，各条目内圈左边中段的显示与消失由运行断言覆盖。

五个实现文件的冻结清单位于 `build/p04i/implementation-frozen.json`。`protected-after.json` 确认既有 qml.qrc 与暂停树 Main.qml 的保护哈希一致。启动 stderr 保留工具链字体目录提示。

## 独立审查

两组星驰 Verifier 分别核对展示规则与执行证据，独立干净上下文 Skeptic 复核后均为 PASS，确认缺陷 0 项。报告为 `build/p04i/verifier-view.md`、`verifier-contracts.md` 与 `skeptic.md`。五个冻结实现文件、验证二进制和两项受保护路径的哈希一致，审查沿用本片已完成的定向运行证据。

## 覆盖边界

本片验证使用合成数据与隔离 profile。焦点来自 Qt Quick 离屏窗口内的程序化切换。原生应用焦点恢复、物理快捷键、多屏/DPI、系统高对比与真实桌面体验仍待对应总项验收。
