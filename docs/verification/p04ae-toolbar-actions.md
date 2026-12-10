# P04ae 工具栏操作收敛

## 改动

- 从 Quick 工具栏移除“新建文本”和 Paste Stack 图标按钮，保留看板加号与搜索/导航。
- 新建文本入口放在看板右键菜单；同一菜单按实时队列数量打开既有 Paste Stack 管理对话框。卡片右键菜单的队列入队行为保持不变。
- 同步尾部宽度、反向 Tab 焦点起点、搜索宽度和窄窗/长看板名布局契约。

## 验证

- Windows 隔离 Debug/Quick 构建通过。
- 宿主菜单契约：6 passed / 0 failed / 0 skipped。
- `tst_toolbarFocus.qml`：28 passed / 0 failed / 0 skipped。
- `tst_toolbarSearchWidth.qml`：38 passed / 0 failed / 0 skipped。
- 独立 Verifier 与 Skeptic 均未发现回归；`git diff --check` 通过。

离屏契约覆盖菜单可达性、队列对话框打开、焦点顺序及多种窗口宽度；未执行真实桌面目视验收。
