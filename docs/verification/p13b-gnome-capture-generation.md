# P13b GNOME 暂停恢复快照代次

## 结果

GNOME D-Bus 新协议通过 `RegisterV2` 协商。注册版本 2 的客户端接收 `ClipboardSnapshot(formats, window, epoch)`，原有 `Register` 与 `ClipboardChanged` 保持原签名供旧客户端使用。扩展以 64 位单调代次标记快照，暂停/恢复均推进代次并取消延迟采集；MIME 异步回调在开始读取、读取回调和发送信号前均检查客户端、暂停状态及代次。

Qt 桥接在注册时发送当前暂停状态和代次，仅转发当前代次快照。`ClipboardMonitor` 同时核对暂停状态、桥接代次和内部采集 token，防止过期回调进入历史。新协议客户端在明确收到初始运行状态前不会启动剪贴板读取，避免已暂停的重连在状态同步前采样。旧协议在首次暂停后停止转发后续旧格式快照，因为旧信号不含代次且无法分辨暂停期回调。

## 验证

`CapturePauseContract.h` 增加定向检查，覆盖旧代次拒收、当前代次接收、暂停时拒收、恢复后暂停期代次仍拒收，以及新代次 GNOME 合成快照可进入 Monitor。契约不启用系统剪贴板许可。

Quick Debug/Tests 构建通过。`application_contracts` 定向 CTest 1/1 通过，其中包含 P13 代次接收边界契约。首次从独立 PowerShell 启动 CTest 时因未继承构建脚本的 MinGW/Qt PATH 而以 `0xc0000135` 退出，按项目工具链清单设置本进程 PATH 后通过。`node --check extensions/mpaste@mpaste.local/extension.js` 与 `git diff --check` 通过。未启动桌面程序，未访问系统剪贴板。

本机是 Windows，因此 P13b 的 `Q_OS_LINUX` 分支未由此次构建编译，且未运行 GJS/GNOME Shell 51 会话级 D-Bus 联验。静态检查和 Windows 定向契约不能替代该平台验收。
