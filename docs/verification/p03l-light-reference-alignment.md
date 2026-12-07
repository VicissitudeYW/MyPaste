# P03l 普通浅色面板与卡片参考收敛

日期：2026-12-07。状态：批准范围的样式修改、受控验证及独立审查完成；用户已批准[方案](../superpowers/specs/2026-12-07-p03l-reference-alignment-design.md)。承接[P03k](p03k-card-layout-and-scale.md)，只覆盖普通浅色主面板及类型卡片。本片是向一比一目标的收敛，非全量逐像素完成声明。

## 参考与尺度

官方原图 `build/p03j/references/official-panel.png` 为2400×916宣传合成图，SHA256 `2833cd4ea080c6df3b0ed2dab0489b29f97b4ca2dc692f1da5d973e15ab4ba7b`。固定ROI及阈值测量见 `build/p03l/reference-measurements.json`，脚本 `measure-reference.ps1` 可重算。坐标从0开始，右/下边界不含端点，抗锯齿边界约±1–2源像素。

Notes完整卡为 `(998,377,247,247)`，Safari为 `(727,377,247,247)`。官方全部区域共用 `256/247=1.03643724696` 的等比尺度；256仅为项目归一化锚点，不是官方DIP。产品before和after也各自以实际完整卡宽计算一个统一尺度，不能逐区域改变比例。对照工具 `build/p03l/compare-reference.ps1` 保存三方输入摘要和尺度；不计算不同素材的全屏相似度分数。

| 区域 | 源图测量 | 归一化目标与边界 |
| --- | --- | --- |
| 卡头 | 54±1 px | 55.97±1.04，采用56 DIP上限 |
| 卡间距 | 24±2 px | 24.87±2.07，采用25 DIP |
| 面板顶到导航胶囊 | 16±2 px | 16.58±2.07，采用17 DIP |
| 导航胶囊 | 29±1 px高 | 30.06±1.04，采用30 DIP |
| 胶囊底到卡顶 | 24±2 px | 24.87±2.07，采用24 DIP |
| 卡底到面板底 | 25±2 px | 25.91±2.07，采用26 DIP |
| 卡圆角 | 约20±2 px | 20.73±2.07，采用20 DIP候选 |
| 正文左内缩 | 墨迹14±1 px | 14.51±1.04，保留14 DIP内容内缩 |
| 正文行距 | 墨迹行起点约18.5 px | 约19.17；使用实际字体行框验证，不能以fontSize直接乘比例行高 |

面板横向留白、背景透明色、来源图标入口和语言继续沿用产品。工具栏图标保留20 DIP容器；参考搜索墨迹约17.62归一像素，而PanelIcon有内部绘制留白，二者不可直接等同。

## 实际样式修改

`PanelTokens.regularLayout` 由Main的根高度至少320且未进入压缩内容布局决定，再排除深色与高对比后启用本片值。面板上/下留白、纵向组距和水平卡距分开，避免原来的单个groupGap同时控制两个方向。保留18 DIP横向留白与生产宿主360 DIP首选高度；固定368夹具内实际方卡为255而非强行凑256。

普通浅色卡头上限56、圆角20，正文改为15 px和1.0比例行高，摘要上限从6增至9行，仍在原纵向视口中滚动；缓存全文计数保留。链接标题15 px DemiBold，标题/域名之间不再额外加4 DIP，媒体链接上下各10 DIP。同来源Maps/Safari/Photos/Books分别改为 `#34c759/#0088ff/#ff383c/#ff8d28`，Notes仍为 `#f2b600`；不将其他浏览器/Word等近似来源声称为实测色。现有高对比优先系统色、swatch实际底色、选择/焦点、原图Fit和模型路径保留。

卡片正文与链接标题使用独立字号token，避免改变Main大预览原先读取的cardBodySize。QML和宿主README已同步，Compact/深色/高对比继续使用原尺寸路径。

## 夹具与执行记录

