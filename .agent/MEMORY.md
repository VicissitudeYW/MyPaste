# Active Tasks

## Paste 前端剩余差异（2026-12-12）

- [x] P04av｜接续 P04aa，定向核对大预览的整屏余差，先固定浅色、深色及短工作区合成截图，再收敛有证据的头栏/正文布局差异；保留原图懒加载、只读选择、焦点恢复与工作区夹限。普通浅色、非 Compact 预览已复用编辑气泡暖色外壳/暖白正文语义 token；Debug/Quick/Tests 构建与预览相关契约 6/0/0，见 `docs/verification/p04av-expanded-preview-surface.md`；L1 `7a977cb`。P14n 动效及 P04ap 非 DWM 材质继续后排。
- [x] P04aw｜普通浅色、非 Compact 富文本编辑气泡关闭 Popup 遮暗，保留 modal/focus 与深色、Compact、普通文本、重命名、高对比回退；Debug/Quick/Tests 构建、浮层契约 3/0/0、编辑器焦点 11/0/0，见 `docs/verification/p04aw-editor-dim.md`；L1 `329d017`（amend 前）。真实桌面与物理 DPI 未验收，P14n 动效及 P04ap 非 DWM 材质继续后排。
- [x] P04at｜Quick 默认停用 Acrylic，保留圆角表面与显隐生命周期；Debug 定向契约通过，未更新 Release。详见 `docs/verification/p04at-default-no-acrylic.md`；L1 `29c77b6`。
- [x] P04aq｜编辑气泡头栏固定为常规/Compact 32/28 DIP，正文区取得剩余高度；编辑器 11/0/0、宿主 3/0/0。详见 `docs/verification/p04aq-rich-text-editor-header.md`；L1 `fbcaf2d`。
- [x] P04ar｜卡片菜单补齐图标与操作名列，保留动作身份和顺序；定向契约 4/0/0。详见 `docs/verification/p04ar-card-menu-columns.md`；L1 `8102172`。
- [x] P04as｜菜单快捷键作用于捕获条目，Space 激活当前菜单项；定向契约 4/0/0。详见 `docs/verification/p04as-menu-shortcuts-handoff.md`；L1 `5aa350f`。
- [x] P04au｜搜索胶囊整合类型、来源和时间筛选，窄窗 Tab 可完整揭示标签；宿主 3/0/0、组件 9/0/0。详见 `docs/verification/p04au-search-filters.md`；L1 `6be69de`。
- [x] P15z｜将当前源码打包并安装为日常 Quick Release，清理本轮测试/构建/打包过程文件；桌面快捷方式与 `current.json`、安装 EXE、包内 EXE 摘要一致，旧 r4 保留。桌面视觉验收未运行，详见 `docs/verification/p15z-desktop-release-2026-12-13.md`；L1 `c2ca3a7`。

当前前端优先队列：之后复核 P04aa 其余可拆分页面差异及 P14n 动效。背景磨砂效果遵循用户决定，后续只评估非 DWM Acrylic 方案，不继续当前 Acrylic 路线。

### P04au 经验与交接（2026-12-13）

- 窄窗真实 Tab 暴露来源标签宽于固定视口的问题；现按焦点标签扩宽搜索胶囊并保留查询空间。宿主 3/0/0、组件 9/0/0；Debug 已验证，未生成 Release 或更新桌面入口。详见 `docs/verification/p04au-search-filters.md`。

### P04as 经验与交接（2026-12-13）

- Debug/Quick Tests 构建 exit 0；私有桌面定向契约最终 4/0/0，8277 ms，日志 `build/p04ak/run-768de87bfa624c7092c2be2bb0975fae/profile/artifacts/application-contracts.txt`。F2、Ctrl+E、Ctrl+Z 均激活唯一 Shortcut、关闭菜单，并验证目标身份和焦点恢复；Space 在浅深主题均触发当前菜单项并打开富文本编辑器。
- 前序快捷键失败是契约错误：`int` 键值让 `QTest::keyClick` 命中字符重载，诊断日志键值为 49（字符“1”）；类型改为 `Qt::Key` 后发送真实 F2。Space 夹具已先 `saveItem()` 再检查可重读的 `canEditRichText`。不再据旧错误更换 Shortcut 所属位置；未更新日常 Release 或桌面入口。

## Paste 面板圆角材质原型（2026-12-12）

- [x] P04ak–P04ao｜验证独立圆角背景 HWND、扩展帧移除、HRGN 重提交、System Backdrop 与 NoBackdrop 对照。原生契约通过，但用户目视确认 Accent 和 System Acrylic 仍出现直角块，决定停止当前 DWM Acrylic 路线。`-WithoutAcrylic` 会隐藏背景 HWND；`-NoBackdrop` 预览未形成目视结论。日常 Release/桌面入口未更新。完整诊断见 `docs/verification/p04ak-rounded-material-diagnosis.md`。

后续若继续磨砂效果，仅评估非 DWM Acrylic 的自绘/合成路线，不重开当前 DWM 试错，除非用户重新要求。

- [ ] P04ap｜后续评估非 DWM Acrylic 的圆角磨砂实现方案，先比较应用自绘/合成的可行性、性能和桌面采样边界，再决定是否制作原型；当前仅登记，不在本轮实施。

> 更新于 2026-12-13（P15z 日常 Quick Release 更新与过程文件清理）。长期架构见 `.agent/patterns.md`；历史切片总表见 `docs/superpowers/plans/2026-12-06-paste-remaining-slices.md`。本文件仅放当前交接与 L1 索引，历史切片细节回正式报告、提交和原始日志核对。

## 当前工作区与用户决定

