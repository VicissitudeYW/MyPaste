# P01 Windows 构建与隔离 Implementation Plan

> **For agentic workers:** 使用已批准的 P01 方案执行；工具链准备可并行，业务集成与验证依次完成。步骤用勾选项跟踪，CSV 为执行进度入口。

**Goal:** 让本机能从源码构建，并在不会读取真实历史或抢占日常热键的测试 profile 中验证采集、存储、搜索、预览及导出。

**Architecture:** 由 QtCore 的 RuntimeProfile 在创建 QApplication、设置单例、日志或单实例锁前解析显式参数。日常模式保持原路径；测试模式使用独立 INI/历史/日志/IPC，默认不接触系统剪贴板、全局钩子或同步目录。合成样本通过实际 LocalSaver/BoardService 加载，不依赖真实历史。

**Tech Stack:** C++17、Qt 6.11.2/MinGW 13.1（按官方归档确认可达）、CMake、PowerShell、Qt Test。

**Spec:** `docs/superpowers/specs/2026-11-28-paste-windows-design.md` 第 7 节。

**Execution outcome (2026-11-28):** P01 环境基线完成；实际采集通过，受控目标粘贴读回曾通过但重复验证焦点不稳定，另列 P01b。分页长尾全文搜索缺陷单列 P01a，明确保留为未通过的 observation。工具链下载和合成 profile 已清理，两个专属排障构建目录因自动审批拒绝删除保留。最终证据和例外见 `docs/verification/p01-windows-isolation.md`，不将这些例外表述为产品全绿。

## Global Constraints

- 当前只做 P01；保留 C++/Widgets 基线，不开始 QML 迁移。
- 保持 `.mpaste v7` 写入和 v4–v6 读取路径、原始 MIME、隐私过滤。
- 不启动或覆盖根目录运行包，不读取或清理真实历史/配置。
- 系统剪贴板在同一 Windows 会话中共享；默认 fixture 模式不读写它，不自动退出日常实例。
- 所有删除先验证绝对路径；仅清理本片创建的下载缓存、带标记测试目录、临时追踪文件和失败构建残片。保留可复用工具链、脚本、测试、设计和验证报告。
- 此 slice 一个最终本地提交；不推送，不进入下一片。用户批准已覆盖本片执行，不再按子步骤询问。

## Task 1: 工具链和启动审计

**Files:** 新增 `tools/windows/bootstrap.ps1` / `build.ps1` / `README.md`；只读 workflow 和入口。

- [x] 使用官方归档及发布校验值，安装到 `%LOCALAPPDATA%/MyPasteDev/toolchains`，新下载缓存放独立子目录。
- [x] 将所有 PATH 修改限制在构建进程；执行批准的 Debug 配置/构建命令，不复制产物到项目根。
- [x] 保存源码版本、工具版本、官方来源和基线构建结果；明确失败不是产品验收。

## Task 2: 显式 profile 与默认模式兼容

**Files:** 新增 `utils/RuntimeProfile.{h,cpp}`、`tests/windows/profile_tests.cpp`；修改 `MPaste.cpp`、`utils/MPasteSettings.{h,cpp}`、`widget/ClipboardAppController.cpp`、`widget/MPasteWidget.cpp` 和最小必要平台入口；CMake 添加可选 `MPASTE_BUILD_TESTS`。

**Interfaces:**

```cpp
namespace RuntimeProfile {
bool configure(const QStringList &arguments, QString *error);
bool isTest();
bool systemClipboardEnabled();
QString rootDir();
QString dataDir();
QString logDir();
QString settingsFile();
QString instanceId();
}
```

- [x] 先加路径/参数/设置隔离回归，检查普通启动仍用原 QSettings 和 `com.mpaste.app`；测试 profile 拒绝相对路径、驱动器根、真实 `.MPaste`、未标记非空目录及符号链接路径。
- [x] `--test-profile <absolute-directory>` 使用该目录中的 `settings.ini`、`history/`、`logs/`；新目录写入专属标记，IPC ID 按规范化根目录散列；同根同实例、异根不同实例。
- [x] 只有显式 `--test-system-clipboard` 才允许测试实例读取/监听/写出系统剪贴板；此开关必须和 profile 一起使用。默认不 prime、不监控、不抢占全局热键或 LL hook、不启动外部同步，阻断修改设置后绕过隔离路径。
- [x] 初始化必须在日志/设置/IPC 之前；无效参数输出错误并非零退出，不能先写日常日志。
- [x] 用 Qt Test 跑实际 INI 读写/重启进程验证、marker 与拒绝路径检查；运行后检查没有写生产配置。

## Task 3: 合成样本和集成回归

**Files:** 新增 `tests/windows/FixtureSmoke.{h,cpp}` 与 `tools/windows/verify.ps1`，修改 CMake 的测试条件源文件列表与 `MPaste.cpp` 的测试入口。

- [x] `MPASTE_BUILD_TESTS=ON` 才编译 `--fixture-smoke`：必须与测试 profile 一起使用，否则在初始化日志前拒绝。
- [x] 使用真实 `ClipboardItem` / `LocalSaver` 写中文、长文本、HTML、链接、颜色、图片、本地文件与额外 MIME；只在 profile 目录生成样本。
- [x] 启动真实 Widgets 面板，等待后台索引完成，通过列表模型验证条目及搜索；Space 打开预览，保存合成内容截图；通过 `ClipboardExportService` 校验文本、HTML、图像和 URL 导出（分页长尾检索失败明确单列 P01a，未作为成功断言）。
- [x] 重新启动同一 fixture profile，校验历史数量与载荷未重复/丢失；报告 JSON 区分 fixture 导出检查与系统剪贴板/目标应用实测。
- [x] 实际剪贴板/SendInput 测试先检查无日常监听实例；不满足则保留待验收项，不自动结束用户应用。可用受控接收窗口时验证其读回结果，不能仅凭“发送按键”判成功。

## Task 4: 验证、审查、文档及清理

**Files:** 同步根 `readme.md`、`utils/README.md`、`widget/README.md` 和修改文件头；新增 `docs/verification/p01-windows-isolation.md`。

- [x] 运行 `cmake --build build --parallel`、新增 Qt Test/fixture 命令、`git diff --check`、暂存前后的差异检查；分别记录构建、隔离、实际桌面结果。
- [x] 独立复核隔离入口、默认行为、路径拒绝和 clipboard gating，修正实质问题后重跑相关检查。
- [x] 检查原运行文件及生产配置未被本片修改。标记 P01 的实际状态；未满足真实回归前不得打勾完成。
- [x] 完成本片本地提交，只暂存 P01 文件。把经过核对的结果写入项目 MEMORY，清理已批准且可执行删除的专属临时文件和已全部 DONE 的 CSV；两个排障构建目录的删除被自动审批阻拦，已记录保留。

## Review Focus

参数失败是否先写生产日志；Windows 大小写、链接目录、INI 指向外部 saveDir、同 profile 锁冲突；禁用监控时是否仍 prime 或通过 GUI 粘贴写系统剪贴板；热键设置和窗口 show 是否重新安装 hook；fixture 是否在报告成功前等待后台写盘/回读；清理是否只作用于本片生成目录。
