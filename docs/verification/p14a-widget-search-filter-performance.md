# P14a Widgets 搜索过滤性能

## 改动

- 双重 `ClipboardBoardProxyModel` 过滤链将候选索引逐层映射回源 `ClipboardBoardModel`，直接读条目指针并调用条目搜索，避免通过 `ItemRole` 取值而深复制 `QMimeData`。其他 `QAbstractItemModel` 源保持原有 role 读取兼容路径。
- MIME 尚未载入的历史条目以 `Qt::CaseInsensitive` 直接搜索缓存正文、标题、网址和别名，不再将整段长正文和各字段重复复制为小写字符串。该分支也不再为每条候选生成查询的小写副本。

## 隔离微基准

环境为 Windows 11、Qt 6.11.2、MinGW 13.1，Quick 与 Widgets 同时编译。使用默认 Widgets 隔离应用契约，在独立 profile/offscreen 平台生成 100、1,000、10,000 条每条 1 KiB 的轻量正文。单次同进程测量以相同关键词逐条筛选，比较复制 `ClipboardItem` 后搜索与筛选代理直接读取模型条目。每组均确认唯一尾部目标命中，另验证轻量条目的别名、标题、网址忽略大小写匹配。

| 条目数 | 逐条复制并搜索 | 代理筛选与结果计数 |
|---:|---:|---:|
| 100 | 0.442 ms | 0.142 ms |
| 1,000 | 2.676 ms | 1.343 ms |
| 10,000 | 30.184 ms | 12.321 ms |

每个值是同进程预热后五轮同义大小写查询的中位数。2026-12-05 运行日志保存在 `build/p14a-final-7b910aee701948658fe15e1f1d872159/artifacts/application-contracts.txt`。这些数据覆盖合成路径的同步筛选耗时，列表绘制、磁盘全文搜索、启动加载和真实桌面帧率测量仍属于 P14 后续范围。

## 检查

- Quick+Widgets Debug 测试构建通过。
- `widgetSearchFiltersLargeLightweightHistories` 与 `widgetSearchPaginationUsesFilteredProxyRows` 定向运行共 4 passed、0 failed（含初始化和清理）。分页契约确认嵌套筛选后的分页按代理结果行号计算，只命中第二页第三条稀疏结果。
- `git diff --check` 通过。
