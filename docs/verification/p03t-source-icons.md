# P03t｜卡片右上角图标不中断

![Quick 隔离宿主：缺少已保存来源图标时，富文本与文本卡显示本机记事本图标](p03t-source-icons.png)

卡片优先读取剪贴板条目保存的真实来源图标。Windows Quick 宿主首次初始化时读取 `GetSystemDirectoryW` 返回目录中的 `notepad.exe`，经系统图标接口提取并复制为应用内存中的 PNG；所有缺图的文本和富文本卡共用这个副本。图标替换只影响卡头展示，卡片的来源名称、历史文件和原始 MIME 都保留原值。

图标开始加载、来源图不存在、加载失败、系统记事本也不可读，或卡片内容不是文本时，右上角仍有类型线图形。全透明的旧图标也视作不可显示；卡片被访问时发布一份不超过 256 × 256 的展示快照到现有图像缓存，不修改持久化数据。

## 验证

- Windows Debug、Quick 和 tests 增量构建成功：`tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/p03q -Parallel 1`。最终隔离测试程序 SHA-256：`8c44fc2f295b29e949892e1f8c63e550885a2012a9730bd12c50914f504f9ca1`。
- 从 `C:/Windows/System32/notepad.exe` 独立提取的 32 × 32 像素，和生产的记事本 PNG 逐像素相同。全透明旧图被过滤，只有一个可见像素的图标则保留。
- 隔离 Quick 启动保存了三条没有来源图标的合成历史：普通文本和富文本实际显示系统记事本图标；图片卡缺图显示图片类型图形。[最新启动材料](../../build/p03t/smoke-8cb4a79bd4c34b83bae248cc7dfe9635/profile/artifacts/quick-startup.json)确认 `clipboardEnabled=false` 且 MIME 未变；截图与记录中的 `p03t-source-icons.png` 逐字节一致。
- 定向宿主契约：`cardsUseTypeSpecificLayoutsAndLiteralTitles`、`missingProviderImageShowsUnavailableInsteadOfBlank`、`shortCardsKeepHeaderTimeAndBodyVisible`，连同初始化和清理为 **5 passed / 0 failed / 0 skipped**。
- 定向 QML 像素契约 `CardLightPolish::test_sourceIconPrecedenceAndRecovery`（同一张卡内对比真实图、缺图替代、图像错误、加载中与加载完成、替代图失效及图片/文件/链接/色值类型图形），含初始化和清理为 **3 passed / 0 failed / 0 skipped**。
- 未安装 Windows 记事本时，文本和富文本会保留各自类型图形；其他无来源图标的类别也按类型显示线图标。本片没有触碰系统剪贴板或日常 MyPaste 实例。
