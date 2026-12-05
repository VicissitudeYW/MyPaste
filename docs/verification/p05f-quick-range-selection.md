# P05f Quick 范围选择与列表全选

2026-12-05。Quick 的范围与全选按当前展示结果的来源看板和稳定条目 ID 计算。源码已顺序集成，正常 Debug 构建与两组隐藏契约通过，输入及稳定身份两组独立审查均为 Spec PASS、Quality PASS。干净上下文 Skeptic 复核同为 Spec PASS、Quality PASS，无阻断发现。

## 交付行为

普通点击建立锚点与 lead，Ctrl 点击切换可多选条目，Shift 点击用锚点至目标的闭区间替换显式集合。精确 Shift+Left/Right 每次移动一条展示行，支持扩展、收缩、反向和端点停止。无修饰方向键清空显式集合并建立新的锚点。

列表焦点下 Ctrl+A 选中当前结果内 Text、Link、RichText、File 条目，包括视口外已加载行。图片、颜色和 Office 行继续允许成为当前项和范围端点。集合按展示顺序整理，身份为 `{boardId, itemId}`，跨看板同名条目分别处理。

模型变化后延迟修剪失效身份并按有效 lead 恢复当前项。查询、筛选、看板、全局范围或显示周期变化时清空选择。输入门禁检查窗口可见、presentationVisible、弹层、IME/preedit 和待提交搜索，键盘入口另要求列表 activeFocus。

上述按键、类型范围与当前展示结果规则由主流程按持续授权确定。功能通过现有粘贴和导航入口消费选择。

## 实施与验证

实现基线为 P12c `69d869b`，九路径摘要与原件已核对。源侧 qmlformat 对三个产品 QML 和合成命令探针解析均退出 0，静态差异检查通过。共享 Host、README 和契约在 P12d/P13d1 完成后从最新主目录三方集成，保留既有业务方法全文。

新增业务组为以下两组。

```text
quickSelectionRangesFollowStableDisplayedIdentities
quickSelectionKeysRespectTextFocusImeAndPopupScope
```

第一组覆盖有序轻量快照、混合内容、双向范围、键盘收缩、Ctrl 锚点、全选、模型变化修剪、跨看板同名条目以及本地/全局 Enter 消费参数。第二组经正文视口真实 Shift 点击核对单次意图，并覆盖列表焦点、精确修饰符、搜索/编辑器文本选择、IME、待提交查询、弹层、空结果及隐藏门禁。

主流程集成到 P12d `34c368a`，三个 output 文件头冲突从最新主目录重新生成并绑定摘要。P12d/P13d1 四个完整业务方法逐字保留。正常 Debug Parallel2 构建退出 0。两新增组首次为 3 passed、1 failed、0 skipped，837ms，证据目录 `build/p05f-contract-20261205-231236-092573`，PID3784 已退出。稳定身份范围组通过，输入组在无结果时 count 为 0、currentIndex 仍为 2，预期 -1。该问题在第一轮定向修复中关闭。

第一轮修复使空展示快照在统一修剪入口同步将 currentIndex 设为 -1，并给共享合成探针补齐既有 localRelatedItemsEnabled 布尔字段。全部九路径修改前后摘要已核对，四个 P12d/P13d1 方法、两项 data、旧搜索快捷键与两个新业务方法共九个完整方法保持本轮原字节。增量正常 Debug Parallel2 退出 0，两组最终 4 passed、0 failed、0 skipped，585ms，证据目录 `build/p05f-fix1-contract-20261205-232315-288444`，PID51668 已退出，CIM 未检出 MPaste/profile_tests。新增 undefined 布尔警告已消失。

## 审查与验收边界

输入规则与稳定身份两位星驰 Verifier 分别核对当前源码、冻结摘要和真实运行日志，均为 Spec PASS、Quality PASS，无发现编号。审查记录位于 `build/p05f-input-verifier.md` 和 `build/p05f-identity-verifier.md`。干净上下文 Skeptic 独立核对源码、摘要、既有接口和原始日志，结论同为 Spec PASS、Quality PASS，无阻断发现，记录位于 `build/p05f-skeptic.md`。

范围组合成窗口销毁阶段仍有 64 条警告，其中 61 条为 null context 属性或方法警告，另 3 条为 null 对象转换警告。探针比拥有窗口的 engine 更早析构，触发绑定重求值，范围与输入组均通过。最终日志中新增的 undefined 布尔赋值警告为 0。

待提交查询的契约由是否出现字段与查询差异的条件分支控制，最终日志不能证明该过渡分支实际进入。旧 `focusedSearchRoutesShiftEnterToPlainTextCommand` 的共享探针兼容性已通过源码核对，本片未单独复跑该组。物理输入法、原生桌面交互和真实目标接收仍留在已有桌面验收范围。
