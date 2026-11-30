# P02c/d 前端统一完成

用户于2026-11-30要求先连续完成主面板前端，最后统一提供删除命令。延续已批准P02a/b视觉方向，以本地官方`build/paste-ui-planning/paste-compact.png`为参考，不扩展P05–P18业务。

## P02c：多类型卡片

1. 新增`qml/ClipboardCard.qml`，Main保留横向稳定ID列表与现有命令。
2. 紧凑顶层显示类型、时间、来源图标，不添加厚色块卡头。
3. 文字/富文本使用PlainText安全预览、标题和正文层级。
4. 图片使用已有缓存缩略图，加载/不可用状态不伪造图片。
5. 链接组合已有预览/标题/安全域名，不访问外网抓新内容。
6. 文件显示图形、名称和数量；只从已有元数据取安全显示值。
7. 颜色使用原色铺底、可读前景及可复制内容的现有动作。
8. 统一选中/悬停/焦点视觉，保留短高度纵向可达。
9. 模型只增加有界字符串和数字，不暴露MIME/原始条目/本地URL。
10. 先观察类型/字面标记/短卡/稳定ID测试RED，再实现。
11. 双配置构建、默认verify及深浅色合成截图对照。
12. 正式报告与本地提交后直接进入P02d。

## P02d：状态、动效和整屏

在P02c提交后细化12行方案，完成空态/搜索无结果/载入/失败、深浅色、克制动效、窄小工作区和逻辑DPI矩阵。只做隔离图像/行为验证，真实Windows材质、IME、物理多屏/DPI及前台读回仍单列待手工验收。

## 执行与验证

- 当前分支`codex/p01-windows-isolation`，基线`a081b5f`；现有分支隔离足够，不新建工作树。
- 本客户端不使用server注入的计划/Office工具，以根TODO CSV和本片ledger一一同步，恰好一项IN_PROGRESS。
- Quick构建：`./tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory 'build/p02cd-ui-build'`。
- Quick验证：`./tools/windows/verify.ps1 -BuildDirectory 'build/p02cd-ui-build'`。
- Widgets：`./tools/windows/build.ps1 -WithTests -BuildDirectory 'build/p02b-widgets-build'`，然后同目录verify。
- 检查：`git diff --check`与`git diff --cached --check`；每片仅暂存该片文件，本地提交，不推送/发版。
- 测试不加SystemClipboard、不启动真实交互实例、不自动退出应用、不改根运行包/真实历史。
- 最终仅一次fresh-context审查本组P02c/d差异；不重审P02b。
- 清理延后到最终统一入口，保留所有构建、正式报告、官方参考、待验profile。

## P02d 具体实施（P02c已提交a5377af）

1. Main按已有历史/收藏/搜索区分空态。
2. QuickHost从现有pending/index/deferred信号转发装载状态。
3. 无结果提供清空搜索并返回键入焦点。
4. 失败提示Enter重试，新搜索/切组清除过期错误。
5. 图片缺预览区显示载入/不可用状态。
6. 正常尺寸自适应图片高度，短高度仍纵滚。
7. 色卡使用线性亮度选择前景，透明色有已知展示底。
8. 配置主题和系统色系变化通知Quick，不重建窗口。
9. 一个短促整体入场，轻量选中反馈，保留既有滚动惯性。
10. 读取Windows客户区动画偏好；hide/取消始终即时。
11. 深浅色宽/窄/短逻辑尺寸截图与逻辑缩放隔离验证。
12. 单次fresh-context审查P02c/d集中修复，双配置验证/提交及最终清理入口。

## P02e 日常应用交付（用户已要求更新并启动）

1. 先完成当前P02d的45项契约、双配置默认回归与一次独立审查。
2. 核对当前MPaste进程、日常入口和配置位置，不读取历史正文。
3. 沿用固定Qt6.11.2/MinGW13.1工具链，不升级依赖。
4. 单独生成WithQuick、无WithTests的Release产物。
5. 使用windeployqt配齐本地Qt/QML与MinGW运行依赖。
6. 日常包放入版本化运行目录，原根便携包保持可回退。
7. 将MyPaste日常快捷方式指向新包，明确传入--ui=quick。
8. 复用原生日常配置和历史，不带test-profile、不注入合成种子。
9. 沿用用户已批准Win+Alt+V；必要变更仅该快捷键并保存回退值。
10. 先验证包内依赖和无测试入口，再启动--show并核对实际进程。
11. 展示用户观察；不自动粘贴、不截图真实历史正文。
12. 最后给一次有界清理命令，保留日常包/可用构建/正式证据/profile。
