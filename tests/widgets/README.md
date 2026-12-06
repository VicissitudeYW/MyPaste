# Widgets 源组件契约

`run_link_preview_focus.ps1` 使用真实 LinkPreviewPane/UrlTidy 源码，覆盖 P04p 四个复制动作的 Tab/Shift+Tab、Space、Return、焦点轮廓、滚动揭示和 32 DIP 外高度。

`run_link_preview_wrapping.ps1` 使用相同组件与独立 QtTest，覆盖 P04q 的连续 180 字符标题、120 字符参数名及 510 字符参数值。在浅色与深色、600 与 768 DIP 宽度下检查完整文本、逐行覆盖、文档与容器几何、主题颜色和字体、鼠标选择能力、纯文本标记、复制信号以及窗口尺寸。夹具保留 QLabel 原文，并检查内部真实可选择文档。全选由 QTextCursor 驱动，未模拟系统剪贴板或真实鼠标拖动。

在仓库根运行以下命令。

```powershell
./tests/widgets/run_link_preview_focus.ps1 -BuildDirectory build/p04p/source-component
./tests/widgets/run_link_preview_wrapping.ps1 -BuildDirectory build/p04q/source-component
```

两个 runner 均使用本地 toolchain manifest，固定 offscreen/software，隐藏启动，120 秒超时后仅回收所属进程。没有应用配置或真实剪贴板服务。`-LinkPreviewSource` 可指定冻结的原始组件复现红契约。证据包含编译日志、QtTest 输出、源码和夹具摘要、进程退出状态及合成截图。字体目录提示与 offscreen propagateSizeHints 警告按原始输出保留，原生桌面验收继续开放。