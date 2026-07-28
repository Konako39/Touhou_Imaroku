# 第 9 章 BOSS 与符卡 —— 异变的元凶登场

> 「符卡是妖怪的名片，也是她的遗言喵。」

---

**米雅**

主人，把手洗一洗，坐直。

**主人**

……为什么？

**米雅**

因为这一章我们要造**东方的正餐**喵。

前面八章都是准备。这一章是**主菜**。

而且米雅要先说一件让主人高兴的事：

> **这一章几乎没有新技术。**

**主人**

真的？

**米雅**

主人自己看喵：

| 这一章要用的 | 来自 |
|-------------|------|
| 弹幕数学（N-way / Ring / turn / accel） | **第 3 章** |
| 状态机（enum + timer + switch） | **第 4 章** |
| 进度归一化（0~1 插值） | **第 4 章** |
| 数据驱动（表 + 库） | **第 7 章** |
| 对话系统 | **第 8 章** |
| 文字渲染 | **第 8 章** |
| 对象池 / 交换删除 | **第 0 章** |

**新东西只有两个：指数缓动，和函数指针。**

其余全是前面已经出现过的零件，米雅会在这里重新解释，再换一种方式组装。

**主人**

……原来是这样。

**米雅**

上个项目米雅在第 14 章说过一句话，现在正好用得上喵：

> **「所有零件全是打败过的怪掉落的装备。
> 到了这个阶段，新功能只是旧知识的排列组合 ——
> 这就是『学会了』的感觉。」**

---

## BOSS 战的完整仪式

**米雅**

主人先看流程，一共九步喵：

```
道中打完 → BOSS 从屏幕外飞入（减速入场，稳稳停在上方）
→ 战前对话（第 8 章的系统直接复用！）
→ 非符阶段（普通弹幕）→ 血条见底 → 清屏
→ 符卡宣言（符卡名浮现）→ 符卡弹幕（更华丽更凶）→ 击破 → 清屏掉宝
→ 非符 / 符卡交替若干轮……每阶段有时间上限，耗完也算过
→ 全部打完 → 大爆炸 → 战后对话 → 关卡结束
```

拆解成工程语言：

> **BOSS = 状态机（入场/对话/战斗/击破）× 阶段表（每阶段：血量 + 时限 + 弹幕函数 + 可选符卡名）**

**主人**

「符卡」到底是什么？我一直没搞清楚。

**米雅**

好问题喵，米雅解释一下这个东方独有的概念。

**符卡（スペルカード）= 一张有名字的必杀技。**

设定上，幻想乡的妖怪和人类为了「不搞出人命地打架」，
定了一套规则叫**「弹幕决斗」**：

- 双方各出几张「符卡」，每张有**名字**、有**时限**
- 攻击方在时限内不被击破就算赢，防守方打掉它就算赢
- **弹幕要漂亮** —— 这是明文规定的（真的）

所以东方的 BOSS 战不是「杀死对方」，是**一场表演赛**。

**主人**

……那也太幻想乡了。

**米雅**

而且这个设定**解决了一个真实的游戏设计问题**喵：

它让「BOSS 有多个阶段」这件事**有了世界观解释**。

不是「BOSS 血特别多所以分段」，是「她打出了下一张符卡」。

而且**每张符卡有名字** —— 于是玩家会记住它们、讨论它们、
说「我卡在那张『満天の星の葬列』上三个小时」。

> **主人，把它刻在脑子里：**
>
> **给东西起名字，玩家才会记住它。**
>
> 这是设计上极便宜、极有效的一招。
> 无名的第 3 阶段，和「夜符『星屑のロンド』」，是完全不同的东西喵。

---

## 本章动手地图

| 步骤 | 为了…… | 请您现在做 |
|------|--------|------------|
| A | BOSS 的数据结构和接口 | **新建** `Src/Gameplay/boss.h` |
| B | 入场 / 阶段 / 血条 / 收取判定 | **新建** `Src/Gameplay/boss.cpp` |
| C | 给第一关写一位 BOSS 和三张符卡 | **改** `Src/Scene/game.cpp` 顶部数据区 |
| D | 关卡流程状态机（开场→道中→BOSS→过关） | **改** `Src/Scene/game.cpp` |
| E | 自机弹能打 BOSS、撞 BOSS 会死 | **改** `Src/Scene/game.cpp` 加两个碰撞函数 |

> **开工前确认主人现在的状态**（第 8 章检查点）：
> 开场对话能演，Z 推进，说完开始道中，60 秒后全场安静。
> 是这样就没问题喵。

**本章做完主人会看到：**
道中打完场面清空，BOSS 从上方**减速**飞入正中，双立绘对话，开打；
血条横贯弹幕区顶部，BOSS 左右游走切换弹幕；
打掉一管血全屏清弹、**符卡名浮现**、弹幕画风突变；时间上限倒数；
全阶段打完大爆炸掉一地道具，战后对话，屏幕打出 **STAGE CLEAR**。

---

## 1. 原理一：缓动（Easing）

### 1.1 匀速运动为什么难看

**米雅**

主人想想 BOSS 入场：从屏幕外飞到舞台中央。

最直接的写法：

```cpp
g_Y += 200.0f * dt;    // 匀速往下
if (g_Y >= kHomeY) g_Y = kHomeY;
```

**结果：BOSS 匀速下来，然后【啪】地停住。**

像一块**木头**掉在地上喵。

**主人**

那怎么办？

**米雅**

原作的 BOSS 入场是**先快后慢** —— 像被一只无形的手**按停**在舞台中央。

这叫 **ease-out**（缓出）。

而实现它，**只要一行喵**：

```cpp
x += (目标x - x) * k * delta_time;      // k ≈ 4
```

### 1.2 为什么这一行就够了

**米雅**

主人跟着算一遍就明白了喵。

假设从 0 出发，目标是 100，k = 4，dt = 1/60（约 0.0167）：

每帧的移动量 = `(100 - 当前位置) × 4 × 0.0167` ≈ `(100 - 当前) × 0.067`

| 帧 | 当前位置 | 距目标 | 这一帧移动 |
|----|---------|--------|-----------|
| 0 | 0 | 100 | **6.7** |
| 10 | 50 | 50 | **3.3** |
| 30 | 87 | 13 | **0.9** |
| 60 | 98 | 2 | **0.13** |

**离目标越远，走得越快；越接近，走得越慢。**

**这正是「被按停」的感觉喵。**

**人话：每一帧，把剩余距离的固定百分比走掉。**

**主人**

那它永远到不了目标？

**米雅**

**数学上是的。** 这叫**渐近**（asymptotic）—— 无限接近，永不到达。

实践中：

- 几十帧之后，距离已经小于一个像素，**肉眼完全看不出差别**
- 我们用**计时**来判断「就位了」（`if (g_Timer >= 1.8f)`），不判断位置

> **⚠️ 但主人要小心：不要用「距离 < 0.001」当结束条件。**
>
> 因为浮点精度问题，可能永远到不了那个阈值，
> 状态机就**卡死**了。
>
> **用时间判断，不要用距离判断。** 这是一条实用的经验规则喵。

### 1.3 这一行的三个用途

**米雅**

主人注意，这同一行代码在本章用了**三次**：

| 用途 | k 值 | 效果 |
|------|------|------|
| 入场 | 3.5 | 从屏幕外飞入并停稳 |
| 战斗中游走 | 2.5 | 慢慢飘到新位置（更柔和） |
| 幕间回中央 | 2.5 | 符卡宣言前飘回舞台中心 |

**k 越大越快，k 越小越飘。**

> **主人，把它刻在脑子里：**
>
> **`x += (target - x) * k * dt` 是万能的平滑跟随。**
>
> 摄像机跟随玩家、UI 面板滑入、血条平滑掉血、
> 音量渐变、鼠标灵敏度平滑 —— **全是它喵。**

**⚠️ 一个常见的错误写法：**

```cpp
x += (target - x) * 0.1f;      // ← 忘了乘 dt
```

**定帧妖又来了喵。** 这个写法在 60Hz 和 144Hz 下的缓动速度差 2.4 倍。

严格来说 `* k * dt` 也是近似（精确解是指数函数），
但在 dt 很小时误差可以忽略，**是行业标准做法**。

---

## 2. 原理二：函数指针 —— 把「行为」当数据存

```cpp
typedef void (*BossPatternFunc)(float x, float y, float t, float dt);
```

**主人**

这个语法我完全看不懂。

**米雅**

**这是 C++ 里最丑的语法之一，米雅同意喵。** 拆开看：

```
typedef void (*BossPatternFunc)(float x, float y, float t, float dt);
   ↑      ↑        ↑                    ↑
 起别名  返回void  指向函数的指针      参数列表
```

**人话：`BossPatternFunc` 是一个类型，它能存「一个函数的地址」，
这个函数要收 4 个 float，不返回东西。**

C++11 之后有更好看的写法：

