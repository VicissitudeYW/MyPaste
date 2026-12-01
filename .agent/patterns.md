# 长期架构与踩坑

- 启动与界面编排分别留在 `MPaste.cpp`、`widget/MPasteWidget.cpp` 与 `widget/ClipboardAppController.h`。后台服务不要塞回窗口，GUI 更新留在主线程。
- `data/ClipboardItem.*` 与 `data/LocalSaver.cpp` 保留原始 MIME 和历史兼容，当前 `.mpaste` v7 写入兼容 v4–v6 读取。粘贴从 `utils/ClipboardExportService.cpp` 导出，缩略图不能代替原始内容。
- `utils/ClipboardMonitor.cpp` 的敏感格式和忽略应用过滤属于采集边界。用户目录 `.MPaste` 下的历史和设置不随仓库改名而迁移或重置。
- Windows 粘贴前台需要原生窗口身份和实际前台核验。Qt 内部焦点不等于 Windows 前台；异步恢复需保留固定目标、取消生命周期与发布结果。
- 隔离回归使用合成样本、独立 profile、配置、日志与 IPC。构建、fixture、系统剪贴板与桌面截图是不同验收层，不能拼接成一次完整验收。
- Qt Quick `ListView` 会虚拟化视口外委托。窄屏键盘导航需验证委托是否创建及焦点可见，延迟内容测量可避免宽度同步反馈；避免以放宽焦点断言掩盖生命周期问题。
- `Text.contentWidth` 在右侧省略后可能只反映已省略文本宽度。原文完整性用 `Text.truncated` 判断，界面几何测试应等待窗口恢复和布局稳定。
- QtTest 鼠标输入的虚拟时钟与墙钟混用可能使 Flickable 测试出现负时间差。滚动测试保持事件时序一致并检查实际可见性。
- Windows MinGW 构建若找不到 `libwinpthread-1.dll`，检查启动构建进程的 PATH，并使用仓库 `tools/windows/build.ps1` 注入工具链路径。
- 比较 `QPixmap` 像素时先统一格式，不透明 ARGB32 输入可能被转成 RGB32。
- Quick 自定义 Pinboard 元数据采用版本化、原子替换；恢复时拒绝与内置板重名。动态板会话由 application 层拥有，QML 负责交互。
