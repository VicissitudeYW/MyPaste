# P01d Windows 剪贴板发布失败返回与阻止发送方案（已批准，修复已实现，完整桌面验收待完成）

**Goal:** 修复已复现的Qt发布失败却返回成功、继续发送粘贴快捷键的问题。仅锁定此已证实机制，保留其他未定位项。

**Evidence:** [P01c验证与失败时间线](../../verification/p01c-paste-readback-diagnosis.md)，系统 `e5a56d40` 第2轮明确OLE失败、export成功返回、Sent及非预期正文消费。不能反推历史 `8475487b` 同因。

1. 固定 `e5a56d40` 的发布失败链为本片回归目标，保留原失败报告，当前不推进P02或猜测瞬时占用者。
2. 核对公开 `QClipboard::ownsClipboard()` 及Qt6.11.2失败释放IDataObject的实现，通过Context7和官方网页记录证据与限制。
3. 在 `widget/ClipboardPasteController.cpp` 保留原MIME构造与 `setMimeData`，仅Windows返回后校验Qt是否仍拥有本次剪贴板数据；不得用void、owner PID或sequence代替该校验。
4. 校验失败即返回false，记录明确的发布失败并恢复monitor；成功状态/lastPastedFingerprint及self-paste guard必须与实际发布结果一致，不保留本次失败的成功标记。
5. 核对 `MPasteWidget`/`ClipboardAppController` 的现有setClipboard返回值调用链，发布失败不得进入hideAndPaste、SendInput或成功历史重排；只改确实漏判的调用点。
6. 不添加自动重发、延长超时或改变快捷键/焦点会话，不读取第三方原剪贴板，也不清空或恢复原内容；不改Linux发布分支。
7. 通过窄发布边界建立确定性失败先行回归，覆盖发布失败返回false、未发送按键、monitor收尾和上次成功状态不冒充本次成功。
8. 成功分支覆盖原格式/纯文本及已有合成MIME；历史格式、敏感过滤和导出载荷保持兼容，不为正文成功退化成一律纯文本。
9. 在显式系统模式加入受控原生剪贴板锁持有者，验证真实发布被拒时失败返回和目标/decoy均空；锁仅有界持有并退出，失败后不自动尝试粘贴。
10. 执行 `./tools/windows/build.ps1 -WithTests -Parallel 6`、默认 `./tools/windows/verify.ps1` 与新增针对性回归，保留RED/GREEN及独立审查结果。
11. 用户准备好后用当前窗口点击握手做有界系统回归，保留十轮精确正文、decoy空、原生前台、真实ForegroundChanged和取消断言；若失败先分析，不用诊断成功代替产品验收。
12. 同步README、验证文档和MEMORY，检查暂存/未暂存差异并单独本地提交；全部过程文件保留，同一卡点三轮无效按协议停止交接。

完成条件：确定性原生发布拒绝不能再被报告为成功或继续发送；成功分支和原桌面契约须通过。发布成功后的所有权变化是后续边界，不能将本片概括为Windows全局输入与剪贴板原子保证。若原生所有权公开接口不足以证明本次发布，则先记录证据并收窄方案，不引入私有Qt依赖或自写OLE转换器。