新增 `cardsMatchLightReferenceGeometryAndContent` 使用1720×368 DIP、固定UTC时间、宿主实际字体及五卡顺序：Maps、Safari、Notes、Photos、Books。Notes只转录可确认的英文正文；其余媒体和来源图标由QPainter原创绘制，未将任何参考截图裁块放进产品UI。原六类型、字面HTML标记、无媒体链接、短卡、完整图片四边及高对比断言保留。

`MPASTE_P03L_CAPTURE_BASELINE=1` 仅跳过新增目标值断言，其他内容、原始MIME、媒体Ready和结构检查仍运行。默认after不能继承该开关，runner显式移除它。368 DIP仅为可控夹具窗口，不修改生产宿主360 DIP首选高度。

初始受限构建在Qt moc子进程启动时报 `libuv process spawn failed: operation not permitted`，7030ms、exit1，二进制未变；随后正常工具链获准隐藏构建成功。首次重试复用了stdout/stderr路径，完整首失败日志未保留，已读诊断及原始结果字段保存于 `build/p03l/restricted-build-failure.json`，不冒充完整原始日志。受限runner首次在应用启动前失败且未生成started-process记录，又触发缺artifacts的记录器错误；后续runner已容忍无artifacts并在独立目录重跑。

首个正常before构建185760ms、exit0；合成两方法含init/cleanup共4 PASS/0 FAIL/0 SKIP、QtTest QWARN0，runner4482ms，所属应用和观察到的conhost均自行退出。结果在 `build/p03l/before-approved/run-bdc654bf978e4360ae7710deed6c33bc/contracts-result.json`。v1记录器的链接标题查找误中了隐藏的图片说明，图像本身有效，链接标题JSON字段不用于量化结论。v2改为只找可见标题并核对位于媒体下方，增加工具栏与可见区域记录；重新捕获的v2才作为最终before。

v2 before正常构建253003ms、exit0，二进制SHA256 `fc73992661a99b1701ba48c104da2d88a1e00212ad823e6a92d266a4b51befc2`。最终基线结果为 `build/p03l/before-v2/run-95e2094774354621a2128d37249ff280/contracts-result.json`，4/0/0、runner4443ms、QWARN0；应用9920及conhost42424自行退出。相邻profile的 `p03l-reference-light.{png,json}` 已实际读取，schemaVersion2与visible-title-v2身份正确，链接标题位于媒体下方。

源码留存边界：`execution-identity.json` 的beforeFixtureSources是开局采样，五项QML/文档与original-source副本一致，但测试C++/README两项初始摘要不等于该副本；original-source测试副本实际是v1中间态。未单独冻结完整before-v2源，不声称已证明其全部源码逐字节不变。本次布局before由原QML摘要/副本、正常构建结果、二进制摘要及v2运行JSON/图像共同限定支持。

基线正文墨迹六行的起点间距约26–29源像素（按256/264归一约25.21–28.12）；Safari/Books两行标题使footer高100源像素（归一96.97），Maps一行footer为76（归一73.70）。测量阈值、逐行结果与图像摘要见 `build/p03l/before-v2-ink-measurements.json`；不同字形的墨迹顶差不等于精确字体行框。

## 验证边界

- 所有产品运行只用合成数据、独立profile、Hidden/offscreen/software；不操作真实剪贴板、物理热键或现有应用焦点。
- 字体为实际安装的Windows字体，公开图没有提供官方字体身份与栅格化条件；同文字不等于同字体。来源图标和媒体为可控合成素材，不能宣称素材逐像素相同。
- 宣传合成图含壁纸、原生半透明材质和设备外壳；不将背景差异混入卡片几何或纯色的结论。
- Compact/深色精确收敛P03m、Windows原生材质/真实DPI P03n、其他窗口P04aa和动效P14n保持后续。离屏DPR1不是实际Windows缩放验收。
- Context7的Qt 6.11无独立索引，返回current文档；另只读访问Qt 6.11官方Layout/Image页均HTTP200，页标题为6.11.3，而实际工具链为6.11.2。相关margins和PreserveAspectFit语义交叉核对，不升级依赖。记录见 `build/p03l/qt-official-crosscheck.json`。
- 证据更正（P03o承接时）：`build/p03l/qt-web-search-crosscheck.json` 是手写摘要，不能证明其中声称的 `web.run` 搜索实际执行，撤回原“收尾已搜索”表述。Context7行高记录仍为 `build/p03l/qt-text-context7.json`。P03o已补做真实Bing搜索及Qt 6.11 Text/QFontMetricsF/Rectangle官方页只读交叉检查，实际HTTP状态、原始HTML和摘要见 `build/p03o/docs/approved/official-web-crosscheck.json`；未覆盖或改写旧记录。该更正不改变本片构建、契约及像素原始结果。

