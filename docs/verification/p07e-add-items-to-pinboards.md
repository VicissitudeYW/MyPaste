# P07e Quick 卡片加入自定义看板

**状态：离屏契约验证通过。** Quick ON 构建成功，聚焦离屏契约为 3 passed、0 failed，`git diff --check` 通过。

Quick 卡片右键菜单将当前条目复制到活动自定义看板的 UUID 类别目录。目标使用现有 `.mpaste` 与异步保存路径，按内容指纹去重；需要时恢复条目的原始 MIME。复制到自定义看板的内容跳过 Clipboard 历史过期清理。

定向契约 `quickPanelAddsCardToActiveCustomBoard` 使用隔离 profile 与合成记录，覆盖目标菜单、来源和目标行、MIME/别名/置顶元数据、已存在内容去重、非法/归档/自指向目标拒绝及过期内容保留，并检查目标目录中的持久化文件。

构建使用 `tools/windows/build.ps1 -WithQuick -WithTests -BuildDirectory build/p02-qml-build -Parallel 4`。离屏契约运行结果位于 `build/p02-qml-build/p07e-contract-98e1a42bcc8242049db1bf91f0c980ed/profile/artifacts/application-contracts.txt`。

测试不打开可见桌面窗口，不访问系统剪贴板或日常历史。离屏结果不涵盖实体右键、日常窗口视觉或 EmEditor 焦点行为。
