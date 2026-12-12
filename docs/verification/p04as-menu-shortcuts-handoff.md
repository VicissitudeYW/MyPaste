# P04as 菜单快捷键验证记录

2026-12-13，工作区 `D:/Projects/Cpp/MyPaste`，分支 `codex/p01-windows-isolation`。目标是让卡片独立菜单窗接收 F2、Ctrl+E、Ctrl+Z，操作右键捕获的来源看板与条目；Space 保留当前菜单项的原生激活。切片已完成定向验证；未构建或安装日常 Release，也未改桌面入口。

## 验证结果

- Windows Quick Debug/Tests 构建通过：`pwsh -NoProfile -File tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/p04ak/repair-build`。
- 定向 runner `build/p04ak/run-p04as-targeted.py` 在合成 profile、独立 TEMP、私有 Win32 桌面及 Windows/D3D11 上运行 `quickItemMenuKeepsIconAndLabelColumns` 与 `quickEditKeysUseStableItemTargets`。结果 **4 PASS / 0 FAIL / 0 SKIP**（含初始化及清理），8277 ms；日志：`build/p04ak/run-768de87bfa624c7092c2be2bb0975fae/profile/artifacts/application-contracts.txt`。
- 右键菜单浅、深主题均验证 Space 原生激活，编辑器以 `richText` 打开并保留来源看板/条目身份。夹具先 `saveItem()` 持久化，再检查磁盘读取后的 `canEditRichText`，避免把“文件缺失”误判成模式识别缺陷。
- F2、Ctrl+E、Ctrl+Z 均在活动的独立菜单窗口激活唯一 Shortcut，并关闭菜单；契约覆盖右键捕获的 `favorites/shared` 身份、多选时目标稳定、重命名别名/编辑富文本/撤销、原搜索焦点恢复及 MIME 原始字节保留。

## 根因与修正

- 首次诊断日志显示事件键值为 `49`（字符“1”），而不是 F2。契约把键存为 `int` 后调用了 `QTest::keyClick(QWindow*, ...)` 的字符重载，导致此前 Shortcut 失败是测试派发错误，不能证明产品路由失效。
- 将变量类型改为 `Qt::Key` 后，QTest 发送真实 F2；分开断言 Shortcut 激活和菜单关闭，并记录窗口激活、shortcut 信号与事件接收者。当前应用级 Shortcut 草稿无需更换归属，三种快捷键定向契约全绿。
- Space 失败源于测试仅 `appendLoaded()`、没有持久化条目；补上 `saveItem()` 及磁盘读取后的 `canEditRichText` 前置断言后，浅深两主题的富文本编辑契约通过。
- 这是隔离 Debug/Tests 与 QtTest 合成输入证据；没有执行日常 Release 部署或物理键盘桌面验收。

## 前端下一片

P04au 是当前优先的未实现视觉差异：Paste 官方 `build/p03j/references/official-filters.png` 将类型/来源 token 放在搜索胶囊内，清除与筛选图标位于右端，时间筛选使用紧凑浮层。当前 Main 仍是独立筛选/全局搜索行和展开的 ComboBox 行。后端查询已存在，下一片可只对齐结构并保留查询、IME 和全局搜索行为。

P04aa 仍有待核对的编辑气泡遮暗候选，P14n 仍需实际动效观感核对；高清图标、字重和单一圆角外沿已有实现，应另列为物理 DPI/真实桌面验收边界。Acrylic 路线按用户决定停止，非 DWM 磨砂仅登记后续评估。
