# MyPaste 与 Paste 功能对应及剩余切片

更新于 2026-12-09。项目目标是开源的 Windows 剪贴板应用，参照 Paste 的桌面外观与操作体验。此前顺序为先样式、再功能；用户现要求当前片尽快收尾并决定后续重构，本表保留已完成成果与未验边界，重构范围另定。原 P 编号保留用于查找历史提交，编号大小不表示当前优先级。

主面板后续小片已完成P03l普通浅色基线、P03o正文留白/段落、P03p外描边与视口所有权，以及本轮P03m普通深色共享几何和Compact字阶。P03m最终构建、三个组件37/0、6/0、22/0及宿主11/0、9/0通过；同前序普通浅色对照0变化像素，工程字体/深色参考、原生材质及DPI边界见[P03m报告](../../verification/p03m-compact-dark-style.md)。P03n保持原生/DPI暂停，P04aa浮层样式与P14n动效保留为未完成交接项；结束本轮切片推进。

本清单依据[项目冻结设计](../specs/2026-11-28-paste-windows-design.md)的 Paste 功能对照，以及各片实现记录整理。表中“已实现”表示已有代码与相应检查记录，真实桌面体验的待验边界另列。总项仍开放的功能按具体缺口继续拆片。

P18 移除构建通过，当次四项编辑契约在重命名时遇到索引未就绪。后续 S00a 补齐夹具前提，文本/富文本与颜色/图片分别在两轮中完整通过，详见[编辑契约前置条件报告](../../verification/s00a-edit-contract-preconditions.md)。

## 第一阶段，外观与操作反馈

| 顺序 | 你能看到的内容 | 对应原切片 | 目前情况 | 剩余工作 |
| --- | --- | --- | --- | --- |
| 1 | 屏幕底部的 Paste 风格面板 | P03，P02 的界面部分 | 已有底部面板、工具栏、透明材质、可调高度和紧凑模式，P03c/d 已收敛顶部握柄及组词期间的工具栏禁用反馈，P03f 已完成 Windows 高对比配色、合成注入验证与独立审查 | 对照整体比例、字体层级、浅深色、工作区与多屏/DPI 的具体差异，高对比系统切换与导航呈现边界见正式报告 |
| 2 | 文字、图片、链接、文件、颜色卡片 | P04，P02c/d | 已有类型卡片、来源和时间，P04a/b/c 已修短窗口裁切、图片缩略图二次裁切及来源图标失效回退，P04h/i 已补共享显示时钟、重显刷新及颜色卡键盘焦点对比色，P04l 已完成类型与时间同行的紧凑标题，P04s 已实现图片Ready后的8 DIP留边、自然比例缩略图和固定叠层标题，最终五方法7/0/0，三份独立审查通过 | 整体排版与状态继续按实际差异核对 |
| 3 | 搜索栏、彩色看板标签与右键菜单 | P03/P04，关联 P05–P07 | 搜索、看板标签和菜单已有实现，P04j 已修归档看板名称的字面显示，P03e 已补窄窗口筛选框可读、横向滚动与键盘焦点揭示 | 继续按实际差异对齐控件尺寸、间距、图标与焦点 |
| 4 | 大预览、编辑窗口、图片文字结果与设置页 | P04/P10/P11/P13 的界面部分 | 对应功能已有窗口，P04d 已修 OCR 复制反馈，P04e 已补侧栏与主题按钮焦点，P04f 已更新空看板操作提示，P04g 已区分成功/中性与错误提示色，P04k 已补大预览头部名称字面显示，P04m 已补齐设置开关焦点轮廓，P04n 已补齐大预览头部操作的键盘可达与焦点轮廓，P04t 已补颜色编辑器短窗校验提示后的 HEX/Alpha 焦点滚动揭示，源组件九检查点及完整宿主颜色相邻契约通过。P04u 已补完整设置的自然尺寸、工作区夹限与固定标题滚动可达，最终两档3/0/0、4/0/0、三份独立审查PASS，首轮横裁及动态/原生边界见[设置工作区报告](../../verification/p04u-settings-work-area.md)。P04v 已补快捷键字段按完整实际文字、字体及留白自适应，浅深两主题和13→20px最终4/0/0、三份独立审查PASS，首轮失败与源码留存边界见[快捷键文字报告](../../verification/p04v-settings-shortcut-text.md) | 继续按实际差异收敛，整体验收边界见正式报告 |
| 5 | 面板显隐、滚动、选择与等待动画 | P02g，P14 的动效部分 | 已有面板收起、OCR 等待及减少动画偏好 | 核对过渡手感、减少动画和高对比下的可读性 |
| 6 | 前端临时材料整理 | C01，维护事项 | 已核对原七目标的清理结果，并交付当前全 DONE 旧 CSV 的精确预览命令 | 命令见[清理说明](../../verification/c01-frontend-cleanup.md)，实际清理由用户执行 |

