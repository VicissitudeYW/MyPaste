# P04ad 主面板外沿与横向滚动条

## 改动

- Quick Windows 继续使用 Acrylic Accent Policy，但不再扩展整窗 DWM frame，避免与 QML 的面板外沿、投影形成双层轮廓。
- 横向滚动条继续附着于卡片 ListView 以同步位置和尺寸，实际绘制在视口下方；卡片区域固定留出 12 DIP，避免滚动条覆盖卡片及其选中描边。
- 保留卡片、选中描边、工具栏与面板内外投影逻辑。

## 验证

- Windows 隔离 Debug/Quick：`tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/p04ad -Parallel 2`，通过。
- `quickPanelCapturesFixedLightDarkAndNarrowLayouts`：离屏检查 1440×360 与 300×200 浅深主题；窄窗有横向溢出时，滚动条与首卡不相交且位于卡片下方。最终结果 3 passed / 0 failed / 0 skipped，无 QML 锚点或绑定环警告。
- 新增契约先在修复前按预期失败，失败位置为横向滚动条与卡片相交断言；修复后通过。
- 300×200 合成截图可见卡片下方保留了独立底栏空间。离屏渲染不能验证真实 Windows DWM Acrylic、原生投影或物理 DPI；桌面实例未启动。
