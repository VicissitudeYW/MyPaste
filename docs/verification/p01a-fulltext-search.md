# P01a 全文搜索验证（2026-11-28）

本切片修复默认分页模式漏搜长文本尾部的问题，不改变历史格式或界面外观。候选从板块完整索引取得，完整 MIME 仍在已有后台工作线程检查；索引就绪后重试当前查询，重载和清空搜索作废旧 token，磁盘匹配与直接索引/OCR 匹配合并。

## 失败证据与回归

- 修改产品代码前，`build/p01-verification/p01-run-8fc8e078ea724108b5156b1f6535c128/fixture-1/fixture-report.json` 记录磁盘 `payloadMatched=true`、实际 UI `uiMatched=false`；提升为必过断言后验证退出 1。
- 扩展后的失败报告为 `p01-run-e39f95da3bda4113b2267e6ef7aa736b`：索引建立前查询、分页 Text/HTML 长尾及切词检查失败。测试的置顶样本随后调整到首个页面，按当前页内置顶语义验证；不在本片重做跨页置顶排序。
- 在同一隔离 profile 下，原 7 类样本验证保存、完整 MIME 导出、中文/前缀/长尾/HTML 搜索、Space 真实预览和重启只读回。
- 独立 `P01aSearch` 板块含 55 条保存的历史，两个目标在第二页且关键词位于索引前 512 字符之后。分页和连续模式覆盖启动期间查询、Text/HTML 长尾、别名、快速切词、异步期间切换类型、计数、页内置顶及清空后旧结果不能跳回第一页。

## 执行与边界

```powershell
./tools/windows/build.ps1 -WithTests -Parallel 6
./tools/windows/verify.ps1
git diff --check
```

首次修复后完整验证 `p01-run-b1ba3b72cc0d405ebbd1e42e79c84a31` 通过；补充清空关键词等待后的 `p01-run-44cb1c77901649b6a85579b4e44310f4` 同样通过。独立审查后的最终验证为 `p01-run-2b7d66fec010473c946d95b5c27a554a`：首次启动 71 项、重复启动 59 项检查，均零失败；包含 28/26 项 P01a 检查（差额为首次种入），`fullLongTextSearchVerified=true`。CTest 的 RuntimeProfile 契约通过，20 个原运行文件 SHA-256 不变。日志和 JSON 均在 `build/p01-verification/<runId>/`，构建及两种 Git 差异检查通过后本地提交。

本片使用 Qt 6.11.2、MinGW 13.1.0、CMake 3.31.6 的独立 Debug 测试构建；默认自动回归没有访问系统剪贴板、全局钩子或生产数据。P01b 的原生前台窗口恢复/真实粘贴稳定性仍待单独处理；本报告不作为这些行为或 Paste 视觉复刻的验收。55 条样本验证检索正确性，大量历史下的查询调度、取消和性能基准留给后续 P06/P14。既有 `LocalSaver` 扫描器跳过单段 >2 MiB 的 MIME 数据、按原始文本检查 HTML 标记间的匹配，本片未改变这些边界，已登记到 P06。

独立只读审查未发现产品阻断，指出回归不能用较早请求的信号数量替代当前请求完成。已补充等待启动查询及每个串行查询的实际磁盘结果，再进行切词/类型/清空场景，保证负面断言在相关 worker 返回后检查。第一次补充等待时，连续模式启动结果尚未排空，`aa2452581d37439cb871c326263df416` 只在 alias 检查失败；保留该失败报告，并补齐启动等待屏障后重新验证。

按用户约定，CSV、`build/p01a-work/`、验证报告及带 `.mypaste-owned-run` 标记的 profile 均暂留，项目结束时统一提供清理脚本/清单。既有 `build/profile-contract`、`build/profile-contract-src` 也保留；本片没有重试其受策略拒绝的删除。复用工具链、原运行包、真实历史和配置不属于过程清理范围。