P04w 已完成正文编辑器新建、纯文本与富文本的 Tab 焦点导航，真实源三入口双向链及 Return/Ctrl+Enter 共8/0/0，一次正常Quick Debug exit0，三份独立审查PASS。完整首轮源码、合成宿主边界与原生待验项见[P04w报告](../../verification/p04w-item-editor-tab.md)。

P04x 已通过正常详情入口的空来源与标记/实体来源字面标题检查，连同相邻P04k共4/0/0、137ms，一次正常Quick Debug exit0，三份独立审查PASS。首轮源码、工作区与原生待验范围见[P04x报告](../../verification/p04x-details-literal-source-title.md)。

P04y 已补看板新建与编辑共用色块的已选键盘焦点内圈。正常新建入口实际四阶段像素、Tab/Backtab、八色导航及取消/Esc共3/0/0、421ms，一次正常Quick Debug exit0。Space覆盖范围、单主题及后续单选逻辑候选见[P04y报告](../../verification/p04y-board-color-keyboard-focus.md)。

本阶段先使用既有截图和检查记录定位差异，按实际问题实施小片。P04l 的浅深常规卡与 184 DIP 置顶短卡定向契约已通过，尺寸选择与动态边界见[同行标题报告](../../verification/p04l-card-inline-header.md)。测试遵循用户当前要求，减少重复检查，使用合成数据与隐藏/离屏方式，结束关闭本轮测试进程。

P03j 已按官方普通与 Compact 参考集中调整面板、导航及五类卡片，普通双行彩色卡头、Compact 同行、卡宽比例和媒体留白均进入正常 Quick 入口。三轮正常构建均 exit0，最终六方法 8/0/0、四张浅深/Compact图、两组独立 Verifier 与干净 Skeptic 通过。四项审查 P2 已合批修复。宣传图相对拟合、来源素材及 Windows 原生/DPI 边界见 [整体面板与卡片报告](../../verification/p03j-paste-panel-and-cards.md)。P04z 已完成预览、编辑、菜单和设置的整屏样式，独立气泡/预览按工作区夹限、选区格式和焦点恢复、菜单及设置侧栏均进入正常入口。最终源Editor10/0/0，最终合批的P04z三方法通过，设置与九相邻通过沿先前记录，两组独立Verifier及干净Skeptic均规格/质量PASS。合批总11/1的卡片夹具、保存重试几何观察及原生边界见 [整屏样式报告](../../verification/p04z-floating-surfaces-and-settings.md)。P03k 已承接卡片反馈重做普通约256方形/Compact约196方形、来源图标、链接层级、文件图形与名称数量、完整Fit图片、富文本缓存缩略图及缓存全文计数。四轮正常构建exit0，最终类型3/0/0和四张浅深/Compact实际图，元数据与九相邻通过沿r3，两组独立Verifier和干净Skeptic均规格/质量PASS。角色P2修正、夹具扩大及逐像素/原生/Release边界见 [卡片整体对照报告](../../verification/p03k-card-layout-and-scale.md)。后续为P14n动效。
## 第二阶段，核心功能收敛

