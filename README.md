<div align="center">
  <img src="./resources/mpaste.png" width="112" alt="MyPaste">
  <h1>MyPaste</h1>
  <p>面向 Windows（兼顾 Linux）的现代化剪贴板管理工具，基于 Qt 6 + Qt Quick 构建，灵感源自 macOS Paste。</p>
  <p>
    <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPLv3-blue.svg" alt="License: GPLv3"></a>
    <img src="https://img.shields.io/badge/Qt-6.11-41CD52.svg" alt="Qt 6">
    <img src="https://img.shields.io/badge/Platform-Windows%20%7C%20Linux-lightgrey.svg" alt="Platform">
  </p>
  <p><strong>简体中文</strong> | <a href="README.en.md">English</a></p>
</div>

---

> 本项目基于 [SeptemberHX/MPaste](https://github.com/SeptemberHX/MPaste)（GPL-3.0）独立演进，聚焦 Windows 桌面体验、全新 Qt Quick 面板宿主（`--ui=quick`）、自定义看板、Paste Stack 与本地 OCR 能力。MyPaste 与 macOS Paste 无隶属关系。

## 核心特性

- **Qt Quick 横向卡片面板（`--ui=quick`）**：支持明暗主题与五种卡片样式（**Still** / **Aurora** / **Glow** / **Borealis** / **Poster**），提取 Windows EXE 原生高清来源图标，支持鼠标滚轮/触控板平滑横向滚动与“减少动态效果”；同时保留经典 Qt Widgets 宿主（`--ui=widgets`）。
- **自定义看板与归档（Pinboards）**：除剪贴板历史与收藏外，支持创建、配色、重命名、归档与恢复多个自定义看板，支持卡片拖拽分类与置顶。
- **Paste Stack（顺序粘贴栈）**：支持批量收集剪贴板条目、顺序/逆序粘贴、单步消费撤销、光标旁悬浮小窗（Floating Paste Stack）以及纯文本/原格式切换。
- **大窗预览与内联编辑**：按 `Space` 展开内容预览（支持图片缩放、链接 OpenGraph 预览、正文阅读），内置纯文本/富文本/颜色编辑气泡，支持将图片条目直接“作为 PNG 文件粘贴/复制”。
- **本地 OCR 与多维检索**：支持本地离线 OCR 文字识别与高亮，支持关键词、内容类型、来源应用与时间范围组合筛选。
- **隐私保护与本地持久化**：自动跳过密码管理器敏感内容、支持应用黑名单与 Windows 防截屏（`SetWindowDisplayAffinity`）；历史以 `.mpaste`（v7，向下兼容 v4–v6）本地存储，可自定义保留周期。

## 下载与运行

从 [GitHub Releases](https://github.com/VicissitudeYW/MyPaste/releases) 获取最新构建：

- **Windows**：下载 `MPaste-<version>-win64.zip`，解压后运行：
  - `MPaste.exe --ui=quick --show`（启动 Qt Quick 面板）
  - `MPaste.exe --show`（启动 Qt Widgets 面板）
- **Ubuntu 26.10**：下载 `mpaste_<version>_amd64.deb` 并执行 `sudo apt install ./mpaste_<version>_amd64.deb`。在 GNOME Wayland 下执行 `gnome-extensions enable mpaste@mpaste.local` 并重新登录即可启用伴随扩展。

### 配置与数据路径

- **Windows 配置**：`HKEY_CURRENT_USER\Software\MPaste\MPaste`
- **Linux 配置**：`~/.config/MPaste/MPaste.conf`
- **历史数据目录**：默认 `~/.MPaste`（可在设置中修改）

## 常用快捷键

### 主面板

| 快捷键 | 功能 |
|---|---|
| `Alt + Q` | 全局唤起 / 隐藏面板（默认） |
| `Alt + [1-9, 0]` | 快速选中并粘贴对应槽位 |
| `Alt + Shift + [1-9, 0]` | 快速以纯文本粘贴 |
| `Ctrl + Enter` | 将当前选中项以纯文本粘贴 |
| `Space` | 打开 / 关闭大窗预览 |
| `Left` / `Right` / `Home` / `End` | 移动选中卡片 |
| `Tab` | 切换看板 |
| 任意可打印字符 | 直接开始搜索 |

### 光标旁悬浮粘贴栈（Floating Paste Stack）

| 快捷键 | 功能 |
|---|---|
| `1`–`9` | 粘贴对应条目 |
| `Shift + [1-9]` / `Shift + Enter` | 以纯文本粘贴 |
| `Up` / `Down`、`Enter` | 选择并粘贴 |
| `Tab` | 打开完整面板 |
| `Esc` | 关闭 |

## 目录结构

| 目录 | 职责 |
|---|---|
| [app/](app/README.md) | 共享应用层（会话、粘贴控制、Paste Stack 与 UI 抽象契约） |
| [data/](data/README.md) | 数据模型、`.mpaste` 格式读写与内容解码 |
| [quick/](quick/README.md) | Qt Quick 面板宿主、托盘管理与 C++/QML 桥接 |
| [qml/](qml/README.md) | Qt Quick 前端界面与弹层组件 |
| `widget/` | 经典 Qt Widgets 界面与设置/关于窗口 |
| [utils/](utils/README.md) | 系统剪贴板监听、OCR、平台封装与隔离配置 |
| [tools/windows/](tools/windows/README.md) | Windows 工具链引导、打包、安装与验证脚本 |

## 从源码构建

### Windows（MinGW + Qt 6.11）

1. 使用 PowerShell 7 准备工具链并构建便携包：

```powershell
./tools/windows/package.ps1
```

2. 或直接使用 CMake 构建：

```sh
cmake -B build -DMPASTE_QT_ROOT=C:/Qt/6.11.2/mingw_64 -DMPASTE_ENABLE_QUICK_UI=ON
cmake --build build --parallel 1
```

### Linux

```sh
git clone https://github.com/VicissitudeYW/MyPaste
cd MyPaste
cmake -B build
cmake --build build -j8
```

## 致谢与协议

- 上游项目：[SeptemberHX/MPaste](https://github.com/SeptemberHX/MPaste)
- [KDSingleApplication](https://github.com/KDAB/KDSingleApplication)
- 音效来源：[Zapsplat](https://www.zapsplat.com/) · 图标来源：[Flaticon (Pixel Perfect)](https://www.flaticon.com/authors/pixel-perfect)

本项目遵循 [GPL-3.0](LICENSE) 开源协议，第三方许可与源码归档说明见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)。
