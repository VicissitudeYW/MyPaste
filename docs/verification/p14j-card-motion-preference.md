# P14j 卡片减少动画即时终态

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施，针对 `ClipboardCard.qml` 的选中边框宽度、选中边框颜色与悬停遮罩颜色。

## 改动与根因

原三处 `Behavior` 的 `enabled` 跟随共享动效偏好，运行中的过渡在偏好关闭后仍继续插值。Qt 6.11.2 的 `QQuickBehavior::setEnabled()` 仅更新标记并发出通知，Behavior 持有自己的动画 job。对子 `NumberAnimation` 或 `ColorAnimation` 调用 `complete()` 无法完成该 job，首轮生产修复因此维持原有 12 行失败。

三处现在使用独立根动画。状态变化时先停止旧动画，同步设置新的 `to`，再按动效偏好启动 100 ms 过渡或立即写入目标值。关闭偏好会同步停止三处动画并写入当前终态。`current`、`multiSelected`、主题与悬停继续计算独立目标属性，初始化直接呈现初始目标。外部 fixture 发现启动前仅依赖 `to` 绑定存在更新顺序问题，最终实现显式同步 `to` 后再启动。

公开 API 已通过 Context7 查询，6.11 独立索引缺失时返回当前文档。机制按固定版本的官方 [Behavior 源码](https://github.com/qt/qtdeclarative/blob/v6.11.2/src/quick/util/qquickbehavior.cpp) 与 [Animation 源码](https://github.com/qt/qtdeclarative/blob/v6.11.2/src/quick/util/qquickanimation.cpp) 核对，独立动画的 `target`、`property` 与停止语义见 Qt 的 [PropertyAnimation](https://doc.qt.io/qt-6/qml-qtquick-propertyanimation.html) 和 [Animation](https://doc.qt.io/qt-6/qml-qtquick-animation.html) 文档。网络交叉核对采用上述固定版本的官方源码与公开 API 页面。

## 独立契约与红绿证据

`tst_cardMotion.qml` 用合成纯文本角色和真实 `PanelTokens`、`ClipboardCard`，通过相对导入直接读取主树源组件。八行浅深主题选中/取消及多选/取消、四行浅深主题悬停进入/离开，在观察到中间宽度或 alpha 后关闭动效。关闭后的下一条断言即要求终态，并等待 125 ms 检查终态稳定。悬停四行随后重新开启偏好，检查反向过渡和终点。

其余数据覆盖开启动效的单选过渡、六行不同动效偏好和选择状态的构造初态，以及关闭动效后的主题同步。共20个测试数据行，含初始化与清理共22项。

| 阶段 | 结果 | PID与退出码 | 证据 |
| --- | --- | --- | --- |
| 原组件红契约 | 3 PASS / 12 FAIL / 0 SKIP | 14344，exit12 | `build/p14j/red/qt-results.txt` |
| 首轮 complete 修复 | 3 PASS / 12 FAIL / 0 SKIP | 24852，exit12 | `build/p14j/round1-complete-failed/qt-results.txt` |
| 独立可控动画外部 fixture | 22 PASS / 0 FAIL / 0 SKIP，3938ms | 63660，exit0 | `build/p14j/controlled-fixture/qt-results-controlled-final.txt` |
| 第2轮真实源组件 | 22 PASS / 0 FAIL / 0 SKIP，3932ms | 26604，exit0 | `build/p14j/production-green/qt-results.txt` |

环境为 Windows 11、Qt 6.11.2、MinGW GCC 13.1.0、offscreen 平台与 software Quick 后端，关闭 QML 磁盘缓存。运行总表见 `build/p14j/validation.json`，最终运行入口和退出状态见 `build/p14j/production-green/run.json`。本片七个所属进程32968、14344、24852、29600、46308、63660、26604均已退出。

验证时的两个源文件 SHA256 如下。

| 源文件 | SHA256 |
| --- | --- |
| `qml/ClipboardCard.qml` | `0647F9D4AC0F4F4984A56968DCE9C7009A7941B08D16F7CAB5AD62C585AA3376` |
| `tests/quick/tst_cardMotion.qml` | `3731D706B5C023BFE2CB71D7CE3C8E30B084E83B99CF08C3B8B2FCAC44D3B6DF` |

## 运行方式

从仓库根执行以下 PowerShell。工具链 manifest 沿用本机既有安装，输出目录按一次运行单独创建。脚本仅对本次启动的进程设置20秒外部超时。

```powershell
$manifest = Get-Content "$env:LOCALAPPDATA/MyPasteDev/toolchains/mypaste-toolchain.json" -Raw | ConvertFrom-Json
$env:PATH = "$($manifest.mingwBin);$($manifest.qtRoot)/bin;$env:PATH"
$env:QT_QPA_PLATFORM = 'offscreen'
$env:QT_QPA_PLATFORM_PLUGIN_PATH = Join-Path $manifest.qtRoot 'plugins/platforms'
$env:QT_QUICK_BACKEND = 'software'
$env:QML_DISABLE_DISK_CACHE = '1'
$runDirectory = Join-Path (Get-Location) ('build/p14j/manual-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $runDirectory | Out-Null
$runner = Join-Path $manifest.qtRoot 'bin/qmltestrunner.exe'
$arguments = @('-input', (Join-Path (Get-Location) 'tests/quick/tst_cardMotion.qml'),
    '-o', ((Join-Path $runDirectory 'qt-results.txt') + ',txt'))
$process = Start-Process -FilePath $runner -ArgumentList $arguments -WindowStyle Hidden -PassThru `
    -RedirectStandardOutput (Join-Path $runDirectory 'stdout.txt') `
    -RedirectStandardError (Join-Path $runDirectory 'stderr.txt')
if (!$process.WaitForExit(20000)) {
    Stop-Process -Id $process.Id
    throw "Qt Quick Test timeout for owned PID $($process.Id)"
}
$process.Refresh()
Get-Content -LiteralPath (Join-Path $runDirectory 'qt-results.txt')
if ($process.ExitCode -ne 0) {
    throw "Qt Quick Test failed with exit code $($process.ExitCode)"
}
```

## 审查与执行边界

两组独立 Verifier 与第三个干净上下文 Skeptic 的规格和质量结论均为 PASS，确认新增及未关闭缺陷均为0项。报告分别见 `build/p14j/verifier-contract.md`、`verifier-quality.md` 与 `skeptic.md`。三者均先核对原始测试输出与六份审查输入摘要，再只读审查实现、契约和文档，未重新运行应用。两个动态测试源文件与 `validation.json` 及审查快照的SHA256一致。

第二组 Verifier 首次启动遇到全局四线程上限，两组规则审查因此在独立干净上下文中串行完成，随后由第三个干净上下文执行 Skeptic。审查后只补齐结论、文档段落与L1提交指针。

初始化六行使用默认浅色主题。悬停关闭后重新开启具有专项动态覆盖，边框对应连续序列、过渡中改变目标或主题、同时运行的三处动画、高对比、深色构造、初始指针在卡片内及运行中销毁等组合沿用源码核查，组合动态覆盖边界由Skeptic逐项记录。

本次动态证据覆盖文件系统中的真实源组件和合成鼠标输入。独立测试通过 `qmltestrunner.exe` 运行，应用内 C++ `ApplicationContracts` 继续使用既有入口。完整应用构建、资源包集成、真实系统偏好切换、可见桌面和实际 GPU 后端属于后续集成验收范围。运行未访问系统剪贴板。stderr 保留 Qt 安装目录缺少 fonts 的提示，本契约验证属性与事件，字形渲染另按视觉验收处理。
