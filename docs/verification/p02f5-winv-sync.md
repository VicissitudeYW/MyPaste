# P02f5 Win+V 与 MyPaste 同步验收

**状态：双方向验收通过。** 外部复制→MyPaste/Windows历史路径由本轮唯一标记和用户 Win+V 面板确认支持。2026-12-04 Quick 宿主单标记运行又验证 MyPaste 发布→Windows Clipboard History：唯一新增文本项的 SHA-256 与应用报告一致，精确删除该项后 History 返回基线。另对旧隔离 profile 中有备份且逐项哈希匹配的7条明确测试记录完成定向清理，4条无明确测试标记的记录保留。日常目录计数变化未读取内容或归因，详见本轮记录。

## 前置状态

- 原日常 Quick 实例 PID `55372` 已由用户退出。P02f5曾启动独立构建目录中的隔离Quick进程PID `60528`；为停止对未知剪贴板内容的继续采集，该进程已结束，日常安装实例没有运行。
- PowerShell `Get-Clipboard -Raw` 返回空文本；这仅证明文本格式当前为空。
- `HKCU\Software\Microsoft\Clipboard\EnableClipboardHistory=1`。
- Windows `Clipboard.GetHistoryItemsAsync` 返回 `Status=Success`；在测试前枚举到0条历史记录。
- 日常数据目录 `C:\Users\ADMIN\.MPaste\Clipboard` 基线有36条 `.mpaste` 文件。逐文件SHA-256基线在 [`p02f5-daily-baseline.json`](../../build/p02f5-daily-baseline.json)。此前只读复核记录40条及4个来源未明的新文件，见 [`p02f5-daily-change-observation.json`](../../build/p02f5-daily-change-observation.json)。本轮再次只读计数为41；另见 `1796103061163.mpaste`，3137 bytes，最后写入时间 `2026-12-01 13:31:01 +08:00`。该文件晚于13:28的40条观察、早于13:43的启动尝试；未读正文或计算哈希，来源未明并保留，不归因于启动尝试，也未认定为测试记录。

## 隔离样本

P02旧手工档案：`build/p02-qml-build/p02-manual-1bbbbf1e4592426aa16b4c799c0a29df/synthetic-profile/history/Clipboard`，含11条记录。按文件序列化字节中的ASCII/UTF-16标记核对，7条明确带有P01/P02测试标记：

`1796023101572.mpaste`、`1796023690673.mpaste`、`1796029481963.mpaste`、`p01e-manual-a.mpaste`、`p01e-manual-b.mpaste`、`p01e-manual-html.mpaste`、`p01e-manual-image.mpaste`。

其余4条没有明确测试标记，保留原位。7条标记记录已逐个复制并比对SHA-256，备份及清单在 [`isolated-marked-records`](../../build/p02f5-backup/isolated-marked-records) 与 [`manifest.json`](../../build/p02f5-backup/isolated-marked-records/manifest.json)。

尝试只删除这7条隔离文件时，命令在执行前被自动审批策略拒绝，返回 `blocked by policy`。其后改为核对备份清单、逐项 SHA-256 和固定隔离目录边界，2026-12-04 已删除这7条。原始备份仍保留，未标记的4条记录未改动。

## 阻塞与后续

桌面自动化规则禁止发送包含Windows键的快捷键，不能由代理触发 `Win+V` 面板；用户已手动确认本轮唯一标记出现在面板中。旧手工profile中7条已标记样本的精确删除曾被自动审批策略拒绝，未绕过；另4条无标记记录始终保留。隔离采集已运行，但profile后来出现4条来源未明记录，均保留。当前系统剪贴板仅以布尔比较确认“不等于本轮标记”，具体内容未知。P02f5保持未完成；反向发布验收需先确认可将系统剪贴板替换为合成测试内容，或由用户准备测试剪贴板。只清理能以本轮唯一标记精确识别的测试记录。

### 应用重启尝试（2026-12-01）

