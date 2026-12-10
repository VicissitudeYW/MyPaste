# P03v 卡片头参考应用图标颜色

2026-12-11 在 `D:/Projects/Cpp/MyPaste` 实施。该切片只影响 Quick 卡片展示，不改写剪贴板来源、MIME、持久化条目或系统图标。

## 实现

`QuickCardIcons::accentColor()` 将图标缩到最多 32×32 像素，以色相分桶汇总有效的不透明、非灰、非过暗像素，按饱和度和 alpha 加权得出代表色。`ClipboardQuickModel` 在现有图像缓存刷新时计算并缓存颜色，通过只读 `iconAccentColor` 展示角色提供给 QML；没有可用颜色时返回空值。

普通非紧凑、非高对比、非颜色卡片将现有来源/类型头色按 78% 与图标色按 22% 混合。卡头主次文字均按最终头色选择黑或白，以维持可读性。无来源图标时原色不变；Compact、高对比和颜色卡继续沿用原行为。新角色被加入纯展示变更白名单，不触发选择快照重建。

## 验证

- Quick Debug/WithTests/WithQuick 构建完成，`MPaste.exe` 与 `profile_tests` 均链接成功。首轮沙箱构建曾因 Qt `moc` 子进程被拒绝而中止，获准执行的构建通过。输出中保留既有 moc、Vulkan 与 Qt 弃用提示。
- 新增 C++ 模型与展示通知契约，以及 P14l 本板/全局搜索颜色角色行；合并定向运行共 **55 PASS / 0 FAIL / 0 SKIP**，15.4 秒。
- `tst_cardLightPolish.qml` 全文件共 **40 PASS / 0 FAIL / 0 SKIP**；`test_iconAccentInfluencesHeaderAndPreservesContrastGates` 同时覆盖浅金底黑字和深紫底白字、主次文字对比度、无图标/无效色回退、颜色卡、高对比和 Compact。
- 真实 Quick 宿主的 P03l 卡片循环逐项断言来源颜色角色及最终卡头混色通过；Notes 合成蓝色图标使原金色头色变为 `#cba834`。该既有大方法随后在卡片循环外失败于原底部留白断言 `cardBottomInset`；切到该方法的 P03l baseline 模式后，它又在既有 Segoe UI 注册预期断言失败。因此不把该宿主方法记为通过。包含第一次宿主运行截图与颜色 JSON 的隔离证据位于 `build/p03v/profile-host-96ac8a0c623a4cb894dca80532b9de58/artifacts/`。
- `git diff --check` 通过。离屏验证证明颜色计算与门控，不代表 Windows Acrylic 材质或真实桌面 DPI 验收。

## 审查与边界

应用角色、QML 门控、源图标缺失路径、文字对比和 P14l 通知白名单由独立审查复核。既有 P03l 几何/字体失败单独记录，不以放宽其历史断言来掩盖。卡头颜色只轻微吸收应用图标色，保留原来源/类型语义。
