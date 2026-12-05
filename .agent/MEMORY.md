# Active Tasks

> 长期架构与稳定踩坑见 `.agent/patterns.md`。

## 未完成切片

- [ ] P02｜共享 application/session、原始 MIME、稳定 ID 与双宿主入口已实现。Quick/Widgets 两轮同 profile 恢复与跨进程 MIME 已由隔离报告验证；用户确认 Esc、中文输入法搜索及其他应用 Enter 粘贴有效。当前快捷键为 `Ctrl+Win+Shift+V`，物理按键尚未确认；EmEditor 焦点跳到菜单栏且关闭面板后不恢复，用户要求暂不复测。原生等待取消短锁诊断三轮未收敛，已暂停，见 `docs/verification/p02-qml-adapter.md`。
- [ ] C01｜前端完成后统一提供清理命令。清理仅限 P02b/c/d 临时文件与全 DONE CSV；保留正式报告、源码、可用构建、手工 profile、运行包和日常数据。
- [ ] P03｜主面板布局、材质、尺寸、多显示器/DPI、唤起与焦点恢复。P03a/b 已完成，真实桌面验收留在 P03。
- [ ] P04｜卡片视觉与内容预览。P04a 已完成。
- [ ] P05｜导航与快捷操作。P05a–d 已完成；系统拖放接收与取消后重拖仍待桌面验收。
- [x] P05f｜Quick 稳定范围选择与列表全选。Shift 点击/左右与列表 Ctrl+A 按展示顺序和来源看板/稳定 ID 计算，输入门禁覆盖文本焦点、IME 与弹层，空模型清除旧 current。正常 Debug、修复后两组 4/0/0、星驰分组审查及独立复核通过，边界见 `docs/verification/p05f-quick-range-selection.md`。 L1 初始提交指针 `df797f3`（最终提交含本指针回填）。
- [ ] P06｜搜索与过滤。P06a–e 已完成，覆盖大 MIME、跨看板条件筛选及按内容指纹跳回历史；历史仍在加载时可稍后重试。
- [ ] P07｜Pinboard 整理与历史格式兼容。P07a–g 已完成，真实桌面拖放验收仍待完成。
- [ ] P08｜直接与多选粘贴。P08a/b 已完成，文本按展示顺序合并，本地文件生成去重文件列表；真实目标接收验收留在 P08。
- [ ] P09｜Paste Stack。P09a–c 已完成，原生接收端顺序读回与桌面拖放验收仍待完成。
- [ ] P10｜详情编辑与变换。P10a 已完成 Quick 文本新建、别名及安全正文编辑。
- [x] P10b｜Quick 原图大预览与缩放。后台读取原始图片，关闭及条目变更使晚到结果失效；独立 64 MiB 解码缓存，支持缩放、拖动和适应窗口。三项离屏契约通过，证据与内存边界见 `docs/verification/p10b-original-image-preview.md`。
- [x] P10c｜正文编辑后的单步撤销。共享会话保留完整 MIME 快照，核对模型/磁盘的指纹和精确字节后原子恢复，并保留最新元信息。Quick 菜单、失败重试与空白变更契约通过，见 `docs/verification/p10c-text-edit-undo.md`。
- [x] P10d｜Quick 富文本编辑。复用编辑弹层保持 Qt 支持的 HTML 格式，同文档生成纯文本；精确 MIME 版本防止旧草稿覆盖，原始 CF_HTML 头尾及 MIME 可撤销恢复。构建、两项离屏契约和星驰审查通过，边界见 `docs/verification/p10d-rich-text-editing.md`。
- [x] P10e｜Quick 原图旋转与翻转。后台执行双向 90° 旋转和水平/垂直翻转，分别核对模型及磁盘版本后保存一致 PNG，保留稳定 ID、最新元信息并复用原 MIME 撤销。构建、三项离屏契约和星驰审查通过，静态输出及内存边界见 `docs/verification/p10e-image-transform.md`。
- [x] P10f｜Quick 颜色值编辑。六位 HEX、原生 Alpha、固定来源与完整 MIME 版本、最新元信息和单步撤销已贯通，旧 color-only 记录支持轻量色值。构建、三项离屏契约和星驰审查通过，边界见 `docs/verification/p10f-color-editing.md`。
- [x] P10g｜Quick 链接派生复制与粘贴。四项菜单读取完整 MIME，复用链接清理、Markdown 格式化与确认发布，失败可重试且旧回调受代次保护。构建、单一离屏菜单契约和星驰审查通过，边界见 `docs/verification/p10g-link-actions.md`。
- [ ] P11｜OCR 与内容识别。P11a 独立颜色识别已完成。
- [x] P11b｜Quick 图片文字识别与即时搜索。共享 OCR 绑定来源/指纹/代次，结果弹层支持查找和确认复制；侧车按保存事件持久化并刷新当前搜索。构建及两项定向离屏契约通过，真实引擎与图片词框仍待后续验收，见 `docs/verification/p11b-quick-ocr-search.md`。
- [x] P11c｜Quick 内容保存。共享文本、HTML 和原图文件导出，统一默认文件名与后缀，文件选择器确认最终目标，失败保留已有文件。构建、定向离屏契约及星驰审查通过，原生选择器与焦点恢复仍待桌面验收，见 `docs/verification/p11c-quick-content-save.md`。
- [x] P11d｜Windows OCR 词框与图片查找联动。贯通 UTF-16 词区间、输入图四点坐标、带像素摘要的 v3 侧车、Quick 底图及搜索高亮，并提供旧缓存重新识别入口。构建及三项定向离屏契约通过，真实引擎与倾斜图视觉效果仍待验收，见 `docs/verification/p11d-ocr-word-highlights.md`。
- [x] P12a｜旧 `.mpaste` v4–v6 读取并迁移回写 v7。契约覆盖历史字段默认值、正文/自定义 MIME 读回与 v7 重写，结果见 `docs/verification/p12a-legacy-format-roundtrip.md`。
- [x] P12b｜历史索引尚未完成时，将启动期间到达的复制内容按序暂存，并在索引完成后全部处理；暂停时清空队列。RED/GREEN 结果见 `docs/verification/p12b-startup-capture-queue.md`。
- [x] P12c｜自动过期清理仅移除磁盘确认成功的条目，主文件失败保留 OCR、索引、模型和选择；保存中或旧扫描结果待应用时暂缓，成功结果按稳定 ID 贯通双宿主。正常 Debug、原契约 10/0/0、跨页修复契约 8/0/0、星驰分组审查和独立复审通过，见 `docs/verification/p12c-checked-history-expiry.md`。L1 初始提交指针 `c3dcd77`（最终提交含本指针回填）。
- [x] P12d｜普通删除与取消收藏按实际磁盘结果提交，贯通 pending fallback、同内容不同 ID、批量部分失败及单项下一位置选择。Debug、两新增组 9/0/0、最终删除组 5/0/0、星驰分组审查及独立复审通过，见 `docs/verification/p12d-checked-explicit-deletion.md`。 L1 初始提交指针 `42bae9c`（最终提交含本指针回填）。
- [x] P12｜采集、持久化、懒加载和重启恢复。去重/保留/惰性载入、旧格式迁移、启动期间并发复制、MIME 持久化与重启读回均有隔离证据，映射见 `docs/verification/p12-history-capture-integrity.md`。
- [ ] P13｜偏好设置与隐私。P13a 托盘暂停/恢复、P13b GNOME 快照代次和 P13c Windows 捕获排除均已完成隔离实现；GNOME Shell 51 与屏幕共享程序桌面联验仍待完成。
- [x] P13d1｜历史保留设置支持日、周、日历月、年和永久，双宿主共享草稿、缩短确认和 checked 保存。旧合法 30 天保留，新 profile 缺省 1 日历月，下一次正常 capture 应用策略。Debug、两组契约 4/0/0、修复后 3/0/0、星驰分组审查及独立复审通过，边界见 `docs/verification/p13d1-history-retention-settings.md`。L1 初始提交指针 `16e7c20`（最终提交含本指针回填）。
- [x] P13c｜Windows 隐私页可选排除 MPaste 顶层窗口的系统捕获；偏好默认关闭、持久化，Widgets/Quick 窗口共享即时策略。隔离契约和限制说明见 `docs/verification/p13c-window-capture-exclusion.md`。
- [ ] P14｜性能与动效。P14a Widgets 轻量历史搜索筛选避免复制条目 MIME 与反复分配长文本小写副本；固定机器综合性能矩阵和动效统一仍待后续切片。
- [x] P14a｜Widgets 搜索过滤通过看板模型的行查询匹配轻量条目，避开 `ItemRole` 的 MIME 深复制；轻量长文本查询改用大小写不敏感匹配。100/1,000/10,000 条合成条目的测量见 `docs/verification/p14a-widget-search-filter-performance.md`。
- [x] P14b｜OCR 等待状态遵循共享动效偏好，关闭动效时显示静态识别图标，保留等待状态与无障碍名称。构建、定向离屏契约和星驰审查通过，见 `docs/verification/p14b-ocr-reduced-motion.md`。
- [x] P14c｜OCR 同源图像复用有效 token，保留识别状态更新中的预览缩放和平移；换图、缓存失效、空图及关闭仍清理旧图。Debug 构建、单项离屏契约 3/0/0、星驰分组审查及独立复核通过，边界见 `docs/verification/p14c-ocr-image-token-reuse.md`。L1 初始提交指针 `ddba22d`（最终提交含本指针回填）。
- [x] P14d｜Quick 卡片、主列表、五处正文滚动区和三个筛选下拉统一遵循共享动效偏好，关闭时立即结束暂停/淡出。Debug 构建、单项离屏契约 3/0/0、星驰分组审查和独立复核通过；桌面交互与高对比视觉边界见 `docs/verification/p14d-scroll-motion-preference.md`。L1 初始提交指针 `de36414`（最终提交含本指针回填）。
- [ ] P15｜便携包、当前用户安装/回退、Windows CI 入口及可核对许可材料已完成；日常安装切换、完整许可材料与原生桌面验收仍待完成。
- [x] P15b｜当前用户安装管理。已解压包逐文件复制核对、并列版本/入口回退、持久化事务和按双清单归属卸载。合成契约 32/0/0，星驰分组审查及独立复核通过；日常版本切换与原生桌面验收留在 P15，见 `docs/verification/p15b-per-user-install.md`。L1 初始提交指针 `e9d0b1d`（最终提交含本指针回填）。
- [x] P15c｜Windows 发布工作流统一 Quick 依赖和本地打包入口，核对类型化结果与四项构建缓存，只上传本轮精确 ZIP，发布限定 tag push。28 项结构检查、两段 PowerShell 解析及星驰分组审查与独立复核通过；真实 Actions 执行仍待确认，见 `docs/verification/p15c-windows-release-ci.md`。L1 初始提交指针 `b307d6e`（最终提交含本指针回填）。
- [x] P15d｜每次 Windows 打包前收集 Qt/MinGW 原始材料、第三方说明及材料/实际载荷摘要，正式入口核对双端哈希、完整索引与缺项。合成 5/5、实际核验段 4/4、全新 Release 包 185 文件摘要及星驰分组审查与独立复核通过；17 份本地材料、164 项载荷，完整许可/资源/源码义务仍为 partial，见 `docs/verification/p15d-windows-license-materials.md`。L1 初始提交指针 `f14a3a0`（最终提交含本指针回填）。
- [x] P15e｜收集 Qt 本地 zlib/libpng 完整原始头文件，CMake 与 PowerShell 同步核对路径、摘要及缺项。合成 5/5、真实材料 19 份/载荷 164 项、星驰分组审查和独立复核通过；本片未重建 Release 或创建新 ZIP，整体仍为 partial，见 `docs/verification/p15e-bundled-header-materials.md`。L1 初始提交指针 `8135426`（最终提交含本指针回填）。
- [x] P15a｜当前源码的独立 Windows Release 便携包。新目录打包入口、Quick/MCP bridge、项目 GPL/署名、相对 Qt 路径、ZIP/程序哈希及包内独立离屏启动通过，星驰分组审查与独立复核通过。安装升级、完整第三方许可材料与桌面验收留在 P15，见 `docs/verification/p15a-windows-portable-package.md`。L1 初始提交指针 `865f488`（最终提交含本指针回填）。
- [ ] P16｜本地 MCP。P16a 已完成，第三方客户端、跨用户端点及 Unix 权限运行仍待验收，后续工具范围另行切片。
- [x] P16a｜默认关闭的本地 MCP、逐客户端工具与精确看板授权、管理界面及独立 stdio bridge。支持 2026-07-28 的搜索、受限正文读取与别名修改，撤销取消旧请求，工具 schema 提供获准看板 ID，bridge 先核验服务端用户。构建、两项离屏业务契约与星驰独立复审通过，边界见 `docs/verification/p16a-local-mcp.md`。
- [ ] P17｜本地智能等效能力。P17a/b 已完成，屏幕上下文与真实相关排序质量仍待后续验收。
- [ ] P17c｜Windows 标准 Win32 Edit 主动上下文查找已实现，初始功能契约通过；UI-01 窄窗可达性三轮修复后，最终仍在 `LocalWritingContracts.cpp:453` 焦点/可见性断言失败，按上限暂停。业务源码保存在 `C:/Users/ADMIN/.codex/worktrees/p17c-handoff/MyPaste`，需新会话接管，见 `docs/verification/p17c-current-application-context.md`。主工作区继续 P12c/d。
- [x] P17b｜Quick 选中纯文本主动查找来源看板相关条目。独立默认关闭，完整有界 MIME/来源预检、至多 8 条候选与 3 条本地 ID 结果、取消及导航复核已贯通。Debug 构建、单项离屏契约 3/0/0、三组星驰审查与独立复核通过；真实模型及屏幕上下文边界见 `docs/verification/p17b-local-related-items.md`。L1 初始提交指针 `1cfbe6c`（最终提交含本指针回填）。
- [x] P17a｜Quick 选中纯文本的本地润色。默认关闭，自建 llama.cpp 与 GGUF、来源绑定、结果预览及确认复制；构建、真实双语模型契约 4/0/0 和星驰独立复审通过。资源与剩余验收边界见 `docs/verification/p17a-local-writing.md`。L1 初始提交指针 `03c9704`（最终提交含本指针回填）。
- [x] P18d1｜Windows 独立接收人身份与显式配对。ECDH 公钥绑定既有签名身份，独立 DPAPI 记录、完整指纹确认和共享 modeless 窗口已贯通。Debug、新增两组 4/0/0、既有兼容四组 6/0/0、星驰分组核验及独立复核通过，边界见 `docs/verification/p18d1-recipient-identity-pairing.md`。内容加密交付与发布者撤权归后续 P18d2/d3，按用户要求完成本片后暂停。 L1 初始提交指针 `76a426e`（最终提交含本指针回填）。
- [ ] P18｜同步与共享等效能力。P18a–c 已完成快照、双向关联和发布者认证，逐接收人读取授权及发布者撤销读权仍待后续切片。
- [x] P18c｜每个 profile 的完整公钥指纹人工配对与发布者身份认证。Windows CNG 签名和 DPAPI 私钥保护、v3 认证包、拒绝关联降级、本地撤销及原签名 pending 恢复已贯通。Debug 构建、四业务组 6/0/0、修复后两认证组 4/0/0、星驰分组审查与独立复审通过；权限与并发边界见 `docs/verification/p18c-publisher-identity.md`。L1 初始提交指针 `9ca7bcd`（最终提交含本指针回填）。
- [x] P18b｜显式关联共享与双向直接后继更新。v2 版本链、完整原始 MIME 基线、稳定本地 UUID、最新完整元信息、冲突/重放和 pending 恢复已贯通；Widgets 支持来源选择。Debug 构建、两组离屏契约 4/0/0、星驰分组审查与独立修复复核通过，可信身份和接收人撤销留在 P18，见 `docs/verification/p18b-linked-folder-updates.md`。L1 初始提交指针 `2a6790c`（最终提交含本指针回填）。
- [x] P18a｜独立历史目录之间的显式快照共享。Quick/Widgets 入口、完整 MIME、有界交换包、预分配 UUID 账本及幂等恢复已贯通；构建、两端子进程/重启和编码拒绝契约 11/0/0、星驰独立复审通过。双向更新和权限撤销另行切片，边界见 `docs/verification/p18a-folder-sharing.md`。L1 初始提交指针 `a5a8035`（最终提交含本指针回填）。

