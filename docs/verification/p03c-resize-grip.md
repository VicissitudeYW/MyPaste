# P03c 主面板顶部握柄

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施。用户已授权按样式优先继续开发。

## 改动

顶部缩放握柄定位到面板表面与工具栏之间的留白内。原实现把透明阴影留边计入握柄的居中区域，紧凑布局下握柄顶边会越出表面约 0.5 DIP。新的视觉项以 `panelSurface` 为锚点，常规与紧凑布局均约束在表面内。

上缘悬停或左键按住时显示握柄，按住时使用现有强调色。完整上缘命中区继续接收拖动输入，拖动距离沿用全局逻辑坐标计算。此次视觉选择依据既有 Paste 缓存参考的默认状态与现有面板样式。

## 实际验证

以下命令在主工作区完成，最终退出码为 0。构建保留既有 Qt 弃用 API 等警告，日志见 `build/p03c/final-build.log`。

```powershell
./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build
```

仅运行两项相关契约，最终为 4 passed / 0 failed，含 QtTest 初始化与清理，耗时 485 ms。

- `quickPanelCapturesFixedLightDarkAndNarrowLayouts` 覆盖浅深主题、1440×360 与 300×200。断言握柄完整位于顶部留白、原命中高度止于工具栏、离开隐藏、悬停显示、按住变色。悬停图等待实际像素出现后保存。
- `quickHostRestoresBottomGeometryAfterShowing` 覆盖宿主关闭再显示后的底边几何和高度约束。

运行使用 `QT_QPA_PLATFORM=offscreen`、显式平台插件路径及 `QT_QUICK_BACKEND=software`。命令通过 `--ui=quick --test-profile <新建空目录> --application-contracts` 进入隔离契约入口。

最终证据位于 `build/p03c/profile-86105454fb004e66baca97767fee7ed6/artifacts/`，包含 `application-contracts.txt` 及浅深主题的默认图和 `-resize-hover.png`。已查看宽窗浅色默认图、宽窗深色悬停图及浅深紧凑悬停图，握柄位于表面内侧且未压入工具栏。进程 PID 44764 正常退出，退出码与档案路径另存于 `build/p03c/test-result.json`。

检查过程中修正了两处测试编排问题。最初把重定向日志放入新 profile 导致空目录保护拒绝启动，随后将日志移到 profile 外。新增鼠标停靠点曾落在合成图片上，卡片悬停遮罩改变了既有颜色断言所读像素，现停靠在透明留边。另为悬停截图补充实际绘制等待，避免属性变化后抓到前一帧。

## 审查与边界

本片按 `code-review-loop` 分组核对输入几何与授权范围，两组 Verifier 与独立干净上下文 Skeptic 均为 PASS，确认缺陷 0 项。独立记录位于 `build/p03c/geometry-verifier.md`、`build/p03c/scope-verifier.md`，最终复核见 `build/p03c/skeptic.md`。

按下测试使用原命中区中心，宽窗 y=13、窄窗 y=9，均位于握柄绘制矩形上方，直接点击握柄绘制像素尚待动态覆盖。测试在同一点按下与释放，已检查按住状态、可见性和颜色属性，按住后移出、实际拖动轨迹及按住颜色的最终像素仍待覆盖。新增截图等待仅核对握柄中心像素，300 宽默认截图沿用非空图像条件。宿主几何契约直接调用 `resizePanelHeight`，其证据覆盖底边恢复与高度约束。

Qt API 核对使用 Context7 当前 Qt 6 索引与官方 MouseArea 页面，记录见 `build/p03c/qt-docs.json`。Context7 未单独收录 6.11.2，客户端工具也未提供独立网页搜索入口。

本次交付为主工作区源码。P03 总项继续开放，Windows 原生 DWM 材质、多显示器/DPI、真实鼠标拖动及桌面焦点恢复仍待相应桌面验收。离屏验证使用合成档案，系统剪贴板、物理快捷键和 EmEditor 复测继续按用户的暂停要求处理。
