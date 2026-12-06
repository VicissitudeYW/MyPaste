# S00a 编辑契约运行前置条件

2026-12-06 在 `D:/Projects/Cpp/MyPaste` 实施，基线为 `b427bf1`。本片接续 S00 记录的四项编辑契约失败。

四个既有夹具保存合成文件并 appendLoaded 后，五个服务实例使用既有 `startAsyncLoad(1, 0)` 入口并等待 `isIndexReady()`，再构造宿主。颜色组分别准备 history 与 favorites。服务级加载保留当前模型，同名首批载入由 appendLoaded 拒绝重复插入，图片组刻意设置的 2×1 缩略图继续参与原图来源检查。

首轮补齐索引后，文本和富文本完整通过。颜色及图片原来的同步撤销断言执行时，P05g 的 `requestItemEdit` 尚在 `Qt.callLater` 队列中，图片组还没有显示面板以满足菜单可见性门禁。两个原条件改用 QTRY_VERIFY 等待，图片组显式选择 history 并显示离屏面板。后续原始 MIME、像素、元数据和失败保护断言继续执行。

源码改动限定 `tests/quick/ApplicationContracts.cpp` 与所属 README，生产实现沿用基线。既有四个函数保留业务检查，两个撤销条件仅调整等待方式。

## 实际构建与执行

两轮均通过 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build` 完成 Quick Debug 构建，exit0。现有 QDateTime 弃用和计数窄化警告保留。

| 执行 | 实际结果 | 覆盖与后续 |
| --- | --- | --- |
| 首轮四组 | 4 PASS / 2 FAIL / 0 SKIP，798 ms | 文本与富文本完整通过，颜色和图片在撤销派发后的同步条件失败 |
| 修正后两组 | 4 PASS / 0 FAIL / 0 SKIP，821 ms | 仅复验受影响的颜色和图片，全部后半段断言通过 |

表中 QtTest 汇总均包含初始化和清理。四个不同编辑契约的完整通过记录分属两轮。第二轮只修改颜色和图片的菜单前提，文本与富文本函数在首轮通过后保持相同内容。当前记录没有声称在最终二进制中重新运行四组。

首轮 profile 为 `build/s00a/contracts-d4ccd14de0f7492592dd69fb77f1ce22`，PID 57772 正常退出，exit2。该轮构建、运行及冻结材料以 `round-1-` 前缀保留，原始 QtTest 输出在 profile 的 `artifacts/application-contracts.txt`。文本组的保存失败警告来自既有 Windows 文件锁故障夹具。

第二轮 profile 为 `build/s00a/contracts-d6d3eb8dbf1c4ad290b5effb0ebcbd22`，PID 12708 正常退出，exit0。构建和运行记录位于 `build/s00a/build.log`、`build-result.json`、`contracts-result.json` 与 `process-check.json`，原始 QtTest 输出同样保存在该 profile。两轮都使用合成独立 profile、hidden/offscreen/software，系统剪贴板关闭。

最终两个源码文件的构建前后 SHA256 一致，见 `frozen-sources.json` 和 `frozen-after-verification.json`。保护记录确认已有 qml.qrc 与暂停树 Main.qml 摘要一致。第二轮二进制 SHA256 为 `06C0E052AB7F32549AD242A799338F9902AFC7B6925D2A8F4AF7D7BEC93D2C95`。

## 独立审查与范围

两组星驰 Verifier 分别核对夹具语义与原断言保留、两轮证据和报告范围，均 PASS、确认缺陷 0 项。干净上下文 Skeptic 独立复核也为 PASS、确认缺陷 0 项。报告路径为 `build/s00a/verifier-source.md`、`verifier-evidence.md` 与 `skeptic.md`。

本片补齐既有编辑检查的运行条件，真实目标应用、原生焦点、物理快捷键及大图片资源边界继续按 P10 等原报告保留。S00 删除前二进制动态对照仍未执行，本片结果仅记录现有源码的验证。