```cpp
using BossPatternFunc = void(*)(float, float, float, float);   // 一样的意思，好读一点
```

**主人**

存函数的地址干嘛？

**米雅**

**因为这样就能把「行为」放进【数据表】里喵。**

```cpp
static const BossPhase kStage1BossPhases[]{
	{ nullptr,                 2200, 30.0f,      0, Stage1BossNonspell1 },
	{ L"夜符「星屑のロンド」",   2800, 45.0f, 100000, Stage1BossSpell1    },
	{ L"散符「満天の星の葬列」", 3200, 50.0f, 150000, Stage1BossSpell2    },
};
```

**最后一列就是函数名 —— 它和 2200、30.0f 一样，是表里的一个数据。**

然后运行时：

```cpp
g_Def->phases[g_Phase].pattern(g_X, g_Y, g_PhaseTime, dt);
//                     ↑取出那个函数并调用它
```

**主人**

……这就是第 7 章数据驱动的升级版？

**米雅**

**完全正确喵，主人抓到本质了。**

第 7 章我们把「移动模式」做成 enum + switch。

那种做法有个限制：**所有模式必须写在一个 switch 里**，
而且模式的复杂度受限（一个 case 里写太多代码会很难看）。

函数指针把这个限制打破了：

| | enum + switch（第 7 章） | 函数指针（本章） |
|--|------------------------|----------------|
| 加一个新模式 | 加 enum 值 + 加 case | **写一个新函数** |
| 模式的代码在哪 | 全挤在一个 switch 里 | **各自独立** |
| 模式能多复杂 | 不宜太长 | **随便多长** |
| 能跨文件定义吗 | ❌ | ✅ |
| 性能 | 略快（跳转表） | 略慢（间接调用） |

**符卡的弹幕逻辑可能有几十行**，用 switch 会变成一个几百行的怪物。

所以这里用函数指针喵。

> **主人，把它刻在脑子里：**
>
> **写一个新符卡 = 写一个新函数 + 表里加一行。**
>
> 引擎代码一个字都不用改。

**为什么参数是 `(x, y, t, dt)`？**

- `x, y`：BOSS 现在在哪（弹从哪发出去）
- `t`：本阶段已经打了多少秒（做「第 10 秒开始变凶」这种设计）
- `dt`：帧时长（节拍器要用）

**这四个参数是「一个弹幕需要知道的全部」喵。**

设计接口时的原则：**给足信息，但不多给。**

如果米雅把整个 `BossDef*` 传进去，弹幕函数就能改 BOSS 的血量、
改阶段号 —— **那就乱套了。**

> **接口暴露的信息越少，能出的错就越少。**

---

## 3. 原理三：符卡收取（Capture）

**米雅**

原作规则：

> **符卡期间【不死、不放 Bomb】打掉它 = 收取成功，奖励大量分数。**

我们记一个 `g_PhaseFailed` 旗子：期间玩家死亡或放 Bomb 就置真，
结算时看旗子给分。

**主人**

为什么要有这个规则？打掉了就是打掉了。

**米雅**

**因为它给了高手一个【自我加码】的理由喵。**

主人想想没有收取会怎样：

玩家遇到难符卡 → **直接放 Bomb 清掉** → 过了。

那所有符卡的难度**上限**就是「有没有 Bomb」。

设计师精心编排的弹幕，**根本没人认真躲**。

有了收取之后：

- **新手**：放 Bomb 过关，游戏能玩下去 ✅
- **老手**：为了收取分，**主动选择不放 Bomb** ✅

**同一张符卡，对两种玩家提供了两种难度 —— 而且是玩家自己选的。**

> **主人，把它刻在脑子里：**
>
> **最好的难度设计，是让玩家【自己选择】增加难度。**
>
> 而不是设计师在选项菜单里给一个「困难模式」。
>
> 因为「我自己选择挑战」的成就感，远大于「我通过了困难模式」喵。

**而且注意一个细节：时间耗尽算「过关但不收取」。**

```cpp
if (g_PhaseTime >= time_limit) {
	FinishPhase(false);    // 时间切符：没收取奖励
}
```

**这叫「时间切符」（タイムアウト）。**

它保证了**任何玩家都能通关** —— 哪怕完全躲不过去，站着挨打也能磨过去
（如果残机够的话）。

**卡关是玩家流失的第一原因。** 时间上限是一道保险喵。

---

## 4. 动手：新建 boss.h

```cpp
#pragma once
#include "collision.h"
#include "dialogue.h"

//=============================================================================
// boss —— BOSS 战：入场演出 × 阶段表(非符/符卡) × 血条 × 战前战后对话
// 谁调用：game.cpp（道中结束时 Boss_Start，每帧 Update/Draw/碰撞）
//=============================================================================

// 弹幕函数：每帧调用。(x,y) = BOSS 中心，t = 本阶段已进行秒数，dt = 帧时长
typedef void (*BossPatternFunc)(float x, float y, float t, float dt);

// 一个阶段（非符或符卡）
struct BossPhase
{
	const wchar_t* spell_name;  // nullptr = 非符；有名字 = 符卡（触发宣言演出）
	int hp;
	float time_limit;           // 秒，耗尽强制进入下一阶段（原作：时间切符）
	long long capture_bonus;    // 符卡收取奖励分
	BossPatternFunc pattern;    // ★行为当数据
};

// 一位 BOSS 的完整定义
struct BossDef
{
	const wchar_t* name;            // 显示名（血条旁）
	const wchar_t* texture_file;
	float size;                     // 显示宽高
	const BossPhase* phases;
	int phase_count;
	const DialogueScript* pre_talk;   // 战前对话（可 nullptr）
	const DialogueScript* post_talk;  // 战后对话（可 nullptr）
};

void Boss_Start(const BossDef* def);  // 从屏幕外开始入场
bool Boss_IsActive();                 // 入场 → 战后对话结束 期间为 true
bool Boss_IsFinished();               // 整场 BOSS 战（含战后对话）已完结
bool Boss_InBattle();                 // 正在战斗阶段（可被打/会碰撞）
void Boss_Update(float delta_time);
void Boss_Draw();

CollisionCircle Boss_GetCollision();
void Boss_ApplyDamage(int damage);
void Boss_NotifyPlayerFail();         // 玩家死亡/放 Bomb 时通知（符卡收取判定用）
void Boss_ForceEnd();                 // 场景退出收尾
```

**米雅**

主人注意有**三个**查询状态的函数，而且含义都不一样喵：

| 函数 | 什么时候为 true | 谁用 |
|------|---------------|------|
| `IsActive()` | 入场 ~ 战后对话结束 | 「现在有 BOSS 吗」 |
| `InBattle()` | **只有战斗阶段** | 碰撞、血条、伤害 |
| `IsFinished()` | 全部完结 | 关卡流程判断 |

**为什么要分这么细？**

因为**「BOSS 在场」和「BOSS 能被打」是两回事**。

入场飞行时 BOSS 在场，但**不能被打**（不然玩家会在对话前就把她打死）。

战后对话时 BOSS 也在场（立绘要显示），但**已经不能被打了**。

> **主人，把它刻在脑子里：**
>
> **状态查询函数要按【用途】设计，不要按【状态】设计。**
>
> 不要写 `Boss_GetState()` 让调用方自己判断 —— 那样每个调用方
> 都要知道内部有哪些状态，改一个状态要改所有调用方喵。

---

## 5. 动手：新建 boss.cpp

### 5.1 状态和数据

```cpp
//=============================================================================
// boss.cpp —— BOSS 状态机
// 入场(缓动) → 战前对话 → [阶段战斗 → 幕间清屏] × N → 大爆炸 → 战后对话
//=============================================================================
#include "boss.h"
#include "playfield.h"
#include "danmaku.h"
#include "item.h"
#include "score.h"
#include "font.h"
#include "sprite.h"
#include "textureManager.h"
#include "explosion.h"
#include "player.h"
#include <DirectXMath.h>
#include <cmath>
#include <cstdlib>

using namespace DirectX;

enum BossState
{
	kBossIdle,       // 没有 BOSS
	kBossEnter,      // 入场飞行中
	kBossPreTalk,    // 战前对话
	kBossFight,      // 阶段战斗中
	kBossInterlude,  // 阶段间幕间（清屏/掉宝/符卡宣言准备）
	kBossExplode,    // 击破大爆炸演出
	kBossPostTalk,   // 战后对话
	kBossDone,       // 全部完结
};

static BossState g_State{ kBossIdle };
static float g_Timer{ 0.0f };          // 当前状态已持续秒数
static const BossDef* g_Def{ nullptr };

static float g_X{}, g_Y{};             // BOSS 中心
static float g_TargetX{}, g_TargetY{}; // 缓动目标
static float g_MoveTimer{ 0.0f };      // 距下次换游走目标
static int g_TexId{ TEXTURE_INVALID_ID };
static int g_TexWhite{ TEXTURE_INVALID_ID };

static int g_Phase{ 0 };               // 当前阶段号
static int g_Hp{ 0 };
static float g_PhaseTime{ 0.0f };      // 本阶段已进行秒数
static bool g_PhaseFailed{ false };    // 本阶段玩家死过/Bomb 过（符卡收取泡汤）
static float g_BonusPopTimer{ 0.0f };  // "收取成功"飘字剩余时间
static long long g_BonusPopValue{ 0 };

// BOSS 定位：舞台上方黄金位置
static constexpr float kHomeY = PLAYFIELD_TOP + 190.0f;
static constexpr float kEnterEase = 3.5f;         // 入场缓动系数
static constexpr float kMoveEase  = 2.5f;         // 游走缓动系数
static constexpr float kBodyRadiusRatio = 0.35f;  // 碰撞半径 = 尺寸 × 比例
```

