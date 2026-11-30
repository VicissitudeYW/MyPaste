# P02应用接口与QML适配验证

2026-11-30 P02b收尾更新：工具栏与导航、一次独立审查及集中修复完成，最终Quick36/0、Widgets14/0，各4CTest/119+107fixture/20原运行文件哈希通过。旧31/1已定位为测试鼠标/滚轮时钟混用，未放松可达或完整ID断言；原P02真实桌面矩阵仍未完成。当前美化版构建与PrepareOnly入口为`build/p02b-ui-build`，使用方法见[P02b验证](p02b-toolbar-navigation.md)，下方旧P02入口作为当时的对照记录保留。

2026-11-30。12行方案已批准，实现基线283c95b；P01d/e用户联合通过仍为e1e7837c，不重跑/覆盖。本片实现、独立审查修复及隔离验证已完成，真实桌面尚未验收，P02保持未勾选，不进入P03。

2026-11-30 UI优先更新：用户先后启动Quick/Widgets并明确Widgets在底部，旧普通窗口属于Quick。获批P02a为Quick加入底部无边框外壳与独立苹方排版，新增几何/字体/合成布局及短卡片滚轮查看契约；P02b工具栏现已完成实现/隔离验证，后续P02c/d继续类型卡片和整屏视觉，P02真实IME/前台/MIME矩阵仍未验，不以截图自动勾选。见[P02a](p02a-panel-typography.md)。

## 范围

固定Qt6.11.2/MinGW13.1，bootstrap -WithQuick下载官方Declarative并核对SHA-1、记录SHA-256。默认关闭Quick，独立两build。sessions共享service/model与数据规则，application共享采集/发布/原生会话/OCR/同步；Widgets兼容，Quick独立顶层。稳定ID、MIME留C++、安全角色、版本化有界QImage缓存。发布确认后才隐藏/发送/重排。

## RED/GREEN

过程保留于build/p02-work和.superpowers/sdd/2026-11-30-p02-qml-application-adapter。

| 记录 | 结果（含init/cleanup） |
|---|---|
| red-profile | 4项缺实现失败，不把配置错误算行为RED |
| roles-cache-red-dfcf67ce → roles-cache-green-12723258 | 角色/图片版本容量，RED→6/0 |
| application-red-41734165 → application-green-c6a05aac | 所有权/稳定ID/MIME/拒绝不重排，RED→8/0 |
| host-capture-red-d8e724ee → host-import-path-check-1735d931 | 跨宿主升级/QML/IME，RED→10/0 |
| boundary-startup-red-3b7e9a8f → boundary-startup-green-9197db67 | sourceModel间接暴露/微小图片项数/实际CLI，RED→12/0 |
| view-policy-red-557575bd → compatibility GREEN | 首项时间/收藏跨逐出/分页待保存/离屏字形4项RED，修复后16/0 |
| second-page-red-b598bdcb → second-page-green-final-6ec33f5d | 55条磁盘历史第二页捕获不提前清行；RED→17/0 |
| shift-enter-red-ad5d5c58 | 真实Main.qml搜索焦点Shift+Enter参数RED，纳入下行最终GREEN |
| review-fixes-red-942f6265 → review-fixes-green-4ff22d03 | 首次采集/Shift+Enter/轻图片/保留期，17/4→21/0 |
| repeat-ctest-red.txt → qml-repeat-ctest-green.txt / widgets-repeat-ctest-green.txt | 唯一板块名隔离持久化场景；两配置重复application_contracts均通过 |

独立只读审查发现5项P2，无P0/P1；第二页问题另计，全部修复并有行为回归。搜索按键使用真实QML与QTest，仅替换发送边界；首次采集仅替换OS monitor输入，真实装载、去重、保存照常执行。持久化场景用UUID板块名保留旧数据而不污染复跑。审查报告保留于`.superpowers/sdd/2026-11-30-p02-qml-application-adapter/review-final.md`，最终修复对应上表，无延后小项。

两次客户端链接中断分别留下全零头95,550,528及94,968,834字节EXE，保留为`build/p02-qml-build/MPaste.interrupted-20261130-132641.exe`及`MPaste.interrupted-20261130-142705.exe`；重新链接恢复，不记产品正文粘贴失败。

## 最终隔离结果

| 配置 | 默认报告（均在对应build/p01-verification下） | 应用契约 | CTest | fixture两次启动 | 根运行文件 |
|---|---|---|---|---|---|
| Quick ON | p01-run-9b98e91087794c93b449b80a39b96ce2/summary.json | 21/0 | 4/4 | 119+107，零失败 | 20个哈希未变 |
| Quick OFF / Widgets | p01-run-66d02803193848d7a66402138873b0ee/summary.json | 14/0 | 4/4 | 119+107，零失败 | 20个哈希未变 |

