# P04h 卡片相对时间刷新

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施，源码基线为 `2e22125`。本片修复 P02d 报告已记录的驻留卡片时间刷新缺口。

## 改动

Main 维护可观察的 `displayTimeMs`，所有卡片共享一个 `cardTimeClock`。窗口可见且 `presentationVisible` 为真时每 60 秒更新，每次开始运行时立即刷新，隐藏时停止。卡片从共享显示时间计算相对时间，按刚刚、分钟、小时、天及日期分档显示。

卡片独立实例的缺省值为创建时的当前毫秒时间。主面板通过绑定传入时钟。原复制时间、身份、原始 MIME 和卡片几何继续由既有路径提供。

## 实际验证

执行 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，Quick Debug 构建 exit0。日志为 `build/p04h/build-round1.log`，本片新增代码无编译警告，构建含既有 AutoMoc、QDateTime 弃用和 P05g 计数窄化提示。

一次隐藏 offscreen/software 进程运行既有 `cardsUseTypeSpecificLayoutsAndLiteralTitles` 与 `shortCardsKeepHeaderTimeAndBodyVisible`，连同初始化和清理共 4 PASS / 0 FAIL，855 ms。新 GUID profile 为 `build/p04h/profile-f1597775839049488395af866c474d3b`，结果位于 `build/p04h/test-result.json`，PID 51984 已退出。

- 同一持久 delegate 的显示时间推进至固定复制时间后的 59、60、3599、3600 秒，实际文字依次为刚刚、1 分钟、59 分钟、1 小时。逐次核对稳定 ID、来源看板以及模型和会话中的原复制时间。
- 核对唯一时钟、默认 60000 ms 及 repeat/running。暂将同一 Timer 间隔调至 10 ms，等待真实调度更新根属性和两张既有 delegate，再恢复 60000 ms。
- 短卡组核对首次显示前停止、首次显示刷新、隐藏停止、重新展示刷新，以及同一 delegate 和原复制时间。启动刷新使用不超过 1000 ms 的预算等待正常事件循环首触发。
- 268×168 合成窗口核对刚刚和2分钟的无截断、完整可见时间。正文检查支持至少 12 DIP 可见或经合成滚动后可见，没有逐行确认第六行。主流程实际查看普通五类型卡片 `artifacts/p02c-types-light.png` 和短面板 `artifacts/p02a-short-card-body.png`。

上述 10 ms 和 1000 ms 为契约调度及等待参数，生产间隔为 60000 ms。首轮动态验证通过，没有动态修复轮次。测试启动 stderr 保留工具链字体目录提示。

六路径源码冻结与验证后哈希一致，清单位于 `build/p04h/source-manifest.json` 与 `post-test-source-check.json`。既有 `qml.qrc` 和暂停树 Main.qml 的保护核对位于 `protected-check.json`。

两组独立星驰 Verifier 与干净上下文 Skeptic 均为规格 PASS、质量 PASS，确认缺陷 0 项。报告为 `build/p04h/lifecycle-verifier.md`、`contract-verifier.md` 和 `skeptic.md`。审查没有要求重复运行或修改业务实现。

## 覆盖边界

两组验证只使用合成数据与隔离 profile。天和日期分档沿用原源码，实际推进断言覆盖刚刚、分钟及小时。隐藏停止由运行状态和隐藏后事件循环核对，周期回调通过临时缩短同一 Timer 间隔验证，未真实等待一分钟。物理多屏/DPI、原生材质、真实桌面和全局快捷键仍按原总项保留待验。

Context7 的查询额度已耗尽，契约作者和 Skeptic 以 Qt 官方 Timer 文档及官方 dev 分支 qqmltimer.cpp 核对 `triggeredOnStart` 的事件循环首触发行为。该源码辅助核对不宣称与本地 Qt 6.11.2 二进制源码逐字相同，本地行为由本片契约结果支持。
