# 工程协作

## 目录与配置

| 用途 | 路径或设置 |
|---|---|
| 唯一 Git 仓库根目录 | G:\UE\KTC |
| 策划库与开发交接 | Docs/，与 UE 工程目录同级 |
| UE 工程根目录 | G:\UE\KTC\KTC |
| 工程入口 | [KTC/KTC.uproject](../KTC/KTC.uproject) |
| 本机引擎 | G:\EpicGames\UE_5.9 |
| 建项时的模板与预设 | First Person，C++，Desktop，Scalable。示例内容已在 [DEV02](Technical/Dev02/README.md) 清理 |
| 编辑器构建目标 | KTCEditor，Win64，Development |
| 运行时模块 | KTC/Source/KTC/，构建规则 KTC.Build.cs |
| 配置与资产 | KTC/Config/、KTC/Content/ |
| 当前默认关卡与模式 | /Game/KTC/Maps/L_Dev01_Layout、/Script/KTC.KTCScaleGameMode |
| 直线计时白盒 | /Game/KTC/Maps/L_Dev01_Scale，对应 KTC/Content/KTC/Maps/L_Dev01_Scale.umap |
| 预留目录 | 仓库根下 ArtSource/ 和 Tools/，有需要时创建 |

在仓库根执行 Git 操作。编译、编辑器启动和自动化脚本指向内层 KTC.uproject。UE 的 /Game/ 映射到内层工程的 Content/。配置来源见 [DefaultEngine.ini](../KTC/Config/DefaultEngine.ini)。

## 首次接入

按 [Epic 的 Unreal MCP 指南](https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor) 检查 Unreal MCP、所需 Toolsets 和服务器状态。All Toolsets 可用于试验，日常按需启用。使用编辑器提供的本地连接配置接入 Codex。默认工具搜索模式只显示发现工具，需进一步搜索具体能力。调用串行执行。

在独立测试关卡依次试验查询当前世界、创建方块、改属性、保存重开核对、编译测试蓝图、运行测试并读取结果。记录每步工具名、错误与人工操作。另测 FBX 重导入、碰撞、双客户端和打包。每项按全自动、需人工、阻塞登记，区分首次配置与反复操作。

## 每个功能先讲清数据流

以制图为例（提案）。指挥官编辑 → 服务端校验阵营、权限、地图版本和编辑操作是否合法 → 更新队伍草图 → 己方客户端刷新。草图使用独立房间编号，与真实地图分开。若允许画错，服务端不能根据真实出口拒绝连线，否则玩家能靠试错探图。测试敌方客户端是否收到草图消息。

建议 C++ 管规则、网络与测试，蓝图调表现和参数，UMG 显示信息。先用固定房间图，生成器以后只负责产出同一格式。每次开发前说明玩家行为、状态归谁、失败路径和替代方案。开发后附变更文件、关键函数阅读顺序、复现步骤和未测项。

## 美术与版本

灰盒尺寸稳定后先做一扇低多边形滑门。你定轮廓、阵营色与读图距离。Agent 用 Blender 脚本建模，保留源文件与导出设置。进 UE 核对厘米尺寸、枢轴、法线、碰撞、最大化身通行和遮挡，再批量生产。

首次纳管工程时分开提交原始模板和功能改动。检查 KTC/KTC.uproject、KTC/Source、KTC/Config、KTC/Content，保留地图配套的外部 Actor 与对象。先核对 Git LFS 和忽略规则，排除 .idea、.vs、生成的 .sln 与 .slnx、缓存和构建产物。避免对整个仓库一键暂存。按任务分支，小步提交。二进制地图和蓝图同一时间只由一方修改。推送前确认远端支持 LFS。

## Git 日常流程

在仓库根目录 G:\UE\KTC 使用 main 跟踪 origin/main。只从清理后的 main 创建功能分支。旧开发历史含本机调试配置，请勿从原备份推送、合并旧分支或使用 git push --mirror。提交前检查 git status 和 git diff --cached --stat，显式选择本次文件。推送前检查 git lfs status，正常使用 git push。

### 本地提交检查

当前工作区已启用 [pre-commit](../Tools/Git/pre-commit)。另行克隆不会自动启用。安装 Git LFS 后，在默认 hooks 目录且没有其他 pre-commit 时，用 Git Bash 在仓库根执行以下命令（需 Perl 和 Encode，本机 Git for Windows 已提供）。

~~~sh
git lfs install --local
hook=$(git rev-parse --git-path hooks/pre-commit)
test ! -e "$hook" && cp Tools/Git/pre-commit "$hook" && chmod +x "$hook"
git hook run pre-commit
~~~

钩子检查暂存版本，遇到常见凭据文件、Android 调试令牌、常见密钥格式、明文口令、超过 10 MiB 的普通 Git 对象或未走 LFS 的指定资源类型时阻止提交。提示只含路径与原因。误报时先检查暂存内容，移除真实值或改用环境变量，重新暂存。更新脚本后需同步安装副本。它不读取 LFS 指针背后的内容，不保证发现所有密钥，也不能替代资产授权和人工审查。
