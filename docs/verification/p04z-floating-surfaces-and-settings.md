# P04z 预览、编辑、菜单与设置样式

2026-12-07 按用户持续授权实施，使用独立合成 profile、Hidden/offscreen/software。实施根为 `D:/Projects/Cpp/MyPaste`，官方参考沿用 `build/p03j/references/official-preview.png` 与 `official-privacy.png`。这些图片提供布局比例，当前实现仍需 Windows 原生材质和物理 DPI 的视觉验收。

正文编辑在卡片上方使用独立 `Popup.Window` 气泡，最大 600×420 DIP。Host 公开当前屏幕的只读全局工作区，Main 换算为父项局部工作区及稳定条目锚点。宽高显式绑定到工作区公式，箭头计入总高。重命名与默认组件实例继续使用 `Popup.Item`。保存沿用打开时的来源看板、条目 ID 与完整 MIME 版本，取消清理草稿。

富文本工具栏使用 Qt 6.11.2 实际提供的 `cursorSelection`，粗体、斜体、下划线和删除线作用于真实选区。IME 或只读期间禁用格式操作。正文、取消、保存保留双向 Tab 链，格式按钮的 Down 显式返回正文，正文普通 Up/Down 继续移动光标。原生 Windows IME 仍待实际环境核对。

大预览使用独立窗口，按工作区夹限到最大 820×560 DIP。面板隐藏时关闭编辑和预览。关闭后的恢复先同步记录焦点，只排队一次，发现用户已选择新焦点时保留新焦点。菜单共用圆角表面与 34 DIP 行高，输入事件按实际 `item.window()` 派发。图片预览保持已有加载、缩放和平移门禁。

设置保留六页与原信号连接，使用独立侧栏、蓝底白字选中、20/14/12 字阶和就近隐私说明。短屏适配、单滚动区与长快捷键测宽沿原实现执行。修正三个换行标题的布局 alignment，避免实际标签宽度与网格行高计算不一致造成文字截断。既有 Widgets 设置没有专门的系统高对比分支，本轮沿现有行为。

| 已执行记录 | 实际结果 |
| --- | --- |
| Quick Debug r1–r6 | 均 exit 0，r2–r5 留存在 `build/p04z/build-result-r2.json` 至 `build-result-r5.json`，r6 留在 `build/p04z/build-result.json`，r1 日志保留 |
| r2 十方法 | 10 PASS / 2 FAIL，菜单返回搜索与 Tab 链失败 |
| r3 十方法 | 10 PASS / 2 FAIL，格式按钮查找及菜单旧焦点失败 |
| r4 十方法 | 11 PASS / 1 FAIL，22320 ms，失败为短工作区合成区超出真实屏幕 |
| r5 单浮层方法 | 2 PASS / 1 FAIL，18979 ms，短区及浅色编辑隐藏已推进通过，重新显示后 Space 的激活前提失败 |
| r6 三方法 | 4 PASS / 1 FAIL，20500 ms，浮层完整方法及颜色方法通过，看板编辑在 I/O 失败后的最后重试关闭断言失败 |
| P03k r3 合批中的 P04z 三方法 | 浮层、颜色编辑与看板编辑保存重试全部 PASS，合批总计 11/1/0、6561 ms，唯一失败属于 P03k 类型夹具，QWARN 0 |
| 真实源编辑组件最终 | 10 PASS / 0 FAIL / 0 SKIP，66 ms，正文方向键与首末格式按钮 Down 回正文通过 |

r1 修复独立窗口尺寸反馈循环。r2 后取消/保存显式处理 Tab，避免 Qt 自动反向导航覆盖原链。r3 后用视觉树查找 Repeater delegate，并消除双层焦点恢复回调。r4 的短区测试原将全局矩形放到真实 offscreen 屏幕之外，Qt `Popup.Window` 会按实际 `QScreen::availableGeometry()` 重新夹限，现改为屏内 720×220 子矩形再转换为负父项局部原点。此项覆盖负的局部坐标，实际负全局坐标屏幕仍待独立环境验收。r5 后夹具等待面板重新激活及列表焦点后再发送 Space。

r4 记录位于 `build/p04z/r4/run-03ac61a77b004477bc2645bd2c694b2b/`。r5 位于 `build/p04z/r5/run-887696f18a924ec8879e7b1cb19faad7/`。组件结果位于 `build/p04z/qml-up-result.json`。r4 原有九个相邻方法通过，包括编辑身份、IME、Space、图片缩放、富文本版本和三个设置方法。r4 的 79 条 QWARN 来自旧合成宿主缺字段、销毁时 panel 为 null 和 offscreen 的 propagateSizeHints，未出现 Binding loop。stderr 保留既有字体目录警告。

独立编辑 Verifier 确认正文 Up 及首末格式按钮 Down 两项自动反向导航问题。最终以显式方向键事件完成工具栏和正文往返，取消及保存也改用显式 Up。直接声明空 Down 的中间方案未通过，失败记录保留。QML 测试改从可视子项递归找到 Repeater delegate，最终真实源 10/0/0。菜单、图片与设置 Verifier 的静态审查未确认新增问题。

r6 后看板菜单入口补稳定 boardId、延后打开与主窗激活，但与 P03k 的 r2 合批结果仍在最终重试保存失败，未将这项入口修正认定为根因修复。后续只针对该场景诊断点击与浮层重排，最后重试前新增抓帧前后按钮几何一致、完整可见且启用的条件，并以 QSignalSpy 确认 clicked 恰好一次，原 I/O、草稿、保存及导航断言保持。窄探针观察到错误提示后按钮纵坐标延后变化 84 DIP，简化宿主即时重试仍成功，完整宿主失败的根因结论据此限定。组件最终结果位于 build/p04z/qml-down-result.json。

最终合批记录位于 build/p03k/r3/run-6137bb39215a47528106b6b14d92ac7f/，正常 Quick Debug exit0、224476 ms。该轮三项 P04z 方法均通过，产品 PID 51248 及观测 conhost 34388 正常退出，无强制终止。编辑与预览的浅深、短区截图已生成。该轮唯一失败为六张 P03k 新尺寸卡片在原 1440 DIP 夹具中超宽，属于后续卡片切片。设置与九项相邻通过依据前述 r4 记录，最终二进制未重复整组运行。两组独立 Verifier 与干净 Skeptic 的最终规格、质量均 PASS，确认新增及未关闭问题 0 项。未将 r3 的 P04z 三方法通过扩大为整组全绿。