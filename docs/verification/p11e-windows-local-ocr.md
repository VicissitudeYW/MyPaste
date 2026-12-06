# P11e 真实 Windows 本地 OCR

2026-12-06，在 `D:/Projects/Cpp/MyPaste` 实施，基线为 `09d89fb`。

## 范围与入口

在现有应用契约中增加精确单方法 opt-in `windowsLocalOcrRecognizesSyntheticText`。门禁要求 Windows、独立测试 profile、系统剪贴板关闭和桌面集成关闭。普通全量运行及多方法筛选会跳过此方法。

唯一输入为 960×180 白底黑字 `HELLO WORLD`，Arial 64 px，主流程已查看实际 PNG 并确认正文。契约临时将内存设置改为 Windows 本地后端，由 scope guard 恢复。直接使用局部 `OcrService`，以一次公共 `requestOcr` 请求识别该图，等待预算为 45 秒。实际结果 JSON 在 OCR 断言前保存，失败或超时同样保留观测。

该后端通过 PowerShell 调用 Windows.Media.Ocr，遍历已安装识别语言并保留最长正文。同会话先前的一次只读查询报告 `de-DE`、`en-US`、`fr-FR`、`ja` 和 `zh-Hans-CN`，原始记录为 `build/p10h/ocr-language-availability.json`，所属 PID 50732 已退出。实际识别未记录每个语言引擎的结果或调用数，结论限于这一次公共请求。

## 实际构建与识别

使用 `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，Quick Debug 构建 exit 0，约 140.2 秒。保留既有 AutoMoc、WrapVulkanHeaders、QDateTime 弃用和计数窄化等诊断。运行前后两份实施文件摘要保持一致。

独立 GUID profile 使用 Hidden/CreateNoWindow、offscreen/software，TEMP/TMP 指向本次合成 profile。精确单方法运行一次，含初始化清理共 **3 PASS / 0 FAIL / 0 SKIP，635 ms**。公共请求的 JSON 计时为 614 ms，父 runner 计时为 1386 ms。

| 观测项 | 实际结果 |
| --- | --- |
| 状态与错误 | Ready，error 为空 |
| 正文 | `HELLO WORLD` |
| 完成次数及身份 | 一次，回传 requestId 与请求一致 |
| 回调线程 | 应用主线程 |
| 尺寸 | 输入及结果均为 960×180 |
| 像素 SHA-256 | 输入及结果均为 `a1b603ad21d1aa89c38e2fe38d354e0d5df6ca128f7064ea560644a8b2f29a99` |
| 词框 | HELLO 和 WORLD 两项，顺序、正文范围、非空边界及图内四点有限坐标均通过 |
| 测试宿主 | PID 54828 已退出，exit 0 |
| 观测到的直接子进程 | powershell.exe PID 62736、conhost.exe PID 35656 均已退出 |
| 临时目录 | profile 下 `mpaste_ocr_*` 残留为零 |

二进制 SHA-256 为 `CACE72F6D421FB80E98A0D26095F900281749EC66B61126146128D04A693616A`。原始材料如下。

- `build/p11e/build.log`、`build-result.json`。
- `build/p11e/contracts-189538b9c0104fab9a918a64d1f46e55/artifacts/application-contracts.txt`。
- 同一 artifacts 目录内 `p11-local-ocr-input.png`、`p11-local-ocr-result.json`。
- `build/p11e/contracts-result.json`、`process-check.json`、`protected-after.json`。
- `build/p11e/frozen-sources.json`、`frozen-after-verification.json`。

PowerShell stderr 包含首次使用模块的 CLIXML 进度文字，应用日志显示部分字符编码替换。OCR 状态 Ready、error 为空且正文通过精确比较。应用启动还记录已有 Qt 字体目录提示，输入 PNG 实际文字已查看。五项保护路径摘要保持。

## 独立审查与保留边界

真实验证完成后，两组星驰 Verifier 与独立干净上下文 Skeptic 均为规格 PASS、质量 PASS，确认新增缺陷 0 项。独立复核 16/16 冻结材料与五项保护路径均匹配。来源报告为 `build/p11e/verifier-contract.md`，证据报告为 `build/p11e/verifier-evidence.md`，终审为 `build/p11e/skeptic.md`。终审关闭十项候选疑点，未新增动态运行。审查后仅回填本报告、项目记忆与中文总清单的结论和状态。

本片补齐当前机器上一个清晰英文样本经真实本地后端识别的证据。词框断言核对坐标结构和范围，倾斜图片、Canvas 叠框、缩放平移后的视觉对齐、其他语言质量、原生保存窗口及焦点恢复继续待验，P11 总项保持开放。

收到完成信号时本地后端已返回，PowerShell 及 QTemporaryDir 已结束生命周期。契约推进事件和 DeferredDelete，未持有内部 worker 句柄，无法单独证明线程对象删除。runner 记录宿主和观测到的直接子进程退出，超时清理使用 `Kill($true)`。本次识别直接接收 Result，未接入应用层侧车写入或历史持久化链。
