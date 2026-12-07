# P03j Paste 主面板与类型卡片对照

2026-12-07 按用户持续授权实施，先样式、减少重复测试，运行使用独立合成 profile 和 hidden/offscreen/software。实施根为 `D:/Projects/Cpp/MyPaste`。

| 项目 | 本轮实现 |
| --- | --- |
| 主面板 | 32 DIP 圆角、26 DIP 内边距、28 DIP 组间距，浅色 alpha 200、深色 208 的表面 |
| 工具栏 | 普通高度 40 DIP，胶囊 36 DIP、图标 20 DIP、字级 16 DIP，窄视口继续压缩与滚动揭示 |
| 卡片比例 | 卡宽跟随可用卡高增长，184–320 DIP。根高度低于 320 DIP 使用 Compact 卡头，极矮面板低于 240 DIP，或低于 360 DIP 且展开筛选时进一步压缩留白 |
| 普通卡头 | 来源配色双行类型与时间，右侧大图标。普通卡头沿参考使用白色前景，颜色卡沿实际内容取黑白，高对比使用系统配色 |
| Compact 卡头 | 单行类型与时间，媒体卡在顶部使用局部渐变，标题承担原有拖动入口 |
| 文本与富文本 | 普通模式使用正文卡底和更清楚的字阶，Compact 沿用类型与来源的正文色，文字按字面展示 |
| 链接 | 上方媒体与下方标题、域名，无媒体时使用紧凑域名图标区 |
| 图片 | 独立普通卡头、6 DIP 留角、自然高度和完整 Fit，纵向滚动揭示缓存四边 |
| 文件与颜色 | 放大的现有文件图形、真实扩展名标签，颜色继续使用内容实际颜色和黑白可读前景 |
| 来源与选中 | 跨看板结果显示来源看板，来源应用说明通过图标提示和可访问名称提供。选框在媒体与卡头上方绘制 |

官方普通模式主参考来自 Paste 官网的 `card-1-media.24ttzouv-xfha.png`，SHA256 为 `2833cd4ea080c6df3b0ed2dab0489b29f97b4ca2dc692f1da5d973e15ab4ba7b`。Compact 参考为既有 `build/paste-ui-planning/paste-compact.png`，SHA256 为 `972dade5316d01d9eFA1ebdde95b247b8f48d1974a7640d7f7798aba1152f24c`。原 `paste-main.png` 是菜单栏图标图像。参考图供视觉研究，来源及下载结果记录在 `build/p03j/references/sources.json`。 [Paste 官网](https://pasteapp.io/) [Paste Mac 帮助](https://pasteapp.io/help/paste-on-mac)

`Image.PreserveAspectFit` 按比例完整显示，`Item.clip` 的 QML 裁切范围为矩形。已通过 Context7 查询并用官方网页及一次定向网页检索核对。Context7 对 6.11 使用当前文档，在线页当前标为 Qt 6.12.1，本轮本地工具链为 Qt 6.11.2。 [Image 文档](https://doc.qt.io/qt-6/qml-qtquick-image.html) [Item 文档](https://doc.qt.io/qt-6/qml-qtquick-item.html#clip-prop)

修改前的正常宿主浅深合成图均为 1440×360。既有单方法为 3 PASS / 0 FAIL / 0 SKIP，2089 ms。证据位于 `build/p03j/before/run-cf76fd7bfe5d4944aa5ec4eafc70bdb5/capture-result.json`。首轮绝对配置路径被 Qt 的冒号参数分隔解析，已改用相对配置路径，首失败保留。

三轮正常 Quick Debug 构建均 exit 0。runner 55356、74296、29528 分别耗时 247357、180461、245430 ms。`build/p03j/build.log` 与 `build-result.json` 为第三轮，第二轮原记录保存为 `build-result-r2.json`、`build-r2.log`。首轮结果已实际读回，完整日志未单独保留。既有 AutoMoc、日期弃用与计数转换诊断保留。

第一次修改后取图为 6 PASS / 1 FAIL / 0 SKIP。高对比恢复时，QColor 内部精度使两个显示为 `#c7000000` 的值不相等，现使用固定 ARGB 字面值。普通卡头按参考使用白字，缺字段链接的 `displayDetail` 补空字符串。首失败保留在 `build/p03j/after/run-eb32250e901d4f0db1d41cca3e7878d8/`，第二轮五方法为 7/0/0、5327 ms，位于 `run-fed5ebfe698f440a9f324b4116985274/`。

两组独立审查及干净 Skeptic 确认四项新增 P2，现已合批修正并补充现有契约。

- 来源提示显式使用 PlainText，实际 hover 核对带标签和实体的名称原文。
- Compact 高对比图片移到卡头下方，背板截止卡头底边，普通缩略图四边与长图缩略图上下边，在两档卡高核对 RGB。
- 240、260、280 DIP 高面板展开筛选时进一步压缩留白，实际检查卡片区至少 64 DIP，正文至少显示 12 DIP。
- 图片未 Ready 时保留已有别名，Ready 时沿用别名与标题回退，缺图实例检查字面说明和滚动可达。

最终六个定向方法连同初始化、清理为 8 PASS / 0 FAIL / 0 SKIP，QtTest 内 3734 ms、runner 外 5883 ms，QtTest QWARN 为 0。覆盖类型布局与字面文字、短卡、普通/Compact 高对比图片边缘、高对比配色恢复、Compact 搜索下看板标题和展开筛选的短面板。stderr 保留一条既有 Qt 字体目录警告。结果位于 `build/p03j/after/run-c191ac3652664c88a1e4725e07c5d155/capture-result.json`。

最终四图位于同次运行的 `profile-dcfc83ddf5e14d5ca5f7495359caa62a/artifacts/`，普通浅深图为 `p02c-types-light.png`、`p02c-types-dark.png`，1440×360，Compact 浅深图为 `p03j-types-compact-light.png`、`p03j-types-compact-dark.png`，1440×300。四张最终截图均已逐张查看。本轮新增高对比边缘图亦由像素契约检查。内容全部为合成数据，无来源应用的夹具使用现有回退图形。

最终 runner 66308、产品 78120 及 conhost 5220 均退出，未强杀且无所属残留。前两次取图与三个构建的登记进程也已退出。产品调用均使用独立 profile、offscreen 和 software 后端。

两组独立 Verifier 与干净 Skeptic 修正后均为规格 PASS、质量 PASS，四项 P2 已关闭，确认未关闭业务缺陷 0 项，证据夸大 0 项。报告的长图边缘采样表述已收窄到实际上下边。
尺寸、来源名配色分类和照片 6 DIP 留角为按现有工程与参考图选择的实现。图片保持完整缓存边缘，官方宣传图中的媒体裁切效果、来源应用图标的实际素材、富文本字体和字符统计仍受当前展示角色与内容影响。Windows 原生 acrylic、系统字体栅格化、物理 DPI、多屏及原生输入焦点继续依赖真实环境的视觉验收。

本片覆盖主面板与卡片整屏外观。接续 P04z 处理预览、编辑、菜单和设置，P14n 处理整体动效。当前所有页面的逐像素一致性仍待整体验收。