- 实施根 `D:/Projects/Cpp/MyPaste`，分支 `codex/p01-windows-isolation`；旧 C 盘 P05g 隔离树按原状态保留，以 D 盘主工作区为准。
- 用户要求尽快收尾并已授权 de-entropy 全局重构；DE01–DE05 已完成，旧前端切片保持暂停。当前切片在 `codex/p01-windows-isolation` 主工作区独立提交；下列旧项只作交接，不自动续做。
- 最近前端收尾：P03l/P03o/P03p/P03m 已完成各自批准范围，P03j/P03k/P04z 为前序基线；这些完成状态不代表官方逐像素等价或整体验收。
- P04ac 非 Compact 普通浅色富文本编辑气泡已完成定向原型并部署到日常 Quick Release：当次版本 `20261210-160004-e4a322e00b80-a5eebd12498e405e9ec8ba17a198495f`，SHA-256 `E4A322E00B80FBB228DBD91312573907742256F3FD1A8FB60729DBC792EB7E34`，当次桌面快捷方式已核对指向此版本并传入 `--ui=quick --show`。上一版本保留；隔离 Release 启动 19 个 Qt 模块均来自包内。原型截图和部署记录见 `docs/verification/p04ac-rich-text-editor-bubble.md`；日常实例未启动，DWM Acrylic、GPU 阴影及物理 DPI 仍未验收。
- 历史 Quick Debug 基线 P03m r5：exit0、252768ms、有效 x64 MZ/PE；组件 37/0、6/0、22/0，宿主视觉 11/0、输入 9/0，普通浅色同前序截图 0 变化像素。696 源码冻结与六项保护保持，登记进程退出，独立审查 PASS；证据 `build/p03m/approved-20261208/`。当前主面板 Debug 见下方 P03s，未发 Release。
- 本地日常 Windows Quick Release 当前为 P15z：版本 `20261213-064705-97e9fcb6dd6f-be2755e4b2234988a009c617b456849a`，源码 HEAD `f231e13`，SHA-256 `97E9FCB6DD6F1440A72F17728E90FDFE7D3DF305BA4985AFD44CA0144569C00C`；桌面入口、current.json、安装 EXE 与包内 EXE 已核对一致，参数为 `--ui=quick --show`，旧 r4 保留。安装时 PID `29556` 仍运行旧版本，未启动、退出或重启日常实例；用户正常退出后下次点击桌面快捷方式将载入新版本，真实 DPI 和视觉验收仍待完成。交付记录见 `docs/verification/p15z-desktop-release-2026-12-13.md`；许可材料状态 partial。
- P15x/P04aj/P03aa/P03ab 最终已安装 Release r4：版本 `20261211-130255-fd7c4060ea3c-a356a67605eb469d91d288a6a93aaab1`，SHA-256 `FD7C4060EA3C7BFBF766A2652DDA9EB74D8E487001C16A7000F868B8E0EAED7C`；当前入口 `--ui=quick --show` 已逐字节读回对齐。版本链保留已安装 r2、P15w 与 P15v 回滚。r2 项目源码 ZIP 有一行旧字体策略文案，r4 从提交快照重打包后已更正。私有桌面 8 秒 smoke 中 19 个 Qt 模块全来自包内，测试结束仅终止本轮 PID 15276；日常实例未运行或操作。许可材料仍 partial，DWM 桌面目视仍 not_run，详见 `docs/verification/p04aj-p03aa-p03ab-feedback.md`。
- P18 同步、共享、配对及后续加密/撤权范围已于 2026-12-06 取消，专用源码/入口/设置/契约已移除；旧报告只供历史追溯。

### P15z 经验与交接（2026-12-13）

- 安装器切换 `current.json` 与桌面快捷方式时不会热更新运行中的实例；`RequiresRestart=true` 只能交给用户下次正常退出后生效，核对时应同时记录新入口和旧 PID 路径。
- 过程清理按报告引用保留两组 P04av 关键截图、契约日志和 `run-contracts.ps1`，删除完整构建树、旧基线、临时 profile、Release staging 与技能状态目录；未触碰安装当前/回滚版本、用户数据或日常进程。

## Paste 面板第三轮实机反馈（2026-12-11）

- [x] P04aj｜修复圆角外直角残影：Quick 自绘窗口关闭原生非客户区阴影，Windows 入退场取消 QML 表面整体位移，避免原生 region 错位；私有桌面圆角/DWM/窄窗契约 5/0/0，DWM 最终桌面像素仍须用户重开后观察。
- [x] P03aa｜卡片正文沿用宿主实际解析的苹方字体与 Medium 字重，移除单独的 Segoe UI 覆盖；QML 卡片 41/0/0、宿主字体契约通过。
- [x] P03ab｜参考 MyDockFinder 的 Shell 256px 缓存证据，为旧历史补足正在运行 DeepSeek Harness 的真实 EXE 高清帧升级；仅精确像素匹配、仅显示缓存，不改历史文件。
- [x] P15x｜最终 Release r4 及源码 ZIP 均包含已修订字体说明；桌面入口、安装记录和包内 EXE 摘要一致，保留 r2/P15w/P15v 回滚。定向测试与隔离 smoke 通过；日常实例未运行或操作。最终 DWM 目视、物理 DPI 和许可完整度仍未验收，详见 `docs/verification/p04aj-p03aa-p03ab-feedback.md`。

## 过程文件与旧版本清理（2026-12-11）

- [x] C02｜移除 4 个无状态链引用的旧版本、3 个完成的隔离 profile 和 191 个可再生成构建目录；归档并校验 225 份诊断材料，共净释放约 14.1 GiB。保留 5 个受管版本及安装状态链、当前/回滚 EXE、桌面入口、关键构建和未完成任务证据；54 个原工作区文件按原字节恢复。未启动日常应用或运行构建/测试；后续复用清理过的构建目录需重新配置。详见 `docs/verification/c02-artifact-cleanup-2026-12-11.md`。