| Paste 功能或工作流 | 对应原切片 | 已经做了什么 | 还差什么 |
| --- | --- | --- | --- |
| 快捷键呼出、关闭并回到原应用 | P02 | 新旧界面复用采集和粘贴内核，用户已确认 Esc、中文搜索和其他应用 Enter 粘贴 | 全局快捷键实体确认、目标应用焦点与原生等待取消仍有待验边界。EmEditor 焦点问题及三轮未收敛诊断保持暂停 |
| 键盘选择、预览、右键操作与拖出 | P05 | 已有导航、Space 预览、范围选择、全选和原格式拖出，P05g 已补精确 F2 重命名、Ctrl+E 编辑和 Ctrl+Z 条目撤销，P05h 已修复空结果恢复后的当前卡片 | 真实接收端、取消后再次拖出及原生输入焦点继续待验 |
| 搜索所有历史和看板，按条件筛选，跳回历史 | P06 | 已有中文/全文搜索、跨看板搜索、类型/来源/时间筛选和定位原条目，P06f 已补延后定位的完整来源身份、稳定 lead 及后续操作失效 | 新契约通过记录分属三轮，最终二进制仅复验历史菜单行。菜单鼠标和真实交互边界见[报告](../../verification/p06f-stable-located-result.md)，历史加载中可能需要稍后重试 |
| 彩色收藏分组 Pinboards | P07 | 已有建组、改名、配色、排序、添加条目、拖入、组内拖排和批量加入看板，以及旧格式兼容，P07h/i/j 已补实际保存结果、副本身份与单条/批量来源隔离，P07k 已补共享颜色表单的重复激活单选保持，单方法3/0/0，三份独立审查PASS | 真实桌面拖放反馈和完整操作流程待验 |
| 原格式、纯文本与多项粘贴 | P08 | 已有直接粘贴、文本合并粘贴和去重的本地文件列表，P08c 已补单条原格式发布的原来源恢复及失败后重试 | 定向契约与独立审查通过，真实目标应用的格式接收待验，混合类型沿已有支持范围处理 |
| 临时粘贴队列 Paste Stack | P09 | 已有连续收集、多选建栈、重排/逆序、逐项/全部粘贴、撤销消费和拖出 | 原生接收端的顺序与拖出消费待验。旧“最近九条选择器”继续保留自己的名称 |
| 预览、改名和编辑剪贴板内容 | P10 | 已有文本/富文本编辑、图片缩放旋转翻转、颜色编辑、链接变体及单步撤销，S00a 已补齐四项编辑契约前提，P10h 已补普通文本草稿的完整 MIME 版本、冲突保留及最新元信息保护 | P10h 新行和相邻契约完整通过记录分属两轮，最终二进制仅复验旧长文组，边界见[报告](../../verification/p10h-plain-text-draft-revision.md)。真实格式、焦点和大图片待验。图片变换当前输出静态 PNG，每看板保留一份进程内撤销 |
| 提取和搜索图片文字，识别颜色，保存为文件 | P11 | 已有 OCR 搜索与词框、六位 HEX 颜色识别、文本/HTML/图片保存。P11e 已通过真实 Windows 本地 OCR 单张英文合成图，P11f 已补齐倾斜图片的保存、重开和词框显示，P11g 已修复同分语言选择并通过清晰中文及中英混合固定图片 | 三张固定图和倾斜 prepare 相邻通过，当前机器及复杂图片边界见[中文 OCR 报告](../../verification/p11g-chinese-local-ocr.md)。其他语言质量、原生保存窗口、焦点恢复及真实桌面边界仍待验收 |
| 历史保存、去重与重启恢复 | P12，已完成基线 | 已完成原始 MIME 保存、旧格式读取、启动采集排队、过期/普通删除/取消收藏的磁盘结果一致性 | 后续切片触及这些逻辑时做所需回归 |
| 偏好设置与隐私保护 | P13 | 已有暂停采集、排除应用/敏感内容过滤、历史保留期限与 Windows 捕获排除 | 受支持屏幕共享程序、设置窗口和相关桌面联验仍开放 |

