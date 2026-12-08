# 架构回归

`application_boundary.cmake` 以构建目录内的合成 include 探针检查共享层边界。覆盖合法 app/utils 依赖、注释、宿主目录、相对/规范化/大小写别名与 QtWidgets 引入，并要求拒绝消息携带修复建议。测试不改真实源码、不启动应用。

启用 `MPASTE_BUILD_TESTS` 后通过 `ctest --test-dir <build> -R application_boundary --output-on-failure` 执行。
