# P05h 空结果恢复当前卡片

2026-12-06 在 `D:/Projects/Cpp/MyPaste` 实施，基线为 `e7da3e1`。

## 改动

`Main.qml` 的统一选择修剪在非空快照且 currentIndex 越界时恢复首条。有效 selection lead 仍优先决定当前项，有效 currentIndex 继续保留，空结果保持 -1。空看板首条插入与搜索无结果后恢复共用现有模型通知与安全身份快照。

原缺口由空快照对 currentIndex 的显式赋值触发，后续非空快照没有恢复越界当前行。普通启动的载入顺序可能避免该状态，已显示空看板与无结果查询恢复可进入该路径。

## 实际验证

执行 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，Quick Debug exit0。既有 QDateTime 弃用和计数窄化警告保留。证据为 `build/p05h/build.log` 和 `build-result.json`。

精确运行 `emptySearchAndLoadingStatesFollowActualHost,quickSelectionKeysRespectTextFocusImeAndPopupScope` 两组，含初始化和清理共 4 PASS / 0 FAIL / 0 SKIP，327 ms。GUID profile 为 `build/p05h/contracts-1ea5d42d48ef4804b6ca470bfb6edaac`，所属 PID 41044 已退出。实际结果见 profile 的 `artifacts/application-contracts.txt`、`contracts-result.json` 和 `process-check.json`。

空态组先等待空模型真实选择修剪结束，确认 currentIndex=-1 且 currentItem 为空，再插入首条并确认 0/present。无结果查询、实际清除搜索和重载回空也在调度结束后检查当前项。键盘组恢复查询后确认四条结果、0/key-0 和空选区，再经两次正常 dataChanged 分别核对有效 current 与完整 history/key-2 lead 保持。原有输入、弹层和选择断言继续执行。

五项源码及说明的冻结清单为 `build/p05h/frozen-sources.json`，差异为 `review.diff`。保护哈希核对 qml.qrc 与暂停树 Main.qml 保持一致，`git diff --check` 通过。

## 独立审查

选择规则与身份、契约与证据两组星驰 Verifier 及独立干净上下文 Skeptic 均 PASS，确认缺陷 0 项。三方核对五项冻结哈希、差异和当前二进制与实际输出，均匹配。报告为 `build/p05h/verifier-selection.md`、`verifier-contracts.md` 与 `skeptic.md`。

## 覆盖边界

采用合成数据、独立 GUID profile 和 hidden/offscreen/software 进程。仅覆盖现有模型通知与 Quick 选择恢复，物理按键、EmEditor、原生焦点及真实桌面验收仍由对应总项承担。

无 lead 时保留有效 current 行号，有效 lead 时按完整身份恢复。首次空态通过显式调用真实 schedule 函数建立，后续检查经正常模型和界面入口调度。本轮未执行修改前二进制对照或完整套件。