## Paste 面板三项视觉反馈（2026-12-11）

- [x] P04ai｜Windows 唯一圆角 panelSurface 铺满 HWND，移除原生窗口内外围留边；Qt mask 与 GetWindowRgn 边界及圆角探针通过。非 Windows 保留留边；契约不等同 DWM 最终像素验收，详见 `docs/verification/p03y-p03z-p04ai-visual-feedback.md`。
- [x] P03y｜移除真实来源/记事本回退图标的额外白色底衬，透明中心像素契约通过；原图自身的白色像素保持原样，不改历史与来源数据。
- [x] P03z｜卡头直接使用实际就绪图标主色，记事本 URL/取色共用一份缓存并完整透传。组件定向 5/0/0、两个 Windows 宿主方法 4/0/0；旧 baseline 字体预期修正后通过，已随 P15w Release 交付。
- [x] P15w｜三项视觉反馈已打包并安装到日常 Quick 版本目录，安装入口与 EXE 哈希读回一致，保留前版回滚；隔离启动与独立交付核对通过。此前隔离的无关文件按原样恢复，保留 stash 作为安全副本；日常桌面材质和物理 DPI 待用户目视。

## 当前用户指定切片（2026-12-10）

- [x] P03t｜卡片右上角应用图标不中断：保留真实来源图标；文本/富文本缺图时显示本机记事本图标，其余状态用随包类型图形兜底。隔离 Debug/Quick、宿主 5/0/0、QML 3/0/0 与启动 smoke 均通过；来源名称、历史文件及 MIME 保持原值，见 `docs/verification/p03t-source-icons.md`。

- [x] P03n 材质前景｜普通浅色面板的投影只画在外侧；实机 D3D11 两处内侧 RGBA 从 (225,213,199,195) 到 (242,230,214,180)，明暗合成对照及可见桌面观察入口见[材质记录](../docs/verification/p03n-panel-material.md)。L1 `abc2a45`（回填 amend 前）。

- [x] P03r｜主面板真实来源图标：Windows 只复制借用图标的像素；普通浅色非短卡、非色值卡的就绪图标使用沿外圆角收口的卡身色底衬。Debug/Quick 和一个定向宿主用例通过，普通浅色变化限五个图标槽；见 `docs/verification/p03r-source-icons.md`；L1 `bd11ecc`（回填 amend 前）。
- [x] P03s｜普通浅色图片卡一体化：缩略图从卡头铺到下圆角，叠加已知原图尺寸，展开仍读原分辨率。四模式像素对照仅普通浅色照片正文变化；[截图与验证](../docs/verification/p03s-photo-card.md)，L1 `eba270c`（回填 amend 前）。原生 Acrylic、投影与真实 DPI 仍归 P03n。

- [x] P03q｜Paste 主面板一体化视觉原型：暖色透明面板与卡片统一暖白卡体只限普通浅色主界面；使用 Windows 系统来源图标和固定原创照片夹具，并断言真实来源图标显示、通用回退隐藏。Debug/Quick 构建与四模式隔离契约通过；真实 Windows Acrylic 模糊、硬件投影和物理 DPI 未验收，见 `docs/verification/p03q-paste-panel-prototype.md`；L1 `b049452`。

## Paste 面板复刻完善切片（2026-12-11）

- [x] P04ad｜Quick Acrylic 保留材质调用并关闭整窗 DWM 扩展帧，避免与 QML 外沿叠成双框；横向滚动条外置到卡片下方，固定预留 12 DIP，窄窗契约同时检查不相交及处于卡片下方。Debug/Quick 构建和 `quickPanelCapturesFixedLightDarkAndNarrowLayouts` 3/0/0，无 QML 警告；原生 DWM 外观仍待实机目视，见 `docs/verification/p04ad-panel-outline-scrollbar.md`。
- [x] P04ae｜移除工具栏“新建文本”和“Paste Stack”按钮，保留看板加号、看板菜单新建文本与 Paste Stack 管理，以及卡片菜单入队行为；同步搜索宽度、焦点顺序和定向契约。Debug/Quick 构建通过；宿主契约 6/0/0、工具栏焦点 28/0/0、搜索宽度 38/0/0；独立 Verifier 与 Skeptic 均 PASS。详见 `docs/verification/p04ae-toolbar-actions.md`；L1 `e0f53ea`。
- [x] P04af｜降低普通浅色主面板前景色层的不透明度，保留暖色 RGB 与既有主题门控；Debug/Quick 构建通过，定向宿主契约的新颜色断言通过，但方法随后在无关的列表底部几何断言失败；独立审查确认失败与 alpha 无关。真实 Acrylic 观感留待本机目视，见 `docs/verification/p04af-acrylic-surface-opacity.md`。
- [x] P03u｜提高卡片真实来源应用图标清晰度，窗口消息、窗口类及 EXE 候选统一选择像素面积最大的图；Quick 按显示器 DPR 请求像素，历史载入上限为 128×128。Debug/Quick 构建通过，隔离来源图与卡片契约 4/0/0；普通模式既有底部几何断言失配后使用项目基线模式验证本片断言。缺图回退、来源名称及 MIME 保持不变，报告 `docs/verification/p03u-source-icon-resolution.md`。
- [x] P03v｜卡片头颜色轻度参考真实应用图标强调色，保留文本对比、无图标旧配色、色值卡及高对比路径；C++ 模型/通知定向契约 55 PASS，QML 卡头混色/前景定向契约 40/0/0。宿主契约命中本片断言后在既有 `cardBottomInset` 几何断言失败，不计作整项通过。详见 `docs/verification/p03v-icon-accent-card-headers.md`。
- [x] P03w｜Quick 面板主窗口字体字重改为 Medium，沿用本机苹方优先及系统回退，不分发字体；定向字体契约 3/0/0，Widgets 全局字体未变。
- [x] P04ag｜Windows 全局快捷键改为 Win+Alt+V；仅迁移旧默认 Ctrl+Win+Shift+V，自定义快捷键保持不变。隔离 profile 覆盖默认、迁移和自定义保存，命令退出码 0。
- [x] P15u｜隔离 Release/Quick 包 `passed=true`，安装版本 `20261210-220156-5169153743ff-d45107125f894f4a8c4fc7f5b4fc1bba`；桌面快捷方式 `--ui=quick --show` 与 `current.json` 指向一致，SHA-256 `5169153743FF3ED838267DB7D89675353261A4B2BF182E91E2777DB3950693A2`。旧版本 `20261210-160004-e4a322e00b80-a5eebd12498e405e9ec8ba17a198495f` 保留回滚，安装器 `RequiresRestart=true`；未启动或关闭日常实例。详见 `docs/verification/p15u-paste-panel-refresh.md`。