**米雅**

**八个状态。** 主人可能觉得多，但每一个都必要喵。

主人试着删掉 `kBossInterlude`（幕间）看看会发生什么：

打掉非符的那一帧，立刻进入符卡阶段 ——

**符卡名【瞬间】出现，新弹幕【瞬间】开始，屏幕上还有旧弹幕的残骸。**

玩家会觉得「刚才发生了什么？」

**那 0.9 秒的幕间，是给玩家【反应和呼吸】的时间。**

> **主人，把它刻在脑子里：**
>
> **每一次重要的变化，前后都要有留白。**
>
> 这在剪辑、音乐、演讲里叫「停顿」，在游戏里叫「幕间」。
>
> **没有停顿的高潮，不是高潮，是噪音喵。**

**`kBodyRadiusRatio = 0.35f`：**

BOSS 贴图 128px，碰撞半径 = `128 × 0.35 = 44.8`。

而贴图的半宽是 64。**判定比看起来小 30%** ——
复习第 0 章：大贴图吓人，小判定放人喵。

### 5.2 节拍器：BossFireEvery

```cpp
// ---- 弹幕函数可用的发射节拍器：每阶段自动清零 ----
static float g_FireAcc[4]{};

bool BossFireEvery(int slot, float interval, float dt)
{
	g_FireAcc[slot] += dt;              // 累加时间
	if (g_FireAcc[slot] >= interval) {
		g_FireAcc[slot] -= interval;    // ★【减去】不是【归零】，理由见下
		return true;
	}
	return false;
}

static void ResetFireTimers()
{
	for (int i = 0; i < 4; ++i) g_FireAcc[i] = 0.0f;
}
```

**米雅**

主人，这个小函数是本章的**隐藏功臣**喵。

**它解决什么问题？**

一张符卡通常有**好几路**同时进行的弹幕：

- 每 0.05 秒发一圈螺旋
- 每 1.6 秒发一发大玉自机狙
- 每 3 秒来一次全屏散射

**三路各自有各自的节奏。**

如果每路都自己维护一个 static 计时器，代码会很乱，而且
「阶段切换时要清零」这件事会被忘掉。

`BossFireEvery(slot, interval, dt)` 提供 **4 路独立节拍器**，
`ResetFireTimers()` 一次性清零全部。

**用法：**

```cpp
if (BossFireEvery(0, 0.05f, dt)) { ...每 0.05 秒发一次... }
if (BossFireEvery(1, 1.6f,  dt)) { ...每 1.6 秒发一次... }
```

**⚠️ 重点：为什么是 `-= interval` 而不是 `= 0`？**

**主人**

有区别吗？

**米雅**

**有，而且是长期误差的区别喵。**

假设 interval = 0.05，dt = 0.0069（144Hz）。

累加到第 8 帧时，`acc = 0.0552`，超过 0.05，触发。

- **`= 0`**：丢掉了 0.0052 秒。**每次都丢一点。**
  长期下来，实际间隔变成 0.0552 而不是 0.05 —— **慢了 10%。**
- **`-= interval`**：剩下 0.0052 留给下一轮。**误差不累积。**

一分钟之后，`= 0` 的版本会比 `-= interval` 的版本**少发几十次**。

对精心设计的弹幕节奏来说，**这是致命的**。

> **主人，把它刻在脑子里：**
>
> **周期性触发器要用「减去周期」，不要「归零」。**
>
> 这条规矩适用于：射击冷却、动画帧推进、音乐节拍、
> 定时刷新 —— 一切「每隔 X 秒做一次」的东西喵。

**⚠️ 另一个陷阱：`slot` 没有范围检查。**

```cpp
static float g_FireAcc[4]{};
bool BossFireEvery(int slot, ...) {
	g_FireAcc[slot] += dt;      // ← slot = 5 会怎样？
```

**数组越界。** 爆池妖的老家喵。

米雅建议主人加一行：

```cpp
	if (slot < 0 || slot >= 4) return false;    // 防御
```

**这是米雅故意留的一个小坑，想看主人有没有养成习惯。**

### 5.3 状态转移的辅助函数

```cpp
static void EnterState(BossState s)
{
	g_State = s;
	g_Timer = 0.0f;      // ★切状态必归零计时
}

static void StartPhase(int phase)
{
	g_Phase = phase;
	g_Hp = g_Def->phases[phase].hp;
	g_PhaseTime = 0.0f;
	g_PhaseFailed = false;      // 新阶段，收取重新开始
	ResetFireTimers();          // 节拍器清零
	g_MoveTimer = 1.0f;         // 1 秒后开始游走
}
```

**米雅**

主人注意 `EnterState` 这个小函数喵。

**它只有两行，但它防止了一整类 bug。**

如果每次切状态都手写：

```cpp
g_State = kBossFight;
g_Timer = 0.0f;      // ← 总有一次会忘
```

**忘掉那一行的后果**：新状态一进来 `g_Timer` 就是上个状态的值，
可能已经是 10 秒了 —— **状态瞬间又切走了。**

而且这个 bug **看起来像「跳过了某个阶段」**，很难联想到计时器。

> **主人，把它刻在脑子里：**
>
> **「必须成对出现的操作」要包成一个函数。**
>
> 状态 + 计时器、加锁 + 解锁、申请 + 释放、
> `SetFireEnabled(false)` + `SetFireEnabled(true)` ——
>
> **把它们绑死在一起，人就没有机会忘喵。**

### 5.4 开始与结束

```cpp
void Boss_Start(const BossDef* def)
{
	g_Def = def;
	g_TexId    = Texture_Load(def->texture_file);
	g_TexWhite = Texture_Load(L"Assets/Images/white.png");

	// 从弹幕区上方【正外侧】出发
	g_X = PLAYFIELD_CENTER_X;
	g_Y = PLAYFIELD_TOP - 150.0f;      // 在区外，画框会挡住她
	g_TargetX = PLAYFIELD_CENTER_X;
	g_TargetY = kHomeY;
	g_BonusPopTimer = 0.0f;
	EnterState(kBossEnter);
}

bool Boss_IsActive()   { return g_State != kBossIdle && g_State != kBossDone; }
bool Boss_IsFinished() { return g_State == kBossDone; }
bool Boss_InBattle()   { return g_State == kBossFight; }

void Boss_ForceEnd()
{
	Texture_Release(g_TexId);
	Texture_Release(g_TexWhite);
	g_TexId = g_TexWhite = TEXTURE_INVALID_ID;
	g_State = kBossIdle;
	g_Def = nullptr;
}

void Boss_NotifyPlayerFail()
{
	if (g_State == kBossFight) g_PhaseFailed = true;
	//  ↑只在战斗中记账。对话时死了不算（对话时本来也死不了）
}
```

### 5.5 游走

```cpp
//-----------------------------------------------------------------------------
// 阶段战斗中的默认游走：每 2~3.5 秒在上方区域随机挑个新落点，缓动飘过去
//-----------------------------------------------------------------------------
static void UpdateWander(float dt)
{
	g_MoveTimer -= dt;
	if (g_MoveTimer <= 0.0f) {
		// 只在弹幕区【中间 60%】的横向范围活动，不贴边（贴边会让弹幕不对称）
		const float bandL = PLAYFIELD_LEFT + PLAYFIELD_WIDTH * 0.2f;
		const float bandW = PLAYFIELD_WIDTH * 0.6f;

		g_TargetX = bandL + static_cast<float>(std::rand() % 1000) / 1000.0f * bandW;
		//                  ↑rand()%1000 得 0~999，÷1000 得 0.0~0.999 的小数
		g_TargetY = kHomeY + static_cast<float>(std::rand() % 120 - 60);  // 上下浮动 ±60

		g_MoveTimer = 2.0f + static_cast<float>(std::rand() % 1500) / 1000.0f;  // 2.0~3.5 秒
	}

	// 指数缓动飘过去
	g_X += (g_TargetX - g_X) * kMoveEase * dt;
	g_Y += (g_TargetY - g_Y) * kMoveEase * dt;
}
```

**米雅**

**为什么 BOSS 要游走？** 三个理由喵。