## 已完成里程碑

- [x] P01 系列｜Windows 构建、隔离回归、发布恢复与 P01d/e 联合桌面验收完成，细节见各 `docs/verification/` 报告。
- [x] P02a–P02d、P02f1–P02g｜Quick 面板、导航、卡片、状态、品牌色和动效已实现；完整 P02 桌面验收仍未完成。
- [x] P02 原生导出子项｜热键虚拟键映射及 Quick/Widgets 跨进程 MIME 读回已通过隔离检查，完整 P02 仍待桌面矩阵。
- [x] P02f5｜外部复制标记可见；Quick 单标记发布后按 History 基线精确核验并移除唯一新增项。旧隔离样本中7条明确测试记录按备份哈希删除，4条来源未明记录保留，详见 `docs/verification/p02f5-winv-sync.md`。
- [x] P02f3r｜紧凑工具栏计入 Paste Stack 后，359 DIP 收起搜索与 204 DIP 展开搜索的标题契约通过。Quick Release `309F20A43BECD4A7FF71713BE95521B101E782D8D08289E016BA8B755DC1A79A` 已并列安装，提交 `77615ce`；19 个 Qt DLL 来自新目录，395×204 DIP 窄窗启动后已关闭。标题截图来自隔离 profile，日常窗口截图未保存，详见 `docs/verification/p02f3-toolbar-title-visibility.md`。
- [x] P07a–P07c｜Quick 自定义看板创建、编辑、归档与恢复完成，细节见 `docs/verification/p07a-create-pinboard.md`、`p07b-edit-pinboard.md`、`p07c-archive-pinboards.md`。
- [x] P03a/b、P04a、P05a–d、P06a–e、P07d–g、P08a/b、P09a–c、P10a、P11a、P13a–c、P14a｜切片状态详见上方 Active Tasks 和各目录 README。

