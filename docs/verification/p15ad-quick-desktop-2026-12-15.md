# P15ad Quick 桌面交付

2026-12-15，Windows 当前用户安装 Release/Quick 0.8.9，桌面 `MyPaste.lnk` 已指向 P15ad。P15ac 保留为当前回滚版。此次包括面板提示、短文预览与搜索结果 `Ctrl+G` 回跳；此前完成的动画偏好、面板动效、九档暖橙夹板图标及纯剪贴板范围也一并包含。

## 使用变化

- 看板、来源、队列入口、卡片拖柄和富文本按钮使用共用悬浮提示。出现 120 毫秒、消失 90 毫秒，支持中途反转；关闭交互动效时立即收敛。窄窗下提示换行，最大宽度 320 DIP。
- 短文本和富文本的展开预览按换行后的正文高度收缩。长文受工作区限制并可滚动；图片与链接保留原布局策略。Esc 关闭预览并恢复卡片焦点。
- 搜索框或单条卡片获得焦点且存在筛选词时按 `Ctrl+G`，清除筛选并回到结果所属看板。右键菜单给出相同快捷键。多选、编辑输入、输入法组合状态不会触发回跳；不注册全局快捷键。

## 桌面与回滚

| 项目 | 当前值 |
| --- | --- |
| 快捷方式 | `C:\Users\ADMIN\Desktop\MyPaste.lnk` |
| 参数 | `--ui=quick --show` |
| 工作目录 | `C:\Users\ADMIN\AppData\Local\Programs\MyPaste\versions\20261215-065823-7aa337cc5d71-1eb1432897514550b7cb8f701260d2b9` |
| 当前 EXE SHA-256 | `7AA337CC5D71FDC503C3F89318C438E5765A99848FCCF6BA02258A77781410AC` |
| 当前安装状态 | `df86736ce3ed4e5fb44d899b2667aa40` |
| 回滚状态 | `9b493d8d08e3445180989ddcfc10452b`，P15ac EXE SHA-256 `46B16510CB8A227E5B0D621B19CCD33DAFB721D52FBA136035C7F952EF3A97D0` |

`current.json`、安装状态中的摘要快照及 `.lnk` 均已读回核对。当前版本和紧邻回滚版各 307 个安装文件均逐项符合安装管理器记录中的路径、长度和 SHA-256。当前桌面入口参数、工作目录、目标 EXE 及图标索引 0 与安装清单一致。回滚命令仍为 `pwsh -NoProfile -File tools/windows/install.ps1 -Action Rollback`；没有执行回滚。

`resources/mpaste.ico` 含 16、20、24、32、40、48、64、128、256 像素九帧，全部 32 bpp。每帧载荷均在候选包 EXE 和当前安装 EXE 中找到匹配项。图标内容沿用既有暖橙夹板设计，本切片没有另行重绘。

## 构建与验证

独立打包目录为 `build/p15ad-release-20261215-hints/`，基线 `54a6aa1dbc775dd914753b21cf989dcf00049f06`，工作区非干净。Release、Quick 开启、测试关闭，`package-result.json` 和 `release-delivery.json` 均为 `completed` / `passed=true`。交付索引六项逐文件 SHA-256/大小一致；便携 ZIP 内 307 项与 `package/MPaste/` 307 项内容逐一一致。

| 范围 | 结果 | 证据 |
| --- | --- | --- |
| 提示和预览离屏组件 | 228/0/0 | `build/contracts-20261215/hints-20261215/components-p15ad/` |
| `Ctrl+G` 定向宿主 / 组件 | 28/0/0 / 117/0/0 | `locate-host-1/`、`locate-components/` |
| 最终软件离屏全量 | 291/0/7，QML 错误 0 条 | `full-locate-p15ad/` |
| Windows 私有桌面原生回归 | 32/0/0 | `build/contracts-20261215/native-focus-549df91886344bedbc62b191868f18b8/` |
| 专项 OCR、倾斜缓存恢复 | 5/0/0；准备及恢复各 3/0/0 | `ocr-p15ad/`、`tilted-ocr-reopen/` |
| 应用边界和基础 CTest | 通过；4/4 | `cmake/CheckApplicationBoundary.cmake`、Windows 测试构建 |
| 已安装 Release 启动 | 同一 HWND 显示、收起、重显，三个进程退出码 0；日志无组件未就绪、QML TypeError、Binding loop 或 ReferenceError | `build/contracts-20261215/hints-20261215/release-startup-17b0019672834f25b00b5042b18f301a/` |

全量七项跳过为四条独立 OCR 场景、Acrylic 和两个性能矩阵；OCR 场景随后单独运行。最初两次启动探针因选择了隐藏辅助窗口而误报未见主面板，修正为筛选可见主面板并锁定同一 HWND 后，候选包与已安装路径均通过。对应原始启动日志和探针回执保留，不作为产品失败记录。

## 验收边界

启动和显隐验证在 Windows 私有桌面完成，使用新建 `--test-profile`、合成数据，并清除了测试机的 Qt/QML/渲染路径覆盖。安装前未发现运行中的 MyPaste。没有启动、退出或重启日常实例，也没有读取真实剪贴板、用户历史或配置。

私有桌面显隐及隔离测试不能代替日常桌面的点击外部、物理快捷键、托盘、真实跨应用粘贴与拖放和动画手感目视验收。没有启动桌面快捷方式做用户桌面验收。系统字体、圆角、托盘小图标与图标缓存仍待日常确认。Acrylic 路线继续关闭。许可材料状态为 `partial`，本包只完成本机安装交付，不据此宣称完整公开发行义务已完成。

便携 ZIP SHA-256 `7B9C9CBD62DD4C66C1DB1BCCD7B55DA74169381E551F83C12FE7A6BB8BC77CA3`；交付索引 SHA-256 `F5099A57E6476CCD1B79024031CC3ACC95EB30F16D14193DEA8A06A479368A9E`。