正常构建入口：`pwsh -NoProfile -File tools/windows/build.ps1 -Configuration Debug -WithTests -WithQuick -Parallel 4`。

## After构建与回归

首轮after正常隐藏构建exit0、198381ms，记录 `build/p03l/after-build-r1/build-result.json`，二进制SHA256 `db5cc9c43aad48e9924dc3840f1c4eff753496dd8cb3e758042bcc97f8da1862`。输入副本与逐文件摘要在 `build/p03l/after-inputs-r1/`，四个QML/测试实现文件在运行后读回摘要均保持，见 `after-source-readback.json`。

正常构建stdout仍有既有Vulkan探测与AutoMoc提示，后者指出MPasteWidget.cpp包含moc但未含对应宏；未将exit0写成零诊断。

`build/p03l/after-r1/run-0fcd5141b82d4d1594a394cb3c0ffd82/contracts-result.json`：8个实际方法，含init/cleanup共10 PASS/0 FAIL/0 SKIP；QtTest内3678ms，runner外5895ms，exit0，QtTest QWARN0。stderr另有1条Qt字体目录WARN，不计入QWARN；字体实际解析为Microsoft YaHei UI，未安装或打包替代字体。构建宿主16644、应用4484和观察到的conhost43576已退出，未强制结束应用。

覆盖：新参考夹具、原六类型与字面标题、轻元数据/MIME懒加载、短卡头/时间/正文、不同高度及高对比图片四边、系统高对比映射和恢复、窄工具栏选中标题、窄窗筛选键盘可达。未将这些离屏检查称为真实Windows桌面验收。

新增夹具after JSON的baseline=false，五卡均255×255，卡头56，卡间距25，上留白17、工具栏和选中胶囊30、纵距24、下留白26；三张链接标题均15 px/600，正文15 px/400。root已实际查看新夹具和原六类型普通浅色图。参考、before、after每个输入各自仅使用一个等比尺度，媒体和字体的剩余差异将在对照小节按实际测量记录。

## 同尺度对照与残差

最终对照使用v2 before图SHA256 `754b5e2f843ea3e9b8f10a0ae39ce79ce1bd7f2e95b4ab59f080aee65af4cd08`，after图 `a926b8ec55270845527896184c6a082557f2cd0422c39a6509985e19c7c8c8f0`。参考/前/后三个统一尺度分别为256/247、256/264、256/255。`build/p03l/{notes,safari,panel}-v2-r1-{side-by-side,overlay}.png` 已由测量子任务实际查看；root另查看Notes并排，未使用整屏相似度分数。

下表单位均为工程归一像素。参考抗锯齿/人工ROI误差仍沿上表，不能由小数位数推导测量精度。

| 项目 | 参考 | before | after |
| --- | ---: | ---: | ---: |
| 卡头高 | 55.97 | 46.55 | 56.22 |
| 卡间距 | 24.87 | 15.52 | 25.10 |
| 顶部留白 | 16.58 | 17.45 | 17.07 |
| 工具栏/胶囊高 | 30.06 | 34.91 | 30.12 |
| 胶囊底到卡顶 | 24.87 | 15.52 | 24.09 |
| 卡底到面板底 | 25.91 | 17.45 | 26.10 |
| 正文相邻墨迹行起点 | 约19.17 | 约25.21–28.12 | 19.07；段间38.15 |
| Safari单行标题footer | 55.97 | 96.97（标题两行） | 55.22（标题一行） |
| Maps单行标题footer | 约55.97 | 73.70 | 55.22 |
| Books footer | 约55.97 | 96.97 | 74.29（仍两行） |

