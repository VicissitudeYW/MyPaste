# P02e 日常Quick应用交付

2026-11-30，用户明确要求“更新到日常应用，然后启动，我看看”。先完成P02d整合、唯一独立审查与隔离回归，再安装本地日常包；没有远程推送或发版。

## 已验证的运行包

`tools/windows/build.ps1 -WithQuick -Configuration Release -BuildDirectory 'build/p02-daily-release'`构建通过，MPASTE_BUILD_TESTS=OFF。固定Qt6.11.2/MinGW13.1工具链；windeployqt扫描项目qml配齐依赖，显式包含匹配的MinGW运行库与相对qt.conf。包位于`build/p02-daily-release/daily-package`，164个部署文件；另保留GPL许可证和上游署名，不分发本机字体。

EXE SHA-256：`E054BE6DA09A079894A7DEAD884838107F279552D466099E5106E8F215DDC3D1`。

使用清除开发Qt/QML环境、仅系统PATH的独立原生隐藏profile探针，2200ms内Quick初始化成功且进程存活；19个已加载Qt模块全部来自包内，没有缺失QML模块或宿主初始化错误。探针只停掉自己启动的隔离进程；未开启系统剪贴板或全局热键。记录`build/p02-daily-release/package-probe-result.json`。正式包对`--application-contracts`返回2并提示需要测试构建，记录`test-entry-rejection.json`。

Context7查阅Qt Windows deployment/qt.conf，当前索引没有精确6.11.2，使用当前官方文档及本机windeployqt实际结果。直接访问官方页本轮403，客户端没有可用公开搜索工具；不宣称进行了网页搜索或升级依赖。

## 日常入口与数据

日常包采用`%LOCALAPPDATA%/Programs/MyPaste/versions/2026-11-30-p02d-<binary-hash>`独立目录，当前指针`%LOCALAPPDATA%/Programs/MyPaste/current.json`；桌面及仓库根`MyPaste.lnk`均固定传入`--ui=quick --show`，避免直接启动默认Widgets宿主。根旧便携包保留回退。

日常启动不带test-profile、不发布合成种子，使用原生`HKCU/Software/MPaste/MPaste`设置与原保存目录。启动前复制并逐文件哈希核对现有日常数据，同时单独备份快捷键旧值；只将快捷键改为用户已批准的Win+Alt+V，其余配置不主动修改。安装/备份及实际启动结果写入`build/p02-daily-release/daily-deployment.json`。

本文件会在完成安装及启动后追加实际路径/PID；初始化与进程存活不等同于物理DPI、多屏、IME或向任意外部应用粘贴的完整验收。
