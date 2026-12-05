# P11b Quick 图片文字识别与搜索

图片卡片右键提供“识别图片文字”，通过共享 `ClipboardApplication::requestItemOcr(boardId,itemId)` 发起。结果弹层支持可选纯文本、下一处查找、错误反馈和复制结果。复制使用共享剪贴板发布流程，确认成功后才显示“已复制”，失败保留识别文字。

手动和自动请求使用独立代次并绑定应用实际 board ID、条目 ID 与内容指纹。同名但内容不同的看板条目分别核验。Widgets 翻页导致来源暂时离开模型时，从原板的轻量文件核验来源。删除或改变内容会使旧结果失效，旧持久化工作按代次失效。

OCR 侧车以 `QSaveFile` 原子写入并携带内容指纹，搜索索引跳过指纹不匹配的结果，兼容旧侧车无指纹的记录。首次保存较慢时，每个来源或同内容副本分别等待板服务的保存完成事件，再核对代次与指纹并写入侧车。Quick 搜索代理监听持久化更新，识别结果写入后重新执行当前查询。

Windows 继续使用系统 `Windows.Media.Ocr`。每个后台工作使用独立临时目录，路径单独编码，超大图片按引擎最大尺寸等比缩小。语言、引擎、进程失败与超时均返回错误，超时等待进程结束后清理目录。

## 验证记录

2026-12-05 执行 `tools/windows/build.ps1 -WithTests -WithQuick -BuildDirectory build`，集成构建通过。

以下两项契约在 `QT_QPA_PLATFORM=offscreen`、软件渲染和隔离 profile 下通过，计入初始化与清理为 4 passed、0 failed。

- `quickOcrCachedResultKeepsBoardIdentityAndCopyFailureVisible` 验证两板同 ID 不串结果、应用 board ID 与 session category 不同、缓存命中不启动引擎、结果按纯文本显示、中文查找、复制失败保留正文、取消后可重试、300×200 短窗和 Esc 清理。
- `quickOcrSidecarRefreshesActiveSearchAndRejectsStaleFingerprint` 验证侧车更新刷新当前查询、内容指纹失配排除，以及旧侧车空指纹兼容。

契约日志位于 `build/p11b-final-3fffe82b4efa420ab731b11a35e42940/artifacts/application-contracts.txt`。Windows OCR PowerShell 脚本通过语法解析，结果弹层通过 qmllint。`git diff --check` 通过，测试结束后无 MPaste 进程。

## 验收边界

本片定向验证使用合成图片和 OCR 侧车缓存。Windows 系统识别引擎、语言包、桌面包身份兼容性和实际识别准确率仍需真实样本验收。当前 OCR 结果只有纯文本，查找高亮位于结果正文中，图片词框坐标留待后续切片。
