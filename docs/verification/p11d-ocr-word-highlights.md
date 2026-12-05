# P11d OCR 词框与图片查找联动

2026-12-05，Quick 图片文字识别弹层增加原图、词框和正文查找联动。常规尺寸同时展示图片与文字，低于 240 DIP 的短窗提供图片和文字切换，默认显示文字。重新识别按钮可更新缺少词框的旧缓存。

Windows OCR 保留最佳语言对应的完整结果，输出识别 bitmap 尺寸、TextAngle 和逐行词矩形。解析器沿用正文 trim 与 CJK 空格删除规则，同时生成原始到最终 UTF-16 边界映射，处理重复词、换行和 surrogate pair。词矩形绕识别 bitmap 中心顺时针旋转，再分别按宽高比例映射到输入图片像素。

新侧车版本为 v3，包含可选图片尺寸、RGBA8888 像素摘要和四点词框。v1/v2 与无来源指纹的旧侧车仍可读取正文。损坏几何头部清空词框，单个坏词框单独丢弃。展示词框前核对来源内容指纹、图片尺寸和像素摘要，底图失配时保留文字和当前底图，并提供重新识别提示。

共享 application 的完整 presentation 携带 board/item、内容指纹和视图代次，覆盖等待、缓存、完成和失败。缓存正文同步发出，随后异步补图，缓存路径不会创建识别引擎。延迟保存及同内容副本持久化保留完整 Result，并沿用来源代次、目标及磁盘指纹检查。Widgets 继续接收原有正文信号。

Quick 使用独立 64 MiB OCR 图片缓存。关闭、开始隐藏、换源、刷新、删除、重置及归档会清理 token 并使旧代次失效。查找用 UTF-16 区间联动正文选择及图片上全部命中，活动命中另行强调。Canvas 大小跟随视口，词框复用底图缩放和平移，输入法组合期间暂停查找。

## 验证记录

执行 `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，集成构建成功。最终构建日志为 `build/p11d-build-final.txt`，存在既有 AutoMoc 警告。

使用合成图片、独立 profile、`QT_QPA_PLATFORM=offscreen` 和软件渲染运行三项定向契约，连同初始化及清理共 5 passed、0 failed，耗时 684 ms。

- `quickOcrGeometryMapsUtf16AndValidatesSidecars` 覆盖中文、emoji、重复词、换行、90° 旋转、分别缩放、像素摘要固定值、v3 往返、单个坏词框、未知坐标系和 v2 空指纹正文兼容。
- `quickOcrCachedResultKeepsBoardIdentityAndCopyFailureVisible` 覆盖跨板同名 ID、同步缓存正文、无引擎补图、两词框与查找状态传递、旧代次及关闭后回调失效、摘要失配降级，以及 300×200 DIP 正文和复制按钮的可见高度与 Escape 关闭。
- `quickOcrSidecarRefreshesActiveSearchAndRejectsStaleFingerprint` 覆盖侧车更新刷新当前搜索、来源指纹失配排除及旧侧车正文兼容。

最终输出位于 `build/p11d-final-d5073b59dc2043d2b56e491a4a8dec72/artifacts/application-contracts.txt`。首轮界面契约的失败为测试侧对 QJSValue 和 QVariantList 的读取方式，修正后上述契约全部通过。翻译 TS XML 已解析，`git diff --check` 通过，测试后未发现 MPaste 进程。Linux/GNOME 专用测试不适用于本机。

后端、Quick/QML 和规格契约分别经星驰代理交叉审查，报告保存在 `build/p11d-backend-review.md`、`build/p11d-ui-review.md` 与 `build/p11d-contract-review.md`。

当前定向契约没有独立执行首次识别与缓存等价、延迟副本几何落盘、全部几何异常、v1 旧侧车、Canvas 绘制像素、缩放平移后对齐、跨词命中、IME、重新识别按钮和全部来源生命周期。300×200 的图片页切换及按钮完整点击区域也未运行断言。相关路径完成源码审查，运行证据限于上述实际断言。

## 实现边界

文件字节读取和像素摘要在 worker 中执行。`LocalSaver::loadFromRawData` 与完整 `getImage()` 解码仍在 GUI 线程，内存回退的 `ensureMimeDataLoaded()` 仍可能同步读盘。手动、自动与缓存补图统一磁盘优先选源，自动 OCR 的选源顺序因此发生变化。后台路径没有调用 QPixmap。

本片以合成识别结果和缓存验证词框数据流。真实 Windows 识别引擎、语言包、EXIF/多 MIME 选源及倾斜图片的桌面叠框效果尚未验收。同一图片在 Pending 和 Ready 阶段重复发布 token 可能重置缩放和平移，作为后续性能切片处理。
