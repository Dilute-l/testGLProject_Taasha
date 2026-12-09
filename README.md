# Attack Demo

Windows / C++17 / OpenGL 3.3 Core 的纯色战斗实验。包含可复用的半平面攻击、圈外攻击、直线激光、持续旋转激光，以及预警期间的平移和方向箭头。默认场景循环展示多种攻击同时出现，预警重叠越多，颜色越深。没有贴图、子弹、字体贴图或第三方库依赖。

## 构建与运行

需要 Visual Studio 2022 C++ Build Tools（含 Windows SDK 和 CMake）以及支持 OpenGL 3.3 的显卡驱动。构建脚本会自动查找 Visual Studio 自带的 CMake。

```powershell
.\build.ps1        # 构建、运行逻辑测试、打开游戏
.\build.ps1 -NoRun # 仅构建和逻辑测试
.\run.ps1          # 等同于 build.ps1，保留启动入口
```

也可以使用 `cmake --preset windows`、`cmake --build --preset release`、`ctest --preset release`。可执行文件为 `build/Release/half_screen_demo.exe`。

## 界面与操作

窗口只显示场地、主角、危险区域和移动箭头。原先框外的标题、生命条、文字、进度条以及暂停弹窗均已去掉。窗口默认客户区为 1152 × 448，改变尺寸时保持场地比例并留黑。内部逻辑坐标保留原场地：左上角 `(64,144)`，中心 `(640,368)`，x 向右、y 向下。

| 按键 | 功能 |
| --- | --- |
| WASD / 方向键 | 移动，斜向速度归一化 |
| Shift | 慢速移动 |
| Space | 暂停 / 继续；暂停时主角变暗 |
| R | 重开 |
| F1 | 几何边界调试 |
| Esc | 退出 |

主角整个青色圆参与判定，中心白点是装饰。生命值为 5，每次命中扣 1 点；原有三种攻击每次释放只判定一次，旋转激光则在旋转期间持续检测、按重复命中间隔扣血。多个攻击同时命中会分别扣血。死亡后主角显示叉号、战斗冻结，按 R 重开。切出窗口或最小化自动暂停。

## Boss 模块与默认 Boss

当前只有 `demo::bosses::cross_spin::Boss`，实现 `IBoss`。`BattleWorld` 直接创建它，并通过统一接口推进战斗；通用攻击继续复用。以后新增 Boss 时，添加独立目录、实现 `reset()` / `nextWave()`，再调整战斗世界的创建入口。

**现在默认选择 `CrossSpin`，只有一招并循环释放：**

- 固定在场地中心 `(640,368)` 的圈外攻击，安全半径为场地较短边的 34%（默认约 152.32）。
- 四个候选旋转中心位于场地中心的左上、右上、左下、右下：横纵偏移均为场地较短边的 25%。默认四点为 `(528,256)`、`(752,256)`、`(528,480)`、`(752,480)`。
- 每次从上侧、左侧、右侧、下侧四组相邻点中等概率随机选择一组，排除左上—右下、右上—左下两组对角组合。各点生成一条完整宽度 32 的旋转线，初始方程由“所选点与场地中心的连线”确定，保证预警时经过场地中点和自己的旋转中心。
- 三者一起预警 **2 秒**，结束后立刻生效，没有额外停顿。
- 圈外攻击只在该时刻结算一次；两条线持续旋转 **0.5 秒**，各转 **90 度**，持续判定。
- 两条线每次释放分别抽取顺/逆时针，即独立选择 **+180 或 -180 度/秒**。可能同向，也可能反向。

旋转期间各线绕自己的候选点转动，不再始终经过场地中心。候选点偏移比例可在 `Boss.cpp` 的 `pivotOffsetRatio` 中调整。

该组合完成 .75 秒收尾后重复，首轮另有 .75 秒的不可见启动等待。参数集中在 `src/game/bosses/cross_spin/Boss.cpp`。

可指定随机种子以复现实验：

