# P02g Quick 面板动效

## 实现

`QuickPanelHost.presentationVisible` 驱动 Quick 根面板视觉层的透明度和垂直位移。普通隐藏时，宿主立即取消发布等待并标记面板不可见，经过与 QML 过渡相同的时长后隐藏原生窗口。延时回调捕获显示周期编号，过渡中 Alt+V 再次唤起会将同一组属性目标反转，旧回调不会隐藏新显示周期。退出期间面板内容立即禁用，避免用户在淡出过程中触发条目操作。

Windows客户区动画设置仍由既有 `SPI_GETCLIENTAREAANIMATION` 提供，并在显示及应用重新激活时刷新。减少动画或 Quick 软件渲染会直接应用目标状态。卡片选中边框宽度和悬停遮罩也接入现有 `motionEnabled`。

成功发布继续通过 `publicationHide_` 直接隐藏窗口，焦点恢复和定向发送不等待 QML 动效。

## 验证

`dismissalMotionCanReverseBeforeNativeHide` 先在旧即时隐藏路径失败，随后覆盖开始收起后重新唤起、等待恢复完成、再次隐藏结束。`entranceMotionNeverDelaysHideAndCanBeDisabled` 同时覆盖减少动效时即时隐藏。两者通过 Quick ON 构建的定向 `application_contracts`，使用隔离 profile、offscreen QML 窗口与软件渲染。

没有启动日常面板或 EmEditor，没有访问系统剪贴板。焦点切窗和真实 Windows 桌面关键帧仍待日常窗口人工确认。
