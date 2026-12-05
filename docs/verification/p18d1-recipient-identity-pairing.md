# P18d1 接收人身份与显式配对

2026-12-05。Windows 独立 ECDH P-256 接收身份、签名公开卡与完整指纹配对目录的源码已集成。主流程已核对 13 个归属文件及修改前原件的 SHA-256 和字节数，正常 Debug 与两组新增契约、四组既有认证/关联兼容契约均通过。星驰密钥和宿主两组核验及独立干净上下文 Skeptic 均为 Spec PASS、Quality PASS，确认 finding 集合为空。

## 身份与产品决定

接收身份表示一个 profile/device。新 ECDH P-256 公钥绑定既有 profile UUID 和 ECDSA P-256 签名公钥，由既有签名身份签署。公开卡包含算法、key ID、完整指纹和签名。key ID 与指纹使用不同的域前缀，均覆盖完整公开绑定。配对要求完整指纹确认，同 UUID 更换绑定须先显式移除原目录项，相同卡及备注重复配对保持记录字节。

主流程根据持续授权裁定使用 Windows CNG 和独立接收密钥，先提供身份及配对。内容加密交付、逐接收人读取授权和发布者对未来版本的撤权仍待 P18d2/d3。共享包的当前解释见 P18a–c 报告。

新增状态使用既有受保护身份目录下的 `recipient-state.dat` 和 `recipient-public.json`，所有身份操作共用 `state.lock`。私钥及目录采用版本化 DPAPI 记录和私有 DACL。加载时核对公开卡、签名、公私钥导出及原生双向 ECDH 派生结果。临时派生值仅在内部比较，并通过 scope guard 清零及销毁句柄。

显式创建先检查既有接收状态，缺少签名身份时再通过其 checked 创建路径生成签名身份。记录损坏、单侧缺失、绑定不符、路径保护或锁冲突均返回明确错误。记录提交成功而公开 marker 提交失败时诊断部分创建，后续读取要求恢复匹配备份。

共享 service 和 modeless FolderShareDialog 增加公开卡读取、显式创建、人工配对、目录列举与移除。Quick 与 Widgets 复用同一窗口。接收者完全相同的本机绑定沿用既有身份页的自身配对语义，本机 UUID 的签名或接收密钥冲突被拒绝。

## 冻结与验证进度

星驰实施树为 `C:/Users/ADMIN/.codex/worktrees/p18d1-recipient/MyPaste`，基线 `69d869b`。13 个归属路径涵盖 identity、service、shared dialog、sharing contracts、所属说明和 34 条简中新文案。主流程逐文件核对源码和 before 原件的实际摘要及字节数均通过。

实施静态检查包括 diff check、翻译 XML、34 条增量及原有翻译逐字保留、API 声明定义、恰好两个新增业务组。实施代理未运行构建或应用。

主流程集成基线为 P05f `c626651`。四份 README 的 output 头保留最新主目录职责，并同时保留 P13d1 与本片新增段落。翻译文件三方合并后，主流程再次核对既有全部消息、位置和状态保持一致，新增 34 条。集成后 13 路径摘要与字节数复核通过，`git diff --check` 通过。构建日志位于 `build/p18d1-build.txt`。

定向筛选如下。

```text
recipientIdentityPairingAndRestart
recipientIdentityRejectsDamageAndPreservesCompatibility
```

第一组使用独立隐藏 A/B profile 创建、双向配对、重启、同 UUID 换钥拒绝及显式移除重配。第二组覆盖实际共享对话框创建、规范编码、签名下无效曲线点、私钥标量损坏、marker 和记录缺失/损坏、锁冲突及旧签名/trust 和 v1/v2/v3 兼容。实际两组 4 passed、0 failed、0 skipped，3015ms，exit0。证据目录 `build/p18d1-contract-20261205-233720-585094`，PID7088 已退出。

## 验收边界

接收记录和公开 marker 同时丢失后，现存状态无法区分首次使用与曾有身份。尚无本机密钥的配对目录整体丢失也存在这一限制。实际 QSaveFile commit 失败尚未注入。settings UUID 保存沿既有无返回值 API，失败反馈能力仍受该接口限制。

Windows 构建、原生 CNG 契约、隐藏窗口控件动作、进程退出核对和独立审查均已完成。非 Windows 执行、实际跨设备指纹核对和桌面视觉仍待验收。本次定向运行未包含 offscreenDialogAndQuickMenuEntry，Quick 菜单入口由当前源码和共享窗口结构核对。busy 拒绝与成功信号顺序经源码复核，新增组没有逐项动态覆盖这些分支。

## 实际运行与审查

正常 Debug Parallel2 构建 exit0，包含翻译生成。四项既有认证、信任撤销/pending、双向关联及冲突恢复用例为 6 passed、0 failed、0 skipped，7096ms，exit0。兼容证据目录 `build/p18d1-compat-20261205-233737-904744`，PID26904 已退出。兼容组存在合成时间回退及 offscreen 插件的窗口能力警告，业务断言全部通过。两次运行均由显式 offscreen 路径、软件 Quick、独立 profile 和隐藏子进程完成，系统剪贴板关闭，CIM 未检出 MPaste/profile_tests。


星驰两组核验和独立干净上下文 Skeptic 读取现存真实执行日志并逐项核对当前源码，三份报告均为 Spec PASS、Quality PASS，未确认 P0/P1/P2 问题。密钥组核对原生导入、完整签名绑定、生产路径私钥一致性、DPAPI/DACL、锁序及 checked 持久化，宿主组核对显式动作、公开投影、modeless 复用、错误反馈和旧调用兼容，Skeptic 重新核对全部 13 个冻结摘要及两组结论。审查材料分别为 build/p18d1-keys-verifier.md、build/p18d1-hosts-verifier.md 和 build/p18d1-skeptic.md。

收尾仅提交当前 P18d1 的源码、归属说明、翻译、正式报告及任务记忆。按用户最新要求，当前切片完成后暂停。
