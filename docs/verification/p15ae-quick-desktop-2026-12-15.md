# P15ae Quick 桌面交付

2026-12-15，Windows 当前用户安装 Release/Quick 0.8.9。桌面 `MyPaste.lnk` 指向 P15ae，紧邻回滚版为 [P15ad](p15ad-quick-desktop-2026-12-15.md)。

## 使用变化

- 在主面板按 `Ctrl+Shift+,`，选择“历史保留期限”旁的“设置…”。它和托盘入口打开同一个窗口。重复打开保留未保存的输入，确认框打开时优先回到确认框。
- 独立窗口沿用原有保留策略，采用与主面板一致的字体、配色、圆角和关闭按钮。开启动效时淡入，关闭动效时直接显示。短屏可以滚动，按 Tab 会把焦点控件带入视口。
- 缩短保留期仍需二次确认，默认选中取消。保存后等下一条新历史采集时再应用，固定项受保护。打开设置不会清除历史。
- 窄窗下历史图片补识别按钮可分行显示。启动和停止识别后，按钮保持可见。自动识别仍默认关闭。

## 安装与回滚

| 项目 | 实测结果 |
| --- | --- |
| 快捷方式 | `C:\Users\ADMIN\Desktop\MyPaste.lnk` |
| 启动参数 | `--ui=quick --show` |
| 工作目录 | `C:\Users\ADMIN\AppData\Local\Programs\MyPaste\versions\20261215-093111-d21e8c8b8dde-04040611642a49bbb99e1b302e7702fb` |
| 启动目标与图标 | 工作目录中的 `MPaste.exe`，图标索引 0 |
| 当前状态 | `1f2fbcb2a94541febf3ceb7c43dd671b` |
| 当前 EXE SHA-256 | `D21E8C8B8DDE2AF205F26A8F52BEBF5717E46DEA837307330624EA3F778C9A02` |
| 回滚状态 | `df86736ce3ed4e5fb44d899b2667aa40` |
| 回滚 EXE SHA-256 | `7AA337CC5D71FDC503C3F89318C438E5765A99848FCCF6BA02258A77781410AC` |

安装前检查了 P15ad 的 307 个文件和桌面入口。安装与清理后，重新核对了 `current.json`、快捷方式、安装管理器保存的两组状态、版本标记和各 307 个文件。文件的相对路径、大小及 SHA-256 均与对应版本打包目录和安装记录一致。保留 P15ac 等历史安装材料。需要恢复上一版时可在仓库根目录执行 `pwsh -NoProfile -File tools/windows/install.ps1 -Action Rollback`。本轮未执行回滚。

本版沿用原创暖橙夹板图标。`resources/mpaste.ico` 中 16、20、24、32、40、48、64、128、256 像素的九个 32 位图像载荷均与候选包和安装版 EXE 内的资源匹配。

## 构建与测试

独立打包目录为 `build/p15ae-release-20261215-retention/`。打包基线为 `54a6aa1dbc775dd914753b21cf989dcf00049f06`，包含工作区未提交改动。构建类型为 Release，启用 Quick，关闭测试。`package-result.json` 和 `release-delivery.json` 均报告完成且通过。

测试使用独立配置和合成数据。下表相对路径位于 `build/contracts-20261215/retention-window/`，数字依次表示通过、失败和跳过。

| 验证项 | 结果 | 证据目录 |
| --- | --- | --- |
| 设置页 Tab、空格、鼠标及识别启停 | 11 / 0 / 0 | `entry-keyboard/` |
| 常规与 1200×480 短屏宿主 | 各 5 / 0 / 0 | `viewport-keyboard-final/`、`short-keyboard-final/` |
| 软件离屏完整应用契约 | 291 / 0 / 7，未发现 QML 错误 | `full-keyboard-final/` |
| 中英文及混合图像识别 | 5 / 0 / 0 | `ocr-keyboard/` |
| 倾斜文字识别、重开后读取缓存 | 两阶段各 3 / 0 / 0 | `tilted-ocr/` |
| Windows 私有桌面 D3D11 原生回归 | 34 / 0 / 0 | `../native-focus-57c574aab6aa4816bcfc6168439c7bcf/` |
| 应用层边界与基础 CTest | 边界通过，CTest 4 / 4 | `run.ps1 -Checks` |
| 候选包与安装版独立启动 | 两组均在同一窗口显示、收起、重显，主进程和两个调用进程均正常退出 | `release-candidate-b6c387ea7f44/`、`release-installed-4b9e831e0ade/` |