## Paste 面板实机反馈（2026-12-11）

- [x] P03x｜EXE 主图标组原生最大帧与历史 64px 内精确匹配升级，仅作用于 Quick 内存显示缓存；历史负载 256px，名称、MIME 与文件不变。三组定向契约内图标方法通过；细节见 `docs/verification/p03x-p04ah-panel-secondary-feedback.md`。
- [x] P04ah｜Quick Windows HWND region 随 `panelSurface` 圆角更新，关闭 Quick 的 DWM 重复圆角/边线。Windows 定向契约含原生 `GetWindowRgn` 验证；Release/Quick 已部署，入口与 SHA-256 对齐。DWM 合成与物理 DPI 待日常重开目视；入退场 Translate 期间遮罩短暂不随动。

## 架构降熵任务池（2026-12-09）

- [x] DE01｜共享层单向依赖：模型、checked 看板操作和发布控制器归 app，声音/目录监听归 utils；迁完 Widgets/Quick/测试调用方并删除旧路径，构建时守卫 app 不依赖宿主目录。
- [x] DE02｜Quick 检索状态所有权：内嵌搜索类提为独立模块，缓存/计时器/取消代次归同一对象；26个方法保持原逻辑，删除旧实现，宿主保留接口别名。
- [x] DE03｜Quick application contracts 按七个责任域拆分实现，保留单个 QTest 类、172 个槽顺序、17 个 `_data` 配对、筛选和单一报告输出；移除不再需要的 MinGW big-obj 设置。Debug/Quick/tests 构建与七分区契约通过，单项 offscreen 设置几何断言仍有环境差异；见 `docs/verification/de-entropy.md`，L1 `9f2ee3d`。
- [x] DE04｜以 `ClipboardBoardSession::service()` 迁移 `ClipboardApplication` 的 6 处调用并删除会话层未使用别名；保留 `ScrollItemsWidget` 的同名适配接口。全库搜索剩余引用均为 Widgets 适配接口；Debug/Quick/tests 构建通过。详见 `docs/verification/de-entropy.md`；L1 `34ec518`（amend 前）。
- [x] DE05｜移除 `QuickPanelHost` 对 `QuickBoardSearchFilter::SearchPeriod` 的类型别名和三个周期常量转发；宿主及四个契约文件改用搜索模型枚举，QML 的 `int` 接口和值 `0/1/2` 保持不变。当前 Quick、测试和应用代码无旧宿主别名引用，Windows Debug/Quick/tests 构建通过；见 `docs/verification/de-entropy.md`，L1 `f94ac70`（amend 前）。

### DE04 经验与交接（2026-12-13）

- `ClipboardBoardSession` 的 service 唯一访问器为 `service()`；同名 `ScrollItemsWidget::boardServiceRef()` 是仍在使用的 Widgets 适配接口，不能按字符串名称一并删除。六处应用层调用已迁移，行为与服务所有权不变；构建通过。详见 `docs/verification/de-entropy.md`。

### DE05 经验与交接（2026-12-13）

- 搜索周期由 `QuickBoardSearchFilter::SearchPeriod` 唯一定义；`QuickPanelHost` 只在 QML 边界转换为既有整数接口。迁移 C++ 契约常量时应引用模型枚举，不改变 `0/1/2` 数值或 QML 元对象签名；Debug/Quick/tests 编译通过，未运行行为测试。详见 `docs/verification/de-entropy.md`。

### [待人工确认]

- Paste Stack 目前只把十六进制文本识别为颜色，普通卡片还识别 `rgb()/rgba()`。若希望 Stack 与普通卡片对文本颜色语法保持一致，复用 `ColorCardBody` 解析器会改变 Stack 当前展示行为；先确认期望范围再实施。`ContentClassifier` 的持久化和类型分类语义不同，保持独立。

## 前端复刻原型切片（2026-12-09）

- [x] P04ab｜隐私设置页浅色视觉原型：以 `build/p03j/references/official-privacy.png` 为布局参考，调整 Privacy 页留白、暖色分组面板、说明层级与忽略应用输入框；复用现有设置行为，不重做全局设置壳。原图是营销合成图，Windows 原生材质、真实 DPI 与像素级验收留待后续。
- [x] P04ac｜富文本编辑气泡整体样式：非 Compact 普通浅色富文本编辑采用 Paste 参考的暖色半透明外壳、暖白正文区与无常驻灰底格式图标；深色、Compact、高对比及编辑/保存行为保持原样。焦点 10/0/0、浮层宿主 3/0/0；已部署本地日常 Quick Release，旧版本保留回退。DWM Acrylic、GPU 阴影和物理 DPI 仍待实机验收，见 `docs/verification/p04ac-rich-text-editor-bubble.md`。实现 L1 `8a101e0`（本次 amend 前）。
## 暂停、阻塞与未验收

