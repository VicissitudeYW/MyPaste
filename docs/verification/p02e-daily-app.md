# P02e 日常Quick应用交付

2026-11-30，用户明确要求“更新到日常应用，然后启动，我看看”。先完成P02d整合、唯一独立审查与隔离回归，再安装本地日常包；没有远程推送或发版。

## 已验证的运行包

`tools/windows/build.ps1 -WithQuick -Configuration Release -BuildDirectory 'build/p02-daily-release'`构建通过，MPASTE_BUILD_TESTS=OFF。固定Qt6.11.2/MinGW13.1工具链；windeployqt扫描项目qml配齐依赖，显式包含匹配的MinGW运行库与相对qt.conf。包位于`build/p02-daily-release/daily-package`，164个部署文件；另保留GPL许可证和上游署名，不分发本机字体。

EXE SHA-256：`E054BE6DA09A079894A7DEAD884838107F279552D466099E5106E8F215DDC3D1`。

使用清除开发Qt/QML环境、仅系统PATH的独立原生隐藏profile探针，2200ms内Quick初始化成功且进程存活；19个已加载Qt模块全部来自包内，没有缺失QML模块或宿主初始化错误。探针只停掉自己启动的隔离进程；未开启系统剪贴板或全局热键。记录`build/p02-daily-release/package-probe-result.json`。正式包对`--application-contracts`返回2并提示需要测试构建，记录`test-entry-rejection.json`。

Context7查阅Qt Windows deployment/qt.conf，当前索引没有精确6.11.2，使用当前官方文档及本机windeployqt实际结果。直接访问官方页本轮403，客户端没有可用公开搜索工具；不宣称进行了网页搜索或升级依赖。

## 日常入口与数据

日常包安装到`%LOCALAPPDATA%/Programs/MyPaste/versions/2026-11-30-p02d-e054be6da09a`，当前指针是`%LOCALAPPDATA%/Programs/MyPaste/current.json`。桌面及仓库根`MyPaste.lnk`均固定传入`--ui=quick --show`。根旧便携包保留回退。

日常启动不带test-profile、不发布合成种子，使用原生`HKCU/Software/MPaste/MPaste`设置与原保存目录。启动前复制并逐文件哈希核对现有日常数据，同时单独备份快捷键旧值；将快捷键设为用户已批准的Win+Alt+V，原值备份在`build/p02-daily-release/daily-backup-b0187356facb43f3a0c6d789fdfa037c/shortcut-backup.json`。4个原数据文件备份于同目录`daily-data`。

Release包SHA-256为`E054BE6DA09A079894A7DEAD884838107F279552D466099E5106E8F215DDC3D1`。初始启动探针记录窗口句柄4460546并报告响应；后续进程检查发现窗口已隐藏且主窗口句柄为0。应用进程仍运行，19个Qt模块全部从版本目录加载。日常快捷键已注册为`Meta+Alt+V`，即Win+Alt+V。当前Codex桌面控制通道因浏览器来源校验停止，无法替用户实际触发按键和观察前台窗口；请在桌面按Win+Alt+V，或双击桌面MyPaste快捷方式查看面板。
