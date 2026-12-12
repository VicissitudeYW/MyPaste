# P04at：Quick 默认停用 Acrylic

Windows Quick 常规启动现在只保留圆角 QML 表面与宿主原生圆角区域，不创建独立 Acrylic 背景 HWND。Accent Acrylic 内容窗效果也在创建及原生表面重建时关闭；旧独立材质窗只保留给测试构建中的显式隔离诊断使用。

`quickAcrylicBackdropCopiesRoundedNativeRegion` 在真实 Windows QPA 与私有 Win32 桌面分别覆盖默认和 `MPASTE_TEST_ENABLE_QUICK_ACRYLIC=1` 诊断路径。两种模式均检查默认窗口生命周期、区域与显隐，诊断模式另检查背景 HWND 的样式、区域、矩形和层级；浅色、深色及窄窗布局由同一隔离 runner 覆盖。

验证：`pwsh -NoProfile -File tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build/p04ak/repair-build` 成功。`build/p04ak/run-targeted-windows.py` 的默认运行与 Acrylic opt-in 运行各为 4 passed / 0 failed / 0 skipped；两次均包含私有桌面原生契约及浅深/窄窗布局契约。源码分析器报告一个既有 `MPasteWidget.cpp` automoc 警告，以及测试文件中的既有弃用和窄化转换警告。

本切片没有构建或安装 Release，也没有更新桌面快捷方式或触碰日常运行实例。Windows QML 表面保留暖色 alpha；实际模糊效果后续另评估非 DWM 方案。