- [ ] P03n｜活动桌面上 Windows Acrylic 的背景模糊仍待目视：私有桌面无法还原校准色，不以 GPU 前景代替 DWM 结果。真实多显示器/DPI、唤起与焦点恢复继续暂停。
- [ ] P04aa｜预览、编辑、菜单与设置的整屏样式剩余差异；P04z 已完成其批准范围，总项 P04 仍开放。
- [ ] P14n｜整体显隐、选择、滚动动效视觉收敛；P14 总项的固定机器综合性能矩阵与真实交互仍待验收。
- [ ] P02｜EmEditor 焦点跳至菜单栏、关闭后不恢复，用户要求暂不复测；原生等待取消短锁诊断三轮未收敛。当前配置快捷键 `Ctrl+Win+Shift+V`，物理按键未确认；见 `docs/verification/p02-qml-adapter.md`。
- [ ] P17c｜当前文本框查找的窄窗焦点/可见性三轮未收敛，禁止无新方案第四轮。未提交业务源码、24 路径快照及最终证据留在 `C:/Users/ADMIN/.codex/worktrees/p17c-handoff/MyPaste`；最终 Debug exit0，context 2/1/0、19166ms，`LocalWritingContracts.cpp:453` 失败，UI-01 未关闭；见 `docs/verification/p17c-current-application-context.md`。
- [ ] P15p｜Actions 工作流登记阻塞：已非强制推送 `03ff112455f2b6cc2405812707961c039ec7b724` 至 origin 同名开发分支并读回；dispatch 404、单工作流 enable 404、仓库 enabled=true 重设 204 后仍零工作流/零运行，三种有限恢复已停止。
  - master 有合法 `workflow_dispatch` 文件；owner 已登录页面的首次启用门禁待核。根目录 `P15p 实际Actions联验 TO DO list.csv` 第二步保持 IN_PROGRESS；恢复登记后才可派发及核验真实 run、Windows/Ubuntu job 与下载产物，独立审查 PASS 只覆盖阻塞交接。见 `docs/verification/p15p-github-actions-registration.md`。
- P15 总项：日常安装切换、真实 Actions、完整许可/资源出处/对应源码义务与原生桌面体验仍开放，材料状态 `partial`；既有本地打包与源码核对通过不能升级为上述完成结论。
- P05/P07/P09：系统拖放接收、取消后重拖及 Paste Stack 接收顺序待桌面验收；P06/P08/P10：真实搜索交互、目标程序接收、编辑格式与资源边界仍按各报告保留。
- P11：英文单图、固定清晰中文/混合图片与倾斜词框保存恢复已有定向通过；其他语言、复杂图片、原生选择器、焦点恢复及真实桌面质量待验。
- P13：GNOME Shell 51、Windows 捕获排除与屏幕共享程序联验待验。P16：官方 SDK 与正式包普通入口已有受控通过，其他第三方产品、跨用户端点及 Unix 权限待验。P17：固定中英文相关推荐通过，广泛质量、资源与屏幕上下文仍未全面验收。

## 经验与交接边界

- P04ak 可见样例（2026-12-11）：后台启动上下文没有可用的前台 HWND，候选筛选阶段也未找到可用遮挡窗口；改为使用屏幕几何后，Qt 能创建样例 HWND，但 CUA 仍不枚举该 HWND。只编译/运行探针不足以验证 DWM 合成像素；需要下一轮从真实交互桌面启动，且只截合成绿色校准区。日志 `stillCovered` 在 null 前台时不可作视觉证据。

- P03n：完整黑色投影会透过半透明面板内部；同一块空白的 GPU RGBA 比仅查 QML 底色更有用。观察 DWM 先核对背景标记，不能用独立窗口前景代替合成像素。

- P03s：软件渲染要等缩略图实际画完再隐藏 Fit 预览；仅断言组件 Ready 或布局坐标不能证明照片可见。尺寸标签独立于完整图片查询缓存，轻载和加载后都不拿缩略图尺寸填充。

- P03r：截图夹具现在经不可见 HWND 两次调用生产取图，不把直接从 EXE 读取图案当成整个采集路径的验证。未改旧历史；真实第三方窗口、Acrylic、投影和物理 DPI 未验收。

