# P07h 加入看板的实际保存结果

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施，基线为 `04d9d17`。

## 改动

单条加入看板使用 session 的 `copyItemAsync` 和 service 的 `processPendingItemCheckedAsync`。发起时预留内容指纹与目标名称，实际后台保存成功且轻读身份匹配后提交模型。失败释放预留并显示重试提示。目标已有同名条目、完整索引、文件或处理中身份时分配独立 UUID，Windows 的名称预留按大小写不敏感比较。

同内容已存在和处理中分别返回 AlreadyPresent 与 Pending。完整索引未就绪时拒绝并提示稍后重试。新创建看板启动正常异步载入。共享新建、正文编辑与撤销也检查复制中的内容预留。

宿主开始时显示中性提示，实际完成后才更新成功或失败。每次状态命令推进代次，完成回调同时核对 host、目标 session、目标映射与代次。普通采集的两参数异步入口与 `pendingItemReady` 信号保留。

## 实际验证

执行 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，最终 Quick Debug 构建 exit0。已有 QDateTime 弃用与计数窄化提示保留。原始证据为 `build/p07h/build.log` 与 `build-result.json`。

最终一次 hidden/offscreen/software 进程只运行下列两组，连同初始化和清理共 4 PASS / 0 FAIL / 0 SKIP，1174 ms。新 GUID profile 为 `build/p07h/contracts-36e90beb17154944a06b9503debd6be7`，所属 PID 71616 已退出。`contracts-result.json`、`process-check.json` 和 profile 的 `artifacts/application-contracts.txt` 保存实际结果。预期的 cannot open for writing 警告来自重试场景对保存目录的合成阻挡。

精确筛选为 `quickPanelAddsCardToActiveCustomBoard,checkedBoardCopiesPreserveIdentityPayloadAndOwnerBoundaries`。菜单组沿真实右键入口验证成功、去重、非法或归档目标、过期保护，以及用同名文件阻挡空目标目录后失败和解除阻挡后重试。会话组验证同 ID 不同内容、处理中重复、完整索引占用、Windows 大小写冲突、精确文件集合、全部 MIME 与元数据、正常重载及新会话恢复。

会话组同时覆盖 owner 线程回调、checked 零 legacy 信号、普通采集信号兼容、较新提示保留，以及 host/session 销毁后的回调边界。

前三次菜单检查分别停在 currentItem、本地轻量副本的正文比较与重试看板创建。夹具在空来源期间等待目标索引会触发选择修剪，正常加载后的正文比较需要显式加载本地副本，重试看板颜色必须属于现有八色调色板。三处分别修正后，源模型轻量断言与全部业务断言保留，各次失败原始证据保存在 `round1/`、`round2/`、`round3/`。空结果恢复的真实交互缺口已独立登记为 P05h。

最终实现清单及差异为 `frozen-sources.json` 与 `review.diff`。`protected-after.json` 确认既有 qml.qrc 与暂停树 Main.qml 的哈希一致。

## 独立审查

持久化与 owner 生命周期、契约与证据两组星驰 Verifier 均 PASS，确认缺陷 0 项。两组独立核对 15 个冻结文件、当前二进制与最终契约记录，均匹配。干净上下文 Skeptic 的结论随后登记。审查原文为 `build/p07h/verifier-persistence.md` 与 `verifier-contracts.md`。

## 覆盖边界

验证使用合成数据、新 GUID profile 和 hidden/offscreen/software 进程。原生拖放、目标应用接收、快捷键、EmEditor 焦点与多屏/DPI 继续由对应总项验收。

保存沿用现有 QSaveFile，worker 检查目标缺失至 commit 之间仍有外部进程抢写窗口。保存成功后若轻读失败或指纹不符，checked 返回失败并保留磁盘内容，避免删除可能被外部替换的文件。取消覆盖采用现有 owner 销毁与晚到提示路径，当前产品没有公开的复制取消命令。

来源文件完整字节比较发生在失败并重试成功后的最终时点。新会话恢复在同一进程内执行，其他状态命令组合与目标映射替换未逐一动态穷举。
