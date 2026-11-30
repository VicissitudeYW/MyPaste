# P02 C++ 应用接口与 QML 适配实施方案

> **For agentic workers:** 批准后使用 executing-plans，由主代理执行并安排独立只读审查。**用户已于2026-11-30批准；实现、独立审查修复及隔离验证完成，真实桌面验收待进行，P02不勾选。**

**Goal:** 独立Qt Quick顶层面板和Widgets回退共享C++板块状态、模型及粘贴编排，完成合成样本对照。

**Architecture:** 保留现有数据/平台内核，抽出板块会话和应用命令。两个宿主负责各自窗口、焦点和视觉事件，不维护两份持久化或发布恢复规则。

**Tech Stack:** C++17、Qt 6.11.2、MinGW 13.1、Qt Qml/Quick、现有CMake及隔离profile。

**Spec:** `docs/superpowers/specs/2026-11-28-paste-windows-design.md`第5节与P02；基线见`docs/verification/p01de-joint-acceptance.md`。

## 实施前证据（方案审批时）

- `ClipboardAppController.h`持有`ScrollItemsWidget*`与`QWidget*`；捕获/同步/板块事件仍依赖窗口。
- `ScrollItemsWidget`拥有板块service/model和装载回调，需要迁移共同数据职责；不能让QML暗建隐藏Widgets窗口充当内核。
- `ClipboardBoardModel`已有name索引和自定义角色，但没有QML角色名，部分角色返回完整ClipboardItem或QPixmap。
- 本机Qt目录缺少Qt6Qml、Qt6Quick、Qt6QuickControls2的CMake模块；批准后才补齐同版本官方组件并校验，不升级已验收Qt基线。

## 当前切片方案（12行，已批准）

1. 固定`7a31977`源码及`e1e7837c`联合验收为回归基线，使用独立`build/p02-qml-build`和合成profile。
2. 批准后扩展`tools/windows/bootstrap.ps1`，补齐Qt 6.11.2 QML/Quick组件和校验记录，保留既有工具链及根运行包。
3. 在`CMakeLists.txt`增加默认关闭的`MPASTE_ENABLE_QUICK_UI`，默认Widgets配置保持可独立构建。
4. 新增`app/ClipboardBoardSession.*`，承接service/model所有权、装载和缩略图更新，Widgets绑定同一会话。
5. 新增`app/ClipboardApplication.*`，提供基于board ID/item ID的查询、选择与发布命令，迁出对窗口的直接引用。
6. 在`widget/ClipboardAppController.*`、`ScrollItemsWidget.*`、`MPasteWidget.*`接回共享会话/命令，保持已验收Widgets行为。
7. 新增`quick/ClipboardQuickModel.*`，只暴露稳定ID、类型、标题、显示文本、来源、时间、状态及图片URL，不暴露原始MIME。
8. 新增`quick/ClipboardImageProvider.*`，提供有界QImage缓存、版本化URL及过期结果丢弃，复用既有后台读取。
9. 新增`quick/QuickPanelHost.*`与`qml/Main.qml`独立顶层面板，在`MPaste.cpp`以`--ui=widgets|quick`选择，默认Widgets并可显式回退。
10. QML粘贴走同一异步发布/Windows会话，先固定目标身份，发布确认后才隐藏/发送，取消及失败保留原保护。
11. 批准后先写模型角色、会话生命周期、图片失效及宿主参数的RED回归，再实现并执行两配置构建、CTest及默认fixture。
12. 用合成样本验证两界面同条目、原格式导出、中文IME、渲染及实际前台恢复，分别记录自动结果与待人工观察项后提交。

## Global Constraints

- 只实施P02，保持`.mpaste`格式、配置路径、敏感过滤及已验收发布/取消机制；不顺带实现后续切片。
- 共享会话不持有QWidget。模型身份使用board ID与item name组合，不以易变行号或内容指纹充当唯一ID。
- item ID在命令发起时解析并快照；无效或已删除ID拒绝。QML只取显示字段，完整MIME保留在C++。
- GUI状态在主线程；磁盘读取继续经后台service。图片提供器消费预备QImage快照，不在渲染线程操作QPixmap或读盘。
- QML路径不得暗建旧主面板；默认Widgets构建、运行及既有fixture继续可用。关闭Quick构建时请求quick或传入非法宿主参数须明确拒绝，不静默改变用户请求。
- 本片最小面板用于接口和宿主对照，正式Paste布局/材质/类型卡片/动效分别留给P03/P04/P14。
- 修改源码文件头及所属README；新增app/quick/qml目录的README随获批实现一并维护。
- 不访问真实历史或覆盖根运行文件，不为本片反复启动系统剪贴板测试。

## Review Focus

- 切换宿主或销毁窗口时，共享service/model和异步回调不悬空、不重复采集。
- 条目删除/重排/板块切换后，命令仍按稳定ID解析，不误粘贴其他行。
- 缺图、图片版本更新、越界请求及过期后台结果不导致崩溃或无限缓存。
- QML中的中文预编辑不得提前触发最终搜索或Enter粘贴。
- 发布失败/等待取消与焦点变化仍阻止隐藏及发送，不倒退P01d/P01e契约。

## 获批后的验证计划（原方案与当前结果）

- `tools/windows/build.ps1`已新增`-WithQuick`传递CMake开关，默认关闭Quick。
- Widgets回退：`./tools/windows/build.ps1 -WithTests -BuildDirectory 'build/p02-widgets-build'`，再运行同目录默认`verify.ps1`。
- Quick配置：`./tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory 'build/p02-qml-build'`，再运行该目录CTest、默认fixture和新增Quick隔离回归。
- 针对role插入/删除/重排、会话销毁、无效ID、图片失效和宿主参数分别先确认RED，再验证GREEN；不创建只比较源码文本的测试。
- 实际IME、渲染及Windows前台恢复单独记录证据，默认离屏通过不等同真实桌面通过；需要用户操作时先准备具体入口，不盲目重复联合轮。
- 最后执行`git diff --check`与`git diff --cached --check`，只提交当前片文件；未验证项明确保留，不能提前勾选P02。

## 官方资料与限制

Context7先查询`/websites/doc_qt_io_qt-6`失败，随后`/qt/qtdeclarative`返回最近索引6.11.3；没有把它描述成6.11.2专版。官方网页QQuickImageProvider、C++ Models及C++属性集成页均HTTP200；网页搜索返回无关内容，不作为有效交叉证据。实施时仍以固定6.11.2工具链实际构建和测试为准。

以上是方案审批时的资料边界；当时只读取源码、检查依赖并编写文档。批准后已补齐固定6.11.2组件并实施，未升级工具链。最终证据及资料复核见`docs/verification/p02-qml-adapter.md`。

## 实施结果（2026-11-30）

- 实施基线`283c95b`。共享会话/命令、安全QML模型、独立Quick宿主、图片缓存与可选构建均落地，没有隐藏Widgets主面板。
- 第二页新采集及独立审查5项P2均已行为RED→GREEN；Quick契约21/0，Widgets契约14/0，固定profile重复CTest通过。
- 最终Quick `9b98e910`、Widgets `66d02803`各4CTest、119+107fixture及20根运行文件哈希核对通过，未申请系统剪贴板许可。
- PrepareOnly准备4条合成历史；复用后历史/INI/标记哈希未变。7项真实CLI拒绝及3项脚本边界通过，未启动手工桌面。
- 真实IME、双宿主人工对照、Windows前台与正文读回仍待验。P03/P04正式Paste视觉、Linux/Wayland及发布包未在本片验收。