**一，防止玩家站桩。**

如果 BOSS 不动，玩家可以找到一个「永远安全」的位置站着不动打完全程。

BOSS 一动，那个安全位置就没了。

**二，让弹幕产生变化。**

弹幕是从 BOSS 位置发出的。BOSS 在左边发的 Ring 和在右边发的 Ring，
落在玩家眼里是**完全不同的图案**。

**一个弹幕函数，因为发射点在动，产生了无穷的变化喵。**

**三，视觉上「活着」。**

不动的 BOSS 像一个靶子，动的 BOSS 像一个人。

**为什么只在中间 60% 活动？**

如果 BOSS 飘到最左边，她的全方位弹会有一半直接飞出弹幕区 ——
**弹幕看起来是残缺的**。

而且玩家在右边会觉得「打不到她」。

> **限制 BOSS 的活动范围，是为了保证弹幕的【可读性】和【公平性】喵。**

### 5.6 阶段结束

```cpp
//-----------------------------------------------------------------------------
// 阶段结束（打掉血 or 时间到）
//-----------------------------------------------------------------------------
static void FinishPhase(bool by_damage)
{
	const BossPhase& ph = g_Def->phases[g_Phase];

	Danmaku_ClearAll();                              // ★清屏：换幕仪式
	GameItem_CreateScatter(kItemPowerSmall, g_X, g_Y, 4);
	GameItem_CreateScatter(kItemPoint,      g_X, g_Y, 4);

	// 符卡收取：【是符卡】+【打掉的】+【全程没死没 Bomb】 → 大奖
	if (ph.spell_name && by_damage && !g_PhaseFailed) {
		Score_Add(ph.capture_bonus);
		g_BonusPopValue = ph.capture_bonus;
		g_BonusPopTimer = 2.5f;
	}

	if (g_Phase + 1 >= g_Def->phase_count) {
		// ---- 最后一管：大爆炸 ----
		GameExplosion_Create(kEnemyExplosion, g_X - 64.0f, g_Y - 64.0f);
		GameItem_CreateScatter(kItemPowerBig, g_X, g_Y, 2);
		GameItem_CreateScatter(kItemPoint,    g_X, g_Y, 6);
		Score_Add(10000);
		EnterState(kBossExplode);
	} else {
		EnterState(kBossInterlude);
	}
}
```

**米雅**

主人看那个收取判断的**三个条件**喵：

```cpp
if (ph.spell_name && by_damage && !g_PhaseFailed)
//     ↑是符卡      ↑打掉的      ↑没死没Bomb
```

- **`ph.spell_name`**：非符（nullptr）没有收取奖励。收取是符卡专属
- **`by_damage`**：时间耗尽不算收取。**必须真的打掉**
- **`!g_PhaseFailed`**：期间死过或 Bomb 过就作废

**三个条件缺一不可，而且每一个都对应原作的一条规则喵。**

**主人**

`by_damage` 这个参数为什么要从外面传进来？

**米雅**

因为 `FinishPhase` 有**两个调用方**：

```cpp
FinishPhase(false);   // 时间到（在 Boss_Update 里）
FinishPhase(true);    // 血打空（在 Boss_ApplyDamage 里）
```

它们的**收尾工作完全一样**（清屏、掉宝、进入下一阶段），
**只有收取判定不同**。

所以用一个 bool 参数区分，而不是写两个函数喵。

> **判断标准：如果两段代码有 90% 相同、10% 不同 → 合成一个函数 + 参数。**
>
> 如果只有 50% 相同 → 分成两个函数，公共部分再抽一个。

---

### 🐉 妖怪战：残响妖·遗弹

**米雅**

主人，把 `FinishPhase` 里那行 `Danmaku_ClearAll();` **注释掉**试试。

然后打掉第一管血，看看会发生什么喵。

> **✦ 妖怪来袭的预感 ✦**
>
> 上一个乐章结束了。但声音还在。

> **🐉 残响妖·遗弹** 登场
>
> 「你打掉了她的第一管血。恭喜。
>
> 血条空了，符卡名浮现了，新的弹幕开始了。
>
> **但上一个阶段的三百发弹，还在飞。**
>
> 它们不知道阶段已经变了。它们只知道自己有一个角度和一个速度。
>
> 于是玩家面对的，是**两张符卡叠在一起的弹幕**。
>
> 而且这个叠加是**随机的** —— 取决于玩家在什么时刻打掉血条。
>
> 你精心设计的第二张符卡，玩家永远看不到它本来的样子。
>
> 他会死。他会重来。他会再死。
>
> 他会说：『这游戏的第二张符卡好难。』
>
> **而你去测试的时候，用无敌模式慢慢打，反而看不出问题。**
>
> 我还有别的住处哦：
>
> **BOSS 被击破的那一刻**，满屏的弹会怎样？
> **玩家死亡的那一刻**，那些弹会跟着他一起消失吗？
> **关卡切换的那一刻**，上一关的弹会带到下一关吗？
> **暂停的时候**，弹会不会继续飞？
>
> 每一个『状态切换』的边界上，都有我的一份残响。」

**主人**

所以每次状态切换都要清弹。

**米雅**

**基本对，但米雅要说得更准确一点喵。**

**不是「每次都清」，是「每次都要【想一想】该不该清」。**

主人看我们的项目里，弹的处理有三种：

| 时刻 | 处理 | 为什么 |
|------|------|--------|
| 阶段切换 | **清屏** | 让下一张符卡完整呈现 |
| BOSS 击破 | **清屏** | 胜利的仪式感 |
| 玩家死亡 | **清屏** | 防死亡螺旋（第 4 章） |
| 放 Bomb | **每帧清** | Bomb 的效果 |
| 对话开始 | **不清** | 对话时本来就没弹 |
| 暂停 | **不清，冻结** | 恢复后要接着玩 |

**每一种都是【设计决策】，不是「顺手」。**

> **主人，把它刻在脑子里：**
>
> **状态切换时，要清点【所有还活着的东西】。**
>
> 弹、敌人、道具、特效、音效、计时器、UI 动画 ——
>
> **问自己：「这个东西跨过这条边界之后，还有意义吗？」**

**克星：在每一个状态转移点，显式处理场上的遗留物。**

米雅的实用建议：**写一个 `ClearBattlefield()` 函数**，
把「清弹 + 清敌 + 清特效」打包，在需要的地方调用它。

这样主人就不会「清了弹忘了清敌人」喵。

> **🐉 残响妖·遗弹** 被驱散
>
> 「你清了弹幕。
>
> 但是 ——
>
> 那些**已经掉在地上的道具**呢？关卡切换时它们会怎样？
>
> 那个**正在播放的爆炸动画**呢？
>
> 玩家**按住的 Z 键**呢？（那位抢帧妖是我兄弟）
>
> 第 11 章你要做三关切换了。
> 第 13 章你要做真正的暂停了。
>
> **每一次切换，都是我的机会。**」

**米雅的收尾**

> **教训：看到「两个阶段的东西混在一起 / 上一次的残留跑到这一次来了」，**
> **第一个查【状态转移时有没有清场】。**
>
> 而且这类 bug 有个特征：**它只在特定时机出现**，所以很难复现喵。

---

### 5.7 Update：八状态的主循环

```cpp
void Boss_Update(float dt)
{
	if (g_State == kBossIdle || g_State == kBossDone) return;
	g_Timer += dt;
	if (g_BonusPopTimer > 0.0f) g_BonusPopTimer -= dt;

	switch (g_State) {

	case kBossEnter:
		// 指数缓动入场：先快后慢，1.8 秒后视为就位
		g_X += (g_TargetX - g_X) * kEnterEase * dt;
		g_Y += (g_TargetY - g_Y) * kEnterEase * dt;
		if (g_Timer >= 1.8f) {                   // 【用时间判断，不用距离】
			if (g_Def->pre_talk) {
				Dialogue_Start(g_Def->pre_talk);
				GamePlayer_SetFireEnabled(false);
				EnterState(kBossPreTalk);
			} else {
				StartPhase(0);
				EnterState(kBossFight);
			}
		}
		break;

	case kBossPreTalk:
		if (!Dialogue_IsActive()) {              // 对话自己会结束，我们等它
			GamePlayer_SetFireEnabled(true);
			StartPhase(0);
			EnterState(kBossFight);
		}
		break;

	case kBossFight:
	{                                            // 【大括号】：这个 case 里有变量声明
		g_PhaseTime += dt;
		UpdateWander(dt);

		// ★本阶段的弹幕函数：BOSS 的灵魂在这一行注入
		g_Def->phases[g_Phase].pattern(g_X, g_Y, g_PhaseTime, dt);

		if (g_PhaseTime >= g_Def->phases[g_Phase].time_limit) {
			FinishPhase(false);    // 时间切符：没收取奖励
		}
		break;
	}

	case kBossInterlude:
		// 幕间 0.9 秒：飘回中央，符卡宣言的留白
		g_X += (PLAYFIELD_CENTER_X - g_X) * kMoveEase * dt;
		g_Y += (kHomeY - g_Y) * kMoveEase * dt;
		if (g_Timer >= 0.9f) {
			StartPhase(g_Phase + 1);
			EnterState(kBossFight);
		}
		break;

	case kBossExplode:
		// 击破演出 1.2 秒：连环小爆炸
		if (fmodf(g_Timer, 0.25f) < dt) {        // 每 0.25 秒放一个（fmod 又立功）
			GameExplosion_Create(kEnemyExplosion,
				g_X - 64.0f + static_cast<float>(std::rand() % 160 - 80),  // 随机偏移
				g_Y - 64.0f + static_cast<float>(std::rand() % 160 - 80));
		}
		if (g_Timer >= 1.2f) {
			if (g_Def->post_talk) {
				Dialogue_Start(g_Def->post_talk);
				GamePlayer_SetFireEnabled(false);
				EnterState(kBossPostTalk);
			} else {
				EnterState(kBossDone);
			}
		}
		break;

	case kBossPostTalk:
		if (!Dialogue_IsActive()) {
			GamePlayer_SetFireEnabled(true);
			EnterState(kBossDone);
		}
		break;

	default: break;
	}
}
```

