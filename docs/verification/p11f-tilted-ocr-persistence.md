# P11f 倾斜图片 OCR 保存、重开与词框显示

2026-12-06，在 `D:/Projects/Cpp/MyPaste` 完成。本片验证图片 OCR 在真实 Windows 本地后端中的倾斜词框、应用侧车保存和第二进程恢复。P11 总项继续开放，其他语言质量、原生保存窗口、焦点恢复及真实桌面边界另行保留。

## 实现

Windows OCR 候选仍按已安装语言顺序识别。`utils/OcrService.cpp` 现在以去除 Unicode 空白后的 UTF-16 代码单元数量比较候选，只有严格更高才替换，平分保留先出现的语言。去空白字符串只用于评分，返回正文、词框和 `TextAngle` 继续来自同一个完整 `OcrResult`。`utils/README.md` 已同步说明。

新增精确 Quick 契约 `windowsTiltedOcrPersistsAndReopens`，只在 Windows、独立测试 profile、系统剪贴板关闭、桌面集成关闭时执行。prepare 生成 1200×700、Arial 80 px、中心顺时针 11° 的 `PASTE SAMPLE` 图像，将同一条目保存到 `P11f-tilted-history` 和 `P11f-tilted-favorites`，通过应用公共 `requestItemOcr` 发起一次识别，并读取应用实际写入的 v3 侧车。restore 使用同一 profile 的第二个进程正常轻量装载和索引，搜索 `SAMPLE`，从真实 QML OCR 弹层打开缓存结果，再在适应窗口与 1.8 倍缩放、`panX=-24`、`panY=6` 的画面中检查持久化词框。

## 首轮问题与修复

首轮 prepare 结果为 `2 PASS / 1 FAIL / 0 SKIP`。输入图像清晰显示 `PASTE SAMPLE`，公共回调和两份侧车返回 `PASTE SAM PLE`。逐语言诊断确认五个候选的非空白长度均为 11，旧的原始 `Text.Length` 规则因日语候选多一个空格而选中它。该轮原始 profile、日志、诊断和结果已归档在 `build/p11f/round1/`，原断言保持不变。

修复后重新构建通过。第二轮 prepare 与 restore 各为 `3 PASS / 0 FAIL / 0 SKIP`，均含初始化和清理。prepare 公共请求一次完成，正文为 `PASTE SAMPLE`，两个词框有效且长边角度约 12°。恢复阶段的 `OcrService` 实例数为 0，恢复正文、词框、图像摘要和指纹与侧车一致。

## 结果证据

最终构建使用 `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，exit 0，时间约 159 秒。两阶段使用 Hidden/CreateNoWindow、`QT_QPA_PLATFORM=offscreen`、`QT_QUICK_BACKEND=software` 和独立 `TEMP/TMP`。prepare runner 记录 PID 71572，restore 记录 PID 27600，两者 exit 0。观察到的直接子进程在两个阶段均退出，profile 内 `mpaste_ocr_*` 临时目录为零，五条保护路径摘要保持不变，16 项冻结源码摘要全部匹配。

实际叠框 PNG 为 1100×600。适应帧 `imageScale=0.24333333333333335`、`fitToWindow=true`，缩放平移帧 `imageScale=0.438`、`fitToWindow=false`、平移为 `(-24, 6)`。两帧的 `SAMPLE` 词框均完整位于视口，契约每边五个点共记录 20/20 个像素命中，覆盖四条边。两组独立 Verifier 与干净上下文 Skeptic 均给出 PASS，确认新增缺陷为零。

原始材料包括 `build/p11f/verified-summary.json`、`contracts-result.json`、两个阶段的 `application-contracts.txt`、输入和四张带/不带叠框 PNG、`verifier-algorithm.md`、`verifier-evidence.md` 及首轮 `round1/` 归档。该报告只把这些材料的结果汇总，不把离屏结果扩展为真实桌面验收。

## 保留边界

- 动态样本为一张英文图和一个 11° 输入角度。其他字体、背景、长文、多角度、其他语言及同分候选质量仍待覆盖。
- 两个分类使用同一条目 ID 和指纹，覆盖现有同指纹副本链。异名副本、并发改写、磁盘失败、超时、旧版或损坏侧车、超大图缩放及其他 OCR 后端未覆盖。
- 缩放和平移由程序入口设置，未覆盖真实桌面上的鼠标拖动、滚轮、GPU、多显示器和 DPI。原生文件选择器及焦点恢复未验收。
- 进程退出证据来自 runner 对所属主进程和采样到的直接子进程的有限观察。临时目录和保护摘要检查也限于明确列出的路径。
- 同分候选仍依赖现有语言枚举顺序。成功运行没有逐候选日志，具体选中语言由评分逻辑和首轮诊断顺序推断。
