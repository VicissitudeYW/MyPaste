# P14b OCR 等待动效

2026-12-05，Windows 11，Qt 6.11.2，MinGW GCC 13.1.0。

OCR 弹层的等待标识遵循共享 `tokens.motionEnabled`。开启动效时运行 BusyIndicator，关闭时显示静态 image 图标。两者使用同一 22×22 DIP 槽，提供“正在识别”的无障碍名称，正文继续提供等待文本和无障碍描述。

## 验证

执行 `tools/windows/build.ps1 -WithTests -WithQuick -Parallel 8 -BuildDirectory build`，构建成功。日志为 `build/p14b-build-final.txt`。

在独立合成 profile、offscreen 和软件渲染环境运行既有 `quickOcrCachedResultKeepsBoardIdentityAndCopyFailureVisible`。结果为 3 passed、0 failed，353 ms，包含初始化、单项业务契约和清理。日志为 `build/p14b-final-41b6e8ef2cf748afb2f53d6e1f53558f/artifacts/application-contracts.txt`。

契约经 application 的同代次 presentation 注入 Pending，切换窗口动效属性，检查两种等待标识的显示、运行状态、尺寸、实际 QAccessible 名称及正文描述。恢复 Ready 后检查等待结束，并沿既有 Escape 关闭流程检查状态清理。执行结束后未发现 MPaste 进程。

首轮构建成功，新增无障碍断言用未提供 QML context 的 QQmlProperty 读取附加属性时得到空值。断言改为读取实际 QAccessible 接口后通过，业务 QML 沿用首轮实现。

星驰独立审查核对完整差异、源码及以上运行证据，需求符合性与代码质量均通过，实质发现为 0。审查记录为 `build/p14b-independent-review.md`。差异空白检查通过。

## 范围

动效偏好通过窗口属性切换。Windows 系统偏好变化、真实 OCR 引擎以及桌面视觉效果尚未验收。