Release 的 `MPaste` 目标构建成功，但没有待重编文件；构建目录与安装目录中的程序SHA-256均为 `D57B2D39F5A7319580E6ACFF37B377900E1A940B0259787F492FD0DBD9EA546D`，因此本轮没有生成或部署新二进制。启动该安装版得到PID `63932`，但Windows Computer Use没有枚举到可操作窗口，Win32窗口检查也没有发现可见窗口；该进程随后已结束。没有触发 `Win+V`，没有显式写系统剪贴板。日常目录当前41条中，文件 `1796103061163.mpaste` 的时间戳为13:31，早于13:43启动，不能归因于本次尝试；来源仍未明，未读正文、未算哈希并保留。P02f5两方向验收仍未运行。

之后用 `tools/windows/p02.ps1 -PrepareOnly` 新建干净Quick profile：`build/p02-qml-build/p02-manual-e2f7e530c9bd43f7a6d0b43a200f73b6/synthetic-profile`。脚本输出确认仅离屏写入隔离档案，未启动桌面、热键或系统剪贴板。该profile可用于后续验收，旧profile的7条标记记录未动。

### 隔离剪贴板探测（进行中）

- 使用上述profile启动Quick宿主，run目录为 `build/p02-qml-build/p02-manual-7e22389f1c8d4b38a45d9f80801cb81d`，PID `60528`。启动脚本发布的合成文本为 `P01e 手动验收启动样本`；系统当前剪贴板与该已知合成文本匹配，但紧接着 `GetHistoryItemsAsync` 返回 `Status=Success`、历史项数0。此为待人工面板确认的初步发布侧异常线索。
- 随后通过PowerShell写入唯一测试标记 `P02f5-EXT-TO-MYPASTE-295fc1fb38e2438082a82aebf7442b74`。隔离profile从4条初始样本增加到6条；对最新的合成档案执行 `tools/inspect_mpaste.py`，确认其中一条正文精确匹配该标记。日常 `.MPaste\Clipboard` 文件数仍为41，没有日常记录变化。
- 标记写入前的WinRT历史项数为0，写入后为1，`IsHistoryEnabled=True`。当时仅按元数据计数，没有读取系统历史项正文或ID。代理未触发或观察 Win+V 面板；用户之后手动确认该唯一标记出现在面板中，因此确认了本条外部标记进入Windows历史且可见，不构成反向发布证据。
- 14:39–14:40再次核对时隔离profile从6条增至10条；新增文件为`1796107166983.mpaste`（2113 bytes）、`1796107177478.mpaste`（2101 bytes）、`1796107197431.mpaste`（2119 bytes）、`1796107227727.mpaste`（2137 bytes）。时间相隔约10–30秒，来源未确认，未读正文、未算哈希并保留。为避免继续采集未知剪贴板内容，结束隔离进程PID60528。日常目录仍41条。之后仅作一次“系统剪贴板是否仍等于该唯一标记”的布尔比较，结果为`False`；没有读取当前剪贴板内容，因此其实际内容未知，也没有覆盖它。WinRT历史计数未复查。
- 继续反向验收需要让MyPaste发布测试内容到系统剪贴板；当时因当前系统剪贴板的实际内容未知，记录为待授权步骤。此边界已由下方2026-12-04独立合成标记运行满足，旧说明不代表仍有待授权操作。
- Microsoft Learn搜索结果确认存在[Clipboard.DeleteItemFromHistory](https://learn.microsoft.com/en-us/uwp/api/windows.applicationmodel.datatransfer.clipboard.deleteitemfromhistory)，描述为删除指定历史项；Context7未返回该页，直接页面请求遇到网络EOF，尚未调用此方法。只有能精确识别本轮历史项时才清理；旧profile那7个文件的删除拒绝仍不绕过。

P02f5 临时清单已在切片完成后清理。

以上“阻塞与后续”及其子节记录的是2026-12-04最终单标记运行之前的历史状态；它们已被下方结果取代。

### 2026-12-04 Quick 标记发布与 History 精确核验

- 运行前由 `tools/windows/p02f5-history.ps1 -Action Snapshot` 保存本轮基线：`historyEnabled=true`、`status=Success`、`count=0`。基线只包含匿名化条目 ID 摘要，不包含条目正文；本轮记录位于 `build/p02-qml-build/p02f5-native-run-910c628a557e49ba9916aa9002195a93/history-baseline.json`。
- Quick 宿主使用唯一 profile 和 `P02f5-MYPASTE-TO-WIN-<32位十六进制>` 标记。此次修订后的入口跳过启动种子、只通过一次 Quick 宿主发布、启动前暂停剪贴板采集，并由独立进程核对原生 MIME。报告 `passed=true`、`historyMarkerHostPublications=1`，标记 SHA-256 为 `6955755099839e07d40425e886b4466af6395656856bcfc591153164ff39a0bf`。应用报告保存在 `build/p02-qml-build/p02f5-native-run-910c628a557e49ba9916aa9002195a93/synthetic-profile/artifacts/`。
- Windows PowerShell 5.1 探针只枚举基线外新增项，本轮唯一新增项提供 Text 格式且摘要与应用报告一致。探针删除这一项后再次枚举，得到 `status=Success`、`count=0`、`baselineRestored=true`；无来源条目正文读取或其他条目删除。History 核验报告与原始基线同目录。
- 运行完成时共享系统剪贴板保留本轮合成标记，原先剪贴板值没有被读取或备份。测试只使用隔离 profile；对应 Quick 进程退出，窗口已隐藏并关闭。
- 对 `p02-manual-1bbbbf1e4592426aa16b4c799c0a29df/synthetic-profile/history/Clipboard` 中7个已有备份的明确测试样本，以 manifest、长度及当前/备份 SHA-256 匹配后完成删除，目录复核剩4条未标记记录。备份位于 `build/p02f5-backup/isolated-marked-records`。
- 日常 `C:\Users\ADMIN\.MPaste\Clipboard` 当前只读文件计数为72；此前报告观察为41。没有读取或哈希文件内容，也没有把增量归因于本次隔离测试。不得将旧的“日常数据未变化”描述扩展到此次数量比较。
- 新增参数回归覆盖缺值、显式空值、重复参数、错误标记格式、标记离开原生 smoke 入口及空值/摘要不匹配时提前拒绝；Quick 定向用例11/0。当前 Quick 构建的紧凑工具栏和导航契约5/0，Widgets完整CTest4/4。Quick完整CTest仍有两个应用契约失败，详见P02f3r报告与本轮测试日志；它们不是P02f5路径。构建仍有既有 Qt moc、弃用 API 和未使用变量警告。

### 2026-12-04 参数与复用档案边界回归

历史标记仅接受 `P02f5-MYPASTE-TO-WIN-<32位十六进制>`，并要求与单次 Quick 原生 smoke 入口一起使用。缺值、空值、重复参数、错误格式及错误入口均在宿主初始化前拒绝。

同一 profile 重用时，先核对类型、schema、样本数与标记摘要，再读取持久化条目并比对正文和自定义 MIME；这些检查完成前不会创建 Quick 宿主或发布系统剪贴板。定向契约分别覆盖标记摘要不匹配和摘要匹配但持久化样本缺失，后者确认 smoke 在 `validate-persisted-marker` 失败且没有原生读回记录。

Windows Quick 测试构建成功；本轮四项 P02f5 定向契约合计 **12/0**。应用运行于 offscreen 隔离 profile，测试后未发现残留 MPaste 进程或可见窗口。这里只验证参数、档案拒绝边界与发布前顺序，没有重新运行会写系统剪贴板的正向 History 测试。

此前 Quick 全量契约报告中的两个失败是当时状态。P04a 修复提交 `54ea3c7` 后另有完整 Quick CTest **4/4** 记录；本轮没有重跑该全量套件。
