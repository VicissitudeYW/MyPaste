# P02c 多类型卡片

2026-11-30，基线`a081b5f`。使用保留的Paste官方Compact Mode配图，延续批准的UI优先范围。

`ClipboardCard.qml`提供文字/富文本、图片、链接、文件/Office、颜色布局；顶部紧凑类型、相对时间、置顶与来源图标。所有标题、别名、文件名和来源均PlainText。只增加displayDetail（256字符内的文件名/HTTP(S)域名）与fileCount角色，不暴露链接账号/路径/查询，不加载原MIME，不改稳定ID或磁盘格式。

新测试旧实现36/2 RED→38/0；验证类型布局、字面标题、磁盘轻MIME未加载、原MIME与稳定ID、文件/链接图标真实像素。截图等待Canvas实际绘制，避免首帧误读。最终Quick默认`build/p02cd-ui-build/p01-verification/p01-run-01357357ef9d4b13970c275e99ccf645/summary.json`；Widgets默认`build/p02b-widgets-build/p01-verification/p01-run-10eeb986e92244558b30eff7c65afea1/summary.json`，各4/4 CTest、两次fixture与20原运行文件哈希不变。`git diff --check`通过。

已查看类型图`build/p02cd-ui-build/p02c-icons-6dceb0ef1ac144a9857d2502b529252d/artifacts/p02c-types-light.png`。正常高度图片尾部仍拥挤，由P02d统一状态/整屏片调整，颜色对比、动态主题与空/加载/错误状态也由P02d接续。

全部运行未请求系统剪贴板，manualDesktopAcceptance=not_run。合成图为offscreen/software/msyh回退，不冒充原生苹方、玻璃材质、物理DPI/多屏、IME或前台粘贴验收；不称像素一致，不自动勾选P02/P03/P04整项。过程材料暂留至最终统一清理。
