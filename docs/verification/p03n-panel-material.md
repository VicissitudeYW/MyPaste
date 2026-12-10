# P03n｜普通浅色面板的透色与外侧投影

Windows 的普通浅色 Quick 面板原先把一整块圆角黑影垫在半透明底色下面。结果不光是圆角外有影子：工具栏两侧和卡片间隙也透出黑色。现在阴影只画在轮廓外，面板仍使用原来的暖色 `#b8f2e6d5`，卡片、应用图标和 Windows Acrylic 调用均未改变。

![同一浅色面板在明暗合成背景上的表现](p03n-material-comparison.jpg)

两幅图使用[同一张实际 GPU 前景图](p03n-panel-light-gpu.png)，只有背景不同。这里保留清晰斜线以便观察透色，不模拟系统模糊。[本机交互对照](../../build/p03n/preview/index.html)可切换修正前后、原图尺寸和模拟背景模糊；[Paste 官方参考图](https://pasteapp.io/img/card-1-media.f14d79fb.avif)用于核对整体观感。

## 从真实 Quick 窗口采到了什么

在未切换至前台的独立 Windows 桌面上，前后两版均以 Qt 6.11.2、D3D11、RTX 5060 渲染同一组合成卡片，普通浅色帧都是 1720 × 360。直接读取窗口自身的 RGBA：

| 位置（像素） | 修正前 | 修正后 |
| --- | --- | --- |
| 工具栏下方 (860, 64) | 225, 213, 199, **195** | 242, 230, 214, **180** |
| 卡片之间 (298, 125) | 225, 213, 199, **195** | 242, 230, 214, **180** |
| 下方投影 (860, 354) | 0, 0, 0, **23** | 0, 0, 0, **31** |
| 窗口外角 (0, 0) | 0, 0, 0, **0** | 0, 0, 0, **0** |

末列分量是 alpha（0–255）。两处内侧更接近设计底色，且当帧更透；外角透明，下方仍有影子。数值是两个实际渲染帧的取样，不是对系统模糊半径的估算。普通深色、Compact 浅色和 Compact 深色继续走原分支：四通道的最大像素差均为 1/255，变化像素分别为 323、530、472。

## 在本机观察 Windows 模糊

从仓库根用 PowerShell 7 执行：

```powershell
pwsh -File tools/windows/preview-panel-material.ps1 -ShowNative
```

[观察脚本](../../tools/windows/preview-panel-material.ps1)会在鼠标所在屏幕的工作区显示测试背景，在其上启动隔离 Debug 面板。四条内置合成历史和浅色主题保持不变；约五秒切换到深背景，再过五秒关闭本次实例。观察宽色块是否能透过卡片间隙、细线的边缘是否在面板内变模糊：单纯降低对比度而边缘依然清晰，只能说明有透色。脚本不截图、不改壁纸，未请求系统剪贴板或全局热键；不带开关只打印用法。

私有桌面的两个校准窗口能各自画出已知色块，但其桌面设备上下文无法同时还原两个标记，因此没有取用桌面截图，也没有把窗口自身的前景当作 DWM 合成结果。**真实可见桌面的 Acrylic 模糊、混合 DPI 和焦点恢复仍未验收。**

## 验证记录

- 隔离 Debug/Quick 构建：`tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/p03q -Parallel 1`。首次链接中断留下无 MZ 头的文件，保留残缺产物后重新链接成功；最终测试程序 SHA-256 为 `e65615f9997f709fd0e9c10b4f9e0413c0e917e94be36e561f3c34d5f85b36c7`。
- 前后均仅运行 `cardsUseTypeSpecificLayoutsAndLiteralTitles`，每次含初始化及清理为 **3 passed / 0 failed / 0 skipped**。使用新测试 profile，无系统剪贴板授权。前次 Qt 日志记录了默认 GPU 管线缓存写入；后次显式关闭该缓存。未替换日常程序。
- [前次日志](../../build/p03n/run-88043c7ceae845f5bdef2bc8759bdfcd/profile/artifacts/application-contracts.txt)、[后次日志](../../build/p03n/run-569bc4e6d5d041e4baf33a2a0afcb156/profile/artifacts/application-contracts.txt)与[逐帧取样](../../build/p03n/measurements.json)保存在本机构建目录。观察脚本已检查语法和无开关返回；本轮未在用户的活动桌面执行 `-ShowNative`。
