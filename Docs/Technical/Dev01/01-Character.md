# 01 · 从 W 到角色移动

先打开 [KTCScaleGameMode.cpp](../../../KTC/Source/KTC/Prototypes/Dev01/KTCScaleGameMode.cpp)。关卡的 World Settings 指定 AKTCScaleGameMode。UE 创建这个游戏模式后，会根据 DefaultPawnClass 生成角色，根据 HUDClass 创建屏幕显示。控制器沿用引擎的 APlayerController，负责接收本地输入和控制朝向。

## 第一次读 C++ 文件

[头文件](../../../KTC/Source/KTC/Prototypes/Dev01/KTCScaleCharacter.h)声明角色有哪些成员，[实现文件](../../../KTC/Source/KTC/Prototypes/Dev01/KTCScaleCharacter.cpp)定义这些成员如何工作。`AKTCScaleCharacter : public ACharacter` 表示继承。引擎的 ACharacter 提供胶囊和移动组件，KTC 增加固定相机、动作绑定和实验档位。

类是定义，每次游戏生成的角色是实例。每个实例有自己的 Gear。构造函数设默认值，BeginPlay 在世界开始运行时找测试场并读取眼高。不要在构造函数里查找当前玩家，因为引擎构造类默认对象时还没有这场游戏。

## 跟踪一次按键

1. 在内容浏览器打开 `KTC/Input/Contexts/IMC_Dev01`。IMC 是按键与动作之间的映射表。W 经 Swizzle 修饰器把按键值转到 IA_Move 的 Y 分量，表示向前。鼠标的二维位移映射到 IA_MouseLook。
2. SetupPlayerInputComponent 将这张表交给当前本地玩家的增强输入子系统，再用 BindAction 注册处理函数。鼠标经 Look 更新控制器旋转。相机跟随控制器俯仰，身体只跟随水平朝向，因此抬头按 W 仍沿地面走。
3. Move 读取二维向量，把前后、左右的请求交给 AddMovementInput。移动组件负责加速、速度上限和碰撞。画面 ACTUAL 读取水平速度向量的长度，撞墙时它可以降到零。
4. 按数字 2 时，SelectSpeed 匹配 GearKeys 的下标 1，从 SpeedMps 取出 1.5。引擎的 MaxWalkSpeed 单位为 cm/s，写入 150。此时角色即使站着不动，档位也已改变。再按 R，原地速度归零，档位保持。

小练习：在 L_Dev01_Scale 切到 2 档观察静止时的两个速度。按住 W，预期 38 m 约 25.33 秒。然后按 1，复位，重复同一路线，预期 4.75 秒。比较两次 ACTUAL 达到目标值的过程。

## 松开 W 和按下 S 有何区别

当前测试角色只改了移动速度上限。UE 5.9 的 UCharacterMovementComponent 为 MaxAcceleration 和 BrakingDecelerationWalking 分别设定了初值 2048 cm/s²。后者在构造时取前者的值，此后可以单独调整。

从静止全力直行时，速度每秒最多增加约 20.48 m/s，到达 6 m/s 理论上需要约 0.29 秒。放开方向键后，CalcVelocity 进入 ApplyVelocityBraking，额外叠加一个与速度成正比的摩擦项。默认使用 GroundFriction 8，乘以 BrakingFrictionFactor 2。因此刚从 6 m/s 松键时，减速度大小约为 20.48 + 8 × 2 × 6 = 116.48 m/s²，随后迅速下降。引擎按时间步积分，在接近零时停下。这个起始值不能当作全程恒定减速度。

放开 W 再按 S 时，有输入的分支先按地面摩擦调整速度方向，再加上反向加速度。正好反向时，原速度与目标方向速度的差为两倍原速。在这些默认参数下，两种减速方式的初始效果接近。持续按 S 会开始倒退。R 的 StopMovementImmediately 仅用于重置实验。

后续急停实验可先单独启用制动摩擦并降低松键阻力，再比较滑行距离与短按反方向的刹停距离。起步响应可单独调试。这一轮没有改动移动行为。

本机引擎源码在 `Engine/Source/Runtime/Engine/Private/Components/CharacterMovementComponent.cpp`，按构造函数、CalcVelocity、ApplyVelocityBraking 的顺序阅读。

## 和模板的关系

DEV02 已移除模板角色、控制器和游戏模式。实验角色直接继承引擎 ACharacter，使用 Enhanced Input 模块和 KTC 自己的输入资产。数字键和 R 由 C++ 的 BindKey 直接绑定，在 IMC 中找不到它们。移动输入资产时需要同步更新构造函数里的三个资源路径，详见 [工程整理与代码阅读指南](../Dev02/README.md)。
