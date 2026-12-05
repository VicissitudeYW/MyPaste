# P14c OCR 同源图片 token 复用

2026-12-05，Quick OCR 展示将源 `QImage::cacheKey()` 与已发布 token 一起保存。同源图片且 token 仍在独立图片缓存时复用 URL，Pending/Ready 更新可保留现有缩放和平移。图片变化或 token 丢失时重新发布。空图、清理和关闭清除 token 及来源身份，发布失败不沿用旧 URL。原有来源看板、条目、指纹及展示代次核对保持有效。

身份比较只保留一个整数和 token，不增加整图持有或 GUI 像素遍历。已发布图像仍遵循既有 64 MiB 独立缓存规则。分别分配但像素相同的图片允许保守重发。

## 实际验证

执行 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，退出码 0，MPaste 与 profile_tests 目标构建通过。日志为 `build/p14c-build-final.txt`。构建仍报告原有 `invalidateFilter()` 弃用警告。

执行 `build/p14c-run-contract.py`，使用合成图与全新独立 profile，明确设置 `QT_QPA_PLATFORM=offscreen`、平台插件路径及软件 Quick 后端。只运行既有 `quickOcrCachedResultKeepsBoardIdentityAndCopyFailureVisible` 契约，结果 3 passed、0 failed、0 skipped，包含初始化和清理。实际测试日志为 `build/p14c-final-20261205-174410-162481/artifacts/application-contracts.txt`，进程退出码 0。

- 800×600 合成图片在真实 QML viewer 中保持 URL、1.5 倍缩放和 24/18 平移，Pending/Ready 正文与等待状态仍可更新。
- 同尺寸像素更改产生新 token，provider 读回红色像素，旧 token 无法读取。旧展示代次携带变化图像仍被拒绝。
- 手动删除缓存 token 后相同源图重新发布。空图、关闭和显式清理将缓存字节归零，旧 token 失效。
- 原有 OCR 查找、复制失败与取消、摘要失配和短窗断言继续通过。

运行后通过 Win32_Process 查询，未发现 MPaste.exe 进程。系统剪贴板授权关闭，未进行原生桌面、快捷键或焦点复测。

## 审查与边界

星驰生命周期组和行为契约组 Verifier 均为规格 PASS、质量 PASS、发现 0。独立干净上下文 Skeptic 复核为规格 PASS、质量 PASS、确认发现 0。完整报告保留在 `build/p14c-lifecycle-review.md`、`build/p14c-contract-review.md` 和 `build/p14c-skeptic-review.md`。主代理已执行 `git diff --check`，提交前继续检查暂存差异。

契约直接设置 viewer 的非默认状态，手势入口沿用 P10b 已有覆盖。生产代码处理发布分配失败，本片未进行分配失败故障注入。原始像素指针在发布后继续被外部修改遵循现有生产者约定，真实 OCR 引擎及倾斜词框视觉验收仍由 P11d 保留。

Qt cacheKey 语义已用 Context7 与官方 QImage 页面及官方站点搜索核对。Context7 没有 Qt 6.11.2 独立索引，返回当前文档，本地使用版本为 6.11.2。
