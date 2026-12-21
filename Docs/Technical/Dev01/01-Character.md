# 01 · 从 W 到角色移动

先打开 [KTCScaleGameMode.cpp](../../../KTC/Source/KTC/Prototypes/Dev01/KTCScaleGameMode.cpp)。关卡的 World Settings 指定 AKTCScaleGameMode。UE 创建这个游戏模式后，会根据 DefaultPawnClass 生成角色，根据 HUDClass 创建屏幕显示。控制器沿用引擎的 APlayerController，负责接收本地输入和控制朝向。

## 第一次读 C++ 文件

[头文件](../../../KTC/Source/KTC/Prototypes/Dev01/KTCScaleCharacter.h)声明角色有哪些成员，[实现文件](../../../KTC/Source/KTC/Prototypes/Dev01/KTCScaleCharacter.cpp)定义这些成员如何工作。`AKTCScaleCharacter : public ACharacter` 表示继承。引擎的 ACharacter 提供胶囊和移动组件，KTC 增加固定相机、动作绑定和实验档位。

类是定义，每次游戏生成的角色是实例。每个实例有自己的 Gear。构造函数设默认值，BeginPlay 在世界开始运行时找测试场并读取眼高。不要在构造函数里查找当前玩家，因为引擎构造类默认对象时还没有这场游戏。

## 跟踪一次按键

1. 在内容浏览器打开 Input/IMC_Default。W 会映射到 IA_Move 的向前分量。IMC 是按键与动作之间的映射表。鼠标的映射单独放在 IMC_MouseLook。
2. SetupPlayerInputComponent 把两套映射交给当前本地玩家，再用 BindAction 注册处理函数。鼠标经 Look 更新控制器旋转。相机跟随控制器俯仰，身体只跟随水平朝向，因此抬头按 W 仍沿地面走。
3. Move 读取二维向量，把前后、左右的请求交给 AddMovementInput。移动组件负责加速、速度上限和碰撞。画面 ACTUAL 读取水平速度向量的长度，撞墙时它可以降到零。
4. 按数字 2 时，SelectSpeed 匹配 GearKeys 的下标 1，从 SpeedMps 取出 1.5。引擎的 MaxWalkSpeed 单位为 cm/s，写入 150。此时角色即使站着不动，档位也已改变。再按 R，原地速度归零，档位保持。

小练习：切到 2 档观察静止时的两个速度。按住 W，预期 30 m 约 20 秒。然后按 7，复位，重复同一路线。比较两次 ACTUAL 达到目标值的过程。

## 和模板的关系

这三个实验类文件组都没有继承 AKTCCharacter、AKTCPlayerController 或模板 GameMode。依赖仍包括 Enhanced Input 模块及现有 Input 文件夹中的两个 IMC 和两个 IA。以后删除模板前，先检查这些资产的引用。移动类或资产需处理原有蓝图引用，保留原模板地图用作手感对照。