**米雅**

三个细节喵。

**一，`case kBossFight:` 后面为什么有大括号 `{ }`？**

因为这个 case 里如果要**声明变量**，C++ 要求有自己的作用域。

不加大括号的话，编译器会报
`初始化 "xxx" 的操作由 "case" 标签跳过`。

**规矩：case 里有变量声明就加大括号，没有就不用。**
（米雅的习惯是**统一都加**，省得想。）

**二，`if (fmodf(g_Timer, 0.25f) < dt)` 这个判断。**

**人话：每 0.25 秒触发一次。**

用 `< dt` 而不是 `< 0.01f`，是因为 **dt 就是一帧的长度** ——
这保证了**每个周期恰好有一帧**满足条件。

如果写 `< 0.01f`，在 144Hz（dt=0.0069）下会有**两帧**满足，放两个爆炸；
在 30Hz（dt=0.033）下可能**一帧都不满足**，一个都不放。

> **这又是「定帧妖」的一个变种喵。**
> 用 dt 当阈值，是这类「每隔 X 秒一次」写法的标准做法。
>
> （更严谨的还是用 `BossFireEvery` 那种累加器。这里图省事。）

**三，`kBossPreTalk` 和 `kBossPostTalk` 几乎一样。**

主人可能想合并它们。**米雅不建议喵。**

因为它们**结束后去的地方不同**（一个去战斗，一个去完结），
而且以后可能会有细微差别（比如战后对话时背景要变色）。

**两段相似但语义不同的代码，保持分开更好。**

> **DRY 原则（Don't Repeat Yourself）是有边界的：**
> **重复的【代码】可以合并，重复的【巧合】不该合并喵。**

### 5.8 Draw：血条与 UI

```cpp
void Boss_Draw()
{
	if (g_State == kBossIdle || g_State == kBossDone) return;

	// ---- 机体（击破演出中闪烁淡出）----
	if (g_State != kBossExplode || fmodf(g_Timer, 0.1f) < 0.05f) {
		const float s = g_Def->size;
		Sprite_Draw(g_TexId, g_X - s * 0.5f, g_Y - s * 0.5f, s, s);
	}

	// ---- 战斗 UI：血条/名字/符卡名/剩余时间 ----
	if (g_State == kBossFight) {
		const BossPhase& ph = g_Def->phases[g_Phase];

		// 血条：弹幕区顶部通栏。底槽深红，上面按血量比例盖亮红
		const float barX = PLAYFIELD_LEFT + 12.0f;
		const float barW = PLAYFIELD_WIDTH - 24.0f;
		const float barY = PLAYFIELD_TOP + 10.0f;
		const float ratio = static_cast<float>(g_Hp) / ph.hp;   // ⚠️ ph.hp 是 0 会怎样？

		Sprite_Draw(g_TexWhite, barX, barY, barW, 8.0f,
			XMFLOAT4{ 0.35f, 0.05f, 0.05f, 0.85f });            // 底槽（永远整条）
		Sprite_Draw(g_TexWhite, barX, barY, barW * ratio, 8.0f, // ★宽度 = 比例
			XMFLOAT4{ 1.0f, 0.25f, 0.30f, 0.95f });             // 亮红（会缩短）

		// 剩余阶段数：血条左下的小星星（原作同款提示）
		const int remain = g_Def->phase_count - g_Phase - 1;
		for (int i = 0; i < remain; ++i) {
			Sprite_Draw(g_TexWhite, barX + i * 20.0f, barY + 14.0f, 12.0f, 12.0f,
				XMFLOAT4{ 0.5f, 0.9f, 1.0f, 0.9f });
		}

		// BOSS 名（左上）与符卡名（右上，金色）
		Font_Draw(g_Def->name, barX, barY + 32.0f, 24.0f,
			XMFLOAT4{ 1.0f, 1.0f, 1.0f, 0.9f });
		if (ph.spell_name) {
			const float w = Font_MeasureWidth(ph.spell_name, 28.0f);
			Font_Draw(ph.spell_name, PLAYFIELD_RIGHT - 12.0f - w, barY + 32.0f, 28.0f,
				//                    ↑右对齐：右边界 - 边距 - 文字宽
				XMFLOAT4{ 1.0f, 0.85f, 0.3f, 0.95f });
		}

		// 剩余秒数（右上角大数字，最后 10 秒变红 —— 原作的心跳加速器）
		const int remainSec = static_cast<int>(ph.time_limit - g_PhaseTime) + 1;
		const XMFLOAT4 timeColor = remainSec <= 10
			? XMFLOAT4{ 1.0f, 0.3f, 0.3f, 1.0f }
			: XMFLOAT4{ 1.0f, 1.0f, 1.0f, 0.9f };
		Font_DrawNumber(remainSec, 2, PLAYFIELD_RIGHT - 70.0f, barY + 66.0f, 34.0f, timeColor);
	}

	// ---- 符卡收取飘字 ----
	if (g_BonusPopTimer > 0.0f) {
		const float a = g_BonusPopTimer > 2.0f ? 1.0f : g_BonusPopTimer / 2.0f;
		//              ↑前 0.5 秒全亮，之后 2 秒线性淡出
		Font_Draw(L"スペル取得！", PLAYFIELD_CENTER_X - 90.0f, PLAYFIELD_TOP + 120.0f, 36.0f,
			XMFLOAT4{ 1.0f, 0.9f, 0.3f, a });
		Font_DrawNumber(g_BonusPopValue, 1,
			PLAYFIELD_CENTER_X - 60.0f, PLAYFIELD_TOP + 160.0f, 30.0f,
			XMFLOAT4{ 1.0f, 1.0f, 1.0f, a });
	}
}

CollisionCircle Boss_GetCollision()
{
	if (!Boss_InBattle()) return { 0.0f, 0.0f, 0.0f };   // 不在战斗 = 半径 0 = 撞不到
	return { g_X, g_Y, g_Def->size * kBodyRadiusRatio };
}

void Boss_ApplyDamage(int damage)
{
	if (!Boss_InBattle()) return;
	g_Hp -= damage;
	if (g_Hp <= 0) {
		g_Hp = 0;              // 【钳到 0】不然血条比例会是负数
		FinishPhase(true);
	}
}
```

**米雅**

主人注意那行 `const float ratio = (float)g_Hp / ph.hp;` 旁边米雅写的警告喵。

**如果哪天主人在表里写了一个 `hp = 0` 的阶段** ——

`除以 0` → NaN → `barW * NaN` = NaN → **血条画不出来**（或者画出一个巨大的怪东西）。

**零距妖·南的地盘。**

主人可以加一行防御：

```cpp
const float ratio = ph.hp > 0 ? (float)g_Hp / ph.hp : 0.0f;
```

**血条这个「两层矩形」的画法请主人记住喵**，它是所有进度条的标准做法：

```
① 先画【完整长度】的暗色底槽    ████████████████
② 再画【比例长度】的亮色前景    ██████████
                                 ↑ 一眼就能看出"还剩多少"
```

**只画前景不画底槽的话**，玩家不知道「满血是多长」——
血条只剩一小截时，看起来像 UI 出错了。

**为什么符卡名要右对齐？**

```cpp
Font_MeasureWidth(ph.spell_name, 28.0f);   // 先量宽度
PLAYFIELD_RIGHT - 12.0f - w                // 右边界 - 边距 - 宽度 = 起始 x
```

因为符卡名**长度不一**。

「夜符「星屑のロンド」」和「散符「満天の星の葬列」」宽度不同 ——
左对齐的话，切换符卡时文字右端会**跳动**。

**右对齐让它们的右端对齐，视觉上稳定喵。**