开发版 EXE 的 SHA-256 为 `F69C4E015DFA9911DEB4C4679F4A0AEB26283399E79AFD55E75A137F53C9537E`。私有桌面原生回归使用 `QSG_NO_VSYNC=1`。原生回归出现一次 `QFont::setPointSize` 的无效字号警告。两组 Release 启动使用独立 `--test-profile`，清除 Qt、QML 及渲染覆盖后，日志仅有启动信息。完整离屏测试跳过的四项 OCR 已专项通过，其余为一个 Acrylic 原生区域检查和两个独立性能测试。

`geometry-check/` 复现 184 DIP 宽的选项列被长按钮撑至最小 215 DIP。`viewport-before/` 复现中英文表单超出视口 3 至 6 DIP。修复后，常规窗口可直接看到保存按钮，84 DIP 高的受限视口可用 Tab 滚动到保存操作。早期失败记录和原生合成截图均保留。

## 清理和验收范围

交付索引所列六项的大小和 SHA-256 均一致。便携 ZIP 的 307 个文件与运行包逐项一致。源码 ZIP 中的 748 个项目文件与清理前快照的逐文件摘要及源码清单相符，另含清单本身。清理后保留 315 个交付文件。详见[项目文件夹整理记录](project-folder-cleanup-2026-12-14.md)。

- 便携 ZIP SHA-256 为 `CF931CF1A86148F5385B18B25D71BC3A3CEC9EF745078DFA28E12C23F189AEDA`。
- 交付索引 SHA-256 为 `B182742B9A7FC7F72F9701D89CBC26B8153B8B535D2FF0CFA3DEA80F78E8D893`。

安装前和收尾时均未发现运行中的 MyPaste。没有启动、关闭或重启日常实例，也没有读写真实剪贴板、历史或应用设置。物理快捷键、托盘、外部点击、动画手感、字体、小图标及跨应用实际接收仍需日常桌面验收。Acrylic 保持关闭。许可材料的状态仍为 `partial`，当前结论仅适用于本机交付。

## 交付后的开发版诊断

以下修复发生在 P15ae 安装和清理之后，尚未进入桌面安装版，不替换上表的交付结果。

私有桌面原生定向复现了一条 `QFont::setPointSize: Point size <= 0 (-1)`。本机调试栈将其定位到 `QScrollArea::setWidget()` 首次测量内部下拉框，Windows 样式此时读取像素字体的 `pointSize()`。只将现有 `refreshAppearance()` 调用提前到挂入滚动内容之前，未改变字体尺寸、主题、清理策略或焦点路径。

开发版 EXE SHA-256 为 `B79FB55F41F75A3FD617A1B7BA499E21D2CA782418F506C7C84125E5F20FD94A`。以下路径均相对 `build/contracts-20261215/`，数字为通过、失败和跳过。

| 验证项 | 结果 | 证据目录 |
| --- | --- | --- |
| 修复前独立原生复现 | 3 / 0 / 0，字号警告 1 条 | `native-focus-ffc148c925014633bc5f371b712e0ab0/` |
| 修复后独立原生复核 | 3 / 0 / 0，字号警告 0 条 | `native-focus-079e9b4c8e364d89b9081f3693207e5b/` |
| 原生整组回归 | 34 / 0 / 0，字号警告 0 条 | `native-focus-df91f5735bdb4afb87dd7479df90273e/` |
| 软件离屏全套 | 291 / 0 / 7，字号警告和 QML 错误均为 0 | `retention-window/full-font-final/` |
| 1200×480 短屏定向 | 5 / 0 / 0，字号警告和 QML 错误均为 0 | `retention-window/short-font-final/` |

应用层边界检查和基础 CTest 4/4 均通过。修复前后的七张保留期截图 SHA-256 全部相同，覆盖浅色、深色、中文、确认、受限视口及保存状态。逐项摘要见 `build/cleanup-20261215/p15ae/font-closeout-verified.json`。

GDB 运行曾有一次 Space 打开窗口超时，其 2/1/0 记录和调用栈保留在 `native-focus-816bc76230d8409b93f3be1a31fbab96/`。修前与修后的非调试定向均通过。只读审查未发现稳定复现的焦点竞争，现有证据不能确定这次失败的原因，未为此加延时或改变焦点逻辑。一次性调试命令已撤去，原生测试启动器已按原摘要恢复。

收尾重新核对了桌面快捷方式以及当前 P15ae、P15ad 回滚 EXE 的 SHA-256，均与安装记录一致。此次没有重新打包或运行日常实例。
