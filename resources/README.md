<!--
input: 依赖 resources 目录的实际资源结构、应用图标源与多尺寸派生文件。
output: 提供 resources 目录的中文说明、文件清单及 SVG/PNG/ICO 应用图标同源维护约定。
pos: 资源目录说明文档。
update: 修改本目录文件时，同步更新本 README。
-->

# resources

> `resources` 目录存放应用打包进程序的静态资源，包括图标、音效和样式子目录。

## 目录职责

- 提供界面图标、菜单图标和状态图标等 SVG / PNG 资源。
- 提供应用提示音与 QSS 样式表入口。

## 文件说明

- `*.svg`：界面图标资源，例如保存、删除、详情、设置、收藏、菜单、在浏览器中打开（`open_link`）等按钮图标。
- `mpaste.svg`：陶土珊瑚底、瓷白便签与深炭灰长尾夹应用图标的 SVG 包装源，内嵌 512×512 透明圆角 PNG。
- `mpaste.png`：512×512 透明圆角应用图标，用于 Qt 窗口、托盘与界面品牌展示。
- `mpaste.ico` / `mpaste.rc`：Windows 程序图标，包含 16/20/24/32/40/48/64/128/256 像素九个尺寸；CMake 显式追踪 ICO 依赖，替换后会重新编译 RC。
- `sound.wav`：复制提示音（16 位 PCM WAV，由系统直接播放，不经解码器）。
- `style/`：QSS 样式目录。
- `README.md`：当前目录说明文档。

## 维护约定

- 新增资源时，确认已经加入 `resources.qrc` 并且命名语义清晰。
- 替换图标时，注意界面中现有尺寸、颜色和可读性是否仍然合适。
- 应用图标由选定设计图导出为 512×512 透明圆角 `mpaste.png`、九帧 `mpaste.ico`（16–256px）及同步包装的 `mpaste.svg`，并确保小尺寸浅深底预览与 EXE 内嵌图标清晰。
- 若本目录结构或职责发生变化，请同步更新本 README。

## Recent Notes

- 新增了深色主题下使用的 `*_light.svg` 亮色图标变体，用于提升图标对比度。
- `resources/style/darkStyle.qss` 现在承载深色主题的额外样式覆盖。
- 新增了 `settings.svg`、`info.svg` 和 `quit.svg`，用于主窗口与托盘菜单按钮。
- Added rename icon variants (`rename.svg`, `rename_light.svg`) for context menu actions.
- `save_black_light.svg` supplies a readable save icon for dark context menus.
