# 本地润色契约

测试构建支持 `MPaste --test-profile <独立绝对路径> --writing-contracts`。入口在日常宿主初始化前运行，拒绝系统剪贴板、交互桌面及其他 smoke 模式混用。运行时设 `QT_QPA_PLATFORM=offscreen`、Qt platforms 插件路径和 `QT_QUICK_BACKEND=software`。

`configurationAndDisabledEntry` 核对默认关闭、非法配置、禁用时错误、设置窗口结构及 Quick 结果入口。指定 `MPASTE_WRITING_CONTRACT_ENGINE` 与 `MPASTE_WRITING_CONTRACT_MODEL` 后，第二项契约通过真实本地运行时和 Quick 菜单执行中英文合成样本，检查预览、数字与 URL、失败重试、确认复制、取消恢复及来源删除后的拒绝。复制使用内存发布边界，原始历史保存在独立 profile，样本输出写入该 profile 的 `artifacts/writing-real-samples.json`。

没有提供运行资源时，真实模型项显式跳过。运行结果和资源测量见 `docs/verification/p17a-local-writing.md`。
