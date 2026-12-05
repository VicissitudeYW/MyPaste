# P05g Quick 列表编辑快捷键

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施，源码基线为 `573f492`。

## 改动与映射

列表获得焦点时，无修饰 F2 重命名，精确 Ctrl+E 打开现有正文编辑器，精确 Ctrl+Z 执行既有条目单步撤销。这组映射由 Agent 根据冻结设计中的编辑类别及用户持续授权确定。自动重复及其他修饰符组合沿门禁处理。

零显式选择使用当前卡片，一项显式选择使用其稳定身份，多项显式选择停用这三项快捷键。派发前捕获 `boardId/itemId` 与原焦点，延后回调再次核对当前展示域。重排行后仍操作原条目，条目删除或离开展示域后结束请求。键盘入口和回调均核对列表焦点、展示、弹层、IME/preedit 及查询同步状态。

`selectionEntries()` 增加现有轻量 `alias` 角色，重命名从重新定位后的快照读取初值。该路径沿用角色的 512 字符上限。正文编辑沿用 Text、Link、RichText、Color 的菜单能力及现有编辑器，图片撤销检查来源看板的处理忙状态。

重命名、正文编辑及撤销菜单复用相同派发逻辑。菜单在触发时捕获实际命中身份和打开前焦点，延后检查展示与其他冲突弹层。编辑器与撤销流程恢复捕获的有效焦点。

## 验证

执行 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，Quick Debug 构建 exit0。日志在 `build/p05g/build-round1.log`。

一次隐藏 offscreen/software 进程运行 `quickEditKeysUseStableItemTargets` 与 `quickEditKeysRespectFocusImeAndSelection`，连同初始化和清理共 4 PASS / 0 FAIL，617 ms。新 GUID profile 为 `build/p05g/profile-5e38649ee63046b4aba341bde7a33650`，结果在 `build/p05g/test-result.json`，PID 15624 已退出。

第一组使用已保存并完成轻索引加载的合成条目，核对 F2 别名保存、Ctrl+E 纯文本保存、Ctrl+Z 原始 MIME 格式及逐字节恢复、稳定 ID/时间/别名、跨看板同名 ID 的富文本目标、真实右键菜单三项操作及焦点，以及延后回调前的重排、删除和过滤离域。第二组以现有命令 probe 核对搜索焦点隔离、编辑器局部撤销、零/单/多选择、IME/preedit、查询待提交、弹层、空结果、额外修饰符、自动重复和图片 busy。重命名同时核对正文读取计数保持为零。

构建含既有 AutoMoc、QSortFilterProxyModel/QDateTime 弃用提示，本片契约计数还产生 `qsizetype` 到 `int` 的窄化警告。测试计数仅覆盖本组有限次合成事件。工具链字体目录提示位于测试启动 stderr。probe 的缺省呈现与销毁阶段保留 QML warning，实际断言与进程均正常结束。

## 审查与边界

目标/MIME 组、输入/焦点组 Verifier 及独立干净上下文 Skeptic 均 PASS，新增业务确认缺陷 0 项。审查报告在 `build/p05g/target-verifier.md`、`input-verifier.md` 与 `skeptic.md`。Skeptic 提出的搜索覆盖措辞和字体提示日志归属两项报告修正已回填。源码冻结清单在 `build/p05g/source-manifest.json`，验证后六路径哈希一致，保护文件核对在 `build/p05g/protected-check.json`。

测试只使用合成数据和独立 profile。图片 busy 使用 probe，presentation 失效及延后回调前逐项焦点/IME/popup 切换采用静态核对。富文本撤销比较原有格式的字节，完整格式集合比较由纯文本夹具覆盖。真实图片变换、颜色 MIME、复杂富文本资源、原生输入法、物理快捷键与真实桌面焦点仍按既有开放项保留。既有 P05f 快照断言已同步增加 alias，本轮只运行上述两组定向契约。
