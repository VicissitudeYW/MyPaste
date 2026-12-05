# P04f 自定义空看板提示

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施。

## 改动

自定义空看板副标题更新为“在其他看板中右键条目，选择‘加入到看板’”。该说明对应 `Main.qml` 已有的“加入到看板”子菜单和 `QuickPanelHost::addItemToBoard()`，中文翻译定点同步同一个消息。目录说明同步当前能力。

复用 `quickPanelCreatesBoardFromChineseTitleAndPaletteWithoutPaste`，沿用中文输入、268×168 创建失败及重试、空板持久化和零粘贴检查。800×360 空板增加 PlainText、无截断和完整可见几何断言，沿用 `artifacts/p07a-created-empty.png` 截图。

## 验证

Quick Debug 构建 exit0，命令为 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，日志在 `build/p04f/build-round1.log`。本项含初始化和清理共 3 PASS / 0 FAIL，208 ms，结果在 `build/p04f/test-result.json`，新 GUID profile 为 `profile-b0ce6e65776a4ee19bb838b314c103db`，PID 36648 已退出。父流程实际查看空板截图，提示完整可读。

翻译 XML 解析通过，context 数保持 29，目标 context 的两条消息数量保持一致，新 source 与 translation 相同，结果在 `build/p04f/translation-check.json`。`git diff --check` 通过，保护文件哈希匹配。

## 审查与边界

两组星驰 Verifier 与独立干净上下文 Skeptic 均 PASS，确认缺陷 0 项，报告在 `build/p04f/contract-verifier.md`、`visual-verifier.md` 与 `skeptic.md`。

只使用合成数据、新 GUID profile、offscreen/software 和隐藏进程。新提示动态覆盖为 800×360 深色空态，268×168 为原创建失败表单。右键加入的实现沿用现有 P07e，本片只静态核对该路径。构建保留既有 AutoMoc、QDateTime 弃用及工具链字体目录警告。原生窗口、多 DPI 和真实桌面验收继续按总项保留。
