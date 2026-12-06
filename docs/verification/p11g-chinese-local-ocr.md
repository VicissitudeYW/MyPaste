# P11g 中文与中英混合本地 OCR

2026-12-07，在 `D:/Projects/Cpp/MyPaste` 实施，基线为 `1137a99`。本片接续 P11 中其他语言质量的待验入口，使用现有 Windows 本地 OCR、独立合成 profile 和隐藏/offscreen 运行。

既有 `windowsLocalOcrRecognizesSyntheticText` 增加 `hello-world`、`chinese`、`mixed` 三行。固定文字分别为 `HELLO WORLD`、`剪贴板历史记录`、`Paste 剪贴板 2026`。每行一次公共 `requestOcr`，沿用精确单方法 opt-in、系统剪贴板和桌面集成关闭、45 秒预算、主线程单次回调、输入尺寸与像素摘要及非空词框检查。每行输入 PNG 和结果 JSON 独立保存，失败也保留原始识别文字和词框。

三张图为 960×180 白底黑字、64 px。英文请求 Arial，中文及混合行请求 Microsoft YaHei。结果记录请求字体及 QFontInfo 解析字体，首轮三行解析为 Microsoft YaHei。主流程已查看中文和混合图，固定原文完整可见。绘制前计算边界，保存后核对完整落在图内。英文继续精确比较 `simplified()` 后的 `HELLO WORLD`，中文及混合行先归一 Unicode 空白，再移除分词空格，与固定原文按同规则比较。该处理保留文字、大小写和数字的精确要求。

本机只读能力查询记录五个可用引擎 `de-DE/en-US/fr-FR/ja/zh-Hans-CN`，最大图片边长 10000。微软雅黑和宋体字体文件均已存在。语言查询 PID 62344 已退出，原始证据为 `build/p11g/language-query.json`。

首轮 Quick Debug 构建 exit 0，约 221.2 秒。三行连同初始化清理共 **3 PASS / 2 FAIL / 0 SKIP，2518 ms**，宿主 PID 54700 exit 2 且已退出，四个观测到的直接子进程均退出，OCR 临时目录残留零。英文通过，中文与混合行分别返回 `剪貼板厖史汜隶` 和 `Paste剪貼板2026`。首轮二进制摘要、运行摘要、构建与运行日志及构建输入清单保存在 `build/p11g/round1/`。三行原始输入 PNG、逐行结果 JSON 和 QtTest 报告保存在首轮 `build/p11g/contracts-e54d8b5d7f4f4009b9f7233b8b2af168` profile。原始失败与预期均保持。

随后对同三张 PNG 做一次隐藏的逐语言诊断，记录于 `build/p11g/candidate-diagnosis.json`。固定原图的候选如下。

| 输入 | de-DE / en-US / fr-FR | ja | zh-Hans-CN |
| --- | --- | --- | --- |
| HELLO WORLD | 各为原文，非空白分数 10 | 原文，10 | 原文，10 |
| 剪贴板历史记录 | 各为空，0 | 剪 貼 板 厖 史 汜 隶，7 | 剪 贴 板 历 史 记 录，7 |
| Paste 剪贴板 2026 | 各为 Paste 2026，9 | Paste 剪 貼 板 2026，12 | Paste 剪 贴 板 2026，12 |

Windows 用户偏好为 `zh-Hans-CN/en-US/ja/fr-FR/de-DE`，`TryCreateFromUserProfileLanguages()` 返回的识别语言为 `zh-Hans-CN`。旧逻辑按非空白 UTF-16 长度评分，同分保留设备枚举顺序，因此日语候选早于正确中文候选成为最佳结果。

`OcrService.cpp` 现在仅在分数相同的候选之间优先匹配 Windows 用户首选识别语言。更长候选继续胜出，其余同分继续保留原枚举顺序，偏好引擎为空或未匹配成功候选时自然沿用原选择。替换时整体保存同一份 OcrResult，正文、词框和角度保持共同来源。偏好引擎只读取语言标识，实际识别仍在原候选循环中完成。

