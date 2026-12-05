# P01 Windows 构建与隔离验证

日期：2026-11-28。范围：可复现开发环境与合成回归基线，不代表 Paste 界面复刻已交付。

## 环境与入口

- PowerShell 7，Qt 6.11.2 / MinGW GCC 13.1.0 / CMake 3.31.6；工具链位于 `%LOCALAPPDATA%/MyPasteDev/toolchains`。
- 归档来自 Qt 官方下载仓库、Kitware 官方 Release；校验信息与来源保存在工具链 manifest。Context7 本次返回 `TypeError: fetch failed`，已用官方 QSettings 网页、Qt 开发头和实际构建交叉核对。
- 构建：`./tools/windows/build.ps1 -WithTests`；自动部署关闭，输出位于 `build/`。
- 环境回归：`./tools/windows/verify.ps1`；系统回归显式增加 `-SystemClipboard`。
- 最新状态：`build/p01-verification/latest.json`；本轮日志、分项 JSON 和合成截图位于其 `runId` 子目录。

## 隔离范围

`--test-profile <绝对目录>` 在日志、QApplication、设置单例和 IPC 初始化前验证。使用独立 `settings.ini`、`history/`、`logs/` 和按路径计算的实例身份，拒绝生产 `.MPaste`、盘符根、未标记非空目录、未知 `--test-*`、链接及 reparse point。Windows 启动使用 Unicode 参数，回归路径包含中文和空格。

普通启动保留原 QSettings 与数据位置。默认自动 fixture 不访问系统剪贴板，应用采集、显式复制和粘贴入口检查许可；测试 profile 不注册全局热键、低层键盘钩子、窗口追踪或外部同步，不显示托盘/首轮引导，不读写开机启动注册表。普通 Qt 文本控件仍有系统复制/粘贴功能，profile 不是任意手动操作的剪贴板沙箱。

## 验证记录

- 完整 Debug 源码构建已通过，普通测试关闭和测试开启配置均已构建。编译器仍报告既有未使用变量、旧 QKeyCombination 转换和 MOC 提示；没有为本片扩大重构范围。
- 路径、INI 子进程持久化、saveDir 防逃逸、内部目录链接及真实 IPC 三子进程检查通过；Qt Test 共 22 passed / 0 failed，CTest 1/1 通过。
- 7 条合成样本逐条验证完整持久化和导出：中文、长文本、两段 HTML、链接、颜色、640×360 图像、本地文件；每条保留自定义 MIME。
- 面板中文/长文本前缀/HTML 检索、Space 预览正文读回和两次启动的 7 条精确数量通过；持久化和导出均校验完整 HTML 与全尺寸图像。
- 系统回归首次失败：Qt 内部焦点已设，但 Windows 原生前台窗口仍是任务栏，SendInput 未能读回。测试增加原生 foreground 条件后再跑通过，未修改产品焦点恢复业务代码。
- 曾通过的系统轮次：`p01-run-ef3f9824572f4d61a18196fad9e430d3`，采集落盘、导出、SendInput 目标正文读回及控制器结束均为 true，20 个原运行文件 SHA-256 一致。
- 最终重复验证未稳定：`p01-run-33d09d8af4e3480b9f65c74d19daae47` 在原生前台条件超时，`p01-run-3431a3f613d44e00aca8c1ade682b7df` 系统回归仍失败；诊断 JSON/日志完整保留，profile 均已清理。这些失败不能用先前成功覆盖，另列 P01b；P01 仅作为环境基线完成，系统粘贴稳定性待修。
- 受控前台窗口单次成功不代表其他应用、管理员窗口、所有 MIME 或产品自动恢复焦点已经验收。系统剪贴板保留合成文本，没有读取或备份先前内容。
- 故障注入验证：工具链 manifest 缺失时非零退出，本轮 `passed=false`，不会沿用旧的通过结论。
- 最终默认环境回归：`p01-run-36b62d0d3285453e86a64d1775582d4e`，`baselinePassed=true`、`status=passed-with-known-issues`、两次 fixture 重启数量为 7、20 个原运行文件哈希不变、`cleaned=true`。本轮没有再执行系统剪贴板回归，不能覆盖上述系统焦点失败记录。

## 已发现的产品缺陷

首轮严格检查复现默认分页模式无法搜到长文本尾部关键词。完整载荷保存/导出正常，`LocalSaver::mimeSectionContainsKeyword` 可作为磁盘全文对照；分页筛选先用截断的索引缩小模型，异步深搜又从模型挑候选，存在漏检路径。

该缺陷单列优先切片 [P01a](../superpowers/plans/2026-11-28-p01a-fulltext-search.md)，当前未修改检索业务代码。环境检查使用明确命名的 `search-long-text-prefix`，尾部探针继续真实执行并记录 `observations.uiMatched`、`payloadMatched`、`knownGaps`；顶层 `fullLongTextSearchVerified=false` 和 `passed-with-known-issues` 明确标识验收例外。P01 环境完成不代表全文搜索通过。

## 清理与保留

下载缓存、各轮带标记的合成 profile 已清理；完成后删除临时追踪 CSV。保留可复用工具链、`build/` 开发构建、脚本/测试、验证报告及合成截图；失败验证记录作为排障证据保留。根目录原有运行包未覆盖，生产历史和配置未清理。测试初始化代码和独立 INI 回归避免读取生产历史/设置，本片没有用真实历史作样本。

两个子代理过程目录 `build/profile-contract`、`build/profile-contract-src` 已核对在仓库 build 内且不含 reparse point；递归删除被自动审批拒绝，仅返回 `blocked by policy`，未改用其他删除接口绕过。它们不包含真实历史，暂作清理受阻项保留。

## P13d1 历史保留设置 probe

`profile_tests --settings-probe <独立profile> retention` 为两个新增共享业务组中的配置组返回 value、unit、error JSON，覆盖原始配置首次加载与显式保存后的进程恢复。该模式保留原 P01 write/read 和 IPC 行为，使用既有 RuntimeProfile 目录校验，默认无桌面集成或系统剪贴板许可。P13d1 构建和契约结果由主流程正式验证报告记录。
