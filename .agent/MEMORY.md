# Active Tasks

> 长期架构与稳定踩坑见 `.agent/patterns.md`。

## 未完成切片

- [ ] P02｜共享 application/session、原始 MIME、稳定 ID 与双宿主入口已实现。用户确认 Esc 和中文输入法搜索有效，EmEditor 中的问题是按快捷键后编辑器焦点跳到菜单栏且关闭面板后不恢复，粘贴本身在其他应用可用；用户明确要求暂不复测。当前快捷键为 `Ctrl+Win+Shift+V`。实体快捷键、目标粘贴和同 profile 重启仍待验收，短锁系统恢复问题已停止盲调，见 `docs/verification/p02-qml-adapter.md`。
- [ ] P02f3r｜日常窗口窄屏标题仍待复核。359 DIP 收起搜索和 204 DIP 展开搜索离屏契约已通过，见 `docs/verification/p02f3-toolbar-title-visibility.md`。
- [ ] P02f5｜Win+V 双向交互尚未完成。用户确认外部复制标记出现在 Win+V 面板，MyPaste 发布到 Windows History 未验；保留报告记录的隔离样本与来源未明记录，见 `docs/verification/p02f5-winv-sync.md`。
- [ ] C01｜前端完成后统一提供清理命令。清理仅限 P02b/c/d 临时文件与全 DONE CSV；保留正式报告、源码、可用构建、手工 profile、运行包和日常数据。
- [ ] P03｜主面板布局、材质、尺寸、多显示器/DPI、唤起与焦点恢复。P03a/b 已完成，真实桌面验收留在 P03。
- [ ] P04｜卡片视觉与内容预览。P04a 已完成。
- [ ] P05｜导航与快捷操作。P05a–d 已完成；系统拖放接收与取消后重拖仍待桌面验收。
- [ ] P06｜搜索与过滤。P06a–e 已完成，覆盖大 MIME、跨看板条件筛选及按内容指纹跳回历史；历史仍在加载时可稍后重试。
- [ ] P07｜Pinboard 整理与历史格式兼容。P07a–g 已完成，真实桌面拖放验收仍待完成。
- [ ] P08｜直接与多选粘贴。P08a/b 已完成，文本按展示顺序合并，本地文件生成去重文件列表；真实目标接收验收留在 P08。
- [ ] P09｜Paste Stack。P09a–c 已完成，原生接收端顺序读回与桌面拖放验收仍待完成。
- [ ] P10｜详情编辑与变换。P10a 已完成 Quick 文本新建、别名及安全正文编辑。
- [ ] P11｜OCR 与内容识别。P11a 独立颜色识别已完成。
- [ ] P12｜采集、持久化、懒加载和重启恢复。
- [ ] P13｜偏好设置与隐私。P13a 托盘暂停/恢复已完成；GNOME 扩展需增加采集代次才能区分恢复后晚到的暂停期快照。
- [ ] P14｜性能与动效。
- [ ] P15｜安装更新与桌面验收。
- [ ] P16｜本地 MCP。
- [ ] P17｜本地智能等效能力。
- [ ] P18｜同步与共享等效能力。

## 已完成里程碑

- [x] P01 系列｜Windows 构建、隔离回归、发布恢复与 P01d/e 联合桌面验收完成，细节见各 `docs/verification/` 报告。
- [x] P02a–P02d、P02f1–P02g｜Quick 面板、导航、卡片、状态、品牌色和动效已实现；完整 P02 桌面验收仍未完成。
- [x] P02 原生导出子项｜热键虚拟键映射及 Quick/Widgets 跨进程 MIME 读回已通过隔离检查，完整 P02 仍待桌面矩阵。
- [x] P07a–P07c｜Quick 自定义看板创建、编辑、归档与恢复完成，细节见 `docs/verification/p07a-create-pinboard.md`、`p07b-edit-pinboard.md`、`p07c-archive-pinboards.md`。
- [x] P03a/b、P04a、P05a–d、P06a–e、P07d–g、P08a/b、P09a–c、P10a、P11a、P13a｜切片状态详见上方 Active Tasks 和各目录 README。

## 经验与交接

- **近期完成（2026-12-04）**：提交 `cc2a86c` 完成 P06e、P08b、P10a、P13a。离屏 Quick/Widgets 构建及定向契约通过；GNOME 桥接代次、原生文件接收与桌面验收仍按上方切片保留。
- **P02 桌面交接**：EmEditor 焦点跳到菜单栏的问题与目标粘贴故障无关；用户要求优先继续功能并减少测试，不再复测此焦点问题。`Ctrl+Win+V` 在本机被系统占用，当前设置为 `Ctrl+Win+Shift+V`；实体按键、目标粘贴与重启仍待用户验收。原生剪贴板短锁实验曾出现空读回或超过预算的阻塞，重启前先诊断发布与接收差异，不继续盲调。
- **P02f5 样本边界**：不要读取、覆盖或删除来源未明条目；清理只按 `docs/verification/p02f5-winv-sync.md` 明确的隔离路径核对。
- **Windows Qt 离屏运行**：设置 `QT_QPA_PLATFORM=offscreen` 时同时指定 Qt `plugins/platforms` 路径。若平台插件未找到，应用可能落回可见 Windows 窗口；核对测试 profile 日志，并在测试后关闭本轮窗口和进程。
- **Windows 构建**：通过 `tools/windows/build.ps1` 注入 MinGW/Qt PATH。若编译器静默以 `0xC0000135` 退出，先确认 `libwinpthread-1.dll` 对启动构建进程可见。
- **Windows 文件替换**：`QSaveFile` 原子替换前关闭同路径源读句柄，避免 Windows 文件共享规则阻止提交；复制或提交失败时保留原文件并记录错误。
- **Quick 布局测试**：`Text.contentWidth` 可能只反映省略后的文本，完整性断言使用 `Text.truncated`。窗口显示与位置器布局需等待稳定，再按裁切后的真实可见区域点击。
- **QtTest 事件时钟**：鼠标操作使用虚拟时钟，滚轮测试使用单调事件时间戳，避免 Flickable 因时间倒退丢弃滚动。
- **安全与数据**：隔离回归使用合成样本和独立 profile；不要清空真实剪贴板、历史、设置或日常目录。构建、离屏验证、系统剪贴板验证与桌面视觉验收分开记录。
- **项目身份**：仓库根为 `D:\Projects\Cpp\MyPaste`，基于 `SeptemberHX/MPaste`。程序目标、资源与配置标识仍是 MPaste，仓库改名不迁移应用品牌、历史或设置。
