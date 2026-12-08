# Attack Demo

Windows / C++17 / OpenGL 3.3 Core 的纯色战斗实验。包含可复用的半平面攻击、圈外攻击、直线激光，以及预警期间的平移和方向箭头。默认场景循环展示多种攻击同时出现，预警重叠越多，颜色越深。没有贴图、子弹、字体贴图或第三方库依赖。

## 构建与运行

需要 Visual Studio 2022 C++ Build Tools（含 Windows SDK 和 CMake）以及支持 OpenGL 3.3 的显卡驱动。构建脚本会自动查找 Visual Studio 自带的 CMake。

```powershell
.\run.ps1       # 构建、运行逻辑测试、打开游戏
.\build.ps1     # 仅构建和逻辑测试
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

主角整个青色圆参与判定，中心白点是装饰。生命值为 5，每个攻击独立扣 1 点；多个攻击同时命中会分别扣血。死亡后主角显示叉号、战斗冻结，按 R 重开。切出窗口或最小化自动暂停。

## 三种攻击的独立封装

每个攻击对象都封装几何范围、预警移动、时序和单次生效事件，不修改主角生命，也不依赖 OpenGL。

| 类 | 定义 | 判定 |
| --- | --- | --- |
| `HalfPlaneAttack` | `a*x+b*y+c=0` 和正/负侧 | 选定半平面与场地的交集 |
| `OutsideCircleAttack` | 安全圆的中心、半径 | 场地内且圆外的区域；玩家需要整个判定圆进入安全圆 |
| `LineAttack` | 中心直线方程和完整宽度 | 沿直线无限延伸的激光带，裁剪到场地 |

所有边界接触都算命中。圆内是安全区，但其他攻击仍然可以命中圆内的玩家。半平面和激光带不受直线系数倍乘影响；直线的 `a`、`b` 不能同时为零。宽度、半径和时长必须为正数。

```cpp
#include "game/HalfPlaneAttack.h"
#include "game/OutsideCircleAttack.h"
#include "game/LineAttack.h"

demo::Rect arena{64,144,1152,448};
demo::AttackTiming timing{240,24,90}; // 120 Hz：预警 2 秒、攻击画面 .2 秒、收尾 .75 秒。

demo::HalfPlaneAttack half(arena,timing);
half.start({1,0,-700}, demo::HalfPlaneSide::Positive, 0, {{-120,0}});
// x >= 700 的半平面在预警期间向左移动 120，生效时为 x >= 580。

demo::OutsideCircleAttack circle(arena,timing);
circle.start({500,368},130,0,{{150,0}});
// 安全圆从 (500,368) 移到 (650,368)，半径不变。

demo::LineAttack beam(arena,timing);
beam.start({0,1,-300},80,0,{{0,100}});
// 完整宽度 80 的横向激光，从 y=300 移到 y=400。
```

`start()` 的最后一个参数是 `WarningMotion`，指定整个预警期间的总平移量，不是速度。缺省为零，即静止攻击。前一个整数参数是预警开始前的等待 tick，默认为 0。

移动只发生在 `Telegraph` 期间：按预警进度从起点线性移动到终点，进入 `Impact` 的同一个 tick 先到达终点，再返回判定事件；生效和收尾期间完全冻结。半平面和无限激光沿直线方向的平移不会改变区域，因此只显示其法向位移对应的箭头。圆可以沿任意方向平移。箭头位于场地内部，只在有实际移动的预警期间显示。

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

## 同时释放多个攻击

`BattleWorld` 使用多个独立攻击实例，支持三种类型混合。自定义场景时关闭默认演示，再添加已启动的实例；实例应使用与战斗世界相同的场地。

```cpp
demo::BattleConfig config;
config.autoDemo=false;
demo::BattleWorld world(config);
// 使用 config.arena 构造并 start() 后：
world.addAttack(half);
world.addAttack(circle);
world.addAttack(beam);
```

当前最多同时容纳 32 个实例，每个实例独立计时、移动、结算和清理。默认 `autoDemo=true` 会循环展示三组组合：半平面与直线、圈外与交叉直线、圈外与斜向半平面。默认演示组合位于 `BattleWorld::spawnWave()`。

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
src/game/Attack.*              共享计时器、预警移动参数和绘制快照
src/game/HalfPlaneAttack.*     半平面攻击
src/game/OutsideCircleAttack.* 圈外攻击
src/game/LineAttack.*          直线带状攻击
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

`build.ps1` 自动运行三组 CTest：原半平面几何、三类移动攻击、战斗集成。图形验证需单独执行：

```powershell
.\build\Release\half_screen_demo.exe --smoke-test .\build\preview.bmp
```

实际编译 GLSL 并读取帧缓冲像素，检查三种区域、圆形安全区、其他攻击穿过安全区、移动箭头、移动后的范围、两重/三重加深、绘制顺序无关性、颜色接口、窗口比例变化和重置。测试窗口隐藏，结束后自动退出。输出 `preview.bmp`、`preview-blue.bmp`、`preview-impact.bmp` 和 `preview-demo.bmp`。
