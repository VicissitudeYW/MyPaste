# P12a 旧历史格式读回与 v7 回写

日期：2026-12-04

`ApplicationContracts::legacyHistoryVersionsReadAndRewriteToVersionSeven` 为 v4、v5、v6 分别生成隔离 `.mpaste` 样本，验证旧版别名/置顶字段默认值、正文和自定义 MIME。每个旧样本重新写为当前 v7，再读回元数据、来源应用名和原始 MIME。

使用 `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8` 完成 Windows Debug Quick+Tests 构建。以 Qt offscreen 平台和独立测试 profile 执行完整应用契约，结果为 101 passed、0 failed、0 skipped，新契约已包含在内。

审查时确认兼容契约应在不启用 Quick 的默认 Widgets 测试构建中也可用，因此将其放入共享契约区。使用 `tools/windows/build.ps1 -WithTests -BuildDirectory build/p12a-widgets -ConfigureOnly` 配置 Widgets+Tests，再构建 `MPaste` 目标。筛选运行 `legacyHistoryVersionsReadAndRewriteToVersionSeven`，结果为 3 passed、0 failed、0 skipped（包含初始化与清理）。

两轮运行均未访问系统剪贴板或打开可见桌面窗口，结束后没有发现遗留的 MPaste 进程。构建输出含有现存弃用/未使用代码警告，CMake 未找到可选 Vulkan 头文件，Qt 运行时提示开发工具链未附带字体目录。这些提示没有阻断构建或契约运行。

本片只完成历史格式迁移契约。并发复制、完整懒加载与真实应用重启矩阵仍属于 P12 后续范围，故 P12 总项保持未完成。