## 经验与交接

- **P18d1 接收身份**：ECDH 导入除规范 blob 和签名外，生产读取路径还核对原生公钥导出与双向派生结果，秘密仅在内部清零。接收 record/marker 同时丢失的历史不可辨、真实 commit 失败未注入及 settings 无返回值保存边界见正式报告。

- **P05f 范围选择**：行变化后按 boardId/itemId 重找 lead，空快照须显式写 currentIndex=-1，因为命令赋值已解除初始绑定。延迟修剪读取最新状态，合成探针的销毁期 null-context 警告及条件分支覆盖限制见正式报告。

- **P12d 普通删除**：同步通知前复制实际名称，通知后重新定位行；成功单项使用被删位置作为选择锚点，批量保留失败项。分页实时索引 prepend 与连续 append 的夹具准备需分别处理，既有早期窗口成员保留边界见正式报告。

- **P13d1 历史保留**：系统恢复窗口会产生 spontaneous show/hide，初始化草稿和取消确认都须区分会话关闭与系统映射。四键 QSettings 使用专用 backend 与 sync/status，跨键回滚为尽力恢复；旧永久投影及同位编辑不可辨边界见正式报告。

- **P12c 实际过期删除**：计数通知会同步重建分页模型，通知前复制稳定名称，通知后按当前筛选坐标定位并重查。部分失败跨页时优先焦点所在页并恢复同页原选择；scanner/raw 门禁覆盖 GUI 排队结果，主文件失败保留侧车。

