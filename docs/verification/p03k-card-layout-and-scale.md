# P03k 卡片与面板比例对照

2026-12-07 承接用户对卡片与 Paste 差距的反馈，先完成卡片的整体构图。参考沿用 Paste 官方普通面板及 Compact 图片，位置为 build/p03j/references/official-panel.png 和 build/paste-ui-planning/paste-compact.png。

普通卡片从约 214 DIP 增至 256 DIP 方形，Compact 从约 184×154 DIP 改至 196 DIP 方形。面板内边距由 26 调整到 18 DIP，组间距由 28 调整到 16 DIP，工具栏从 40 调整到 36 DIP。卡片使用列表可用高度，宽度仍保留 184 DIP 下限及 320 DIP 上限。

普通来源图标使用 48 DIP 卡头槽，上侧及右侧各留 6 DIP，实际图形可用 42 DIP，避免不透明方形盖出右上圆角。标题使用加粗字重，链接标题先于域名。文件预览图形按剩余高度缩放，短卡文件名和数量同一行。图片沿现有缩略图缓存完整 Fit，左右与普通顶部额外留白归零，底部保留圆角安全区。Compact 图片顶部同样保留圆角安全区。

富文本使用现有 provider 和缓存缩略图。正文下方的计数复用缓存全文 UTF-16 长度，新增角色只追加在原角色枚举末尾，保留旧角色编号。轻量和压缩条目不会因此加载原始 MIME。六种类型样本使用合成图标、景物与 HTML，截图仅表示这些样本的实际 Quick 渲染。

| 实际执行 | 结果 |
| --- | --- |
| 正常 Quick Debug r1 | exit0，328925 ms |
| 正常 Quick Debug r2 | exit0，242505 ms，包含最终 Editor QML |
| r2 十方法 | 10 PASS / 2 FAIL / 0 SKIP，42756 ms，计数缺失与 P04z 看板最后重试失败 |
| 正常 Quick Debug r3 | exit0，224476 ms，角色分离及 Host 断言进入实际二进制 |
| r3 十方法 | 11 PASS / 1 FAIL / 0 SKIP，6561 ms，元数据、图片边缘、短卡、高对比、筛选、导航与 P04z 三方法通过，类型卡旧夹具超宽 |
| 正常 Quick Debug r4 | exit0，240952 ms，只改类型夹具初始窗口宽度 |
| r4 类型方法 | 3 PASS / 0 FAIL / 0 SKIP，QtTest 783 ms，runner 2721 ms，QWARN 0，四张浅深与 Compact 类型图生成 |

r2 的计数缺失由独立数据 Verifier 确认为新增 P2。CharacterCountRole 原编号与既有 resultBoardId 相撞，现显式取 FileCountRole+2，保留原身份编号。既有元数据方法新增正常 QuickPanelHost.displayModel 路径断言，覆盖角色名称、不同编号、2048 中文加 emoji 的完整 UTF-16 长度、Clipboard 身份及 MIME 未载入。r3 该方法通过，另一 P04z 保存重试也通过。

r3 类型方法的唯一失败来自初始窗口仍为 1440 DIP。原夹具五张卡改为六张新尺寸卡后，末卡图标超出列表可见区，相对位置断言失败。r4 只把该方法初始宽度改为与普通截图相同的 1720 DIP，原可见性、层级、字面标题、图片、字符计数及 MIME 断言保留。最终二进制仅补跑这一方法，其余通过依据 r3 记录。

r3 记录位于 build/p03k/r3/run-6137bb39215a47528106b6b14d92ac7f/，主进程 51248 与观测 conhost 34388 均退出。r4 记录位于 build/p03k/r4/run-6beb5315c7b040d68aa228c014c01702/，主进程 84456 与观测 conhost 53744 均退出，两轮没有强制终止和剩余观测进程。r3 与 r4 的 QtTest QWARN 均为 0，stderr 保留 Qt 字体目录 WARN。四张最终截图位于 r4 下 profile-cdcefa0c60534b82b2139843abd539fe/artifacts/，文件名为 p03k-types-light.png、p03k-types-dark.png、p03k-types-compact-light.png 与 p03k-types-compact-dark.png，已实际查看。

数据与视觉两组独立 Verifier 均为规格、质量 PASS，新增角色 P2 已关闭，未关闭确认问题 0 项。干净 Skeptic 实际核对四张最终图、正常 Host 角色和两轮原始结果后，规格、质量均 PASS，确认新增缺陷及证据夸大 0 项。

普通 256 DIP、Compact 196 DIP、间距及图标内缩为按官方宣传图相对比例拟合的工程选择。Windows 原生材质、物理 DPI 及与 Paste 相同内容和字体的逐像素对照尚未完成。此片更新源码与正常 Quick Debug 构建，日常 Release 包尚待更新。