- P03q（2026-12-10）：暖色必须留在 `mainPanel*` token，避免编辑器/预览共享表面变色；离屏软件截图不能证明 Windows Acrylic 模糊和硬件投影。固定原创海岸照片与真实来源图标经隔离契约验证，真实桌面材质、投影及 DPI 仍待单独验收，详见 `docs/verification/p03q-paste-panel-prototype.md`。
- P04ac（2026-12-10）：浮层外观门控同时检查主面板主题布局与编辑器自身 Compact 几何；仅看主面板布局会让短编辑窗口误用普通浅色样式。更新后的常规浅色、深色及短窗帧见 `build/p04ac/profile-review-r2/artifacts/`，原生 Acrylic、投影和 DPI 仍待验收。
- P03t（2026-12-10）：系统记事本图通过根属性注入卡片，加载失败/类型图形持续兜底；审查中“未接通 URL”属误报，QuickPanelHost→Main.qml→卡片链已复核。沙箱内宿主契约的 Qt 临时目录无写权限，须走获准隔离执行路径复跑（5/0/0）；离屏截图只证明图标呈现，不证明桌面材质或 DPI。
- DE01（2026-12-09）：共享模型/checked 操作/发布状态机归 app，声音/目录监听归 utils；构建时直接 include 守卫与14条正反探针防回流。Debug+Quick+tests、CTest3/3、35方法59/0通过，完整36方法与基线同75/2（两条菜单空焦点）；独立审查PASS，详见 `docs/verification/de-entropy.md`。
- DE02（2026-12-09）：QuickBoardSearchFilter 独占检索条件、缓存、单在途取消状态和 SearchPeriod；宿主类型/常量别名不增加第二套状态。Debug0、35方法59/0、36方法与原基线逐条同75/2、CTest3/3及两组Verifier+干净Skeptic通过；Focused排除完整定位方法，原菜单焦点和DE03未解决，详见同一报告。
- DE03（2026-12-13）：Quick application contracts 保持单一元对象和运行入口，172 个槽实现分成七个 TU；Debug/Quick/tests 构建通过且不需 big-obj，七分区 9/0/0，定向注册顺序与基线一致。当前 Qt 6.11.2 offscreen 下设置快捷键几何单项仍失败，未证明为拆分回归，详见 `docs/verification/de-entropy.md`；L1 `9f2ee3d`。
- P04ab（2026-12-09）：Privacy 卡片使用页面专属暖色样式，应用排除仍用原逗号分隔读写和 editingFinished 保存；Quick Debug r2 exit0，两个既有设置契约 4/0/0。浅深原型图在 `build/p04ab/run-a00baa2c0ef54a7b8d7e6da8f5ec51a9/profile/artifacts/p04z-light-settings-page-3.png` 与对应 `p04z-dark-settings-page-3.png`；offscreen/software 只核对布局可见性，不代表真实 DPI 或逐像素验收。

- 测试使用合成数据、独立 profile/TEMP、Hidden/offscreen/software 路径，结束只关闭本轮登记进程。禁止占屏、物理输入、触碰真实剪贴板、清空真实历史/配置，以及启动、退出或覆盖日常应用/根目录已有 `MPaste.exe`。
- 原有 `qml.qrc` 改动、P15p/P17c 根 CSV、P07a 未跟踪方案及缓存不属于本次范围；不批量暂存、清理或重置。未完成切片的源码、夹具、日志与冻结副本保留在各交接树，清理授权以 C01 及原报告为准。
- 保持 `.mpaste` 兼容、原始 MIME、懒加载、稳定 ID 和敏感过滤；UI 留在主线程，磁盘 I/O 遵循服务分层。按完整来源身份操作，不用跨板裸 ID 恢复；模型/磁盘版本按精确字节核对，成功通知后重新定位可能已重建的模型。
- Windows offscreen 同时指定平台插件路径，构建走既有脚本注入匹配 Qt/MinGW PATH；QSaveFile 替换前关闭源读句柄，失败保留原数据。
- P03p 最小编译探针确认过沙箱管道拒绝，获准路径构建通过，但未证明 PATH 是旧阻塞的唯一根因。P03m 构建中断可留下坏 EXE，随后增量 exit0 仍不足以验收；必须核对真实链接、有效 PE 与实际宿主。观察器“内存不足”的根因未证实，不能归为 CIM 唯一原因。
- 构建、组件、宿主、截图与真实桌面是不同证据；分轮通过不得写成同一最终二进制全量通过。字体告警单独披露；P03p 的 133 条生命周期/null QWARN 未逐条证明存量，不能统称旧警告。
- 官方全深色整屏参考不足；普通深色 15/19、Compact 16/20 等字阶属工程选择。P03o 换行/字宽等残差仍在报告，P03m 短图片标题遗漏已修复，不再列作待办。原生材质、实际 DPI、物理输入与日常 Release 视觉验收仍未完成。

## 历史决策与踩坑索引（L1）

> 近期条目使用最近 15 次日志中的最终提交；更早细节统一锚定已提交的完整记忆 `b384730:.agent/MEMORY.md`，其中旧 amend 前哈希只作历史线索。按需回 L2，不复制整段日志。