诊断首次尝试通过 PowerShell `-File` 执行被本机脚本策略拒绝，未调用识别。随后沿用应用已有 `-EncodedCommand` 方式成功执行同一诊断。失败记录独立保留于 `candidate-diagnosis-script-policy.json`，系统策略未修改。

第二轮沿用 `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 2 -BuildDirectory build`，Quick Debug exit 0，约 239.4 秒。构建日志包含 7 条 `warning:`，涉及原有 QDateTime 弃用和计数窄化，另保留 AutoMoc、WrapVulkanHeaders 提示。322 项构建输入在构建和定向运行前后摘要一致，记录于 `inputs-before.json` 与 `inputs-after.json`。

三行连同初始化清理共 **5 PASS / 0 FAIL / 0 SKIP，1734 ms**。第二轮实际输入与首轮摘要相同，主流程已查看三张 PNG。英文、中文、混合的 JSON 耗时分别为 560、533、596 ms，正文分别为 `HELLO WORLD`、`剪贴板历史记录`、`Paste剪贴板2026`。三行均 Ready、error 为空、一次主线程回调、requestId 正确，960×180 尺寸、像素摘要和有效非空词框均通过。词框数量分别为 2、7、5。宿主 PID 6996 exit 0，观测的四个直接子进程已退出，临时目录残留零。

另以同一最终二进制运行已有 `windowsTiltedOcrPersistsAndReopens` 的 prepare 阶段，**3 PASS / 0 FAIL / 0 SKIP，1799 ms**。倾斜英文 `PASTE SAMPLE`、词框和两份应用侧车保存通过。PID 17732 exit 0，观测的两个直接子进程退出，临时目录残留零。本轮只复验 prepare，P11f 原先的 restore 跨进程与叠框证据仍以原报告为准。

最终二进制 SHA-256 为 `3A3A522B11C8FEBF1FE7BE7F63C759D93FE1607E0698A09279FA2CADABA5F30B`。第二轮 profile 为 `build/p11g/contracts-50ee33ac0fe2415ca25fe846431be02c`，内含原始输入、结果 JSON 和 QtTest 报告。相邻 profile 为 `build/p11g/tilted-adjacent/contracts-aece19186c254fb7900e6e1a42f2ace2`。两组 `contracts-result.json`、`process-check.json` 及 `protected-after.json` 均已记录，五项保护路径摘要保持。PowerShell 首次模块加载的 CLIXML 进度文字在应用日志中有编码替换，识别 error 为空、固定正文比较通过。

真实验证后，两组 Verifier 和独立干净上下文 Skeptic 最终均为规格 PASS、质量 PASS。证据组初审确认一项 P2，报告曾将首轮二进制摘要误写为原始二进制，并混淆结果的留存位置，已按实际目录修正。累计确认 1 项、已关闭 1 项、未关闭 0 项，新增业务或测试逻辑缺陷为零。三份报告保存在 `build/p11g/verifier-logic.md`、`verifier-evidence.md` 和 `skeptic.md`。P11 总项继续开放。

Context7 解析得到 Windows API 文档库，但该次查询仅返回 ApplicationLanguages 片段。工具发现未提供独立 Web Search，主流程直接核对 Microsoft Learn 的 TryCreateFromUserProfileLanguages、RecognizerLanguage 和 AvailableRecognizerLanguages 三个官方页面，均 HTTP 200。返回片段与观察时间保存在 `build/p11g/windows-ocr-official-docs.json`。

本片的固定样本覆盖当前机器上的英文、简体中文和中英混合文字。首选语言的同分规则不能替代其他语言、复杂照片、手写字和噪声图片的质量验收。倾斜图仅复验 prepare 相邻入口，原生保存选择器、焦点、真实桌面及其他语言质量继续按 P11 总项管理。