- **P17c 三轮暂停**：最终 Debug exit0，context 2/1/0、19166ms，`build/p17c-fix3-contract-20261205-210107-680041`。204/640 DIP 实际几何已输出，最后焦点断言失败时弹层按钮不可见，尚未判定生产问题与夹具序列的责任。24 路径源码、精确摘要及全部切片证据保存在独立交接工作树；禁止在当前会话进入第四轮。初始功能 4/0/0 与隐藏原生探针 8/0 不足以关闭 UI-01。

- **P18c 发布者认证**：结构检查与原生验证须分开，保留不支持平台的明确错误；公开身份 UI 限长与后端 UTF-8 字节上限分别执行。认证 pending 必须复用精确原签名字节，最终接受前重读持久信任；跨进程最终读取到提交竞态及读取授权继续开放，详见正式报告。

- **P17b 相关条目**：v7 sourceApp 必须贯穿轻索引和完整快照，旧格式来源缺失保守跳过。推荐读取先核对完整有界 MIME 目录及 dedup 敏感值，结果仅映射本地编号；Repeater 按视觉树查找，真实模型模板/token/语义质量与设置失败边界见正式报告。

- **P18b 关联更新**：light reader 会缩小图标，保留完整元信息须从最新完整读取取值。账本写读共用总量/schema，关联发布先落 pending 再建目录及载荷；Widgets checked 保存会同步物化分页来源，夹具不能重复 append。importLink/publishUpdate 独立 pending 窗口、真实磁盘失败与桌面边界见正式报告。