（这就是 `Font_MeasureWidth` 存在的理由。第 8 章米雅埋的管道，这里用上了。）

**「最后 10 秒变红」这个细节：**

**主人**

这个有必要吗？倒计时本来就在那儿。

**米雅**

**非常有必要喵。**

玩家在打符卡的时候，眼睛**盯着弹幕**，根本没空看右上角的数字。

变红是一个**周边视觉**（peripheral vision）能捕捉到的信号 ——
玩家不用移开视线，也能感觉到「快结束了」。

> **UI 设计原则：**
> **玩家在紧张时读不了文字，只能读【颜色】和【运动】。**
>
> 所以血量低要变红闪烁，冷却好了要发光，重要提示要跳动 ——
> **不是为了好看，是为了在玩家没空看的时候还能传达信息喵。**

---

## 6. 动手：给第一关写一位 BOSS

**米雅**

主人，这一节是**创作**，不是编程喵。

米雅给一个模板，但强烈建议主人**自己改数值、自己起名字**。

### 6.1 先声明节拍器

在 `game.cpp` 里：

```cpp
#include "boss.h"
extern bool BossFireEvery(int slot, float interval, float dt); // boss.cpp 提供的节拍器
```

**`extern` 是什么？**

**人话：「这个函数在别的 .cpp 里定义，编译器你先信我，链接器会找到它。」**

（更干净的做法是把它声明在 `boss.h` 里。米雅这里用 `extern` 是想让主人
看到「跨文件用函数」的另一种写法喵。主人喜欢的话可以挪进头文件。）

### 6.2 三张符卡

```cpp
static constexpr float kBPi = 3.14159265f;

// ---- 非符 1：自机狙 5-way 齐射 + 慢速弹环，教学难度 ----
static void Stage1BossNonspell1(float x, float y, float t, float dt)
{
	if (BossFireEvery(0, 0.9f, dt)) {                 // 第 0 路：每 0.9 秒
		Danmaku_FireNWay(kBulletSmall, { 1.0f, 0.4f, 0.4f, 1.0f },
			x, y, Danmaku_AngleToPlayer(x, y),        // 瞄准自机
			10.0f * kBPi / 180.0f, 5, 320.0f);        // 间隔 10°，5 发，320px/s
	}
	if (BossFireEvery(1, 2.2f, dt)) {                 // 第 1 路：每 2.2 秒
		Danmaku_FireRing(kBulletMid, { 0.4f, 0.7f, 1.0f, 1.0f },
			x, y, t, 22, 170.0f);                     // 起始角 = t（慢慢转），22 发慢速环
	}
}

// ---- 符卡 1「夜符：星屑のロンド」：双向螺旋 + 定期自机狙提醒你别站桩 ----
static void Stage1BossSpell1(float x, float y, float t, float dt)
{
	if (BossFireEvery(0, 0.05f, dt)) {                // 高频：每秒 20 次
		// 顺时针旋臂
		Danmaku_FireRing(kBulletSmall, { 0.9f, 0.5f, 1.0f, 1.0f },
			x, y, t * 2.4f, 3, 240.0f, 0.0f, 0.25f);
		//         ↑起始角正向转   ↑3发  ↑速度  ↑accel=0  ↑turn=+0.25（弹自己也拐弯）

		// 逆时针旋臂（起始角和 turn 都取负）：两股弹流交织成网
		Danmaku_FireRing(kBulletSmall, { 0.5f, 0.9f, 1.0f, 1.0f },
			x, y, -t * 2.4f, 3, 240.0f, 0.0f, -0.25f);
	}
	if (BossFireEvery(1, 1.6f, dt)) {
		Danmaku_Fire(kBulletLarge, { 1.0f, 0.3f, 0.3f, 1.0f },   // 红色大玉
			x, y, Danmaku_AngleToPlayer(x, y), 300.0f);
	}
}

// ---- 符卡 2「散符：満天の星の葬列」：减速开花弹 —— 飞出去减到停，再倒着回来 ----
static void Stage1BossSpell2(float x, float y, float t, float dt)
{
	if (BossFireEvery(0, 0.8f, dt)) {
		// ★accel 为负：飞行中减速；减到负值后【反向】→ "盛开又坠落"
		Danmaku_FireRing(kBulletMid, { 1.0f, 0.8f, 0.3f, 1.0f },
			x, y, t * 1.7f, 26, 380.0f, -180.0f, 0.0f);
		//                       ↑初速快  ↑每秒减 180 → 2.1 秒后停住，之后倒飞
	}
	if (BossFireEvery(1, 0.5f, dt)) {
		Danmaku_FireNWay(kBulletSmall, { 1.0f, 0.4f, 0.4f, 1.0f },
			x, y, Danmaku_AngleToPlayer(x, y), 24.0f * kBPi / 180.0f, 2, 340.0f);
		// ★2-way：正中间【没有】弹，逼你贴着弹缝走位（第 3 章说的偶数 way 的恶意）
	}
}
```

### 6.3 三张符卡的设计意图

**米雅**

主人，请对照着看这张表 —— **这才是本节的重点喵。**

| 阶段 | 主武器 | 副武器 | 考验什么 | 第 3 章的哪个原子 |
|------|--------|--------|---------|-----------------|
| 非符 1 | 5-way 自机狙 | 慢速弹环 | **基础反应** | N-Way + Ring |
| 符卡 1 | 双向螺旋网 | 大玉自机狙 | **在网中找缝** | Ring × 2 + turn |
| 符卡 2 | 减速开花弹 | 2-way 自机狙 | **预判 + 二次躲避** | Ring + 负 accel |

**注意难度是怎么递增的喵：**

- **非符 1**：弹少、速度慢、间隔长。**玩家在学习这位 BOSS 的节奏**
- **符卡 1**：弹变密了，但**有清晰的规律**（两股旋臂）。玩家要「读懂图案」
- **符卡 2**：弹会**变向** —— 玩家躲开了第一次，还要躲第二次

**每一张都比上一张多要求一样东西，而不是「全面变难」。**

**主人**

符卡 2 的减速弹听起来很有意思。

**米雅**

那是米雅最喜欢的一个设计喵。主人算一下它的轨迹：

初速 380，accel = -180（每秒减 180）：

| 时刻 | 速度 | 在干什么 |
|------|------|---------|
| 0.0s | +380 | 快速向外飞 |
| 1.0s | +200 | 慢下来了 |
| **2.1s** | **0** | **停住！**（最远点） |
| 3.0s | -162 | **倒着飞回来** |
| 4.0s | -342 | 加速冲回 BOSS 那边 |

**视觉效果：一朵花盛开，停顿，然后所有花瓣坠落回中心。**

而玩家的体验是：

> 躲开了扩散的弹 → 站在「安全区」 → 松了口气 →
> **弹全部掉头回来了。**

**这就是第 3 章米雅说的「回归弹」喵。**

而实现它，只需要 `accel` 填一个负数。**一个数。**

> **主人，把它刻在脑子里：**
>
> **好的抽象会免费送你没设计过的功能。**
>
> 米雅设计 `accel` 的时候想的是「加速弹」，
> 「盛开又坠落」是这个设计**自己长出来的**。

### 6.4 阶段表和对话

```cpp
// ---- 阶段表 ----
static const BossPhase kStage1BossPhases[]{
	{ nullptr,                 2200, 30.0f,      0, Stage1BossNonspell1 },
	{ L"夜符「星屑のロンド」",   2800, 45.0f, 100000, Stage1BossSpell1    },
	{ L"散符「満天の星の葬列」", 3200, 50.0f, 150000, Stage1BossSpell2    },
};

// ---- 战前/战后对话（复用第 8 章的立绘差分表 kReimuFiles）----
static const wchar_t* kBoss1Files[]{
	L"Assets/Images/Boss1Normal.png",   // 占位：先复制 Enemy.png 改名
	L"Assets/Images/Boss1Angry.png",
};

static const DialogueLine kStage1PreTalk[]{
	{ kSideRight, 0, L"???",      L"あら、紅白の巫女。そんなに急いでどこへ？" },
	{ kSideLeft,  1, L"博麗霊夢", L"あんたが騒ぎの元ね。名前を言いなさい。" },
	{ kSideRight, 1, L"夜雀",     L"失礼ね〜。なら聞かせてあげる、夜雀の歌を！" },
};

static const DialogueLine kStage1PostTalk[]{
	{ kSideRight, 1, L"夜雀",     L"うぅ……歌が途切れちゃった……" },
	{ kSideLeft,  0, L"博麗霊夢", L"次。異変の元はまだ先にいるわ。" },
};

static const DialogueScript kStage1PreScript{
	kReimuFiles, 2, kBoss1Files, 2, kStage1PreTalk, 3,
};
static const DialogueScript kStage1PostScript{
	kReimuFiles, 2, kBoss1Files, 2, kStage1PostTalk, 2,
};

static const BossDef kStage1Boss{
	L"夜雀", L"Assets/Images/Boss1.png", 128.0f,
	kStage1BossPhases, 3,
	&kStage1PreScript, &kStage1PostScript,
};
```