P00 对应设计与功能对照基线，P01 对应 Windows 构建、启动和运行基础，均已有前置成果。P02 承担界面与应用适配，C01 承担临时材料维护。这些编号帮助追踪工程进度。

## 核心功能之后的性能、交付与可选扩展

| 名称 | 原切片 | 与 Paste 或项目的关系 | 状态与剩余边界 |
| --- | --- | --- | --- |
| 大量历史下的流畅度 | P14 的性能部分 | 搜索、滚动、唤起和预览的体验保障 | P14e/f 已完成 100/1000/10000 条合成历史的持久化检索、正常首卡可读、十次重显及资源基线。P14g 已完成过期磁盘搜索取消，P14h 已完成轻量长文压缩。一万条历史的搜索 Private Bytes 峰值较历史基线下降约 82%，三类查询 p95 增加约 22%–27%，历史比较及边界见[报告](../../verification/p14h-compressed-light-text.md)。预览和滚动按具体缺口推进 |
| Windows 安装、升级和最终交付 | P15 | Windows 发行工作 | 便携包、当前用户安装/回退、CI 入口及材料收集已实现。P15f–l 已补齐三模块 108 份原件及三张来源表。P15j 已完成当前源码 Quick Release 与完整打包入口，294 个 ZIP 文件和展开目录逐项一致。P15k 已完成固定项目源码快照与对应二进制绑定。P15l 一次十五场景15/0、130材料/164既有载荷核对及三份独立审查通过，旧包复制与partial边界见[四原件报告](../../verification/p15l-copyright-originals.md)。P15m 已生成含 P04t 的新 Release，298 个便携文件与 664 个项目源文件及清单逐项匹配，真实包 A→B→A 在新临时目录完成，72/0，首轮 runner 排序修正保留。两组独立 Verifier 与干净 Skeptic 均规格/质量 PASS，证据限定提示 1 项已处理、未关闭 0 项，见[最新 Release 与安装报告](../../verification/p15m-current-release-install.md)。P15n 已补入七份供应商配置并交付三份完整 Qt 模块源码、三 SBOM、来源索引及独立伴随源码 ZIP，108 原件样本/14 文件/15 ZIP 项一致，三材料场景3/0，三独立审查 PASS。QtDeclarative tree-tag、旧 Release 与重建边界见[Qt 源码交付报告](../../verification/p15n-qt-source-and-config.md)。P15o 已通过正常入口生成包含 P17d 修正与 P15n 配置的新 Quick Release，305便携文件、668项目源加清单、137材料/164载荷及Qt四副本核对一致，三ZIP由交付索引关联，两组独立Verifier与干净Skeptic均PASS，见[最终Windows交付报告](../../verification/p15o-final-windows-delivery.md)。P15p 已推送固定开发提交，dispatch 404、单工作流 enable 404、仓库开关重设 204 后仍为零工作流和零运行，三种有限恢复已停止，接续需核对 owner 已登录页面提示，见[Actions 登记交接](../../verification/p15p-github-actions-registration.md)。P15q 已完成两个同名义版本0.8.9实际Release的普通入口A1→B→A2合成别名写入、五次1868字节全文读回及三独立审查，49冻结保持、八PID退出，见[跨构建读回报告](../../verification/p15q-cross-build-alias-persistence.md)。P15r 已通过正常入口生成含P04u/P04v设置修正的新Quick Release，305便携文件、674项目源加清单、137材料/164载荷及Qt四副本逐项一致，三包由索引关联，1048冻结保持至核对结束、489观察身份退出，三份独立审查PASS。来源dirty、0.8.9/空PE版本、警告、P04v首轮源码留存和partial边界见[最新设置样式交付报告](../../verification/p15r-current-settings-release.md)。P15s 已生成包含P04w/P04x/P04y/P07k的统一Quick Release，305便携文件、680项目源加清单、137材料/164载荷与Qt四副本逐项一致，1056冻结保持至核对结束，479观察身份及三个登记宿主退出，两组独立Verifier与干净Skeptic均规格/质量PASS，确认新增、夸大及未关闭问题0项，见[统一界面交付报告](../../verification/p15s-current-ui-release.md)。P15t 已将Qt伴随源码接入普通打包默认入口与Actions，支持显式复用完成的收集根，三个固定模块及七配置/三SBOM与同kit和包内副本绑定，三ZIP/七工件由相对索引关联。唯一正常隐藏Release exit0，helper7/0共48断言、完整文件核对及原样工作流校验段通过，1035冻结保持、484观察身份与五宿主退出，三份独立审查均规格/质量PASS，见[普通入口Qt源码交付报告](../../verification/p15t-ordinary-qt-source-delivery.md)。默认联网、首冻结/首verifier修正、dirty/版本/诊断及partial边界保留。实际 Actions、不同语义版本迁移、正文编辑和真实历史、正常宿主退出、日常切换、原生桌面与完整许可义务继续开放 |
| 授权 AI 工具访问剪贴板 | P16，可选 MCP | 对应冻结设计中的 Paste MCP。主动授权后，AI 客户端可调用受限工具 | 默认关闭，已有逐客户端/工具/看板授权、搜索、受限文本读取、改别名与撤销。P16b 已完成官方 Python SDK 2.3.0 的一次自动发现、真实 bridge、中文全文检索、完整 Unicode 读取及越权看板拒绝。P16c 已补 P15o 正式 Release 普通入口的持久授权恢复、包内 bridge、中文搜索及1868字节全文，单会话exit0、22冻结项保持、四登记PID退出。普通宿主受控终止、字体WARN和其余边界见[正式包读取报告](../../verification/p16c-packaged-ordinary-sdk.md)。其他第三方产品、跨用户端点、Unix 权限与真实桌面继续待验 |
| 根据当前内容推荐相关历史 | P17b，可选 | 对应冻结设计的智能剪贴板推荐方向 | 已能从选中的纯文本主动查找当前看板相关条目。候选最多八条、结果最多三项。P17d 已收紧逐候选资格提示，并通过本机固定中英文各一例的真实模型唯一相关结果和稳定 ID 导航，最终4/0/0、三独立审查PASS。前两轮误选、来源读取排队取消及额外提示预算等边界见[真实推荐报告](../../verification/p17d-real-related-navigation.md)。P15o 新 Release 已包含该修正，更广质量仍待验 |
| 读取当前文本框后查找相关历史 | P17c，可选，暂停 | 推荐功能的有限 Windows 上下文实现 | 标准 Win32 Edit 文本框的主动读取源码保存在独立树。窄窗焦点/可见性检查三轮未收敛，浏览器、现代控件及屏幕理解范围尚未确定 |
| 润色选中的文字 | P17a，可选附加能力 | 本项目已有的本地写作实现，冻结推荐证据不足以将其全部细节列为 Paste 复刻必需项 | 默认关闭，已有本地模型润色、预览和确认复制。真实质量与资源占用仍按原报告保留边界 |

