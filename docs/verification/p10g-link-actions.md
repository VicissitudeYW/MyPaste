# P10g Quick 链接派生操作

2026-12-05。链接卡片菜单提供复制干净链接、复制 Markdown、复制标题及粘贴 Markdown。标题为空时 Markdown 沿已有 Widgets 语义使用完整地址，复制标题禁用。

动作固定来源看板和条目 ID，从完整 MIME 提取唯一 HTTP(S) URL。URL 列表优先，随后使用完整文本，只有两者皆空时才使用旧 URL 元信息。清理动作沿现有 UrlTidy 参数规则，Markdown 共用标题与地址转义。原始条目作为读取来源。

发布前固定当前目标和自动粘贴选项。复制与关闭自动粘贴时使用复制目标，自动粘贴开启则沿既有目标窗口路径。动作有独立代次，切板、搜索、关闭及新发布使旧回调失效。发布确认成功后关闭面板，失败保留可重试状态。

Markdown 粘贴沿既有条目粘贴语义更新时间并重排来源，自动粘贴关闭时只发布文本。四项动作保留来源的稳定 ID、标题、内容指纹和每种原始 MIME 字节。

## 验证

`tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build` 通过，构建日志为 `build/p10g-build.txt`。`git diff --check` 通过。

离屏执行 `quickLinkMenuPublishesDerivedTextAndKeepsSource`，含初始化和清理共 3 passed、0 failed，耗时 362 ms。正式结果为 `build/p10g-final-78be5742f77841279ff81170d69655d4/artifacts/application-contracts.txt`。测试使用合成独立 profile、真实 Quick 菜单与 Windows 内存发布边界，结束后无 MPaste 进程。

契约验证全局搜索中同名 ID 的实际来源、66000 字业务参数完整保留、跟踪参数清理、标题和 Markdown 转义，以及确认成功后的关闭时机。确定发布失败时保留面板，搜索取消后立即重试时旧取消回调不清除新 pending，末尾核对两个来源的全部 MIME 字节。故意拒绝一次发布产生未持有剪贴板警告，后续重试确认成功。

初次两轮失败来自测试脚本的菜单重开遗漏，以及把既有粘贴更新时间与整文件字节比较混为同一要求。已分别补齐菜单生命周期和来源 MIME 校验。真实系统剪贴板、自动粘贴目标接收和焦点行为仍待桌面验收。

星驰独立规格与质量审查均通过，未发现确定的 P1/P2，记录见 `build/p10g-review.md`。自动粘贴开启、原生目标与焦点、Escape、多 URL 和旧元数据回退未单独强制运行。