```cpp
demo::BattleConfig config;
config.bossSeed = 42; // 可选：固定随机序列，便于复现实验。
demo::BattleWorld world(config);
```

不设置 `bossSeed` 时，每次创建战斗会获取新的随机种子；同一场战斗每轮继续抽取新的方向。按 R 重开会从该场战斗的种子重新开始，便于重放。`autoDemo=false` 仍可关闭自动出招、手动添加攻击。

## 通用招式创建接口

`src/game/AttackFactory.h` / `AttackFactory.cpp` 封装四种通用招式的创建。不同 Boss 的组合顺序分别放在各自的命名空间中。工厂返回已启动的攻击实例，交给 `world.addAttack()` 后，由战斗世界负责推进、判定、扣血和清理。

```cpp
#include "game/BattleWorld.h"
#include "game/AttackFactory.h"

demo::BattleConfig config;
config.autoDemo = false; // 自定义出招时关闭自动演示。
demo::BattleWorld world(config);
demo::AttackFactory attackFactory(config.arena);

auto motion = demo::AttackFactory::defaultMotion({120,0});
// 以下四行分别演示四种调用；同时执行就会同时释放。
world.addAttack(attackFactory.halfPlane({1,0,-640}, demo::HalfPlaneSide::Positive, motion));
world.addAttack(attackFactory.outsideCircle({640,368}, 150, motion));
world.addAttack(attackFactory.line({0,1,-368}, 60, demo::AttackFactory::defaultMotion({0,100})));
world.addAttack(attackFactory.rotatingLine({640,368}, {0,1,-368}, 52, 45.0,
    demo::RotatingLineTiming::seconds(2.5,1.0,4.0)));
```

| AttackFactory 接口 | 参数顺序 | 行为 |
| --- | --- | --- |
| `halfPlane` | 直线方程、正负侧、移动序列、初始等待 tick | 选定半平面，单次判定 |
| `outsideCircle` | 安全圆中心、半径、移动序列、初始等待 tick | 圈外伤害，单次判定 |
| `line` | 中心直线、完整宽度、移动序列、初始等待 tick | 直线激光带，单次判定 |
| `rotatingLine` | 旋转中心、经过中心的直线、完整宽度、度/秒、旋转时序、初始等待 tick | 绕中心旋转，全程持续判定 |

前三种的移动序列可省略，默认是零位移的“停 2.5 秒、动 .5 秒、停 .5 秒”；传入 `AttackFactory::defaultMotion({dx,dy})` 即指定这 .5 秒里的总位移，也可以改传任意 `WarningMotion::sequence()`。末尾初始等待 tick 均可省略，默认为 0。半屏的正负侧默认 `Positive`。旋转时序可省略，默认预警 2.5 秒、停顿 1 秒、旋转 4 秒、重复扣血间隔 .5 秒、收尾 .75 秒。

具体 Boss 实现 `IBoss::nextWave()` 和 `IBoss::reset()`，由 `BattleWorld` 通过统一接口调用。重开整个战斗使用 `world.reset()`，它还会清理已释放的招式并恢复主角状态。

## 攻击的独立封装

每个攻击对象都封装几何范围和时序，不修改主角生命，也不依赖 OpenGL。前三种使用预警移动和单次生效事件；旋转激光独立管理持续判定。

| 类 | 定义 | 判定 |
| --- | --- | --- |
| `HalfPlaneAttack` | `a*x+b*y+c=0` 和正/负侧 | 选定半平面与场地的交集 |
| `OutsideCircleAttack` | 安全圆的中心、半径 | 场地内且圆外的区域；玩家需要整个判定圆进入安全圆 |
| `LineAttack` | 中心直线方程和完整宽度 | 沿直线无限延伸的激光带，裁剪到场地 |
| `RotatingLineAttack` | 中心点、经过中心的直线、完整宽度、角速度和时序 | 绕中心旋转的激光带，旋转全程检测并按间隔重复命中 |

