# P04d OCR 复制反馈

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施。

## 改动

OCR 查找未命中后，页脚此前始终优先显示旧查找提示。现在新 `copyFeedback` 非空时清掉旧 `searchFeedback`，复制中、失败、取消及成功消息可以进入既有页脚。用户随后再次查找仍可显示新的查找提示。

## 验证

Windows Quick Debug 构建 exit0，命令为 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，日志在 `build/p04d/build.log`。保留既有 AutoMoc 与 QDateTime 弃用警告。

仅扩展并运行既有 `quickOcrCachedResultKeepsBoardIdentityAndCopyFailureVisible`。合成缓存正文先产生无匹配提示，再检查实际反馈标签显示复制失败。Windows 分支再次制造无匹配提示，检查复制中及取消消息，随后验证重新查找可用。300×200 短窗检查正文、复制按钮和反馈的可见几何。

含初始化和清理共 3 PASS / 0 FAIL，551 ms。新 GUID 空 profile 位于 `build/p04d/profile-9482cc26b4cf45849db82a019c1d527b/`，结果见 `build/p04d/test-result.json`。PID 56612 正常退出。父流程实际查看 `artifacts/p04d-copy-failure.png` 与 `p04d-copy-narrow.png`，分别显示失败和取消消息。

## 审查与边界

两组星驰 Verifier 及独立干净上下文 Skeptic 均 PASS，确认问题 0 项。记录见 `build/p04d/visual-verifier.md`、`contract-verifier.md` 和 `skeptic.md`。

Context7 返回月度额度耗尽，直接读取 Qt 官方 QML Property change signal handlers 文档成功，确认属性值变化会发出对应变化信号，记录在 `build/p04d/qt-doc-check.json`。

本轮使用 offscreen/software、深色主题、合成 OCR 缓存和独立空 profile，未运行 OCR 引擎或开放系统剪贴板。成功复制沿相同 `copyFeedback` 变化处理，成功分支和浅色主题本轮未动态执行。真实桌面交互继续按各总项保留。
