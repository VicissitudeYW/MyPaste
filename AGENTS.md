# MyPaste Agent Rules

## 技术栈
- MyPaste 基于 SeptemberHX/MPaste；fork：`https://github.com/VicissitudeYW/MyPaste`，保留上游 GPL-3.0 许可证与署名。
- C++17、Qt 6 Widgets/Network/Xml/LinguistTools、CMake ≥ 3.16；Windows 使用 MinGW，Linux 含 X11/DBus 与可选 Wayland/OCR 集成。
- 当前 CMake 项目名、目标名、资源与配置标识仍为 MPaste；仓库改名不代表程序与数据已迁移。

## 目录职责
- `MPaste.cpp`：应用入口、单实例、日志、热键；`CMakeLists.txt`：构建、平台依赖与打包。
- `app/`：共享会话、模型、checked 操作及发布/粘贴编排；`widget/`、`quick/`：各宿主与展示；`data/`：条目、类型识别与 LocalSaver 持久化。
- `utils/`：剪贴板采集/导出、后台服务、设置、主题、OCR 与平台适配；`ocr/`：Linux OCR 辅助程序。
- `resources/`、`resources.qrc`、`images/`、`translations/`：样式、资源和翻译；`extensions/`：GNOME Wayland 桥接。
- `tools/`：条目诊断、安装和截图工具；`tests/gnome-wayland/`：隔离桌面回归；`docs/`：架构参考；`.agent/MEMORY.md`：切片与交接。

## 常用命令
- 以下均在仓库根执行；Windows 构建前将 Qt 开发版及匹配的 MinGW、CMake 加入 PATH，`$env:QT_ROOT_DIR` 指向 Qt 的 `mingw_64` 目录。
- Windows 配置：`cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug "-DMPASTE_QT_ROOT=$env:QT_ROOT_DIR" -DMPASTE_ENABLE_WINDOWS_DEPLOY=OFF`。
- 构建：`cmake --build build --parallel`；Windows 发布打包使用 `.github/workflows/release.yml` 的 Release 配置与 `package` 目标。
- Linux 配置/构建：`cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug`，随后 `cmake --build build --parallel`（先满足 CMake 声明的系统依赖）。
- 测试（仅 Linux/GNOME Shell 51，依赖见测试 README）：`python3 tests/gnome-wayland/run.py --binary build/MPaste`。
- Windows 隔离构建：`pwsh -NoProfile -File tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/dev`；CTest 已注册 profile、receiver、paste-focus 与 application 契约。宿主契约用 `MPASTE_APPLICATION_CONTRACTS_FILTER` 选择精确方法，配合独立 `--test-profile`、offscreen/software；详见 `tests/quick/README.md`。
- 共享层直接依赖由 `cmake/CheckApplicationBoundary.cmake` 随配置/构建检查，独立检查可用 `cmake -P cmake/CheckApplicationBoundary.cmake`。
- 检查：`git diff --check` 与提交前 `git diff --cached --check`；仅规范/文档变更检查差异和引用路径，无须完整构建。
- 特定历史条目问题先按 `CLAUDE.md` 执行 `python tools/inspect_mpaste.py '<条目路径.mpaste>'`，再定位源码。
- 环境不满足时记录缺失依赖和未执行项；静态检查、构建成功与真实桌面验收分别汇报。

## 红线
- 开局先读 `.agent/MEMORY.md`；新需求/Bug 先写入 Active Tasks，按阻断性 Bug、逻辑缺陷、新功能排序，仅锁定首个未完成切片。
- 当前切片先给 10–15 行方案（文件、思路、验证命令），获得用户批准后才修改业务代码；只改当前切片，不顺手重构。
- 多步变更用根目录 `{任务名} TO DO list.csv` 跟踪且恰好一项 IN_PROGRESS；有 `update_plan` 时一一同步，工具不可用须说明；全 DONE 后删除 CSV。
- 修改后主动运行适用的上述检查、构建和测试；同一问题连续自愈 3 轮仍失败即停止，把现象与无效路径写入交接，建议新会话接管。
- 验证后标记任务 `[x]`，补 1–2 句交接，只暂存当前切片文件并 `git commit`；远程推送、发版按用户授权执行。
- 保持 `.mpaste` 格式兼容、原始 MIME 和懒加载路径一致；UI 留在主线程，磁盘 I/O 与后台任务遵循现有服务分层。
- 保留既有敏感剪贴板过滤；调试不清空真实历史/配置、不覆盖根目录已有运行文件，日志与截图避免泄露真实内容。
- 修改现有文件遵循其文件头的同步要求；目录职责变更同步所属 README，翻译修改遵循 `translations/README.md`。
- 用户说「dream」或「记忆整理」时，仅审视 `git log -n 15 --stat` 与项目记忆，提纯后独立提交；交接超过 80 行时提议抽取 `.agent/patterns.md` 并保留 MEMORY 入口。
- 完整协议按需参考 `~/.agents/agent-template/PROTOCOL.md`；本文件保留核心规则，其他开发机无该模板时仍可执行。
