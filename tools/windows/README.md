# tools/windows/

Windows 平台构建、打包、安装与性能/隔离验证脚本。

## 常用脚本
- `bootstrap.ps1`：校验或准备本地 Qt / MinGW / CMake 工具链。
- `build.ps1`：配置并构建 MPaste（支持 `-Configuration Debug|Release`、`-WithTests`、`-WithQuick`、`-Parallel`）。
- `package.ps1` / `install.ps1` / `verify-install.ps1`：生成便携包、本机安装与安装包校验。
- `manual.ps1` / `verify.ps1`：创建隔离测试 profile 进行手动或自动化回归验证（不触碰日常配置与真实剪贴板）。
- `collect-qt-sources.ps1` / `qt-source-delivery.ps1` / `source-snapshot.ps1`：收集 Qt 对应源码与开源合规材料。
