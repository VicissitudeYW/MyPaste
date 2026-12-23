# Project Rules

> 一屏地图：只放代码里看不出来的隐性约束（附 Why）、常用聚合命令与路由索引（不写会过时的技术栈与目录导览）；详细细则按需读 `PROTOCOL` / `.agent/REVIEW.md` / 对应 Skill（引用 §x 或技能时先读原文）。

## 常用命令
- Windows 一键聚合检查（构建 + CTest + `git diff --check`）：`pwsh -NoProfile -File scripts/check.ps1`（默认增量复用 `build/visual-contract-release-20261219`，`-BuildDirectory build/agent-verify` 可切独立目录；私有工具链位于 `%LOCALAPPDATA%/MyPasteDev/toolchains`）
- 共享层依赖边界：`cmake -P cmake/CheckApplicationBoundary.cmake`
- Quick 独立 QML 测试：`tst_*.qml` 按 `tests/quick/README.md` 用独立 profile + `offscreen/software` + `qmltestrunner.exe` 逐文件运行
- Linux 构建与 GNOME 51 回归：`cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build --parallel`；`python3 tests/gnome-wayland/run.py --binary build/MPaste`
- 打包与安装（Tier C，非日常验证）：`tools/windows/package.ps1`、`tools/windows/install.ps1`、`.github/workflows/release.yml`

## 隐性约束与红线（仅写代码里看不出来的，每条附 Why）
- **配置与构建标识保持 `MPaste`，保留 GPL-3.0 与上游署名**：fork 自 `SeptemberHX/MPaste`，历史配置/注册表/数据目录键均绑定 `MPaste`。
- **保持 `.mpaste` v4–v7 读取兼容、原始 MIME、懒加载路径与敏感剪贴板过滤**：防止老历史静默丢数据、破坏富文本/图片原格式或泄露密码管理器内容。
- **UI 留在主线程，磁盘 I/O 走现有服务层**：避免 Qt Widgets/Quick 跨线程崩溃与阻塞面板显隐动效。
- **调试严格隔离**：只用 `--test-profile`、合成数据与独立 TEMP；严禁读写/清空真实历史与配置、覆盖运行文件或启动/关闭用户日常实例（防止污染日常剪贴板与触发文件锁冲突）。
- **Release 内存与进程边界**：本机内存吃紧时 Release 构建用 `-Parallel 1` 防 `cc1plus` OOM；离屏/私有桌面验证不得冒充真实 DWM、物理 DPI 或物理桌面验收。

## 工作流
切片状态见 `.agent/MEMORY.md`，审查准则见 `.agent/REVIEW.md`，项目特例见 `CLAUDE.md`（`.mpaste` 诊断）与 `.agent/patterns.md`；执行协议、分级门禁与技能路由一律遵循全局切片循环协议（`~/.agents/agent-template/PROTOCOL.md`），不在此复述流程细节。

## 技能路由
- **降熵/重构治理**：`de-entropy` 技能。
- **切片审查 / 收敛**：`code-review-loop` 技能；准则 `.agent/REVIEW.md`。
- **并行升级**：按 `PROTOCOL` §6；其余保持单兵串行。