**米雅**

主人注意第一句对话的名字是 **`L"???"`** 喵。

**这是一个很小但很讲究的细节。**

第一句她还没报名字，所以名牌显示「???」。

第三句她自称「夜雀」，名牌才变成真名。

**玩家会下意识地注意到这个变化。** 那是一个微小的「啊，她叫这个」的瞬间。

> **好的演出是由一堆没人会明确注意到的细节堆出来的喵。**

**关于血量数值：**

2200 / 2800 / 3200。

主人打完第 7 章应该有感觉了：满火力集中射击约 **800 伤害/秒**。

所以理论上每管 3~4 秒。**但实际上玩家要躲弹，实际输出大概只有一半。**

**预期：每管 6~8 秒，全场 20~25 秒。**

**主人自己玩一遍，觉得太短就往上加喵。**

（`Assets/Images/` 下放 `Boss1.png`、`Boss1Normal.png`、`Boss1Angry.png`，
没图先复制 `Enemy.png` 改名占位。）

---

## 7. 动手：关卡流程状态机（game.cpp）

### (1) 加流程阶段变量

在 `g_AccumulatedTime` 旁：

```cpp
// 关卡流程：开场对话 → 道中 → BOSS → 过关
enum GamePhase { kPhaseOpening, kPhaseRoad, kPhaseBoss, kPhaseClear };
static GamePhase g_GamePhase{ kPhaseOpening };
static float g_ClearTimer{ 0.0f };
```

`Game_Initialize` 里重置：

```cpp
	g_GamePhase = kPhaseOpening;
	g_ClearTimer = 0.0f;
```

**米雅**

主人数一数，我们现在有**几个**状态机了喵：

1. `Scene`（kTitle / kGame / kPause）—— 第 0 章就有的
2. `GamePhase`（开场 / 道中 / BOSS / 过关）—— 本章新加
3. `PlayerState`（活着 / 死亡 / 复活）—— 第 4 章
4. `BossState`（八个）—— 本章
5. `TalkState`（对话四态）—— 第 8 章

**五层嵌套的状态机，而且它们互相协作。**

**主人**

……这不会乱吗？

**米雅**

**不会，因为它们的【层级是清晰的】喵。**

```
Scene（我在哪个画面）
 └─ GamePhase（这一关进行到哪了）
     ├─ BossState（BOSS 战内部的进度）
     │   └─ TalkState（对话的进度）
     └─ PlayerState（自机的生死）
```

**每一层只关心自己那一层的事，通过简单的接口和上下层沟通。**

比如 `GamePhase` 不需要知道 BOSS 内部有八个状态，
它只问一句 `Boss_IsFinished()`。

> **主人，把它刻在脑子里：**
>
> **复杂系统不是靠一个大状态机管住的，是靠【很多小状态机分层协作】。**
>
> 每个状态机只有 3~8 个状态，只管一件事，
> 对外只暴露几个 bool 查询函数。
>
> **这是本教程最重要的架构经验喵。**

### (2) `Game_Update` 的流程段重构

```cpp
	// ---- 永远在跑的层 ----
	GamePlayer_Update(delta_time);
	GamePlayerBullet_Update(delta_time);
	GameExplosion_Update(delta_time);
	GameItem_Update(delta_time);
	Background_Update(delta_time);
	Danmaku_Update(delta_time);              // ★敌弹现在永远在跑（对话时也让残弹飞完）
	if (Dialogue_IsActive()) Dialogue_Update(delta_time);

	// ---- 流程状态机 ----
	switch (g_GamePhase) {

	case kPhaseOpening:
		if (!Dialogue_IsActive()) {
			GamePlayer_SetFireEnabled(true);
			g_GamePhase = kPhaseRoad;
		}
		break;

	case kPhaseRoad:
		Stage_Update(delta_time);
		GameEnemy_Update(delta_time);
		// 道中放完【且】清场干净 → BOSS 登场
		if (Stage_AllSpawned() && GameEnemy_ActiveCount() == 0) {
			Boss_Start(&kStage1Boss);
			g_GamePhase = kPhaseBoss;
		}
		break;

	case kPhaseBoss:
		Boss_Update(delta_time);
		if (Boss_IsFinished()) {
			Boss_ForceEnd();
			g_GamePhase = kPhaseClear;
			g_ClearTimer = 0.0f;
		}
		break;

	case kPhaseClear:
		g_ClearTimer += delta_time;
		// 第 11 章这里会切去结算画面；现在停留 3 秒回标题
		if (g_ClearTimer >= 3.0f) {
			Scene_SetNextScene(kTitle);
		}
		break;
	}

	// ---- 碰撞层（对话或非战斗期自动没对象可撞，无需 special case）----
	CheckPlayerBulletEnemyCollision();
	CheckPlayerHitByDanmaku();
	CheckPlayerEnemyBodyCollision();
	CheckPlayerBulletBossCollision();   // ★新增
	CheckPlayerBossBodyCollision();     // ★新增

	// Bomb 清场（原有段落保留，加一行通知 BOSS）
	if (GamePlayer_IsBombing()) {
		Danmaku_ClearAll();
		Boss_NotifyPlayerFail();        // ★放 Bomb = 收取泡汤
		for (int e = GameEnemy_ActiveCount() - 1; e >= 0; --e) {
			GameEnemy_CollideOverlap(e);
		}
	}
	if (GamePlayer_IsGameOver()) {
		Scene_SetNextScene(kTitle);
	}
```

**米雅**

主人注意那句注释：**「对话或非战斗期自动没对象可撞，无需 special case」**。

**这是本章一个很舒服的设计成果喵。**

第 8 章我们用 `if (Dialogue_IsActive()) { ... } else { ...碰撞... }` 来分流。

现在**碰撞层全部无条件执行**，因为：

- 对话时敌人数是 0 → 循环不执行
- 对话时敌弹数是 0（清过了）→ 循环不执行
- 非战斗时 `Boss_GetCollision()` 返回半径 0 → 撞不到

**每个模块自己保证了「不该发生的事不会发生」，
所以上层不需要写一堆 if。**

> **主人，把它刻在脑子里：**
>
> **好的模块化，会让上层代码【越写越短】。**
>
> 如果主人发现上层的 if 越来越多，那说明**下层封装得不够好**喵。

### (3) 两个新碰撞函数

```cpp
//-----------------------------------------------------------------------------
// 自机弹 × BOSS
//-----------------------------------------------------------------------------
static void CheckPlayerBulletBossCollision()
{
	if (!Boss_InBattle()) return;                        // 性能预检查
	const CollisionCircle bossCircle = Boss_GetCollision();  // 循环外算一次

	for (int b = GamePlayerBullet_ActiveCount() - 1; b >= 0; --b) {   // 倒序
		if (Collision_isOverlap(GamePlayerBullet_GetCollision(b), bossCircle)) {
			Boss_ApplyDamage(GamePlayerBullet_GetDamage(b));
			GamePlayerBullet_Overlap(b);                 // 子弹消失
		}
	}
}

//-----------------------------------------------------------------------------
// 自机判定点 × BOSS 机体
//-----------------------------------------------------------------------------
static void CheckPlayerBossBodyCollision()
{
	if (!Boss_InBattle()) return;
	if (!GamePlayer_IsAlive() || GamePlayer_IsInvincible()) return;
	if (Collision_isOverlap(GamePlayer_GetHitbox(), Boss_GetCollision())) {
		GamePlayer_Kill();
		Boss_NotifyPlayerFail();
	}
}
```

**米雅**

主人注意 `const CollisionCircle bossCircle = Boss_GetCollision();` 在**循环外面**喵。

BOSS 只有一个，它的碰撞圆在这一帧里不会变。

放在循环里的话，256 发子弹就要调用 256 次 —— **浪费。**

> **第 2 章那条规矩的又一次应用：能在循环外算的，绝不放进循环。**

**⚠️ 关于「撞 BOSS 会死」这件事，米雅要更正一下自己第 4 章说的话。**

第 4 章米雅说：

> 「**杂鱼撞死，BOSS 撞不死喵。**」

**但这段代码里 BOSS 是会撞死的。**

**主人**

……你自己打自己脸？

**米雅**

米雅承认这里不一致喵，而且米雅要说清楚为什么。

**原作的规则更细致：** BOSS 的机体**通常**没有杀伤判定，
但 BOSS 附近有一个「贴脸警告区」，而且有些 BOSS 有护身弹。

我们这里简化成「有判定」，是因为：

- 不然玩家可以**贴脸站着**打 BOSS（复习第 4 章：贴脸 = 无敌 + 高 DPS）
- 我们的 BOSS 会游走，所以「被 BOSS 压死」的情况**很少发生**
- 判定半径只有 44.8，比贴图小 30%

