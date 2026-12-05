# C01 前端临时材料清理说明

2026-12-06 在 `D:/Projects/Cpp/MyPaste` 核对原 P02b/c/d 清理约定，并交付当前精确命令。此次交付完成 C01 的命令提供事项。P03/P04 的原生桌面验收继续按功能清单跟踪。

## 已有清理结果

`build/p02-frontend-cleanup-result.json` 保存 `Apply=true`、`status=completed`、`PendingTasks=0`，以下七个原目标均列入 `Deleted`。此次逐个执行 `Test-Path -LiteralPath`，结果均为 False。

| 仓库内原目标 | 当前存在性 |
| --- | --- |
| `build/p02b-work` | False |
| `build/p02cd-work` | False |
| `.superpowers/sdd/2026-11-30-paste-toolbar-navigation` | False |
| `.superpowers/sdd/2026-11-30-paste-cards-states` | False |
| `P02b 工具栏与导航 TO DO list.csv` | False |
| `P02cd 前端统一完成 TO DO list.csv` | False |
| `build/cleanup-p02b-process.ps1` | False |

旧入口 `build/cleanup-p02-frontend.ps1` 也已不存在，与原报告记录的成功后自删行为相符。旧报告中的执行命令只供历史追溯。此次核验记录为 `build/c01/inventory.json`。

## 当前精确命令

当前根目录全 DONE 的旧清单只有 `P02f4 Alt V TO DO list.csv`，共三行。它已被 Git 跟踪，实际删除后会出现该文件的 Git 删除差异。

在 PowerShell 中执行以下命令可预览这一文件的清理。需要实际删除时，移除最后一行的 `-WhatIf`。

```powershell
$target = 'D:\Projects\Cpp\MyPaste\P02f4 Alt V TO DO list.csv'
if (Test-Path -LiteralPath $target -PathType Leaf) {
    $file = Get-Item -LiteralPath $target -Force
    if ($file.Attributes -band [IO.FileAttributes]::ReparsePoint) {
        throw '目标为链接，停止清理。'
    }
    $rows = @(Import-Csv -LiteralPath $target)
    if ($rows.Count -eq 0 -or @($rows | Where-Object { $_.status -cne 'DONE' }).Count -ne 0) {
        throw 'CSV 含未完成项或无数据，停止清理。'
    }
    Remove-Item -LiteralPath $target -WhatIf
}
```

`P02 桌面验收 TO DO list.csv` 和 `P17c 当前应用上下文 TO DO list.csv` 均有未完成项。当前 C01 清单在本片全部完成后由流程收尾。

## 检查记录

此次仅执行命令语法解析与 `-WhatIf` 预览，确认目标文件随后仍存在且 SHA-256 一致。结果见 `build/c01/preview-check.json`。三路径文档变更通过 `git diff --check` 与提交前缓存差异检查。

正式报告、源码、可用构建、手工合成 profile、运行包、日常数据及来源未明记录继续按原保留约定管理。P02f 的构建、快捷键备份和运行资料仍有各自的历史用途。