P16 让用户授权的 AI 工具访问历史。P17 帮助用户查找相关历史或处理选中文字。各自开关与授权独立，排在核心桌面体验之后。

## 取消的范围与继续入口

- **P18 已于 2026-12-06 取消。** 跨设备同步、共享快照、双向关联更新、发布者/接收者身份配对、接收人加密授权和撤权全部移出产品范围，P18d2a/P18d2b/P18d3 后续任务关闭为取消。专用源码、菜单、设置、配置读写和契约随本片移除。
- 保留本机历史保存目录及其文件变更监听。旧共享资料继续保存在原位置，正式历史报告供追溯删除前行为。
- 样式优先顺序继续为主面板、类型卡片、现有控件/窗口与动效。P15s收尾时的有限核对未确认新的独立源码缺口，后续按实际差异形成小片。现有开放项的具体依赖见build/p15s/remaining-scope.md及上表。
- P05g 编辑快捷键、P04h 卡片相对时间刷新、[P04i 颜色卡焦点内圈](../../verification/p04i-swatch-keyboard-focus.md)、[P04j 归档看板名称](../../verification/p04j-archived-board-literal-title.md)、C01 清理命令交付、[P14e 持久化检索基线](../../verification/p14e-persisted-search-baseline.md)、[P14f 首卡可读与重显基线](../../verification/p14f-panel-readable-baseline.md)、[P14g 过期搜索取消](../../verification/p14g-obsolete-search-cancellation.md)及 [P07h 单条看板复制](../../verification/p07h-checked-board-copies.md)已完成。P05h 已完成空结果恢复后的当前卡片，[P07i 批量加入看板](../../verification/p07i-batch-board-copies.md)、[P04k 预览头部字面显示](../../verification/p04k-preview-literal-headers.md)、[P03e 窄窗筛选呈现](../../verification/p03e-narrow-search-filters.md)及 [P07j 单条来源隔离](../../verification/p07j-single-board-source-isolation.md)已完成。[S00a 编辑契约前置条件](../../verification/s00a-edit-contract-preconditions.md)已完成，四项完整通过记录分属两轮。[P06f 搜索跳转稳定身份](../../verification/p06f-stable-located-result.md)已完成，18 行及相邻契约通过记录分属三轮。有限样式核对未确认新源码缺口，[P08c 原格式发布来源隔离](../../verification/p08c-original-publication-source.md)已完成，八行定向契约与独立审查通过。[P10h 纯文本草稿版本保护](../../verification/p10h-plain-text-draft-revision.md)已完成，新行与相邻契约分两轮通过，独立审查通过。[P11e 真实 Windows 本地 OCR](../../verification/p11e-windows-local-ocr.md)已完成，单张合成图、主线程单次回调和两个词框通过，相关进程已退出，独立审查通过。[P11f 倾斜图片 OCR 保存与词框](../../verification/p11f-tilted-ocr-persistence.md)已完成，首轮失败和修复后的两进程恢复、搜索及两种视图叠框均有证据，两组 Verifier 与独立 Skeptic 通过。[P11g 中文与混合 OCR](../../verification/p11g-chinese-local-ocr.md)已完成，修复同分误选日语候选，固定三图5/0/0、倾斜prepare3/0/0，三份独立审查最终通过。P04s 图片卡构图已完成，五方法定向检查与三份独立审查通过，实际选择和原生边界见[图片卡构图报告](../../verification/p04s-photo-card-composition.md)。随后继续优先处理有明确证据的样式缺口，再处理有明确交付入口的核心余片。剩余真实桌面、第三方环境及交付材料依赖按上表保留。P17c 保存在 `C:/Users/ADMIN/.codex/worktrees/p17c-handoff/MyPaste`。当前状态与接续指针见[项目记忆](../../../.agent/MEMORY.md)。

详细实现及待验边界分别见 [P02](../../verification/p02-qml-adapter.md)、[P05f](../../verification/p05f-quick-range-selection.md)、[P07](../../verification/p07g-reorder-pinboard-items.md)、[P08](../../verification/p08a-multi-select-paste.md)、[P09](../../verification/p09-paste-stack.md)、[P10](../../verification/p10d-rich-text-editing.md)、[P11](../../verification/p11d-ocr-word-highlights.md)、[P11f](../../verification/p11f-tilted-ocr-persistence.md)、[P12](../../verification/p12-history-capture-integrity.md)、[P13](../../verification/p13d1-history-retention-settings.md)、[P14](../../verification/p14d-scroll-motion-preference.md)、[P15](../../verification/p15d-windows-license-materials.md)、[P16](../../verification/p16a-local-mcp.md)、[P17b](../../verification/p17b-local-related-items.md) 和 [P17c](../../verification/p17c-current-application-context.md)。
