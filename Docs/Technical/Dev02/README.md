# DEV02 · 工程整理与代码阅读指南

打开 [KTC.uproject](../../../KTC/KTC.uproject) 默认进入综合白盒 `L_Dev01_Layout`。直线计时仍用 `L_Dev01_Scale`。切换场地、调速度和尺寸见 [DEV01 实验手册](../Dev01/README.md)。

## 先分清构建目标、模块和目录

以下路径从包含 KTC.uproject 的内层工程目录算起。内容浏览器里的 `/Game/` 就是磁盘上的 `Content/`。

```text
KTC/
├── Config/                             启动地图、模式及输入系统设置
├── Source/
│   ├── KTC.Target.cs                   游戏构建目标
│   ├── KTCEditor.Target.cs             编辑器构建目标
│   └── KTC/
│       ├── KTC.Build.cs                模块的编译依赖
│       ├── KTC.h、KTC.cpp              日志类别与主模块注册
│       └── Prototypes/Dev01/           两个白盒场地共用的十个 C++ 文件
└── Content/
    ├── KTC/
    │   ├── Maps/                       两张地图
    │   ├── Dev01/                      五个白盒材质实例
    │   └── Input/
    │       ├── Actions/                IA_Move、IA_MouseLook
    │       └── Contexts/               IMC_Dev01
    └── Characters/Mannequins/          暂留的人偶及其依赖
```

**目标**决定这次要构建游戏还是编辑器。**模块**决定一组代码编译时可以使用哪些库。两个目标共用一个 KTC 运行时模块。[KTC.Build.cs](../../../KTC/Source/KTC/KTC.Build.cs) 声明了五项直接依赖。Core 提供基础类型与容器，CoreUObject 提供对象和反射，Engine 提供世界、Actor 及角色移动，InputCore 提供按键，EnhancedInput 负责输入动作和映射。

**目录**帮助人查找功能。把文件放进 Prototypes/Dev01 不会生成新模块，也不会自动把实验代码排除在游戏构建之外。当前代码仍用于两个实验场。将来提取正式功能时，建议按职责建立 Player、World 等目录，正式类不依赖实验场的计时、切档或复位。只在出现独立编译需求时考虑拆模块，例如只在编辑器里工作的制图工具。

## 从启动到画面

1. [DefaultEngine.ini](../../../KTC/Config/DefaultEngine.ini) 用 EditorStartupMap 决定编辑器初始地图，用 GameDefaultMap 决定游戏的默认地图。GlobalDefaultGameMode 指定默认模式，具体地图可以覆盖它。当前模式需要场景里有一位 AKTCScaleCourse 或其子类的实例。新建空地图时要考虑这一点。
2. [KTCScaleGameMode.cpp](../../../KTC/Source/KTC/Prototypes/Dev01/KTCScaleGameMode.cpp) 中的 AKTCScaleGameMode 指定玩家角色和 HUD。控制器沿用 UE 的 APlayerController。AKTCScaleHUD 从角色和测试场读取速度、计时与尺寸，通过 Canvas 绘字，因此这里没有直接依赖 UMG。
3. [KTCScaleCharacter.cpp](../../../KTC/Source/KTC/Prototypes/Dev01/KTCScaleCharacter.cpp) 的构造函数读取输入资产。SetupPlayerInputComponent 把映射表装到本地玩家，再将动作绑定到 Move 和 Look。BeginPlay 找到测试场并读取眼高。角色持有相机和移动组件，场地负责实验设置。
4. [KTCScaleCourse.cpp](../../../KTC/Source/KTC/Prototypes/Dev01/KTCScaleCourse.cpp) 中的 OnConstruction 调用虚函数 BuildLayout。直线场执行基类版本。综合场的 [AKTCLayoutCourse](../../../KTC/Source/KTC/Prototypes/Dev01/KTCLayoutCourse.cpp) 重写该函数，复用父类构建几何体和复位的方法，并通过 UsesTimingLines 关闭直线计时。
5. [KTCLayout.h](../../../KTC/Source/KTC/Prototypes/Dev01/KTCLayout.h) 中的 FRoom 保存房间编号和占用格，FConnection 保存一条连接两端的格坐标。[FLayout::BuildTiles](../../../KTC/Source/KTC/Prototypes/Dev01/KTCLayout.cpp) 校验布局并生成施工用格子。数据层不需要知道墙用什么材质。场景层根据施工格生成可见、可碰撞的结构。