- **P14d 滚动动效**：保留 Basic 内容项，初始化时明确清空继承 states/transitions，再由单一动画组控制透明度。Qt 策略枚举须从 fixture 读取，不能硬编码；当前调用方契约已通过，真实输入与高对比视觉仍待桌面验收。

- **P15e 原始头文件**：Qt include 材料须保留完整相对路径，两端白名单与目标映射一致。真实验证复用 P15d 载荷并保持摘要，本片验证不代表当前源码的新发行包；完整组件/资源/源码义务继续开放。

- **P14c 图片身份**：保存源 QImage cacheKey 与 token，并核对缓存成员后复用，不能比较缓存深拷贝的 key。分别分配的相同像素图片可保守重发，分配失败未注入；滚动手势沿用 P10b，真实 OCR 与桌面边界见正式报告。

- **P15d 许可材料**：材料目录含 17 份原件、两份相对路径摘要索引与 partial 状态，空本地缺项不能表示完整许可闭环。缺源保留旧副本，由打包核验拒绝未索引残留；新包及 185 文件 ZIP 摘要证据见正式报告，原始 SBOM 摘要差异、完整许可/资源出处/对应源码义务继续开放。

- **P15c 发布工作流**：新构建目录须交给 package 创建，诊断 JSON 留在日志，artifact 只包含 ZIP。发布作业同时核对事件和 ref 类型；静态验证与审查通过，远程运行边界见正式报告。

