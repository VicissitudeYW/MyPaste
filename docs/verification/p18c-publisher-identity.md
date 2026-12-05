# P18c 发布者身份认证

2026-12-05。实现每个本地 profile 的共享签名身份、完整公钥指纹人工配对、认证快照及关联更新，以及接收端本地撤销信任。

## 范围和实现决定

本片选择 Windows CNG ECDSA P-256/SHA-256，每个 profile 一个签名密钥和既有 publisher UUID。用户在共享窗口显式创建身份，经独立可信渠道核对完整 64 位十六进制指纹，再输入公开身份及该指纹配对。新快照和关联根提供默认未勾选的认证发布选项，关联更新沿已保存的认证模式继续签名。

私钥与信任表保存在本地专用状态中，采用当前用户 DPAPI、私有 DACL、路径检查、专用锁和 QSaveFile。公开恢复标记帮助识别私有状态缺失。已有 UUID 对应不同公钥时拒绝替换，同钥被撤销后可经显式配对恢复信任。全部私有状态和公开恢复标记同时丢失后，无法检测此前身份。本片没有密钥迁移或恢复界面。

认证包采用有界 v3 外层，封装原 v1/v2 清单的精确字节、公钥和签名。带独立域的签名覆盖公钥与原清单，原清单继续绑定完整载荷摘要、MIME 描述、元信息和版本关系。接收端先验签，再沿原有格式、载荷和来源检查。已认证关联拒绝未签名后继，双向更新显示实际验证的签名者。待完成发布先持久保存完整签名字节，重试复用同一版本和签名。

本地撤销信任决定当前 profile 是否继续接受某个发布者，撤销使当前请求代次失效，最终导入和重放再次读取持久信任。逐接收人读取授权和发布者撤销接收人读权继续留在 P18。载荷保持现有明文目录传输，目录读取权限决定内容可见范围。认证 API 仅支持 Windows，其他平台保留原有未签名共享路径。

## 实际验证

执行 `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，Debug 构建退出码为 0，日志为 `build/p18c-build.txt`。

一次组合运行两组新增身份契约与两组既有关联兼容检查，连同初始化和清理共 6 passed、0 failed、0 skipped，耗时 6518 ms。四组为 `authenticatedProfilesRoundtripAndRestart`、`authenticatedTamperTrustRevocationAndPending`、`linkedProfilesBidirectionalRoundtripAndRestart` 和 `linkedConflictsRecoveryAndCancellation`。证据位于 `build/p18c-contract-20261205-193053-515523/run-result.json` 和同目录 `artifacts/sharing-contracts.txt`。

真实 CNG 密钥与签名经过独立 A/B profile 子进程往返，覆盖完整指纹配对、认证快照与关联根、双向后继更新、重启回读及完整原始 MIME 和元信息。拒绝用例包含重算摘要后的篡改、错误公钥、缺失指纹、UUID 换钥、畸形认证和关联降级。worker 结果挂起后撤销阻止本地提交，重新配对后沿原 pending UUID 恢复。认证关联根的 pending 意图在实际子进程退出后恢复，并逐字节核对原 envelope、签名和版本。

全部运行使用合成数据、独立 profile、明确 offscreen 插件路径、软件 Quick 后端和隐藏子进程。系统剪贴板通过内存边界隔离。运行后检查没有 MPaste 残留进程。17 个冻结源码摘要一致，定点 `git diff --check` 通过。真实桌面验收继续开放。

81 条新增中文译文通过 Qt `lrelease`，日志为 `build/p18c-lrelease.txt`。源码与译文清单为 `build/p18c-strings.json`，原消息保留检查由实施报告记录。全库另有存量未完成和未翻译消息，本片新增消息已全部翻译。

## 审查和验收边界

身份与密码学、事务与信任、界面与契约三组星驰 Verifier 完成首轮审查，独立 Skeptic 确认两项 P2。第 1 轮修复保留非 Windows 的明确不支持错误，并将公开身份配对输入改为限长 QLineEdit。控件限制 2048 个 UTF-16 单元，后端继续限制 2048 UTF-8 bytes。新增隐藏控件断言覆盖 setText、insert 超限截断及真实公开身份保留。

修复后 Debug 复建退出码为 0，日志为 `build/p18c-fix1-build.txt`。仅重跑两组认证业务契约，连同初始化和清理共 4 passed、0 failed、0 skipped，耗时 2896 ms。证据位于 `build/p18c-fix1-contract-20261205-194618-262506/run-result.json` 和同目录 `artifacts/sharing-contracts.txt`。17 个最终冻结源码摘要全部匹配，差异检查通过，运行后没有 MPaste 残留进程。修复没有新增译文。

独立定点复审 Spec PASS、Quality PASS，两项问题均为 ADDRESSED，修复差异没有新增可确认缺陷。事务组保持原 PASS，报告为 `build/p18c-fix1-rereview.md`。非 Windows 错误传播仅经静态控制流核对，本次 Windows 契约不构成跨平台动态验证。

实际 QSaveFile 已写临时文件后的 commit 失败、认证 publishUpdate 单独的 pending 重启、跨进程最终信任读取到内容保存之间的撤销竞态、非 Windows 分支、路径并发替换及多机器目录权限仍待独立验收。state.lock 和 imports.lock 没有构成跨进程统一授权临界区，正常使用沿用同 profile 单实例限制。私有字节缓冲尽力擦除，Qt JSON 和字符串解析的临时分配无法保证全面擦除。当前有界的最终保存/回读与身份操作仍含 GUI 同步段。界面证据主要为结构和程序化输入断言，原生窗口布局、完整创建/配对/撤销点击流程、真实剪贴板与多机网络目录未在本片运行验证。