所有边界接触都算命中。圆内是安全区，但其他攻击仍然可以命中圆内的玩家。半平面和激光带不受直线系数倍乘影响；直线的 `a`、`b` 不能同时为零。宽度、半径和时长必须为正数。

```cpp
#include "game/HalfPlaneAttack.h"
#include "game/OutsideCircleAttack.h"
#include "game/LineAttack.h"

demo::Rect arena{64,144,1152,448};
demo::AttackTiming timing{240,24,90}; // 分段预警会覆盖第一个时长；攻击画面 .2 秒、收尾 .75 秒。

using Segment = demo::WarningSegment;
auto holdMoveHold = [](demo::Vec2 displacement) {
    return demo::WarningMotion::sequence({
        Segment::holdSeconds(2.5),
        Segment::moveSeconds(0.5,displacement),
        Segment::holdSeconds(0.5)
    }); // 可见预警共 3.5 秒：先停留、再移动、在终点停留后结算。
};

demo::HalfPlaneAttack half(arena,timing);
half.start({1,0,-700}, demo::HalfPlaneSide::Positive, 0, holdMoveHold({-120,0}));
// x >= 700 的半平面先不动，再向左移动 120，在 x >= 580 停留后结算。

demo::OutsideCircleAttack circle(arena,timing);
circle.start({500,368},130,0,holdMoveHold({150,0}));
// 安全圆从 (500,368) 移到 (650,368)，半径不变。

demo::LineAttack beam(arena,timing);
beam.start({0,1,-300},80,0,holdMoveHold({0,100}));
// 完整宽度 80 的横向激光，从 y=300 移到 y=400。
```

`start()` 的最后一个参数是 `WarningMotion`，可以传入任意多段“停留 / 移动”。每段位移是相对上一段终点的增量，不是绝对位置或速度。圆可以改变移动方向；半平面和激光根据各段位移的法向分量平移。

例如两次动静循环：

```cpp
auto motion = demo::WarningMotion::sequence({
    Segment::holdSeconds(1.5),
    Segment::moveSeconds(0.75,{100,0}),
    Segment::holdSeconds(0.5),
    Segment::moveSeconds(0.75,{-40,30}),
    Segment::holdSeconds(0.5)
});
circle.start({500,368},130,0,motion);
// 起点 (500,368) → (600,368) → (560,398)，最后停留 .5 秒，再在该位置结算。
```

`WarningSegment::holdSeconds()` / `moveSeconds()` 接受秒，按统一的 120 Hz 逻辑时钟取最近整数 tick；每段必须至少占 1 tick。也可使用 `holdTicks()` / `moveTicks()` 精确指定整数 tick。分段时长之和自动成为本次可见预警总时长，覆盖 `AttackTiming::telegraphTicks`，无需另外同步两个总时长。空序列、非正时长、非有限位移或总时长溢出都会报错。

每段停留期间预警仍可见，但不会移动或提前扣血。末段结束的那个 tick 才进入 `Impact` 并返回一次判定事件，之后位置保持冻结；如需“移动后再等一会儿结算”，在末尾添加 `holdSeconds()` 即可。

初始/中间停留段的箭头指向下一次实际移动；移动段指向当前移动方向。最后一次移动完成后，末尾停留段不再显示箭头。半平面和无限激光的切向位移不改变区域，箭头会跳过这类段。即使来回移动最终回到原位，仍会正常显示各段方向。

`start()` 中预警前的整数参数仍然是**不可见等待** tick，默认为 0，与序列内**可见预警停留**不同。省略 `WarningMotion` 时保持静止；原先的 `{{dx,dy}}` 简单平移接口也保留，它会在 `AttackTiming::telegraphTicks` 内匀速移动，供已有调用兼容使用。

复用时，在每个固定逻辑 tick 调用一次 `step()`：

```cpp
if (circle.step()) { // 每次 start() 只返回一次 true。
    if (circle.hitsCircle(playerPosition,playerRadius)) {
        --playerHp;
    }
    // 多个目标也在这个 if 内逐一查询。
}
auto visual=circle.snapshot();
```