- **P15b 安装管理**：文件和目录删除权限须同时绑定 manager 与 marker 的身份及完整清单，新增空目录也要保留报告；旧双方无目录字段时仅从文件祖先保守推导。锁获取失败保留持锁方结果，调用者以异常判断；仅管理指定目录的单个快捷方式，仓库根旧入口保留，路径竞态与桌面边界见正式报告。

- **P15a 便携包**：`tools/windows/package.ps1` 要求全新仓库内目录，结果区分打包 passed 与 desktopAcceptance。Release 包主程序 SHA-256 为 `3A2ACAA1BC8571A449B384C7CB78DB202EB8C7E2F6AD695F81BF63F882616198`，解压后23个观察到的Qt/MinGW模块来自包内，本轮进程已退出；完整第三方许可与原生桌面边界见正式报告。

- **P18a 快照共享**：文本过滤须使用消费者的 BOM/meta charset 解码语义，并匹配完整 file scheme，原始 MIME 用于精确保存。跨 worker/GUI 的账本锁由共享操作对象持有，取消需等 worker 退出再解 busy；最终有界本地保存/回读和图片解码仍在 GUI，路径竞态与网络 ACL 等限制见正式报告。

- **P17a 本地润色**：跨异步阶段共用的 60 秒请求预算须传递剩余值，模型启动另计 45 秒。真实 Qwen3-4B Q4_K_M 双语样本保留日期、金额及 URL，引擎约 2.85 GiB RAM、增量显存约 3.08 GiB；准备阶段取消与恢复通过，token 生成中取消、真实超时及原生设置层级仍待验收。

