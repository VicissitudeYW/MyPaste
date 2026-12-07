# P15s 最新界面与看板颜色统一 Windows Release

2026-12-07 在 D:/Projects/Cpp/MyPaste 生成包含 P04w 正文 Tab 导航、P04x 详情来源字面标题、P04y 已选颜色焦点及 P07k 颜色单选修正的新 Quick Release。交付根为 build/p15s-release-20261207-r1/，便携包、项目源码包与 Qt 源码包由 release-delivery.json 关联。固定来源 HEAD 为 0647e153748bd49520b5f5f9d34bcb1b378d137f。

唯一正常入口为 ./tools/windows/package.ps1 -ToolchainRoot C:/Users/ADMIN/AppData/Local/MyPasteDev/toolchains -Parallel 8 -BuildDirectory build/p15s-release-20261207-r1。正常入口 exit0，runner记录209234 ms，隐藏 Python 宿主75088记录211410 ms并exit0。运行采用 Hidden/CreateNoWindow、先以挂起状态加入所属Job后恢复、900秒上限，实际无超时与自动重试。实际 Cache 为 Release、Quick ON、tests OFF、deploy ON，工具链为Qt6.11.2、MinGW13.1.0和CMake3.31.6。Cache副本与实际文件字节一致，摘要为f395688ed8ea6220e5ac6b19601539202790519cd98e36dbb1f422f3c11cbd71。

sourceDirty为true，sourceChanges在源码清单、打包结果和交付索引中保持一致。变化条目包括本片登记时的MEMORY和CSV、既有qml.qrc、两个暂停CSV、两份未跟踪看板文档与两个pycache目录。来源身份和1056个冻结文件在构建前后及文件核对完成时保持。冻结按实际683个tracked文件、五保护、当前CSV与五准备文件、旧P15r的305便携文件和十一根工件、P15n的17项、工具链27项及三份旧证据依赖去重。根CSV、MEMORY、正式报告及总表在文件核对结束后推进。

| 交付文件 | 字节数 | SHA-256 |
| --- | ---: | --- |
| MPaste-0.8.9-win64.zip | 27435995 | `20b2e382ec8dcd558babdb4ebb2133c1de9edaa7b8cfeca9c29eb98fb897f6f4` |
| MPaste-0.8.9-source.zip | 8309967 | `dd2b10330005761df263773914012707f79d3c4f69f03bdc4c939ced4f34928f` |
| MPaste-0.8.9-source-binding.json | 2746 | `90b9c7c2fad2fa5d0e04ab13764b59ef36c0dda85339623f782ce4a2073ebecb` |
| source-files.json | 142056 | `6ce051feb3aba779c4a620d2fd1653433d3090bc9cc65438ada79271012a7655` |
| MPaste-qt-6.11.2-source.zip | 91901540 | `082bbb668a4be54bd8b8300ba0d381b16daca7498f2e67a25add2184955195ca` |
| release-delivery.json | 11583 | `f0c8cdd1424a705ae8a57514de940c62af8cb13f67b0b6cbe2356e6806cd6f1c` |

唯一文件核对helper69084记录exit0、9048 ms，内部核对8875 ms，stdout/stderr为132/0字节。305个便携文件及ZIP逐项相同，另有135个ZIP目录项。680个项目源文件在快照与清单中集合、长度和摘要相同，源码ZIP另含根清单，共681文件项。十六个指定源码输入同时匹配当前来源、冻结记录、固定快照和源码ZIP，覆盖最近四项修正及既有设置与打包入口。137份材料和164项载荷逐项一致，材料种类为repo111、Qt12、MinGW14，Missing为空，状态为partial。

Qt四副本逐字节一致，七份供应商配置和三模块SBOM与kit、既有Qt材料和新便携包匹配。交付索引使用本轮根目录的相对路径和摘要关联三种ZIP。Qt原始结果及来源索引中的绝对路径指向P15n原采集环境，本轮核对副本和供应商关联，归档内部既有样本审计沿P15n。QtDeclarative tree-tag、完整Git tree和相同二进制重建范围继续见原报告。[Qt源码与配置报告](p15n-qt-source-and-config.md)

名义版本继续为0.8.9，两个EXE的PE FileVersion和ProductVersion均为空。主程序4139023字节、SHA-256为b387f26697fc88090d6b2e57804599b315398fd74737ef67594abce5a44dfd40，bridge3009608字节、SHA-256为4fd70f49626f984eae0af6c39c1f432fa328a3fb05548d1899adc6d5ce22999c。交付身份使用完整来源提交、固定源码清单、实际Cache和摘要绑定。

stdout包含一个AutoMoc warning块、两个AutoMoc note、四条可选Vulkan头文件提示及一块翻译状态。stderr包含32条编译warning和两条dxcompiler/dxil部署warning。编译分类为弃用15、未用函数9、未用变量3、非虚析构3、switch1及未用设置变量1，分类外十五条为Qt头文件note。原始流、行号与分类位于build/p15s/raw-diagnostics.json，摘要5cb17713edcf1de85a519fe98b03f6803a8c9095a15845af9a8e9a325f271bca。

所属Job观察到479个进程身份，全部确认退出，Job清理通过。隐藏打包宿主75088、正常入口73112和文件核对宿主69084均已退出，逐项见build/p15s/owned-processes-after.json。冻结和五保护描述文件的摘要与root初始记录一致，见baseline-after.json。原始构建、核对与产物记录位于package-process.json、package-summary.json、package-host-result.json及verification-host-result.json。

本片应用、安装及测试执行次数均为0，desktopAcceptance为not_run。最近四项定向验证沿各自报告，P04v首轮完整契约源码副本缺失，现存为摘要、说明和日志。多屏/DPI、原生拖放与真实接收格式、日常安装切换、屏幕共享及广泛模型质量继续按总表待验，许可材料整体仍为partial。P15p实际Actions依赖owner已登录页面提示，P02/EmEditor与P17c按既有三轮暂停交接保留。[P04v源码留存边界](p04v-settings-shortcut-text.md)

真实验证后的两组独立Verifier与干净上下文Skeptic均为规格PASS、质量PASS。确认新增业务或交付缺陷0项，当前证据夸大0项，未关闭审查发现0项。原件分别为build/p15s/verifier-source.md、verifier-artifacts.md与skeptic.md。来源Verifier逐项核对固定快照及十六指定输入，工件Verifier重算便携、源码、Qt关联及材料，Skeptic按列明样本独立复核结论与披露范围。

登记余项的有限核对见build/p15s/remaining-scope.md。现有清单未指定新的已确认源码缺口，后续样式按实际差异推进。真实桌面与接收应用、Actions登记、已暂停诊断、第三方环境及广泛模型质量继续按总表保留。
