# P03e 窄窗口搜索筛选

2026-12-06 在 `D:/Projects/Cpp/MyPaste` 实施，基线提交为 `ad06284`。

268×168 合成窗口的原始探针显示，三个筛选框各宽 38 DIP，文字内容区均为 0。筛选区现使用单行横向 Flickable，三个框最低 120 DIP、最高 170 DIP，清除按钮保留原隐式宽度。控件获得键盘焦点或视口尺寸变化后，滚动到完整显示当前焦点的位置。弹出列表的位置随 contentX 更新并约束在筛选视口内，框内 Text 使用 Control 已分配的内边距，保留 PlainText 和省略。

## 实际验证

`./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build` 的 Quick Debug 构建 exit0。现有 QDateTime 弃用和计数窄化警告保留，证据位于 `build/p03e/build.log` 与 `build-result.json`。

hidden/offscreen/software 进程仅执行 `quickNarrowSearchFiltersRemainReadableAndKeyboardReachable`。连同初始化和清理共 3 PASS / 0 FAIL / 0 SKIP，203 ms，PID 30772 正常 exit0。profile 为 `build/p03e/contracts-3567997d42a34fed8dad4fc301bf2295`，原始日志与截图位于其 `artifacts/`，运行和退出记录位于 `contracts-result.json` 与 `process-check.json`。

正常点击搜索框和筛选入口后，筛选区为 232×24 DIP，三个框各为 120×24 DIP，文字内容区各宽 80 DIP。实际 Text 的当前短标签均无截断，卡片列表和当前卡片高度至少为 24 DIP。

从全局搜索按钮设置焦点起点，真实 Tab 逐一进入三框，以 Space 打开弹窗，检查弹窗内容左右边界，再以 Down、Return 选择类型 Text、来源 ScopeA、时间 Today。三个合成条目的结果数依次为 3→2→1→1，最终身份为首条。启用清除按钮后，完整正反 Tab 均能揭示四个控件，Space 清除恢复默认条件、三个索引 0 和三条结果。单张截图记录清除按钮获得焦点时的滚动位置。

四个实现与契约文件构建前后哈希匹配，冻结记录为 `frozen-sources.json` 与 `frozen-after-verification.json`。保护记录核对原有 qml.qrc 与暂停树 Main.qml 的哈希一致。修改前观测探针的源码、截图及执行记录保留在 `build/p03e/probe/`。

## 独立审查

两组星驰 Verifier 分别核对展示交互及契约证据，随后由干净上下文 Skeptic 复核，均为 PASS，确认缺陷 0 项。结论见 `build/p03e/verifier-view.md`、`verifier-contracts.md` 与 `skeptic.md`。

## 范围

本片使用单个 268×168 合成窗口、当前主题与离屏软件后端。120 DIP 沿用原首选宽度，长标签继续省略。当视口窄于单个控件时，完整展示该控件受视口限制。真实桌面、其他尺寸、多主题、物理 DPI、触摸及宽度变化的动态覆盖仍待后续验收。