- **P16a 本地 MCP**：QLocalServer 的 UserAccessOption 只限制合法服务接收方，bridge 发凭据前还需核对服务端用户；Windows 同用户 HANDLE→PID→SID 已通过真实往返，跨用户拒绝和 Unix 分支只静态审查。全文 scanner 要保留 MIME charset，工具要求内部 ID 时应在获准 schema 中提供枚举；来源保护继续使用有界 stat 快照。

- **P14b 等待动效**：动效开关需同时控制 BusyIndicator 的显示与运行，静态图标保留等待文本和无障碍名称。未传 context 的 QQmlProperty 无法可靠读取 QML 附加属性，契约通过实际 QAccessible 接口核验。

- **P11d 词框**：缓存正文先同步发出，再补来源绑定图片，词框需同时核对指纹、输入尺寸及像素摘要。文件读取和摘要在 worker，完整 MIME 图片解码仍在 GUI，自动 OCR 已统一磁盘优先选源；真实引擎、EXIF/多 MIME 及倾斜图视觉效果尚未验收。

- **P10g 链接动作**：发布前捕获自动粘贴与目标，确认后才隐藏，旧取消回调须检查独立代次。Markdown 粘贴沿既有路径更新时间并重排，来源完整性按稳定 ID、标题、指纹与原始 MIME 字节核对。

- **P10f 颜色编辑**：原生色保存与导出须使用同一 QColor，含 Alpha 的文本使用 `#AARRGGBB`。轻量颜色 hint 只定向读取小载荷并保留去重索引，避免绘制角色触发全部 MIME；未改草稿按可见 8 位 RGBA 比较并保留原字节。

- **P10e 图片变换**：原图 worker 只接收值，完成后在 GUI 核对模型和磁盘各自的原始 MIME 版本，再用最新元信息提交。输出采用静态 PNG，原全部 MIME 可撤销恢复；保存器会重建卡片缩略图，定向测试需在轻量模型显式设置小缩略图以区分来源。

- **P10d 富文本编辑**：常规 MIME 加载会清洗 CF_HTML 头尾，编辑快照与版本核对须用 `loadMimeSection(..., false, true)` 原始字节模式。实际修改由 Qt 重新序列化 HTML，资源型 HTML 和未知正文格式显示限制原因；旧已物化模型的兼容分支经源码审查，尚未单独强制覆盖。

- **P10c 正文撤销**：指纹会折叠空白，撤销需同时核对精确 MIME 字节。模型字段相同的 URL 原文变更要显式通知更新，否则保存后的模型会留旧载荷；分页移除时 rowForName 可能暂未重建，核对行内稳定 ID 后再读。

- **P11c 文件保存**：覆盖确认前通过文件选择器的 defaultSuffix 决定最终后缀，确认后直接使用 selectedFiles。图片先编码到 QSaveFile，再提交，避免编码失败截断旧文件；原图编码目前仍为同步路径。

- **P11b OCR**：应用映射 board ID 可能不同于 session category，请求必须保存实际映射 ID。首次大图保存可能晚于 OCR 完成，侧车持久化等待每个目标的保存事件，按来源代次与指纹失效；发布取消回调异步派发，界面须清理复制等待状态。

- **P10b 原图预览**：轻量采集条目可能 `isMimeDataLoaded=false` 却已有图片字节，先用不触发懒加载的快速载荷访问，再回退磁盘。QML 缩放回读 `Image.implicitWidth/Height` 会与 PreserveAspectFit 形成循环，原始尺寸回退使用只读 `sourceSize`。

