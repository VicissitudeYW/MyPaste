# P04as 菜单快捷键未完成交接

2026-12-13，工作区 `D:/Projects/Cpp/MyPaste`，分支 `codex/p01-windows-isolation`，基线 `29c77b6`。目标是让卡片独立菜单窗接收 F2、Ctrl+E、Ctrl+Z，操作右键捕获的来源看板与条目；Space 保留当前菜单项的原生激活。该切片未完成，源码、契约和根目录 TODO CSV 保持未提交状态，没有构建或安装日常 Release，也没有改桌面入口。

## 当前证据

- Windows Quick Debug/Tests 构建通过，沿用 `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build/p04ak/repair-build`。沙箱内 Qt moc 曾报 `libuv process spawn failed: operation not permitted`，提升权限后完整构建退出 0。构建成功不能证明菜单按键可用。
- 定向 runner 为 `build/p04ak/run-p04as-targeted.py`，只运行 `quickItemMenuKeepsIconAndLabelColumns,quickEditKeysUseStableItemTargets`，使用合成 profile、独立 TEMP、私有 Win32 桌面及 Windows/D3D11；没有切换用户桌面或注入物理输入。
- 最终同一二进制在沙箱外对照仍为 **2 PASS / 2 FAIL / 0 SKIP**，含初始化及清理，23330 ms。日志：`build/p04ak/run-37ee2a7391294c0c9b8e02cfff869a23/profile/artifacts/application-contracts.txt`。
- 菜单快捷键契约先确认菜单打开、目标来源为 favorites、焦点返回目标为 search、Shortcut 启用且菜单项有活动焦点，再向该项的独立 `QQuickWindow` 发送 F2；之后菜单仍可见。Ctrl+E、Ctrl+Z 和后续焦点恢复断言因此没有到达。
- 沙箱外样式契约已越过 `createBoard()`，保存了 `p04ar-menu-light.png`，Space 触发当前菜单项且关闭菜单，编辑器打开；但随后的模式断言实际为 text、预期 richText。日志同时记录 `loadFromFileLight ... menu-rich-item.mpaste ... cannot open for reading`。该夹具只有 `appendLoaded()`，没有创建供编辑入口重新读取的持久化条目，因此这次结果不足以判断真实富文本编辑或深色分支。
- 沙箱内 `createBoard()` 曾因“拒绝访问”失败；沙箱外对照越过该前置，不再将这项权限失败当作产品缺陷。

## 已试路径与停止点

承接前序主窗口 Shortcut 的失败后，尝试了菜单声明内的 WindowShortcut、实际菜单项内的 WindowShortcut、菜单项 `Keys.BeforeItem`、菜单项内仅在菜单打开时启用的 ApplicationShortcut；定向运行均未越过“按键后菜单关闭”断言。最后保留 ApplicationShortcut 草稿及失败契约。上述结果未证明根因是 Qt 不支持该键位，也未证明真实用户桌面输入同样失败；私有桌面窗口激活、Qt shortcut 匹配与测试派发前提仍须进一步辨别。

同点连续修复超过项目三轮上限，本会话停止继续改业务代码。新会话应先验证测试前提：合成富文本是否持久化并可读、菜单窗及应用的实际激活状态、QTest 发键是否进入预期事件/shortcut 路径。先用证据区分夹具、私有桌面和产品处理，再选择新的最小方案；不要第四轮直接换一个 Shortcut 放置位置或降低原断言。

## 前端下一片

P04au 是明确尚未实现的视觉差异：Paste 官方 `build/p03j/references/official-filters.png` 将类型/来源 token 放在搜索胶囊内，清除与筛选图标位于右端，时间筛选使用紧凑浮层。当前 Main 仍是独立筛选/全局搜索行和展开的 ComboBox 行。后端查询已存在，下一片可只对齐结构并保留查询、IME 和全局搜索行为。

P04aa 仍有待核对的编辑气泡遮暗候选，P14n 仍需实际动效观感核对；高清图标、字重和单一圆角外沿已有实现，应另列为物理 DPI/真实桌面验收边界。Acrylic 路线按用户决定停止，非 DWM 磨砂仅登记后续评估。