两报告均为`passed=true`、`systemClipboardRequested=false`、`manualDesktopAcceptance=not_run`。两配置在默认CTest后再次执行application_contracts均通过；详见`build/p02-work/final-suite-evidence.json`和两份repeat-ctest-green日志。构建/验证日志为该目录的quick-reviewed与widgets-reviewed文件；测试结果不扩展为系统剪贴板验收。

真实main子进程离屏启动显示三条合成卡片，断言无Widgets顶层；已查看`build/p02-qml-build/p02-contract-profile/startup-child-c7f71d59484246d7890aeb7c4c1d237f/artifacts/quick-startup.png`，中英文可读。此图仅是P02最小界面与字形检查，不是正式Paste视觉或真实桌面验收。

`build/p02-work/final-boundary-check.json`记录7项真实子进程CLI退出2（Quick OFF请求Quick、非法/重复/缺值宿主、smoke/契约缺profile及smoke宿主错误）和3项手工脚本拒绝（profile越界、无标记、OFF构建）。PrepareOnly复用4条样本后，历史/INI/标记文件前后哈希一致；未启动桌面或系统剪贴板。补查脚本最初两次断言分别误匹配诊断文本、选用了build外的无标记路径，已校正验证脚本；产品拒绝行为未改。

## 自动命令

```powershell
./tools/windows/build.ps1 -WithTests -BuildDirectory 'build/p02-widgets-build'
./tools/windows/verify.ps1 -BuildDirectory 'build/p02-widgets-build'
./tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory 'build/p02-qml-build'
./tools/windows/verify.ps1 -BuildDirectory 'build/p02-qml-build'
./tools/windows/p02.ps1 -PrepareOnly
```

默认verify不访问系统剪贴板；Quick CTest软件/offscreen。qt.conf和手工入口提供导入路径；发布包扫描已接线，包未验收。

## 桌面待验

p02.ps1 -PrepareOnly只种4条合成样本并保留JSON/手测表/启动命令。用同ProfileDirectory分别-Ui quick/widgets启动，切换前托盘退出；实际启动会替换共享剪贴板为合成种子，开放Win+Alt+V/托盘/追踪，先手动退出冲突管理器。

本轮已准备的profile及使用方法（先退出冲突实例；第二次启动前从托盘退出第一个宿主）：

```powershell
$profile = (Get-Content -LiteralPath 'D:/Projects/Cpp/MyPaste/build/p02-work/prepared-profile.txt' -Raw).Trim()
./tools/windows/p02.ps1 -Ui quick -ProfileDirectory $profile
# 对照时先退出Quick，再执行：
./tools/windows/p02.ps1 -Ui widgets -ProfileDirectory $profile
```

profile为`build/p02-qml-build/p02-manual-1bbbbf1e4592426aa16b4c799c0a29df/synthetic-profile`；初次session.json仍为prepared/not_run、无PID，每次实际启动另留session与manual-results，不自动判通过。本轮没有启动上述桌面命令。

尚需真实观察：中文IME选词/提交、同profile双宿主、原格式/纯文本/图片读回、唤起前目标、失败/等待取消无晚到发送、重启保留。不把合成事件/截图/旧P01结果写成上述通过。搜索限载入预览，不是P06；最小面板不是P03/P04视觉完成证据。真实历史/配置、根运行包及敏感过滤保持原边界。

## 官方资料

Context7 /websites/doc_qt_io_qt-6无6.11.2专版，明确返回当前；官方网页HTTP200，标题6.12.1，未因此升级。记录build/p02-work/official-docs-check.json。

最终补查Keys/TextInput仍为官方当前6.12.1页，核对BeforeItem、特定键处理与accepted规则；Context7同主题检索在本轮实施期间已执行。两次限定官方域的Bing网页搜索返回无关结果，未作为技术依据；当前客户端无独立web搜索工具，直接HTTP保留搜索和官方原页核对记录于`build/p02-work/official-keys-web-check.json`。无精确6.11.2在线文档覆盖的部分，以固定6.11.2实际构建及按键/预编辑回归为准，不据当前文档声称版本完全相同。

- [图片provider](https://doc.qt.io/qt-6/qquickimageprovider.html)：请求可重入，engine拥有provider。
- [ListModel](https://doc.qt.io/qt-6/qabstractlistmodel.html)：roles和行信号。
- [TextInput](https://doc.qt.io/qt-6/qml-qtquick-textinput.html)：预编辑保护。
- [Keys](https://doc.qt.io/qt-6/qml-qtquick-keys.html)：按键优先级与传播。
- [Controls](https://doc.qt.io/qt-6/qtquickcontrols-styles.html)：Basic样式。