**主人如果觉得这样太严苛，可以：**

```cpp
// 方案：撞 BOSS 不死，但把自机推开
// 或者：只在 BOSS 静止时不判定，游走时判定
```

> **主人，米雅想借这个机会说一句喵：**
>
> **教程里的每一个设计决策，都是可以质疑的。**
>
> 米雅给的是「一个能跑通、有理由的版本」，不是「唯一正确答案」。
>
> **主人觉得不对劲的地方，就去改它。** 那才是主人的游戏。

### (4) 玩家死亡通知 BOSS

`CheckPlayerHitByDanmaku` 命中分支里，`GamePlayer_Kill();` 后面加：

```cpp
			Boss_NotifyPlayerFail();
```

`CheckPlayerEnemyBodyCollision` 同样。

**⚠️ 这里有一个「容易漏一处」的风险喵。**

死亡有**四个入口**：敌弹、敌人机体、BOSS 机体、（将来的）BOSS 激光。

**漏掉任何一个，收取判定就会误判**（玩家死了但还是给了收取奖励）。

> **米雅的建议：把通知放进 `GamePlayer_Kill()` 里面。**
>
> ```cpp
> void GamePlayer_Kill() {
>     ...
>     Boss_NotifyPlayerFail();     // ← 死亡的唯一出口，不可能漏
> }
> ```
>
> **这就是「防御性接口」的又一次应用**（第 4 章讲过）。
>
> 代价是 `player.cpp` 要 include `boss.h`，多一层依赖。
>
> 主人自己权衡喵 —— **两种做法米雅都见过，各有各的道理。**

### (5) `Game_Draw` 加 BOSS 层

```cpp
	GameItem_Draw();
	GameEnemy_Draw();
	Boss_Draw();               // ★BOSS（含血条/符卡名 UI）
	GamePlayerBullet_Draw();
	GamePlayer_Draw();
	Danmaku_Draw();
	GameExplosion_Draw();
	Dialogue_Draw();
	if (g_GamePhase == kPhaseClear) {
		Font_Draw(L"STAGE CLEAR!", PLAYFIELD_CENTER_X - 130.0f, PLAYFIELD_CENTER_Y - 40.0f,
			44.0f, DirectX::XMFLOAT4{ 1.0f, 0.9f, 0.4f, 1.0f });
	}
	// ---- 画框 ----
```

（include 区确认有 `#include "font.h"`。）

### (6) `Game_Finalize` 加

```cpp
	Boss_ForceEnd();
```

---

## 概念小抄

| 词 | 人话 |
|----|------|
| 指数缓动 (ease-out) | `x += (target-x)*k*dt`，先快后慢，永远优雅 |
| 渐近 | 无限接近但永不到达 → 用**时间**判断结束，不用距离 |
| 函数指针 | 把「一个函数的地址」当数据存 |
| `typedef void (*F)(...)` | 声明函数指针类型（C++11 可写成 `using F = void(*)(...)`) |
| 节拍器 | 累加器 + 减去周期，管理多路独立射速 |
| `-= interval` vs `= 0` | 前者误差不累积，后者会越来越慢 |
| 符卡 | 有名字、有时限的必杀技，东方独有 |
| 收取 (Capture) | 不死不 Bomb 打掉符卡 = 大量奖励 |
| 时间切符 | 时限耗尽也算过，但没有收取奖励 —— 防卡关 |
| 幕间 | 状态之间的留白，给玩家反应时间 |
| 分层状态机 | 每层只管一件事，通过 bool 查询协作 |
| 进度条两层画法 | 暗色底槽（全长）+ 亮色前景（按比例） |
| `extern` | 「这个符号在别的 .cpp 里，链接时会找到」 |

---

## 本章检查点

- [ ] 道中打完清场后，BOSS 从上方**减速**滑入正中（不是匀速木头式移动）
- [ ] 双立绘战前对话：右边妖怪、左边灵梦，说话方亮、听话方暗
- [ ] 第一句名牌是「???」，第三句变成「夜雀」
- [ ] 开打：顶部血条、左上 BOSS 名、蓝色小星 = 剩余阶段数
- [ ] BOSS 每 2~3 秒换个位置游走，弹幕跟着位置走
- [ ] 非符打掉 → **清屏**掉宝 → 符卡名**金字**浮现在右上 → 弹幕换成双螺旋
- [ ] 右上倒计时最后 10 秒**变红**；站着挂机等时间耗尽也会切阶段（但没有收取奖励）
- [ ] 无伤无 Bomb 打掉符卡 → **「スペル取得！」**（符卡收取）+ 分数飘字；死过一次再打掉 → 没有
- [ ] 第二张符卡的开花弹会**减速悬停再倒飞回来**
- [ ] 全部打完：连环爆炸 → 战后对话 → **STAGE CLEAR** → 回标题
- [ ] 阶段切换时**上一阶段的弹全部消失**（残响妖已被击败）
- [ ] 说得出「为什么缓动要用时间判断结束而不是距离」
- [ ] 说得出「为什么节拍器要 `-= interval` 而不是 `= 0`」
- [ ] 说得出「符卡收取的三个条件分别是什么」

---

## 踩坑预报（小妖怪们）

| 症状 | 真身 | 解法 |
|------|------|------|
| BOSS 入场后卡住不进对话 | 状态推进写在了别的 case 里 | 检查 switch 有没有漏 `break` 或抄串分支 |
| BOSS 永远飞不到位置 | 用「距离 < 阈值」当结束条件 | 改用 `g_Timer >= 1.8f` |
| 符卡弹幕一帧爆几百发 | `Danmaku_Fire` 裸调用 | **必须**包在 `BossFireEvery` 里 |
| 弹幕节奏越来越慢 | 节拍器用了 `= 0` | 改成 `-= interval` |
| 血条打不动 | 碰撞函数没加进 `Game_Update` | 检查两个 Check 函数 |
| 对话期间打不了 BOSS | `Boss_InBattle()` 只在 kBossFight 为真 | **这是特性不是 bug** |
| 两个新 Check 函数报「未定义」 | C++ 要求先声明后使用 | 定义放在 `Game_Update` 之前，或顶部加前置声明 |
| 收取判定永远失败 | 某个死亡入口漏了通知 | 把 `NotifyPlayerFail` 放进 `GamePlayer_Kill()` |
| 收取判定永远成功 | 忘了在 Bomb 时通知 | Bomb 清场那段加一行 |
| 两张符卡的弹混在一起 | `FinishPhase` 里没清屏 | 补 `Danmaku_ClearAll()`（残响妖） |
| 血条画成一个巨大的怪东西 | `ph.hp = 0` 导致除零 NaN | 加 `ph.hp > 0 ?` 防御 |
| 切阶段后弹幕节奏不对 | 忘了 `ResetFireTimers()` | `StartPhase` 里已经有，检查有没有抄漏 |
| 符卡名切换时左右跳动 | 用了左对齐 | 用 `Font_MeasureWidth` 右对齐 |
| `BossFireEvery(4, ...)` 直接崩 | slot 越界 | 加范围检查（爆池妖） |

---

## 📝 本章记的账

| 现象 | 原因 | 什么时候还 |
|------|------|-----------|
| 只有一位 BOSS，写死在 `game.cpp` | 只有第 1 关 | 第 11 章做成关卡数据的一部分 |
| BOSS 只会游走，没有特殊移动演出 | 优先做骨架 | 主人可以给 `BossPhase` 加一个 move 函数指针 |
| `Shot_02` 里的箭形弹还没启用 | 定向子图需要按 `b.angle` 旋转 | 第 13 章扩展旋转绘制 |
| 符卡宣言没有「卡片飞入」的动画 | 只有文字浮现 | 第 10 章演出打磨 |
| 击破没有「屏幕震动」 | 缺打击感 | 第 10 章 |
| 击破没有音效 | 音频还没做 | 第 12 章 |
| 撞 BOSS 会死（和第 4 章的说法不一致） | 简化实现，防贴脸 | 主人自行权衡 |

---

## 下一章

**米雅**

主人。

**主人**

嗯？

**米雅**

主人现在**打完了一整关**喵。

开场对话 → 道中七波 → BOSS 入场 → 战前对话 →
非符 → 符卡 → 符卡 → 击破 → 战后对话 → STAGE CLEAR。

**这已经是一个完整的东方关卡了。**

**主人**

……确实。

**米雅**

但是主人有没有注意到 —— **屏幕右边那一千像素，还是空的。**

主人的分数在涨，但看不到。
主人的残机在掉，但看不到。
主人的火力在变，但只能靠弹幕宽度猜。

**主人玩的是一个没有仪表盘的游戏喵。**

下一章我们把右边那块地填满，再加上东方最爽的那个东西 ——

**Graze。擦弹。**

主人会明白，为什么高手都要贴着弹飞。

→ [第 10 章 仪表盘与演出](10-HUD与演出.md)