- **近期切片（2026-12-04）**：提交 `cc2a86c` 完成 P06e、P08b、P10a、P13a；`54ea3c7` 修复 P04a 短卡片正文视口；`8e7d587` 将短卡回归改为检查头部时间固定且正文可滚入视口；`1a52cc4` 通过 GNOME 协议 v2 和隔离代次契约拒绝恢复后的晚到快照；`77615ce` 修复 Paste Stack 挤压紧凑工具栏标题。提交 `65b7403` 完成 P12a 旧 `.mpaste` v4–v6 读回与 v7 回写契约；`47599f2` 完成 P12b 启动索引期间多条复制的有序暂存。P12 验收映射见 `docs/verification/p12-history-capture-integrity.md`。P13c 的 Windows 显示亲和性能力已完成隔离契约，真实录屏/共享程序仍待 P13 桌面联验。P14a 的筛选微基准见 `docs/verification/p14a-widget-search-filter-performance.md`。Quick 完整 CTest 为 4/4；桌面验收仍按各切片说明保留。
- **P02 桌面交接**：EmEditor 焦点跳到菜单栏的问题与目标粘贴故障无关；用户要求优先继续功能并减少测试，不再复测此焦点问题。`Ctrl+Win+V` 在本机被系统占用，当前设置为 `Ctrl+Win+Shift+V`；实体按键、目标粘贴与重启仍待用户验收。原生剪贴板短锁实验曾出现空读回或超过预算的阻塞，重启前先诊断发布与接收差异，不继续盲调。
- **P02f5 样本边界**：不要读取、覆盖或删除来源未明条目；清理只按 `docs/verification/p02f5-winv-sync.md` 明确的隔离路径核对。
- **P02f5 反向验收**：Quick 原生 smoke 的唯一标记模式必须跳过启动种子、在创建宿主前暂停剪贴板采集、绑定标记摘要与复用 profile，并只经正常 Quick 发布一次。拒绝不完整或样本缺失的复用 profile 后才能碰系统剪贴板；WinRT 核验按基线匿名化 ID 差集只读唯一新增文本项，摘要匹配后才精确删除并复核基线。
- **P02f3 紧凑工具栏**：P09增加尾部 Paste Stack 按钮后，204 DIP布局要把新增按钮计入可用宽度；不超过240 DIP时缩小固定间距与导航内边距，避免标题再次截断。
- **P04a 短卡片视口**：卡片短于176 DIP时，头部时间和底部元信息会占满布局高度；将外边距压至5 DIP、区块间距压至2 DIP，给正文 Flickable 保留可读视口。契约把滚轮事件发到真实视口并检查正文可见，同时确认时间仍固定在头部。
- **Windows Qt 离屏运行**：设置 `QT_QPA_PLATFORM=offscreen` 时同时指定 Qt `plugins/platforms` 路径。若平台插件未找到，应用可能落回可见 Windows 窗口；核对测试 profile 日志，并在测试后关闭本轮窗口和进程。
- **Windows 构建**：通过 `tools/windows/build.ps1` 注入 MinGW/Qt PATH。若编译器静默以 `0xC0000135` 退出，先确认 `libwinpthread-1.dll` 对启动构建进程可见。
- **Windows 文件替换**：`QSaveFile` 原子替换前关闭同路径源读句柄，避免 Windows 文件共享规则阻止提交；复制或提交失败时保留原文件并记录错误。
- **Quick 布局测试**：`Text.contentWidth` 可能只反映省略后的文本，完整性断言使用 `Text.truncated`。窗口显示与位置器布局需等待稳定，再按裁切后的真实可见区域点击。
- **QtTest 事件时钟**：鼠标操作使用虚拟时钟，滚轮测试使用单调事件时间戳，避免 Flickable 因时间倒退丢弃滚动。
- **安全与数据**：隔离回归使用合成样本和独立 profile；不要清空真实剪贴板、历史、设置或日常目录。构建、离屏验证、系统剪贴板验证与桌面视觉验收分开记录。
- **项目身份**：仓库根为 `D:\Projects\Cpp\MyPaste`，基于 `SeptemberHX/MPaste`。程序目标、资源与配置标识仍是 MPaste，仓库改名不迁移应用品牌、历史或设置。
