# P15l 四项新增版权承载原件

2026-12-07 在 `D:/Projects/Cpp/MyPaste` 实施，基线 `17ce869`。本片继续补齐现有发行材料中已定位的逐文件版权声明，沿用 QtBase 与 QtDeclarative 6.11.2 的固定官方提交。

QtBase 的 `ef55f427f2c8b410d34f8a7681020a3000cf6866` 提供 HarfBuzz 的 `src/3rdparty/harfbuzz-ng/config.h`、`src/3rdparty/harfbuzz-ng/src/OT/Color/COLR/colrv1-depend.hh`，以及 `src/gui/painting/qimagescale.cpp`。QtDeclarative 的 `4e3399c26ec57246c08de019cfcbda8d23604cfa` 提供 `src/3rdparty/masm/yarr/YarrErrorCode.cpp`。原件保留上游相对路径，接入各模块五列 `Path Commit Url Bytes Sha256` 来源表和两个实际收集与打包白名单。

## 获取与原字节

四个固定官方 URL 首次均返回 HTTP 200。响应为 chunked，捕获的响应头没有 Content-Length，记录中的 declaredContentLength 为 null。bufferedContentLength 表示读完响应后 HttpClient 计算的长度。该证据字段的时序已修正，修正期间新增网络请求为零。

| 原件 | 字节数 | SHA-256 |
| --- | ---: | --- |
| HarfBuzz config.h | 2095 | 300e0047c2dfbfaa692516d8c3a700ac42f85283d606ef824ed37da03d2745f8 |
| HarfBuzz colrv1-depend.hh | 4060 | e0bc4c69822793e30daa4fd990dd2ee4f84d500d34d95319bc63e8f274f13ad7 |
| qimagescale.cpp | 44522 | d2654709b5df6c40cbdafc2f4ef2c050f34968ebaa800ef186e49ce9ccc90f1a |
| YarrErrorCode.cpp | 4930 | 8d1aa4eb49859cc32a2d54d97ed7112992b6bd195a35f8f8d384de1a2b9693ad |

四项共 55607 字节，均保留 HTTP 响应的 LF、无 BOM 原始字节。原始 SHA-1 均与本机 source SPDX 不同，只在内存将孤立 LF 转为 CRLF 后，四项 SHA-1 全部匹配该 SPDX 对应记录。该诊断保留于 build/p15l/materials-acquisition.json 及 originals-result.json，保存原件使用原始 LF。

两张来源表分别扩到 QtBase 94 项和 QtDeclarative 11 项，QtSvg 继续提供 3 项，共 108 份原件及 3 张来源表。旧记录顺序与字节已核对。四条精确 Git -text 属性生效，四份新原件无行尾空白。git hash-object --no-filters、--path 和独立计算 blob SHA-1 四组一致。定向 git diff --check exit 0，四个新增文件 no-index --check 返回差异状态 1 且诊断为空。

主流程另核对三表全部 108 份原件的长度和 SHA-256，冻结材料与运行脚本、说明等 119 项输入及五项保护摘要，基线保存于 build/p15l/inputs-before.json。

## 定向材料核验

使用 P15k 现有 Release 展开包的新复制目录，精确校验新增材料接线。真实成功场景得到 130 项材料、164 项既有载荷与缺项空数组，另以独立合成目录覆盖四项新原件各自来源篡改、目标篡改及缺失，还有两张变更来源表分别缺失。脚本仅提取当前 `package.ps1` 的实际材料验证段，绑定其使用的 `projectSourceRoot`。

实际执行一次内置 Python 的 -u build/p15l/fixture.py。隐藏宿主 PID 30588，exit 0，165227 ms，stderr 0 字节。host-start.json、host-result.json 及 stdout/stderr 保存在 build/p15l/host-d5a32b50324c4c03af81a7e9bbbb1a9d/。十五场景全部通过，15 PASS / 0 FAIL，无重试。

结果目录为 build/p15l/materials-ffc3c1d6a5554bfea81ab3792a453cd4/，含 result.json、逐场景 cases、rawlogs 及 actual-material-result.json。真实场景 collector 和 validator 均 exit 0，130 项材料由 repo 111、qt 5、mingw 14 组成，Missing 为 []，整体状态 partial。materials.tsv 的 SHA-256 为 920c8a37cdc921fc68cb7bce4b3b0f5c8b6bae3dd3a0191c11d44dd19449a447，164 项既有载荷逐路径、逐摘要核对。

四原件各自源篡改、目标篡改与缺失，以及两张来源表分别缺失，共十四个独立合成场景通过。源篡改的 collector 与 validator 均拒绝，目标篡改由 validator 拒绝。缺失场景从 source 和 package 均无该文件的新目录开始，按现有 partial 约定接受并精确记录一个缺项，材料数为 118。完整合成材料数为 119。

old-delivery-before.json 和 old-delivery-after.json 核对旧包 294 文件及 package-result、便携 ZIP、源码 ZIP、绑定 JSON 四项外部交付产物。主流程的 inputs-after.json 确认 119 输入和五保护摘要与运行前相同。本片构建和应用执行均为 0 次。

rawlogs 共保存 42 次子进程调用的结果，30 次 exit 0、12 次按预期非零拒绝，超时 0。subprocess.run 均已返回。host 目录的 post-run-audit.json 确认宿主 PID 30588 已不存在，CIM 直属子进程查询为空。每次 CMake/pwsh 的历史 PID 未记录，退出证据粒度为逐调用退出日志及运行后查询。

## 独立审查与范围

实际材料核验完成后，原件及接线两个独立 Verifier 和干净上下文 Skeptic 均为规格 PASS、质量 PASS，新增及未关闭确认问题 0 项，Skeptic 确认的证据夸大 0 项。冻结报告分别为 build/p15l/verifier-originals.md、verifier-wiring.md 和 skeptic.md。三份审查均复核现存证据，新增场景、构建、应用和网络执行均为 0 次。

本片复用的 P15k 载荷来源 HEAD 为 `aad836d4f807d6b211b6d962ff5a1ca034e808d5`，当次 `sourceDirty=true`。计划只在新目录验证材料，保留旧展开包、便携 ZIP、源码 ZIP、绑定 JSON 及结果文件。当前源码 Release、完整 package 入口、新 ZIP 和原生桌面验收均在本片执行范围之外。

完整 HarfBuzz、smooth scaling 和 masm 逐文件版权覆盖、准确编译文件选择、全部许可变体、smooth scaling 引用材料的完整关系，以及 Qt/MinGW 等依赖对应源码与资源出处继续开放。材料状态保持 `partial`。
