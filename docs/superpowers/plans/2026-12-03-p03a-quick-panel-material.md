# P03a Quick 主面板材质计划

- [x] 保留 `WindowBlurHelper` 现有 QWidget 调用与 Widgets 外观。
- [x] 为 QWindow 增加可复用的原生背景模糊入口。
- [x] Windows 继续使用现有 DWM acrylic 实现和 tint 参数。
- [x] 新增 Windows composition API 不可用时返回 false；其他平台明确返回不可用。
- [x] Quick 宿主在显示和主题变化时刷新材质。
- [x] 保留 QML 现有高可读半透明底色作为回退。
- [x] 更新 Quick 目录文档。
- [x] 运行一次 Quick ON Windows 构建和差异检查。
- [x] 完成合并验证和最终差异复核。
- [x] 仅提交 P03a 文件。

此切片只接入 Windows QWindow DWM acrylic。其他平台继续使用 QML 半透明底色回退，Linux QQuickWindow 原生区域模糊不属于本切片。
