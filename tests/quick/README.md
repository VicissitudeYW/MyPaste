# P02应用与Quick契约

ApplicationContracts编入测试主程序，通过--application-contracts在主窗口/IPC/桌面集成前执行，需要隔离profile并拒绝系统剪贴板许可。

OFF也测共享会话、稳定ID/MIME、Widgets兼容/宿主参数；ON增加安全角色、QAbstractItemModelTester、缓存失效/容量、独立窗口、预编辑保护、失败保留和真实main子进程。

P02a增加底部矩形负坐标/大屏无宽度上限/极小工作区/空区域、苹方别名及已安装回退策略、无边框透明宿主、Quick字体传播且Widgets全局字体不变、显示后360高度校正。固定合成样本输出深浅色1440×360和300×200 PNG，先等Quick实际surface完成尺寸更新；268×168窗口另用真实Quick滚轮事件验证正文和时间可滚入视口。这些不证明原生任务栏/DPI/IME/前台恢复。字体数据库缺少苹方的offscreen使用原有msyh.ttc回退，不能称为原生苹方截图。见[P02a](../../docs/verification/p02a-panel-typography.md)。

审查回归覆盖真实55条磁盘历史的第二页捕获、索引完成后单次启动采集、共享过期清理（保留置顶/收藏）、实际Main.qml搜索焦点Shift+Enter参数，以及轻量磁盘图片的单次后台缩略图读取。持久化场景使用唯一板块名，重复CTest保留旧证据且互不污染。QML命令探针只替换发送边界，不改真实UI事件路由；初始采集monitor只替换OS输入边界。

--ui=quick --quick-host-smoke --test-profile <独立目录>只用于Quick测试构建：存三条合成样本，走真实启动/异步载入，截图、记录artifacts/quick-startup.json后有界退出。断言零Widgets顶层窗口、原始MIME、三行及系统剪贴板关闭，不注册热键或原生粘贴。

Windows隔离offscreen启动注册系统msyh.ttc再按正常规则选字体；日常原生路径不变，缺字体时字形契约失败。输出application-contracts.txt及PNG不替代真实IME/前台/读回，见[P02](../../docs/verification/p02-qml-adapter.md)。
