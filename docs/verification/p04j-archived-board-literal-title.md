# P04j 归档看板名称纯文本

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施，基线为 `0ecfca7`。

## 改动

Main.qml 归档列表的名称 Label 明确使用 `Text.PlainText`，并通过 `archivedBoardTitle:<boardId>` 定位。名称中的标签和实体按原文呈现，长名称沿用右侧省略。恢复操作继续使用稳定看板 ID。

## 实际验证

执行 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，Quick Debug 构建 exit0。构建保留已有 QDateTime 弃用与计数窄化提示，原始证据为 `build/p04j/build.log` 与 `build-result.json`。

一次 hidden/offscreen/software 进程仅运行既有 `quickPanelArchivesAndRestoresCustomBoardWithoutMovingItems`，连同初始化和清理共 3 PASS / 0 FAIL / 0 SKIP，266 ms。独立 GUID profile 为 `build/p04j/contracts-e9574f2f2be44cac86d976baa5af14e7`，所属 PID 42268 已退出。

- 合成看板名为 `<b>工作</b> &amp;`。从原有菜单归档后实际打开归档列表，在点击恢复前检查名称原文、PlainText、可见性和正宽度。
- 用独立 PlainText `Text` 复制同一字体、宽度、省略和换行规则，核对实际 Label 的 contentWidth 差小于 2 DIP。
- 归档、菜单恢复及 API 保存失败后的重试恢复均重新读取 JSON，核对标题原文。
- 保留原会话、条目行数、导航回退、保存失败前字节及恢复行为的全部既有断言。

结果位于 `contracts-result.json`、`process-check.json` 和 profile 的 `artifacts/application-contracts.txt`。五个实现文件的冻结清单为 `implementation-frozen.json`，`protected-after.json` 确认既有 qml.qrc 与暂停树 Main.qml 的哈希一致。

## 独立审查

两组星驰 Verifier 分别核对展示语义与契约证据，独立干净上下文 Skeptic 复核后均为 PASS，确认业务与契约缺陷 0 项。报告为 `build/p04j/verifier-view.md`、`verifier-contracts.md` 与 `skeptic.md`。契约审查报告的断言计数已按每处宏调用修正，原断言完整保留。所有冻结实现、二进制和保护路径哈希均匹配。

## 覆盖边界

本片使用合成数据和隔离 profile，动态检查沿用单一主题与软件离屏窗口。多主题视觉、原生桌面、物理 DPI 和系统焦点继续由对应总项验收。
