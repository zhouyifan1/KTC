# 02 · 从一个数字到两间房

先读 [KTCScaleCourse.h](../../../KTC/Source/KTC/Prototypes/Dev01/KTCScaleCourse.h)，再对照 [KTCScaleCourse.cpp](../../../KTC/Source/KTC/Prototypes/Dev01/KTCScaleCourse.cpp)。一个测试场实例控制整条路线，保持它的位置、旋转和缩放为默认值。改几何请使用 Scale 分类里的尺寸，勿直接缩放 Actor。

## 改 Room Size 时发生了什么

UE 通过 UPROPERTY 把成员变量展示在详情面板。EditAnywhere 允许在关卡实例中编辑，ClampMin 和 ClampMax 限制输入范围。改值后引擎重新执行 OnConstruction。Part 创建的组件标记为 UserConstructionScript，重建时由引擎清理上一轮生成物。构造函数中创建的 Origin 和 Spawn 则一直保留。

以沿 X 轴前进为例，01 中心是局部原点。PitchCm 计算相邻中心间距，BuildRoom 以中心为基准向两侧铺开，BuildHall 从第一间的内墙面接到第二间的内墙面。两端各 20 cm 墙厚包含在走廊长度里。Box 的输入为中心和完整尺寸，单位 cm。引擎方块边长 100 cm，缩放量等于目标尺寸除以 100。

| 局部位置（米） | 25 m 方房 | 改为 15 m 方房 |
|---|---:|---:|
| 出生点 X | −6.25 | −3.75 |
| 蓝线 X | 0 | 0 |
| 走廊起点 X | 12.5 | 7.5 |
| 走廊终点 X | 17.5 | 12.5 |
| 02 中心橙线 X | 30 | 20 |

勾选 Add Turn 会在 02 右侧沿 +Y 新开一条通道并生成 03。原计时仍截止于 02 中心。03 的地面线只作标记。墙边竖尺由四段 50 cm 组成，路线中每米一个短划，每五米加长。

## 其他可调参数

| 名称 | 默认（米） | 作用 |
|---|---:|---|
| Hall Length / Hall Width | 5 / 5 | 走廊净长、净宽 |
| Room Height / Hall Height | 4 / 3 | 室内、走廊净高 |
| Door Width / Door Height | 2.4 / 2.6 | 双端门洞宽高 |
| Eye Height | 1.75 | 重新播放后生效 |

走廊高度不超过房间高度，门宽、高不超过走廊宽、高。缩小空间会同步调低超限的数值，再放大时要自行检查门洞。模型暂未制作。2 m 是参考标尺，胶囊全高 1.92 m、半径 0.34 m。角色原点在胶囊中心，相机高度还要扣掉胶囊半高和移动组件保持的离地间隙。

## 为什么不用按 W 的时间计时

按 W 时还有加速过程。Tick 在物理更新之后取角色中心的局部 X，判断前一帧与当前帧之间是否正向穿过中心线。假设一帧从 −3 cm 走到 +7 cm，跨过起点后只应计入这帧的 70%。终点帧同理，扣掉越过终点之后的时间。

Ready 等待穿过蓝线，Timing 累积游戏时间，Finished 冻结成绩。按 R 调用 ResetRun，清空速度和上一次采样，防止瞬移被计成穿线。计时期间停步、后退、绕路仍会计时。只想测标准速度时保持直行。

[DrawHUD](../../../KTC/Source/KTC/Prototypes/Dev01/KTCScaleGameMode.cpp) 每帧读取档位、速度和测试场状态并绘制。改变 HUD 文案不会改变移动和计时。