`hitsCircle()` 是纯几何查询，不消耗事件。`step()` 返回值约束单次判定，不能在每帧无条件调用命中检测后扣血。预警、等待期间不扣血；红色攻击画面保留期间不重复扣血，也不对后来进入的目标补判。一次攻击完成后停在 `Finished`，再次 `start()` 可复用该对象。

## 旋转激光（持续伤害）

`RotatingLineAttack` 接受固定中心点和一条经过该点的初始直线，先预警、再原地停顿，然后以恒定角速度旋转。激光双向延伸到场地边界，旋转期间一直具有攻击判定；预警、停顿和收尾均无伤害。

```cpp
#include "game/RotatingLineAttack.h"

auto timing = demo::RotatingLineTiming::seconds(
    2.5,  // 可见预警秒数
    1.0,  // 预警结束后的原地停顿秒数，可以为 0
    4.0,  // 持续旋转秒数
    0.5,  // 同一个目标的重复扣血间隔秒数
    0.75  // 无伤害的收尾秒数
);
demo::RotatingLineAttack laser({64,144,1152,448},timing);
laser.start(
    {640,368},     // 旋转中心
    {0,1,-368},    // 初始直线 y=368，必须经过中心
    52,            // 完整宽度
    45.0           // 角速度，度/秒；正数顺时针，负数逆时针
);
```

初始直线会归一化，中心到直线的距离须不超过 `1e-4` 个逻辑单位，否则报错。角速度可以为 0，此时作为持续固定激光。`start()` 最后还可以传入不可见的初始等待 tick，默认为 0。时序也可以直接以整数 tick 设置：`RotatingLineTiming{300,120,480,90,60}`，顺序为预警、停顿、旋转、收尾、重复扣血间隔。

```text
Telegraph（预警，无伤害）
→ Pause（静止，无伤害）
→ Impact（恒速旋转，持续判定）
→ Recovery（停止，无伤害）
→ Finished
```

每个逻辑 tick 推进并查询：

```cpp
laser.step();
if (laser.tryHitCircle(playerPosition,playerRadius,0)) {
    --playerHp;
}
```

与单次攻击不同，旋转激光的 `step()` 在旋转期间每次都返回 `true`。`hitsCircle()` 是纯碰撞查询，只在旋转期间生效；`tryHitCircle()` 额外约束同一目标的重复扣血间隔，防止按 120 Hz 瞬间扣光生命。多个目标传入不同 ID，命中记录各自独立。默认间隔 .5 秒，如需每个逻辑 tick 都能扣血，可把 `hitIntervalTicks` 设为 1。后来进入激光的目标同样会被命中，原有三种攻击仍保持单次结算。

旋转角度由“角速度 × 已旋转时间”直接计算，不逐帧累加。碰撞包含相邻逻辑 tick 之间扫过的区域，避免高角速度导致激光跨过玩家而漏判；检查覆盖整个激光带及其场地内扫过部分。旋转首尾时刻都参与检测，进入收尾后立刻关闭判定。`start()` 重用时会清空此前的目标命中记录。

画面用中心点标记和弧形箭头提示旋转方向；预警和停顿仍使用可配置的预警颜色，旋转时切换为生效亮色。

## 同时释放多个攻击

`BattleWorld` 使用多个独立攻击实例，支持四种类型混合。自定义场景时关闭默认演示，再添加已启动的实例；实例应使用与战斗世界相同的场地。

```cpp
demo::BattleConfig config;
config.autoDemo=false;
demo::BattleWorld world(config);
// 使用 config.arena 构造并 start() 后：
world.addAttack(half);
world.addAttack(circle);
world.addAttack(beam);
world.addAttack(laser);
```

当前最多同时容纳 32 个实例，每个实例独立计时、移动、结算和清理。`autoDemo=true` 时，当前 Boss 只循环释放中心圈外攻击加两条随机旋转线。自定义攻击时，可以使用 `AttackFactory::defaultMotion()` 的 3.5 秒分段时间轴：

