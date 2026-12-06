# P04n 大预览头部键盘焦点

2026-12-06 在主工作区 `D:/Projects/Cpp/MyPaste` 实施。

## 改动

Widgets 大预览的粘贴、复制、在浏览器中打开、识别文字和另存为五个现有动作恢复 `Qt::TabFocus`。按钮关闭 `autoDefault`，显示预览时焦点回到对话框。初始 Space 关闭，Tab 到动作后 Space 激活，Return 继续经过预览粘贴入口。关闭按钮也有显式 TabFocus 与焦点轮廓。

轮廓采用完整设置已有的 2 DIP `#5B8DEF` 描边。动作内容高度为 24 DIP、水平 padding 为 11 DIP，加上透明边框后外高维持 28 DIP。关闭按钮内容为 28×28 DIP，加边框后外尺寸维持 32×32 DIP。样式仅附加在预览对话框，描边尺寸和颜色为工程选择。

## 验证

Quick Debug 的成功构建命令为 `./tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，退出码 0。记录见 `build/p04n/build-result.json`、`build.log`。前一次执行会话在链接阶段被宿主回收，未获得退出码，本报告仅以后续隐藏 helper 完成的构建计成功。构建保留既有 AutoMoc、QDateTime 弃用及其他契约 narrowing 警告。

精确筛选 `widgetsPreviewActionsSupportKeyboardFocus,widgetsPreviewHeadersKeepLiteralAliasAndSource`，浅深主题各文本、图片和链接六个新数据行，加上字面标题回归、初始化与清理，共 9 PASS / 0 FAIL / 0 SKIP，2636 ms。记录见 `build/p04n/contracts-result.json` 与隔离 profile 的 `artifacts/application-contracts.txt`。

新契约先检查五个按钮的初始 TabFocus、非自动默认和非默认属性，再核对按类型显隐、真实正反 Tab 顺序、进入及离开焦点的实际顶部像素、动作与关闭按钮的外尺寸及导航前后几何一致。可见的粘贴、复制、OCR、另存为逐一使用 Space 检查一条 clicked、一个对应意图及条目身份，且 checked 外观恢复。初始和复制焦点下 Return 都只发粘贴，初始 Space、复制焦点 Esc、关闭按钮焦点 Space 都关闭且不增加发布意图。

六张复制焦点合成 PNG 保存在 `build/p04n/contracts-e42e2405f9444d5bb7872bdddbde8f40/artifacts/p04n-{light,dark}-{1,2,3}.png`。主流程查看浅色图片与深色链接两帧，其他四帧由同组像素断言覆盖。所用新 GUID profile、Hidden/offscreen/software、显式 Qt 平台插件路径均见 runner。所属 PID 1580 已正常退出，见 `process-check.json`。五项保护路径的 SHA256 匹配，见 `protected-after.json`。

## 审查与边界

两组独立星驰 GPT-6.1 Verifier 与干净上下文 Skeptic 的规格和质量结论均为 PASS，确认新增缺陷与未关闭确认缺陷均为 0 项。报告分别见 `build/p04n/verifier-control.md`、`verifier-contract.md` 与 `skeptic.md`。三者均核对冻结源码、构建和原始契约证据，未重新运行应用。主流程另核对四个冻结文件及五个保护路径的当前摘要一致。

最初的直接 HTTP 审查路由两次返回 400 `Upstream request failed`，错误保留于 `build/p04n/verifier-control-error.json` 与 `verifier-contract-error.json`。这些失败未计入审查通过结论，最终三轮独立审查使用平台星驰 GPT-6.1 子 Agent 路由完成。

运行仅使用合成条目并在契约内确认系统剪贴板关闭。外部浏览器动作覆盖 Tab/Shift+Tab 与焦点像素，外部打开未动态执行。OCR 与保存只观察对话框信号，未执行真实识别或原生选择器。Keypad Enter、链接 Markdown 快捷键及图片缩放键未在本组重复运行，正文现有鼠标选择路径沿用。

构建工作树同时含父流程已授权的 P14i QML 和既有 `qml.qrc` 改动，本片定向验证只验收上述 Widgets 行为。offscreen 提示不支持 raise/propagateSizeHints，工具链字体目录缺失造成部分图标字形回退。真实桌面、实际系统主题、物理 DPI、多屏和原生焦点体验仍按 P04 总项保留。
