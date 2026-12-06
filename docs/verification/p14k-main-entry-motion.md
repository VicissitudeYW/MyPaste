# P14k 主面板入场动效关闭即时终态

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施，基线 HEAD `d185792`。用户持续授权覆盖实施与独立审查。update_plan 调用返回 unsupported，使用根目录 CSV 保持一项 IN_PROGRESS 跟踪。

## 改动

`Main.qml` 的面板透明度和 Translate.y 改用两项独立 NumberAnimation。展示状态或共享偏好变化时先停止旧动画，同步目标，再启动或直接写终态。关闭偏好后两项立即到达当前终态，隐藏期继续调用宿主原 completeAnimatedHide。时长继续来自 QuickPanelHost 的 140 ms 常量，缓动保持 OutCubic。

完全隐藏且尚未展示时直接准备收起姿态，首次显示从该姿态播放。收起或反向唤起先停止当前进度再设置相反目标，宿主 showCycle 与原隐藏计时保持既有调用路径。

## 红绿验证

原版真实 Main.qml 的仓库外 Qt Quick Test 使用生产 140 ms 时长，两行分别在观察到入场中间态后关闭偏好，下一条断言要求 opacity=1 与 y=0。实际分别为0.9667393221574344和2.8288600583090373，且 entering 已为 false。结果2 PASS / 2 FAIL / 0 SKIP，521ms，PID71788 exit2。原 fixture、日志和 stderr 保存在 build/p14k/red，初始400ms诊断保留在仓库外审计目录。

独立契约最初使用名为 layer 的属性，与 Qt 内置 final 属性重名，编译阶段0 PASS / 1 FAIL，6ms，PID11892 exit1。改为 panelLayerItem，补齐 canMoveBoard 菜单查询桩后，首轮独立 Main 契约8 PASS / 0 FAIL，2823ms，PID22296 exit0，卡片相邻回归22 PASS / 0 FAIL，3834ms，PID38296 exit0。中间一次夹具运行PID51552亦正常退出。

首轮 Quick Debug 构建exit0，144762ms，真实宿主三组为3 PASS / 2 FAIL，42524ms，PID41740 exit2。两项失败均为首次显示的 entering=false。原因是隐藏时启用动效先启动独立动画，紧接首次显示会停在原可见终态。第二轮让完全隐藏的准备即时到收起端点，并增加启用后立即show的独立回归。

第二轮 Quick Debug 构建exit0，187791ms。最终真实源组件独立契约为9 PASS / 0 FAIL / 0 SKIP，2997ms，PID32920 exit0。七个数据行覆盖入场中关闭的两个属性即时终态与180ms稳定性、双向动效、收起中关闭的隐藏完成回调、收起反向唤起、禁用动效显隐和首次启用立即显示。独立 fixture 使用空模型及合成宿主展示输入与隐藏完成计时。

最终二进制执行 `entranceMotionNeverDelaysHideAndCanBeDisabled,dismissalMotionCanReverseBeforeNativeHide,quickScrollFadesFollowMotionPreference`，含初始化清理共5 PASS / 0 FAIL / 0 SKIP，6272ms，PID19148 exit0。真实 QuickPanelHost 的首次显示、原隐藏计时、收起反向唤起和滚动偏好传播已由这三组动态核对。结果见 build/p14k/contracts-final-run.json 及其 profile/artifacts/application-contracts.txt。

两次构建均运行 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`。日志保留既有 WrapVulkanHeaders 未找到与 MPasteWidget AutoMoc 警告。最终二进制SHA256为 D7538322730724F8C400AF0B77551CFD7DC02E12DE9708ED6B801C5F1995DB60。

独立契约运行入口为 `qmltestrunner.exe -input tests/quick/tst_mainMotion.qml -o build/p14k/mainMotion-final-results.txt,txt`。使用 Hidden 进程、QT_QPA_PLATFORM=offscreen、显式QT_QPA_PLATFORM_PLUGIN_PATH、QT_QUICK_BACKEND=software、QML_DISABLE_DISK_CACHE=1。软件后端默认关闭主面板动效，本契约沿既有C++动效契约显式覆写motionEnabled。最终独立运行stderr仅保留Qt安装缺少fonts目录提示。

## 审查与证据

两项源文件及两份README摘要在 build/p14k/review-freeze.json，Main差异在review.diff。两组独立 Verifier 均为规格和质量PASS，确认缺陷0项，分别核对生命周期与原始运行证据。Verifier A 已在最终冻结后补充核对第二轮完整构建和真实宿主结果，最终结论分别保存在 verifier-source.md 与 verifier-evidence.md。干净上下文Skeptic已独立核对两份审查、源码与原始日志，规格和质量PASS，confirm为0，结果保存在skeptic.md。三份审查均为只读。

build/p14k/process-check.json记录本片九个所属PID全部退出。protected-after.json核对原qml.qrc、P17c CSV、两篇P07a文档及tools/__pycache__既有文件摘要保持。构建包含既有保护qml.qrc的工作树来源，该路径未计入本片提交。

## 边界

动态证据使用真实QML源组件和最终应用资源包，合成数据及隔离profile，系统剪贴板与桌面整合关闭。源组件契约中的隐藏完成输入由合成宿主提供，真实宿主路径另由最终三组集成回归覆盖。实际Windows系统动画偏好切换、原生桌面、GPU/DWM、多屏和DPI仍由对应开放总项验收。终态通过实际透明度和位移属性核对，尚无视觉像素断言。红 fixture 绝对导入当前主树，原版红结果依据保存日志，修复后重跑该副本会使用当前源码。red/qml-runs.json 记录的是后续绿色源组件 PID22296/38296。进程结论限已登记九个PID，运行JSON未完整保存命令行与环境，Hidden/offscreen/software启动配置依据执行记录与本报告，无法只凭JSON重建。