例如要把“向前”也绑定到其他键，可以在 IMC_Dev01 里参考 W 的 IA_Move 和轴交换修饰器。要调整 1 档速度，则看角色代码里的 SpeedMps。要修改哪些房间相通，则去看 MakePlayground 的连接表。三个修改各有独立入口。

## 为什么能删模板

清理前从两处查依赖。UE 资产注册表可以追踪已保存资产之间的硬引用、软引用和编辑器依赖。C++ 构造函数里写死的加载路径和配置文件里的地图路径还要单独查。仅凭内容浏览器显示零引用，无法排除代码仍会在启动时寻找某个文件。

| 对象 | 处理结果与原因 |
|---|---|
| First Person、Horror、Shooter | 移除模板角色、模式、相机管理器、控制器、变体代码、示例蓝图、地图及配套外部 Actor 和对象。DEV01 直接使用引擎基类。 |
| 原 Input、触控界面、示例武器、LevelPrototyping | 先把需要的移动和鼠标动作迁到 KTC，再移除旧资源。两张旧映射表由一张 IMC_Dev01 接替。构造函数中的三个路径已同步更新。 |
| 构建与配置 | 去掉模板的 AI、StateTree、UMG 和 Slate 直接依赖、旧类重定向及示例 Projectile 碰撞设置。将来实现弹道时需自行定义碰撞规则。 |
| 人偶 | 保留 Manny 和 Quinn 的 Simple 网格、共享骨架、物理资产、身体控制绑定、5 个材质类资产和 13 张纹理，共 23 项。移除 102 个示例动画和其余 3 个无引用资源。 |

人偶是后续模型与动画迁移的参考，DEV01 角色没有装配它们。检查时还发现插件内容对 CR_Mannequin_Body 有软引用。将来替换时应复查插件引用和新骨架依赖，再决定是否移除这一组。ControlRig 和 FullBodyIK 插件继续保留。

## 验证记录与交接

- UE 5.9，KTCEditor Win64 Development 编译成功。构建时有 Fab 插件缺少 ToolsetRegistry 依赖声明的警告。
- 重启后通过 Unreal MCP 确认当前关卡为 L_Dev01_Layout。UE 的地图检查为 0 错误、0 警告。启动日志另有 13 条 `LogAutomationTest: Error: Condition failed`，清理前两份日志中数量相同，原因未定位。
- 项目资产由 549 项移除 519 项、新增 3 项，留下 33 项。重启后扫描全部磁盘项目资产，没有发现指向缺失项目包的注册表引用。KTC 的 10 个资产没有指向人偶目录的项目包依赖。
- 重读 IMC_Dev01，WASD、方向键、手柄左摇杆和鼠标共 10 条映射的键、动作及修饰器顺序与保存前一致。数字键和 R 仍由 C++ 直接绑定。
- 两张地图清理前后的 SHA-256 一致。原有 L_Dev01_Scale 本地改动未纳入提交。Git LFS 对当前提交的对象检查通过。
- 本轮未进入 PIE、未打包。若要人工复核，可在综合场看移动、鼠标转向和 R 复位，再到直线场检查切档与计时。手感由主策划评价。

本地分支 `codex/dev02-cleanup` 的清理前版本为 `e3b1d0a`。需要查旧模板时可在该版本查看，未提交的个人地图调整只存在于本地。

| 提交 | 范围 |
|---|---|
| `e2f86ee` | 输入资产、角色绑定及默认启动入口 |
| `43f57a8` | Horror、Shooter、示例武器及其依赖 |
| `7b5bd88` | First Person、旧输入、场景示例和模块配置 |
| `7041fcb` | 精简人偶资源 |

**给主策划的摘要**　DEV02 已完成模板清理。综合场作为默认入口，直线计时场继续保留。没有改动 DEV01 的地图、移动参数或玩法规则。Manny 和 Quinn 基础资产暂留作迁移参考，后续按实际模型与动画需求替换。