- [2026-12-11] C02 过程文件及旧版本清理：移除无引用版本、完成的 smoke profile 和旧构建中间产物，归档 225 份诊断记录 → L1 `67f4f48`（回填 amend 前） | `docs/verification/c02-artifact-cleanup-2026-12-11.md`；净减少约 14.1 GiB，保留 5 个受管版本及回滚版。
- [2026-12-11] P03y/P03z/P04ai/P15w 透明来源图标、实际就绪图标主题色与 Windows 单一圆角外沿，已安装日常 Quick Release → L1 `a8d3282`（交付记录回填 amend 前） | `docs/verification/p03y-p03z-p04ai-visual-feedback.md`；组件5/0/0、私有桌面宿主4/0/0、两组Verifier与干净Skeptic通过；安装哈希 `023CB1C3ED47B59674E6C42F664772EF379C05FC381DB6FD4B2A8BF8BAF2CB10`，独立入口核对通过；DWM最终观感仍待目视。
- [2026-12-11] P04ac 本地 Quick Release 安装到日常版本目录、切换桌面快捷方式并清理临时测试构建 → commit `3887a34`（本次 amend 前） | `docs/verification/p04ac-rich-text-editor-bubble.md`；SHA-256 `E4A322E00B80FBB228DBD91312573907742256F3FD1A8FB60729DBC792EB7E34`，旧版本仍保留，日常实例未启动。
- [2026-12-11] P04ad Quick 单一外沿和外置横向滚动条 → commit `ac63931` | `docs/verification/p04ad-panel-outline-scrollbar.md`；窄窗布局契约 3/0/0，DWM 实机验收未执行。
- [2026-12-12] P04ar 卡片菜单线图标与操作名列 → L1 `8102172` | `docs/verification/p04ar-card-menu-columns.md`；保留动作身份和顺序，定向契约 4/0/0。
- [2026-12-13] P04au Paste 搜索筛选栏整合与窄窗焦点揭示 → L1 `6be69de` | `docs/verification/p04au-search-filters.md`；宿主 3/0/0、组件 9/0/0；已随 P15z 安装桌面 Release，目视验收待进行。
- [2026-12-13] P04av 展开预览普通浅色表面与编辑气泡暖色一致 → L1 `7a977cb` | `docs/verification/p04av-expanded-preview-surface.md`；预览相关契约 6/0/0，深色/Compact 回退保持，真实桌面与物理 DPI 未验收。
- [2026-12-13] P04aw 浅色富文本编辑气泡关闭 Popup 遮暗 → L1 `329d017`（amend 前） | `docs/verification/p04aw-editor-dim.md`；浮层契约 3/0/0、编辑器焦点 11/0/0，截图确认主面板由压暗灰恢复暖色，真实桌面与物理 DPI 未验收。
- [2026-12-12] P04at Windows Quick 常规路径停用 Acrylic → L1 `29c77b6` | `docs/verification/p04at-default-no-acrylic.md`；已随 P15z 安装桌面 Release，原生桌面观感待目视确认。
- [2026-12-13] P15z 当前源码 Release/Quick 安装与过程文件清理 → L1 `c2ca3a7` | `docs/verification/p15z-desktop-release-2026-12-13.md`；安装哈希 `97E9FCB6DD6F1440A72F17728E90FDFE7D3DF305BA4985AFD44CA0144569C00C`，快捷方式参数 `--ui=quick --show`，旧 r4 保留，PID `29556` 未被操作，桌面视觉验收待用户重开。
- [2026-12-11] P04af 普通浅色常规面板 alpha 由约 72% 降到约 62%，保留暖色 RGB 与主题门控 → L1 `c6cc602`（amend 前） | `docs/verification/p04af-acrylic-surface-opacity.md`；构建通过、契约目标断言通过，后续独立几何断言失败且与颜色无关；DWM Acrylic 未实机目视。
- [2026-12-11] P03u Windows 来源图标从窗口消息/类及 EXE 资源统一取最大像素候选，历史轻载上限 128×128、Quick 按屏幕 DPR 请求 → L1 `cb063cd`（amend 前） | `docs/verification/p03u-source-icon-resolution.md`；最终隔离契约 4/0/0，离屏测试不等同物理 DPI 目视。
- [2026-12-11] P15u Paste 面板七项样式收敛、Release/Quick 安装并切换桌面入口 → L1 `db82253`（amend 前） | `docs/verification/p15u-paste-panel-refresh.md`；安装 SHA-256 `5169153743FF3ED838267DB7D89675353261A4B2BF182E91E2777DB3950693A2`，旧版保留；DWM、物理 DPI 与真实热键未验收。
- [2026-12-11] P03x/P04ah 二次反馈：提高来源图标实际分辨率、消除 Acrylic 双外沿；验证并部署 Release/Quick → L1 `0e69684` | `docs/verification/p03x-p04ah-panel-secondary-feedback.md`；SHA-256 `65403D2FB351F8D9F002E2907D3671DA3EE3141A0B364FE80CA6E2E3BA10B433`；P15u 回滚保留，桌面 DWM 目视待重开。
- [2026-12-11] P04aj/P03aa/P03ab 关闭直角残影、恢复苹方优先卡片正文并补足 DeepSeek Harness 高清候选；r4 Release 与源码说明一起安装 → L1 `ace5e02`（本次指针回填 amend 前） | `docs/verification/p04aj-p03aa-p03ab-feedback.md`；EXE SHA-256 `FD7C4060EA3C7BFBF766A2652DDA9EB74D8E487001C16A7000F868B8E0EAED7C`；r2/P15w/P15v 回滚保留，DWM 最终观感仍待用户重开目视。
- [2026-12-10] P04ac 非 Compact 普通浅色富文本编辑气泡整体表面与工具栏收敛，深色/Compact/高对比回退原样 → commit `8a101e0`（本次 amend 前） | `docs/verification/p04ac-rich-text-editor-bubble.md`；离屏结果不代表 DWM Acrylic、硬件阴影或物理 DPI 验收。
- [2026-12-10] P03t 卡片真实来源图标、记事本显示替代和类型图形兜底 → commit `14d4ffe`（回填 amend 前） | `docs/verification/p03t-source-icons.md`；系统图标只影响展示，隔离 TEMP 写入失败须走获准执行路径。
- [2026-12-09] P04ab Privacy 页浅色原型与双主题预览 → commit `54c3c2b` | `widget/README.md`、`build/p04ab/run-a00baa2c0ef54a7b8d7e6da8f5ec51a9/profile/artifacts/`。
- [2026-12-09] P03m Compact/深色收尾、坏 PE 与恢复记录 → commit `b384730` | `docs/verification/p03m-compact-dark-style.md`。
- [2026-12-08] P03p 普通浅色外描边/裁剪所有权、精确构建与宿主契约命令 → commit `f965dc0` | `docs/verification/p03p-light-selection-outline.md`。
- [2026-12-07] P03o 普通浅色正文 inset、排版残差 → commit `a800ef4` | `docs/verification/p03o-light-card-polish.md`。
- [2026-12-07] P03l 官方参考固定、统一尺度与普通浅色基线 → commit `d93569e` | `docs/verification/p03l-light-reference-alignment.md`、`docs/verification/p03l-pixel-reference-baseline.md`。
- [2026-12-07] P03k 普通约 256/Compact 约 196 DIP 卡片、Fit 与类型布局 → commit `7e95c60` | `docs/verification/p03k-card-layout-and-scale.md`。
- [2026-12-07] P04z 浮动编辑/预览、菜单与设置 → commit `3f63ea4` | `docs/verification/p04z-floating-surfaces-and-settings.md`；r3 夹具失败与相邻分轮记录保留。
- [2026-12-07] P03j 面板比例、导航与双行卡头 → commit `654c6f9` | `docs/verification/p03j-paste-panel-and-cards.md`。
- [2026-12-07] P15t 普通打包入口/Actions 接入 Qt 源码、三 ZIP/七工件 → commit `3cf59c0` | `docs/verification/p15t-ordinary-qt-source-delivery.md`；实际 Actions 及许可 partial 仍开放。
- [2026-12-07] P15s 四项界面修正统一 Release → commit `3196861` | `docs/verification/p15s-current-ui-release.md`。
- [2026-12-07] P07k 看板颜色重复激活保持单选 → commit `0647e15` | `docs/verification/p07k-board-color-exclusive-selection.md`；关闭 P04y 登记的单选候选。
- [2026-12-07] P04y 已选看板颜色键盘焦点 → commit `b017922` | `docs/verification/p04y-board-color-keyboard-focus.md`。
- [2026-12-07] P04x Widgets 详情来源标题 PlainText → commit `589e5c7` | `docs/verification/p04x-details-literal-source-title.md`。
- [2026-12-07] P04w 正文 Tab 保留草稿与焦点导航 → commit `2b5251f` | `docs/verification/p04w-item-editor-tab.md`。
- [2026-12-07] P15r 设置修正 Release → commit `0fb31a0` | `docs/verification/p15r-current-settings-release.md`。
- [2026-12-07] P04v 快捷键实际 NativeText/字体测宽 → commit `e7f3bd2` | `docs/verification/p04v-settings-shortcut-text.md`；首轮完整契约副本缺失仍保留。