```text
停留 2.5 秒 → 移动 .5 秒 → 停留 .5 秒 → 结算
```

一次移动完成全部位移，也可以为各个实例传入不同序列。通用攻击的生效/收尾时长通过 `AttackFactory` 或攻击对象构造函数的 `AttackTiming` 参数设置；分段预警时长由序列决定。当前 Boss 的固定 2 秒预警在其 `Boss.cpp` 中设置。

## 预警颜色接口与重叠规则

全局更换预警颜色，不影响命中范围、方向箭头或生效阶段颜色：

```cpp
renderer.setWarningColor({0.28f,0.46f,0.90f}); // 蓝色，RGB 为 0..1。
```

也可以同时调整颜色、与底色的混合比例和每次重叠的加深系数：

```cpp
renderer.setWarningStyle({
    {0.86f,0.30f,0.29f}, // 预警颜色
    0.70f,              // opacity，0..1
    0.62f               // overlapDarkening，必须在 (0,1)，越小重叠处越深
});
```

片元着色器按当前几何参数计算每个像素的预警覆盖数量 `N`，颜色为：

```text
tint = warningColor * overlapDarkening^(N-1)
final = mix(arenaColor, tint, opacity)
```

先统计数量再着色，所以重叠效果与攻击绘制顺序无关。圈内只排除该圆形攻击的贡献，不会覆盖或抹掉其他危险区域。生效中的攻击使用独立的亮色显示。

## 文件职责

```text
src/game/Attack.*              共享计时器、停留/移动分段时间轴和绘制快照
src/game/AttackFactory.*       四个通用招式创建接口、通用移动节奏
src/game/AttackInstance.h      四种招式的统一实例类型
src/game/bosses/IBoss.h        Boss 统一行为接口
src/game/bosses/cross_spin/    新默认 Boss 的唯一随机交叉旋转组合
src/game/HalfPlaneAttack.*     半平面攻击
src/game/OutsideCircleAttack.* 圈外攻击
src/game/LineAttack.*          直线带状攻击
src/game/RotatingLineAttack.*  旋转激光、持续碰撞、按目标命中间隔
src/game/Geometry.*            直线归一化、凸多边形裁剪、圆形碰撞
src/game/BattleWorld.*         主角、多个攻击调度、扣血与演示组合
src/render/Renderer2D.*        GLSL 危险区域计数、纯色图形、箭头、颜色接口
src/platform/                 Win32 / WGL 窗口与输入
src/main.cpp                  固定 120 Hz 的主循环、暂停、重开
src/SmokeTest.*                真实 OpenGL 图形验证
tests/                        无窗口逻辑测试
```

所有画面仍为纯色几何和解析形状，没有纹理。渲染分为底色、危险区域合成、边界/箭头/主角三个步骤。

## 验证

`build.ps1` 自动运行六组 CTest：原半平面几何、三类移动攻击、战斗集成、分段动静时间轴、旋转激光、当前 Boss。Boss 测试覆盖四种相邻点位组合、禁止对角组合、初始直线经过场地中点、同步 2 秒预警、.5 秒转过 90 度、方向独立随机和种子复现。旋转测试覆盖警告/停顿无伤害、顺逆时针、旋转中心、连续与后来进入的目标命中、重复间隔、高速扫过、结束与重用。图形验证需单独执行：

```powershell
.\build\Release\half_screen_demo.exe --smoke-test .\build\preview.bmp
```

实际编译 GLSL 并读取帧缓冲像素，检查前三种攻击的停留/移动/结算、重叠加深、颜色接口，以及四点随机旋转在预警、中途和终点的 GPU 区域与 CPU 几何一致性。测试窗口隐藏，结束后自动退出。输出 `preview.bmp`、`preview-initial.bmp`、`preview-settled.bmp`、`preview-blue.bmp`、`preview-impact.bmp`、`preview-demo.bmp`、`preview-rotating.bmp` 和 `preview-cross-spin-active.bmp`。