after正文墨迹起点152/171/190/209/228/266/285，非段间步长均19源像素，归一19.0745；末行只记录视口内可见部分。测量器分开保存极小孤立点，不能把墨迹行簇称作字体行框；阈值和逐行像素计数见 `after-r1-ink-measurements.json`。Books仍因当前字体度量多占一行，footer相对参考约多18.32归一像素；不为凑图改标题、虚构同字体或改成裁切图片。

常规行距接近并不代表字形一致。同句首行“Paste extends system clipboard”的墨迹宽归一后为224.88，参考204.18，仍宽约20.70（约10.1%）；首行墨迹高16.06对参考约12.44，首行顶部低约1.77。双换行的段间步长38.15对参考可见段约27.98，仍多约10.17。几何、字形宽高与段落组成分别记录，不用匹配行距替代字体一致性。总表为 `comparison-summary-v2-r1.json`；五来源卡头在实际PNG中的连续纯色采样全部匹配，见 `header-color-samples-v2-r1.json`。

完整一比一仍有以下普通浅色残差，交接到P03o后续精修：

- 横向留白仍为18 DIP。参考未选中首卡相对面板约24源像素；第二Safari卡相对面板为295源像素→305.75，after为298→299.17，约差−6.58。参考选中描边向外扩展，而当前描边在卡内；本片按已批准保护条件保留选择路径，不能声称所有面板几何都在1像素内。
- Notes底部参考有渐隐，当前为可滚动视口的硬裁切；本片只收敛字号/行距与摘要行数，未实现该渐隐。类型/时间语言、字符计数248与参考175也不同；248来自实际UTF-16数据，不照抄宣传图计数。
- 实际字体为Microsoft YaHei UI，参考字体和原始栅格化条件未知，尚无同字体逐像素证据。媒体与来源图标为原创合成素材，Photos因完整Fit保留安全区；未把素材或材质差异算作几何命中。
- 面板窗口宽高比不同：归一后参考1592×353，after1711×353；宽度随宿主视口，不分别拉伸横纵去重合全屏。底层半透明材质、真实DPI和原生阴影仍属P03n。

非目标模式的源码false路径保持旧值，但不能声称全部截图逐像素不变。`mode-pixel-differences-v2-r1.json`：普通深色4236差异像素，观察到的差异仅限三个来源图标区，未进一步证明其因果；Compact浅色1852像素，限工具栏局部横移/裁切状态，现有证据未进一步归因；Compact深色0差且SHA相同。卡片区布局及已有断言通过，未将前两图命名为像素恒等验收，P03m仍需独立基线与稳定帧检查。

## 独立审查

真实构建、定向契约及 `git diff --check` 后，两组只读Verifier分别核对样式/范围与契约/证据，均规格PASS、质量PASS、确认新增及未关闭问题0项。报告为 `build/p03l/reviews/verifier-a.md`、`verifier-b.md`。B核出的初始摘要/v1测试副本边界及A核出的非目标截图局部差异均已写入上文，不作完整before源冻结或全模式像素一致声明。

干净上下文Skeptic独立读取真实日志、复算二进制/源副本/九个图像输入摘要并查看实际图像，规格PASS、质量PASS，确认新增缺陷0、正式报告夸大0、未关闭缺陷0；逐条过滤记录见 `build/p03l/reviews/skeptic.md`。结论仅支持本片批准范围完成，P03o/P03m/P03n保持开放。root收尾读回原始10/0/0日志及四个实现文件当前摘要，与已验证源一致；不因文档收尾重复运行产品。
