# P04au Paste 搜索筛选栏

2026-12-13 对齐 Paste 搜索栏中的已选条件布局。内容类型、来源应用和时间范围已作为短标签显示在搜索胶囊里；右侧清除与筛选按钮留在原位，筛选浮层集中提供时间选项、类型/来源子页、跨看板搜索和清除全部筛选。筛选和搜索仍由原有 Quick 宿主状态及结果代理处理。

窄窗中按 Tab 进入标签时，搜索胶囊会暂时扩宽到完整容纳当前标签，并保留查询输入空间；横向标签视口随后揭示完整焦点项。关闭筛选浮层后焦点回到筛选按钮。没有改动持久化数据、剪贴板内容或原始 MIME。

| 验证 | 结果 |
| --- | --- |
| Windows Quick Debug/Tests 构建 | `pwsh -NoProfile -File tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/dev`，exit 0 |
| 窄窗宿主契约 | `quickNarrowSearchFiltersRemainReadableAndKeyboardReachable`，3 PASS / 0 FAIL / 0 SKIP；真实 Tab 遍历标签，并覆盖浅/深、宽/窄、浮层边界、筛选结果、搜索清除与 IME 门禁 |
| 筛选 QML 组件测试 | `tst_filterPalette.qml`，9 PASS / 0 FAIL / 0 SKIP |
| 差异格式检查 | `git diff --check`，通过 |

宿主契约的隔离 profile 为 `build/dev/p04au-final-profile-d95b91b7a48940efbd1ee3b9b786b117`。四种布局的搜索栏及浮层截图保存在其 `artifacts/` 目录。离屏窗口使用软件合成；日志中的 window-mask unsupported 是 offscreen 平台提示，不属于本切片的几何断言。测试捕获的 Qt font-directory 提示也不影响筛选用例。

第一次定向宿主运行发现窄窗来源标签大于固定的 token 视口，焦点虽已到达却仍被裁切。实现改为在标签获焦时临时扩大搜索胶囊，并把契约恢复为真实 Tab 遍历；重新构建和验证后通过。

本切片没有生成 Release、更新桌面快捷方式或对真实桌面做视觉验收。浅深主题、不同窗宽、原生窗口材质、实体 DPI 与日常入口运行效果属于后续交付/桌面验收边界。
