# P18a 文件夹快照共享

2026-12-05。所选已保存条目可显式发布到单独的交换文件夹，另一个独立 profile 可刷新并将快照导入现有看板。

## 操作与范围

Quick 单选文本、富文本或图片卡片的“共享快照”菜单打开共享窗口，发布按钮提交所选条目。Quick 托盘和 Widgets 设置的同步页打开同一个管理窗口。接收端选择交换文件夹、刷新快照、选择目标看板并导入。操作成功后窗口保留反馈，关闭或 Esc 取消正在进行的工作。

共享文件夹的访问权由文件系统权限控制。包中的来源配置 UUID 用于记录出处，导入的副本归接收端本地管理。每个快照及目标看板对应预分配的本地 UUID，导入时间采用接收端当前时间，来源时间保留在清单。导入不会主动复制或粘贴。

双向更新、删除传播、冲突合并、可信身份和权限撤销属于后续 P18 切片。

## 格式与存储边界

交换目录采用 `UUID/manifest.json` 和固定 `payload.bin`。发布先写载荷，最后原子提交清单，接收端跳过不完整包。导入仅解析有界 JSON 和载荷描述，不反序列化外部 `.mpaste`。

| 内容 | 上限或核验 |
| --- | --- |
| 载荷 | 16 MiB，精确大小及 SHA-256 |
| 清单 | 64 KiB，固定 schema 和版本 |
| MIME | 最多 64 种，名称最多 512 个字符，偏移连续、长度完整 |
| 单项元信息 | 最多 4096 个字符 |
| 图片 | 位图解码器，单边最多 16384，最多 1600 万像素 |
| 目录扫描 | 最多检查 2000 个目录项，返回最多 200 个有效快照 |
| 本地账本 | 最多 4 MiB 和 10000 条记录 |

交换目录须与本地历史和账本目录分开。包路径只使用规范 UUID 与固定文件名，拒绝符号链接、Windows junction、reparse point 和路径逃逸。本地文件引用不可作为快照共享。来源保存文件的 MIME 读取在分配前限制字段及载荷长度，发布清单前再次核对 application、session、service、来源索引与磁盘快照。

本地账本使用 `QLockFile` 串行保护，先原子记录 `pending` 及本地 UUID，再保存条目并精确读回 MIME，随后插入模型并记录 `complete`。重试使用同一 UUID，已有不同内容会报冲突。完成记录的重复导入保留接收者后续编辑和删除。

读取、摘要、目录扫描和账本处理在服务拥有的 worker 上执行。GUI 持有 QPixmap 和模型，最终有界保存沿既有 session/service checked 同步路径执行，最终清单提交也在 GUI 上执行。取消通过独立代次作废晚到结果，并等待已有 worker 退出后恢复可操作状态。

## MIME 语义

发布包和导入本地 `.mpaste` 保留完整原始 MIME 字节，包括 CF_HTML 头尾和自定义二进制格式。普通复制沿用现有导出规则，纯文本和 HTML 会按既有规则生成或清洗。契约分别检查原始落盘字节，以及普通复制的正文、自定义 MIME 和图片像素。

HTML 校验采用 Qt 的 BOM/meta charset 编码选择，并检查显式 MIME charset。文本会在解码后的临时视图中检查 `file:` scheme 和 HTML 实体，原始载荷字节用于保存。无法完整解码、含 NUL 或 charset 声明有歧义的文本会被拒绝，这会收紧旧版 UTF-8 固定视图曾接受的输入范围。

## 真实验证

