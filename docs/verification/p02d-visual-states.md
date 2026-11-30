# P02d 主面板状态与整屏

2026-11-30，承接P02c的`a5377af`；本组唯一独立审查覆盖`a081b5f`之后的P02c/d。用户批准连续完成前端，后明确要求更新日常应用并启动。范围是已批准的主面板视觉，不扩展P05及以后的新业务。

## 实现

- 空历史、空收藏、搜索无结果和装载中分别显示；无结果可清除搜索并返回输入焦点。
- 装载状态复用service的index/pending/deferred信号；主题配置及系统色系变更实时通知，不重建窗口或新增I/O轮询。
- 图片依据实际Image状态显示预览/正在载入/暂不可用，包括过期provider URL；无标题链接保留现有有界PlainText内容作为标题回退，同站链接可区分。
- 正常高度图片与说明适配，极短面板压缩内边距并隐藏普通页脚；错误仍显示，卡片内容保留纵向滚动。
- 透明色合成到已知卡底并以线性亮度选择黑白前景；原色值文字保留。
- 140ms整体入场及100ms选中颜色过渡；读取Windows客户区动画偏好，software默认禁动画，隐藏和取消即时生效。
- 搜索/切组清理过期错误；只有发布失败提示Enter重试，目标窗口缺失仍保留相应恢复指引。

不改原始MIME、磁盘格式、稳定ID、敏感采集过滤及既有发布/取消控制器。

## 回归与一次独立审查

初始状态回归38/4 RED；实际过期provider用例后43/2 RED，修正后`p02d-resume-green-e6746a3b74fd440db33199ddd401700b`为45/0。审查发现无标题同站链接丢失内容；真实双链接用例在`p02d-review-red-36332d74e38b400db7d03cf740d58ee4`失败，再恢复既有预览回退。最终套件新增为46项。

逻辑缩放暴露的测试设施假设也已定位并保留失败证据：grabWindow返回物理像素但QImage的DPR为1；位置器在信号到达后仍可能待polish；QtTest混合滚轮时钟和固定四分之一刻度的距离不能保证到达短卡底部。测试改为实际surface坐标、先polish再点击、单调滚轮事件、细刻度观察正文后完整刻度到达底部；没有修改产品滚动参数或放宽正文/时间可见断言。

最终Quick默认`build/p02cd-ui-build/p01-verification/p01-run-c915637a96f84a59a4e2ffcef93a88cf/summary.json`为passed；Widgets默认`build/p02b-widgets-build/p01-verification/p01-run-78aa6841037a4d3fb918522f74d156df/summary.json`为passed。两配置各4/4 CTest、119+107 fixture、20个原运行文件哈希不变；Quick46/0、Widgets14/0。Widgets最后一次源码变更之后的追加内容仅在Quick条件编译段中。`git diff --check`通过。

三档独立profile的应用契约各46/0：

| QT_SCALE_FACTOR | build/p02cd-ui-build 下的最终profile |
|---|---|
| 1.25 | p02d-delivery-scale-1_25-96bdc9d422f24743a7815773b25e7c15 |
| 1.5 | p02d-delivery-scale-1_5-ec36df048dad44e4806e3d8a9d70a92f |
| 2 | p02d-delivery-scale-2-35331f484ebc434ead2fdfc9ebfc50c2 |

每份`artifacts/application-contracts.txt`与14张主面板矩阵PNG保留；另实际查看200%极短面板及滚动到底图。旧失败报告均保留原结果，不拼接为通过。

## 验证边界与保留项

已实际查看宽屏深浅色、搜索空态和268×168短屏合成图；全部为offscreen/software，使用msyh回退。原生字体探针此前匹配PingFang SC，日常包不复制/分发字体。逻辑缩放不等同于物理多屏/DPI、Windows原生材质、真实IME或外部目标粘贴验收；P02/P03/P04整项不因此勾选。

唯一审查的Minor暂留：持久delegate的相对时间缺少共享显示时钟，面板长时间驻留后可能显示旧的“刚刚”。不为此引入每卡片定时器；正文、原始时间和粘贴内容不受影响。

执行取舍：沿用现有功能分支、CSV/ledger替代本客户端不可用的计划控件；成本是没有实时计划界面。过程材料保留至用户统一清理；成本是临时磁盘占用。原生行为、P02b及P05+没有被本次隔离审查重新宣称通过；成本是相关验收/功能继续待办。日常交付使用版本化包和明确Quick快捷方式，保留根旧包回退；成本是多保留一份运行目录。

## 最终统一清理

唯一入口`build/cleanup-p02-frontend.ps1`默认预览，显式`-Apply`才删除7个精确列出的scratch/ledger/全DONE CSV/旧清理入口，并在成功后移除自身。不调用CIM，运行中拒绝，不停止任何进程。拒绝仓库外、reparse、已跟踪源文件、含手工profile的目标，以及未完成的P02d/e或CSV。

保留源码、正式报告、全部可用构建/运行依赖、全部手工profile、官方参考、最终截图与验收报告、日常安装包/备份和根原运行包。本轮仅预览，不执行实删；C01继续待用户运行。