- [2026-12-09] DE01 共享层所有权与构建依赖守卫 → commit `6479c68` | `docs/verification/de-entropy.md`。
- [2026-12-09] DE02 检索状态独立所有权、宿主接口保持与同基线结果 → commit `e86fc17`（本次L1回填 amend 前） | `docs/verification/de-entropy.md`。

### 更早的实现与验收入口

- P15p 阻塞、P17c 未提交源码位置与三轮熔断 → commit `b384730` | `.agent/MEMORY.md:68`、`.agent/MEMORY.md:123`；以顶部当前交接为准。
- P12 采集/去重/迁移/懒加载及 checked 删除 → commit `b384730` | `docs/verification/p12-history-capture-integrity.md`；完成里程碑映射在旧记忆 `:269`。
- P07h/i/j 来源隔离与保存结果、P05h 空结果恢复、P06f 延后定位 → commit `b384730` | `.agent/MEMORY.md:356`、`.agent/MEMORY.md:384`；对应报告标题可在原索引定位，禁止跨板裸 ID 回退。
- P10h 完整 MIME 草稿版本、P08c 原来源发布 → commit `b384730` | `docs/verification/p10h-plain-text-draft-revision.md`、`docs/verification/p08c-original-publication-source.md`；跨进程提交窗口及二级降级边界保留。
- P11e/f/g 本地 OCR、多语言候选、倾斜侧车恢复 → commit `b384730` | `docs/verification/p11e-windows-local-ocr.md`、`docs/verification/p11f-tilted-ocr-persistence.md`、`docs/verification/p11g-chinese-local-ocr.md`。
- P14e/f/h 性能基线与压缩轻量长文 → commit `b384730` | `docs/verification/p14e-persisted-search-baseline.md`、`docs/verification/p14f-panel-readable-baseline.md`、`docs/verification/p14h-compressed-light-text.md`；内存收益伴随载入/查询成本，历史比较非受控 A/B。
- P14g/i/j/k/l/m 取消、加载门禁、减少动画及生命周期 → commit `b384730` | `.agent/MEMORY.md:330`；保留文件间协作取消、独立动画 stop 后写终态、纯展示角色白名单与代次保护。
- S00 P18 移除与 S00a 编辑夹具前提 → commit `b384730` | `docs/verification/p18-removal-and-paste-slices.md`、`docs/verification/s00a-edit-contract-preconditions.md`；四项通过分属两轮，删除前二进制动态对照未执行。
- P15f–o/q 许可原字节、Qt 完整源码/配置、来源绑定及 Release 安装/读回 → commit `b384730` | `.agent/MEMORY.md:368`、`docs/verification/p15n-qt-source-and-config.md`、`docs/verification/p15q-cross-build-alias-persistence.md`；完整材料义务仍 partial，文件切换、受控别名读回与应用级迁移分开判断。
- P16b/c SDK/普通包授权、P17d 固定样本相关推荐 → commit `b384730` | `docs/verification/p16b-official-python-sdk.md`、`docs/verification/p16c-packaged-ordinary-sdk.md`、`docs/verification/p17d-real-related-navigation.md`；受控宿主 exit1、有限样本等边界见报告。
- 全部早期完成切片、旧 P18 历史与原 amend 前索引 → commit `b384730` | `.agent/MEMORY.md:280`；更早 P01/P10/P11/P14/P16/P17 的入口见同文件 `:416`，不将当次构建/CTest 扩写为当前验收。

## 本次整理

- [x] 2026-12-13 Dream：压缩 P04ak–P04ao 重复诊断，统一 P04aq–P04au 的近期完成记录与最终 L1 指针；保留待验收队列、用户暂停决定和 Release 未交付边界。只读 `git log -n 15 --stat` 并编辑本文件，未改业务代码、报告或证据。

