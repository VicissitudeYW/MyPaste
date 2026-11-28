# Active Tasks

- [x] 接入 agent-coding 范式：建立项目规则、架构交接与验证边界（2026-11-28；仅规范文件，不改业务代码）。

---

# 经验与交接（Agent 自主维护）

## 项目定位与接入基线

- MyPaste 是 `https://github.com/VicissitudeYW/MyPaste`，基于 `https://github.com/SeptemberHX/MPaste` 继续开发；本次接入不包含程序品牌、标识、数据路径或功能改造。
- 工作根目录：`D:\Projects\Cpp\MyPaste`；2026-11-28 从 fork 的 `master` 拉取，基线 `2c85b1ad2d2c4403705fbfbe7abfe0c0724c4c0a`；`origin` 为 fork，`upstream` 为 MPaste。远程更新以实际 Git 状态为准。
- 原目录是解压运行包，无源码或 Git 元数据；本次补入源码与历史，20 个原有运行文件保留，路径仅在本机 `.git/info/exclude` 排除。源码翻译与运行翻译共用 `translations/`，不要整体删除该目录或把运行包加入提交。

## 核心架构约定

1. 启动与编排：`MPaste.cpp` 初始化 Qt、单实例、日志和热键；`widget/MPasteWidget.cpp` 管面板，`widget/ClipboardAppController.h` 编排采集、粘贴、OCR 和板块服务，避免把后台服务塞回窗口。
2. 数据与导出：`data/ClipboardItem.*` 保留原始 MIME；`data/LocalSaver.cpp` 当前写 `.mpaste v7`、兼容读 v4–v6，别名/置顶/来源应用与轻加载元数据必须一致；粘贴经 `utils/ClipboardExportService.cpp`，缩略图不能替代原始内容。
3. 线程与持久化：`utils/ClipboardBoardService.h` 声明线程边界；索引/调度在 `ClipboardBoardService.cpp`，写盘在 `ClipboardBoardServiceIO.cpp`，后台工作在 `ClipboardBoardServiceAsync.cpp`；GUI 更新留在主线程。
4. 隐私与路径：`utils/ClipboardMonitor.cpp` 有敏感格式与忽略应用过滤；`utils/MPasteSettings.cpp` 默认保存到用户目录 `.MPaste`，`MPaste.cpp` 日志默认同目录，可用 `MPASTE_LOG_DIR` 改日志位置；改名不能隐式迁移或重置历史/设置。
5. 平台与构建：`CMakeLists.txt` 是 C++17/Qt 6 构建入口，目标仍叫 MPaste；Windows 平台粘贴与 Linux X11/DBus/Wayland 分支分别核对；发布入口为 `.github/workflows/release.yml`，架构文档 `docs/clipboard-item-architecture.md` 只作参考，行为以源码为准。

## 验证边界

- 构建、检查和诊断命令见根目录 `AGENTS.md`；`CLAUDE.md` 的特定条目先诊断规则继续保留，已有文件没有覆盖或改写。
- 2026-11-28 接入检查时，本机 PATH 未检测到 CMake、Qt 开发工具或 C++ 编译器，常见 Qt 安装目录也未发现；仅有应用运行库不等于具备开发工具链。本次不安装依赖，不启动运行包。
- 唯一已发现的桌面回归入口是 `tests/gnome-wayland/run.py`，要求 Linux/GNOME Shell 51、Qt 开发包与私有 D-Bus/无头合成器；当前 CMake 未注册 CTest，Windows 无现成自动化入口。本次规范变更仅做文档、Git 与原文件保留检查，未验证构建或实际剪贴板行为。

## 切片交接

- 2026-11-28：新增 `AGENTS.md` 与本文件，完成 36 行规则、21 处文件引用和流程检查、Git 差异检查及 20 个原运行文件 SHA-256 核对；作为独立本地提交收尾，未推送远程。
- 接入时发现工作目录原先只有运行包，已补齐 fork 源码及 Git 历史；Qt DLL 不能替代开发工具链，后续业务切片开始前先核对构建环境。目前没有待开发切片，等待用户提出具体需求。