执行 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build` 成功，Qt 6.11.2、MinGW GCC 13.1.0。最终构建日志为 `build/p18a-build-review-fix.txt`，保留了既有 AutoMoc 提示。

通过 `build/p18a-run.ps1` 使用独立 profile 和隐藏进程运行 `--sharing-contracts`，最终结果为 11 passed、0 failed、0 skipped，含初始化、清理、三项原功能契约及六组编码回归。QtTest 用时 1987 ms，外部进程用时 2472 ms，退出码为 0。证据为 `build/p18a-summary.json` 及 `build/p18a-profile-352355d6fb0143c7aa94f6f9a011498b/artifacts/sharing-contracts.txt`。

| 契约 | 实际核验 |
| --- | --- |
| 独立两端及重启 | 三个实际子进程依次使用 A、B、原 B profile，实例 ID 独立，B 重启沿用本地 UUID。导入与重启 JSON 的 `rawMimeVerified`、`memoryCopyVerified` 均为 true，账本状态为 complete |
| 文本、图片和拒绝路径 | 纯文本及 2×3 Alpha PNG 发布、导入和内存复制，CF_HTML 与自定义二进制 MIME 精确保存，正文编辑后重复导入保留本地内容，半包、`../` 和摘要不符均拒绝 |
| 编码与文件引用 | UTF-16LE/BE BOM HTML 本地 URL、UTF-8 相对 file URL、数值 HTML 实体及声明 UTF-16LE 的纯文本引用均在正常发布和导入入口拒绝。合法 UTF-16LE HTML 含 meta charset、中文和 Ω，正常发布及外部克隆包导入均保留精确 MIME |
| 界面入口 | 离屏实例化共享窗口并触发真实 Quick 菜单，核验单选类型边界、纯文本反馈、目标看板及菜单打开后等待显式发布 |

首轮合成文本以 `P18` 开头，Qt 图片探测将短签名误识别为 PBM，但尺寸无效。已修复为对声明为图片的 MIME 严格校验，对其他 MIME 的无效短签名跳过图片处理，真实可识别图片继续受尺寸与解码检查。后续正文编辑断言使用的样本夹带自定义 MIME，触发现有编辑格式限制，已将该样本调整为纯文本，富文本和图片路径继续核对自定义 MIME。

继承的发布日志含 `setClipboard wrote system clipboard`，本片契约实际注入 `MemoryPublisher` 并禁用系统剪贴板。所有进程均使用 offscreen，测试结束后核对没有 MPaste 进程存留。`git diff --check` 及新增源码尾空格检查通过。

三个星驰 Verifier 分别审查包边界、一致性与生命周期、界面及契约，独立 Skeptic 确认两条发现。P1 为 HTML 解码及相对 file scheme 导致本地文件引用过滤不完整，P3 为重复导入反馈承诺显示实际未展示的本地 ID。第 1 轮修复补齐解码及 scheme 校验，并修正反馈和简中译文。新增拒绝样本的外部包从真实发布清单克隆，重算连续偏移、长度和 SHA-256，断言精确的本地引用错误。审查材料为 `build/p18a-verifier-*.md`、`build/p18a-skeptic.md` 和 `build/p18a-review-fix-round1.diff`。

修复后定向独立复审的规格符合性和质量均为 PASS，首轮两项发现全部关闭，开放发现 0 条。最终报告为 `build/p18a-skeptic-round1.md`。退出核对记录 `build/p18a-process-exit-check.json` 的 MPaste 进程数为 0。

## 验收边界

本片使用合成内容、独立 profile、`offscreen` 平台和内存发布器。原生文件选择器、系统剪贴板、桌面视觉、多机网络目录及文件系统 ACL 尚未联验。保存失败注入、链接目录、同账本并发、来源读取中变更和 pending 崩溃窗口尚未动态覆盖。取消覆盖刷新操作的取消与恢复，发布最终提交窗口仅由代次及源码核验。

编码回归覆盖上述六组输入。未知或重复 charset、截断编码及其他 Qt 支持的非 UTF-8 meta charset 主要由源码核验，尚未逐项动态注入。

路径检查会拒绝检查时存在的链接及重解析点，并在提交前复核父路径。Qt 基于路径的文件操作仍有目录树被外部并发替换的竞态，操作系统及文件系统 I/O 也没有硬截止时间。最终最多 16 MiB 的本地保存、精确 MIME 回读及图片解码在 GUI 线程执行，最大载荷下的界面停顿尚未单独测量。

Qt 官方 QDataStream 文档说明了不可信输入中长度字段导致超量分配的风险。实现采用独立有界交换格式，本地源 MIME 也在读取 QString 及载荷前限制长度。Context7 的 Qt 6 索引和官方网页已交叉核对，6.11.2 专用索引未提供。[QDataStream](https://doc.qt.io/qt-6/qdatastream.html)
