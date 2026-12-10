# P03r｜主面板卡头的真实应用图标

在 [Paste 当前首页的桌面面板原图](https://pasteapp.io/img/card-1-media.f14d79fb.avif) 中，Safari 图标的浅色区域与卡头等高，右上角沿卡片轮廓收口。旧原型直接把蓝绿色 Edge 图标放在蓝色卡头上，右侧轮廓不清楚。官网图是设备宣传图，实际图标属于 macOS；对照的是占位、轮廓和对比度，Windows 保留来源应用自己的图案。

普通浅色、非短卡的就绪图标使用与正文同色的底衬，随卡头贴右，图案四边各留 6 DIP。色值卡保持完整色样，其他模式和未就绪图标沿用原显示方式。没有修改布局尺寸、选中描边、面板透明度或媒体裁切。

Windows 采集入口原来会对 `WM_GETICON` 借出的图标调用 `DestroyIcon`。现在依次尝试窗口、窗口类、来源 EXE：前两者只复制像素，只有 EXE 提取出的图标需要释放。没有来源窗口时不再把通用 SVG 当成真实应用图标保存。旧历史不重写，也不凭名称猜测缺失的图标。

## 参考与验证方法

- 当前官网原图为 2400 × 916 AVIF；旧的 Next.js PNG 直链已经失效。两版是同一构图；本轮使用当前 AVIF（SHA-256 `7fe4909e310800341028239a1de15f8c9063aab2f7fa87193c2cd5cf5c5b08a8`）。参考中 Safari 卡片和两张实际宿主截图的 Edge 卡片均宽 247 px，三个卡头按同一比例展示。
- 截图复用 `cardsUseTypeSpecificLayoutsAndLiteralTitles`、合成内容和固定时间。Windows 夹具把本机记事本、Edge、资源管理器的真实图标依次赋给只接收消息的窗口，连续两次调用生产取图入口，比较两份像素与从原句柄直接得到的 Qt 图像，再送入真实 Quick 卡头。MyPaste 样本仍使用产品 SVG。未启动这些来源应用，也未读取日常剪贴板。
- [本轮官方 / 改前 / 改后对照图](../../build/p03r/source-icons-comparison.png) 及 [四模式像素差](../../build/p03r/pixel-diff.json) 位于本机构建目录；可用同目录 `compare.py` 从原始截图重新生成。

**结果：** Windows Debug/Quick 增量构建退出 0，最终二进制 SHA-256 `f0a395e7e3e969832616d68d7fcdc244b891f68743a5799bd2a8b3644d5acb91`。定向用例连同初始化及清理为 **3 passed / 0 failed / 0 skipped**。QtTest 无 QWARN，stderr 另有 Qt 字体目录提示。进程自然退出；[原始结果](../../build/p03q/p03r-after/run-11217412204a420a9d01c0dc6a48b6ad/contracts-result.json)。

同尺寸改前/改后截图的普通浅色共有 14,475 个变化像素，全部位于五个来源图标槽内。色值卡和其余区域无变化；各卡右上弧线外（避开 1.5 px 抗锯齿边缘）无变化。普通深色、Compact 浅色和 Compact 深色的三对截图像素均相同。结论限该固定样例，不代表所有第三方窗口、旧记录、真实桌面材质或物理 DPI 均已验收。

两项只读审查分别核对图标所有权和卡头门控，独立复核未发现阻断问题。像素比对以 Qt 从原 HICON 读出的图像为基准，不能视为使用另一解码器验证；窗口类和 EXE 回退仅做了源码检查。

接口参考：[Qt 6 QImage::fromHICON](https://doc.qt.io/qt-6/qimage.html#fromHICON)、[Microsoft WM_GETICON](https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-geticon)。本轮 Context7 未能在执行端调用，改用官网资料核对。

```powershell
pwsh -NoProfile -File tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/p03q -Parallel 2
pwsh -NoProfile -File build/p03q/run-contracts.ps1 -Label p03r-after -Filter cardsUseTypeSpecificLayoutsAndLiteralTitles
```

## 后续优先级

1. **P03s：图片卡的一体化。** 官方照片从卡头接到下缘，并在图上显示尺寸；当前宽幅照片在预览区居中，上下可见卡底。下一片先比较缩略构图，保留原图完整查看。
2. **P03n：原生 Acrylic。** 离屏截图可以核对 QML 色层，无法判断桌面壁纸透色、实际模糊或硬件投影。真机复测仍按现有约定暂停。
