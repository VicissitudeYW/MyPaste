# P02c/d 前端统一完成

用户于2026-11-30要求先连续完成主面板前端，最后统一提供删除命令。延续已批准P02a/b视觉方向，以本地官方`build/paste-ui-planning/paste-compact.png`为参考，不扩展P05–P18业务。

## P02c：多类型卡片

1. 新增`qml/ClipboardCard.qml`，Main保留横向稳定ID列表与现有命令。
2. 紧凑顶层显示类型、时间、来源图标，不添加厚色块卡头。
3. 文字/富文本使用PlainText安全预览、标题和正文层级。
4. 图片使用已有缓存缩略图，加载/不可用状态不伪造图片。
5. 链接组合已有预览/标题/安全域名，不访问外网抓新内容。
6. 文件显示图形、名称和数量；只从已有元数据取安全显示值。
7. 颜色使用原色铺底、可读前景及可复制内容的现有动作。
8. 统一选中/悬停/焦点视觉，保留短高度纵向可达。
9. 模型只增加有界字符串和数字，不暴露MIME/原始条目/本地URL。
10. 先观察类型/字面标记/短卡/稳定ID测试RED，再实现。
11. 双配置构建、默认verify及深浅色合成截图对照。
12. 正式报告与本地提交后直接进入P02d。

## P02d：状态、动效和整屏

在P02c提交后细化12行方案，完成空态/搜索无结果/载入/失败、深浅色、克制动效、窄小工作区和逻辑DPI矩阵。只做隔离图像/行为验证，真实Windows材质、IME、物理多屏/DPI及前台读回仍单列待手工验收。

## 执行与验证

- 当前分支`codex/p01-windows-isolation`，基线`a081b5f`；现有分支隔离足够，不新建工作树。
- 本客户端不使用server注入的计划/Office工具，以根TODO CSV和本片ledger一一同步，恰好一项IN_PROGRESS。
- Quick构建：`./tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory 'build/p02cd-ui-build'`。
- Quick验证：`./tools/windows/verify.ps1 -BuildDirectory 'build/p02cd-ui-build'`。
- Widgets：`./tools/windows/build.ps1 -WithTests -BuildDirectory 'build/p02b-widgets-build'`，然后同目录verify。
- 检查：`git diff --check`与`git diff --cached --check`；每片仅暂存该片文件，本地提交，不推送/发版。
- 测试不加SystemClipboard、不启动真实交互实例、不自动退出应用、不改根运行包/真实历史。
- 最终仅一次fresh-context审查本组P02c/d差异；不重审P02b。
- 清理延后到最终统一入口，保留所有构建、正式报告、官方参考、待验profile。
