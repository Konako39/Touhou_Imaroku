# 第 4 章 生死与 Bomb —— 被弹、残机与最后的手段

> 「东方玩家的一生：被弹的 0.1 秒前，总觉得自己能躲开喵。」

---

**米雅**

主人，上一章结束时主人被弹了会怎样？

**主人**

清屏。然后……就没了。什么都没发生。

**米雅**

对喵。主人的自机现在是**不死之身**，而且**毫无反应**。

这不是「难度低」的问题 —— 这是**游戏还不知道什么叫「死」**。

**主人**

那就加个残机变量减一，不就完了？

**米雅**

主人，米雅要认真反驳这个想法喵。

**东方的被弹流程是一场精心设计的情绪过山车**，一共六个环节，**每一个都是设计**：

**一，Miss。** 判定点碰弹 → 自机爆炸消失（死亡演出约 0.8 秒）。

**二，决死 Bomb（Deathbomb）。**
被弹后的**极短时间**内（原作约 8 帧 ≈ 0.13 秒）按下 X，
可以**取消死亡**，改为放 Bomb！

**主人**

……被打中之后还能反悔？

**米雅**

这是**东方最著名的怜悯机制**喵，必须还原。

米雅等会儿会专门讲它为什么天才。

**三，扣残机复活。** 残机 -1，掉一截火力，自机从下方重新出现。

**四，无敌时间。** 复活后约 3 秒无敌，机体闪烁提示。

**五，Bomb。** X 键消耗 1 枚，全屏清弹 + 无敌 + 大演出。

**六，Game Over。** 残机耗尽。

**主人**

这么多状态互相衔接，代码会不会很乱？

**米雅**

主人问到本章的核心了喵。

如果用「一堆 bool 旗子」写，会**乱到把主人逼疯**：

```cpp
bool g_IsDying;
bool g_IsRespawning;
bool g_IsInvincible;
bool g_CanDeathbomb;
bool g_IsBombing;
bool g_IsGameOver;
```

六个 bool = **64 种组合**。其中 58 种是**非法状态**（比如「又在死又在复活」）。

主人会花整晚在调「为什么会同时进入两个分支」。

**正确的答案是状态机。**

```
活着 → 濒死(可决死) → 死亡演出 → 无敌复活 → 活着
```

**一个 enum + 一个 timer + 一个 switch。** 就这三样。

上个项目主人做主菜单和背包时用过它，这次我们把它用在生死上喵。

---

## 本章动手地图

| 步骤 | 为了…… | 请您现在做 |
|------|--------|------------|
| A | 外界能查询自机的生死状态 | **改** `Src/Gameplay/player.h`：末尾追加接口 |
| B | 自机有生死状态机、Bomb、残机 | **改** `Src/Gameplay/player.cpp`：加状态机 + 重写 Update/Draw |
| C | 被弹真的会死，撞敌人也会死，Bomb 真的清场 | **改** `Src/Scene/game.cpp` |

> **开工前确认主人现在的状态**（第 3 章检查点）：
> 杂鱼打 3-way 自机狙，中型怪喷旋转弹环，碰弹会清屏。
> 是这样就没问题喵。

**本章做完主人会看到：**
被弹瞬间自机炸出爆焰，短暂空白期后从底部复活、闪烁 3 秒无敌，期间火力掉一级。
按 X 放 Bomb：白光扩散、全屏敌弹蒸发、杂鱼团灭。
**被弹瞬间手速按 X 能决死免命。**
残机用完回标题（第 11 章会换成 Continue 画面）。

---

## 1. 原理：状态机是游戏开发的万能积木

**米雅**

主人，这一节请认真读。**状态机是本教程后面每一章都会用到的东西喵。**

### 1.1 什么是状态机

**人话：状态机 = 「现在处于哪个阶段」+「这个阶段过了多久」+「什么条件下跳去哪」。**

三个要素：

```cpp
enum PlayerState { kStateAlive, kStateDying, kStateRespawn };  // ① 有哪些状态
static PlayerState g_State{ kStateAlive };                     // ② 现在是哪个
static float g_StateTimer{ 0.0f };                             // ③ 这个状态持续多久了
```

然后每帧：

```cpp
g_StateTimer += delta_time;      // 计时
switch (g_State) {               // 分支处理
case kStateA:
    ...做 A 该做的事...
    if (该走了) { g_State = kStateB; g_StateTimer = 0.0f; }   // 切换时【必须】归零计时
    break;
...
}
```

### 1.2 状态机 vs 一堆 bool

**米雅**

主人对比一下就明白为什么状态机好喵。

| | 一堆 bool | 状态机 |
|--|----------|--------|
| 可能的组合 | 2ⁿ 种，大多数非法 | **n 种，全部合法** |
| 「同时是死的和活的」 | ✅ 可能发生 | ❌ **不可能** |
| 加一个新阶段 | 要检查它和所有旧 bool 的关系 | 加一个 enum 值 + 一个 case |
| 调试时想知道现在什么情况 | 看 6 个变量拼图 | **看 1 个变量** |
| 忘了重置某个旗子 | 幽灵 bug | 不存在（切换时统一归零） |

> **主人，把它刻在脑子里：**
>
> **「互斥的阶段」用 enum，不用 bool。**
>
> 只要主人发现自己写了两个「不可能同时为真」的 bool，
> 那就是状态机在敲门喵。

**⚠️ 注意：不是所有 bool 都该并进状态机。**

主人看我们的设计：

| 数据 | 类型 | 为什么 |
|------|------|--------|
| `g_State` | enum | 活着/死亡演出/复活 —— **互斥** |
| `g_InvincibleTimer` | float | 无敌可以**和 Alive 并存**，也可以和 Respawn 并存 |
| `g_BombTimer` | float | Bomb 可以**和任何状态并存** |

**判断标准：能同时发生的，就不该塞进同一个 enum。**

无敌和 Bomb 是**叠加在状态之上的效果**，不是状态本身喵。

而且用 `float timer` 而不是 `bool + 另一个 timer`，
是因为 **timer > 0 本身就是布尔信息**，省一个变量还不会不同步。

> **通用技巧：用「剩余时间」代替「布尔标志 + 计时器」。**
> `if (g_InvincibleTimer > 0.0f)` 一个变量搞定两件事喵。

### 1.3 闪烁 = 时间的周期函数

**米雅**

无敌闪烁**不需要动画系统**，一行就够：

```cpp
if (fmodf(g_InvincibleTimer, 0.15f) < 0.06f) { 这帧不画 }
```

**人话：`fmod` 是「浮点数取余数」。**

`fmodf(t, 0.15f)` 的意思是：t 除以 0.15 之后**剩下多少**。

结果永远在 `[0, 0.15)` 之间，而且随着 t 增长，它会 **0 → 0.15 → 0 → 0.15** 地循环。

**它把一个一直增长的数，变成了一个周期性的锯齿波喵。**

然后 `< 0.06` 就是「一个周期里前 40% 的时间」。

于是：

```
t=0.00 → fmod=0.00 → <0.06 ✅ 不画
t=0.03 → fmod=0.03 → <0.06 ✅ 不画
t=0.08 → fmod=0.08 → ✗    画
t=0.14 → fmod=0.14 → ✗    画
t=0.16 → fmod=0.01 → <0.06 ✅ 不画   ← 新的周期
```

**每 0.15 秒闪一下，其中 0.06 秒是隐形的。**

> **`fmod` 是「周期函数制造器」喵。**
>
> 闪烁、呼吸灯、循环动画、无限滚动背景（第 6 章！）、
> 交替颜色 —— 全都是它。
>
> 主人只要看到「每隔 X 秒重复一次」，就想到 `fmod`。

**主人**

用 `sin` 不也行吗？

**米雅**

行喵，而且各有各的用处：

| | `fmod` | `sin` |
|--|--------|-------|
| 波形 | **锯齿波**（突变） | **正弦波**（平滑） |
| 适合 | 闪烁、切帧、离散跳变 | 呼吸、摇摆、渐变 |
| 开销 | 一次除法 | 超越函数，贵一点 |

闪烁要的是**突然消失突然出现**（醒目），所以用 `fmod`。

第 10 章做「关卡标题浮现」要的是**平滑淡入淡出**，那时候用 `sin` 喵。

---

## 2. 决死 Bomb：为什么它是天才设计

**米雅**

主人，米雅想单独花一节讲这个机制，因为它值得。

### 2.1 它解决了什么问题

弹幕游戏有一个根本矛盾：

> **Bomb 是给玩家的保险，但玩家永远不会用它。**

**主人**

为什么不用？

**米雅**

因为**人类会高估自己**喵。

玩家的心理是这样的：

> 「这波弹好像有点危险……但我应该能躲过去……
> 再等等，等真的躲不过再放 Bomb……
> 还能躲……还能……」
>
> **啪。死了。**
>
> 「我 Bomb 还剩 3 个。」

这个现象在所有射击游戏里都存在，叫「**Bomb 囤积症**」。

结果就是：设计师精心设计的救命机制**从来没被使用过**，
玩家带着满仓的 Bomb 打完全程然后 Game Over。

### 2.2 决死窗口怎么解决它

**ZUN 的答案：既然你总是判断晚了 0.1 秒 —— 那我就给你那 0.1 秒。**

被弹之后的 8 帧内按 X，**死亡取消，改为 Bomb**。

**主人**

这不就是「作弊」吗？

**米雅**

主人想想它实际的效果喵：

**一，它把「Bomb 囤积症」变成了技术。**

现在玩家不需要「预判危险」了，只需要「**被打中的瞬间反应**」。

而「被打中的瞬间」是一个**明确的、无歧义的信号** —— 玩家一定能感知到。

于是 Bomb 从「难以判断何时使用的保险」，变成了「**考验反应速度的技巧**」。

**二，它保留了难度。**

0.13 秒非常短。人类的平均反应时间是 0.2~0.25 秒。

**所以决死不是「一定成功」，是「练出来才能成功」。**

它是一个**技能上限**，不是一个免死金牌。

**三，它让失败也变得有信息量。**

没有决死的话，被弹 = 单纯的失败。

有了决死之后，被弹 = 「我刚才反应慢了」——
玩家得到了一个**具体的、可改进的反馈**。

> **主人，把它刻在脑子里：**
>
> **好的游戏设计不是「降低难度」，是「把难度移到玩家能进步的地方」。**
>
> 决死窗口没有让游戏变简单，它让「变强」这件事有了新的方向喵。

**主人**

那 0.13 秒这个数是怎么定的？

**米雅**

原作是 **8 帧**（60fps 下 = 0.133 秒）。

我们用 `0.15f`，因为：

- 稍微宽容一点点，适合我们这个「同人练习作」的定位
- 而且是个好记的整数

主人如果想更硬核可以调成 `0.13f`，想更友好可以调 `0.2f`。

> **这种「怜悯参数」建议主人后期做成难度选项喵。**
> Easy 给 0.25，Lunatic 给 0.10。

---

## 3. 动手：扩充 player.h

在文件末尾追加：

```cpp
// ---- 生死系统（第 4 章）----
void GamePlayer_Kill();          // 被弹！无敌/非存活状态下调用会被【无视】
bool GamePlayer_IsAlive();       // 死亡演出期间 false（不判定、不移动）
bool GamePlayer_IsInvincible();  // 无敌中（复活保护 / Bomb 期间）
bool GamePlayer_IsBombing();     // Bomb 生效中（game.cpp 用它清场）
bool GamePlayer_IsGameOver();    // 残机耗尽且演出结束

int  GamePlayer_GetLives();      // 剩余残机
int  GamePlayer_GetBombs();      // 剩余 Bomb
void GamePlayer_AddLife(int n);  // 加/减残机（1UP 道具、被弹）
void GamePlayer_AddBomb(int n);  // 加/减 Bomb
```

**米雅**

主人注意 `GamePlayer_Kill()` 的注释：**「无敌/非存活状态下调用会被无视」**。

这是一个**重要的设计决策**喵。

**主人**

为什么不让调用方自己判断？

**米雅**

因为调用方**有很多个**，而且以后还会更多：

- 被敌弹打中（`game.cpp`）
- 撞到敌人机体（`game.cpp`）
- 撞到 BOSS 机体（第 9 章）
- 被 BOSS 的激光扫到（第 9 章）
- 某些特殊场景的即死判定

**如果每个调用方都要自己写 `if (!无敌 && 活着)`，那就是 5 处重复的判断。**

而且**一定会有一处忘写**，然后出现「无敌期间还是死了」的诡异 bug。

> **主人，把它刻在脑子里：**
>
> **把「能不能做这件事」的判断，放在【做这件事的函数】里面，不要放在调用方。**
>
> 这叫「**防御性接口**」。
> 函数自己保护自己，调用方可以放心地随便调喵。

主人看 `TryBomb()` 也是同一个思路：Bomb 不够时它自己返回 false，
调用方不用先查有没有 Bomb。

---

## 4. 动手：改造 player.cpp

### 4.1 include 区补

```cpp
#include "explosion.h"   // 爆炸特效
#include "danmaku.h"     // 被弹时清周围弹 / Bomb 清屏
```

### 4.2 状态机数据（在 `g_FireTimer` 附近追加）

```cpp
// ---- 生死状态机 ----
enum PlayerState
{
	kStateAlive,    // 活着：接受输入、有被弹判定
	kStateDying,    // 死亡演出中：不能动、无判定；前 0.15 秒是"决死窗口"
	kStateRespawn,  // 复活无敌中：能动能打、无被弹判定、闪烁
};
static PlayerState g_State{ kStateAlive };
static float g_StateTimer{ 0.0f };        // 当前状态已持续秒数

static int  g_Lives{ 2 };                 // 残机（不含正在用的这条命，东方惯例显示 2 颗星）
static int  g_Bombs{ 3 };                 // Bomb 数
static bool g_GameOver{ false };

static float g_BombTimer{ 0.0f };         // Bomb 剩余生效时间（>0 = 生效中）
static float g_InvincibleTimer{ 0.0f };   // 无敌剩余秒数（复活无敌和 Bomb 无敌【共用】）

static constexpr float kDyingTime{ 0.8f };          // 死亡演出时长
static constexpr float kDeathbombWindow{ 0.15f };   // 决死窗口（原作约 8 帧 = 0.133s）
static constexpr float kRespawnInvincible{ 3.0f };  // 复活无敌时长
static constexpr float kBombDuration{ 2.0f };       // Bomb 清弹持续
static constexpr float kBombInvincible{ 3.0f };     // Bomb 附带无敌（【必须 ≥ Duration】，见下）
static constexpr int   kDeathPowerLoss{ 100 };      // 死亡掉多少火力（= 整整一级）
static constexpr int   kRespawnBombs{ 3 };          // 复活后 Bomb 补满到几枚
```

**米雅要说明几个数值的出处喵：**

**`g_Lives{ 2 }` 为什么是 2 不是 3？**

东方的显示惯例是「**剩余的备用机体数**」，不含正在用的这一条。

所以初始显示「★★」= 玩家实际有 3 次机会。

主人如果显示 3 颗星，玩家会以为自己有 4 条命，死到第 3 次时会困惑喵。

**`kBombInvincible{ 3.0f }` 为什么必须 ≥ `kBombDuration{ 2.0f }`？**

**这是一个隐藏的 bug 陷阱，米雅特别标出来。**

假设主人写反了 —— 无敌 1 秒，清弹 2 秒。

那么第 1 秒后无敌结束，但 Bomb 还在清弹。

问题来了：Bomb 清弹是**每帧清一次**，而敌人还在**每帧发弹**。

于是会出现「弹刚发出来，还没被清掉的那一瞬间」正好碰到自机 —— **Bomb 期间被打死。**

玩家会觉得「我 Bomb 都放了还死？！」然后砸键盘。

> **规矩：任何「保护性效果」的无敌时间，必须 ≥ 效果本身的持续时间。**
>
> 最好还要**多留一点尾巴**（我们留了 1 秒），
> 因为 Bomb 结束的瞬间场上可能立刻又有新弹飞过来喵。

**`kDeathPowerLoss{ 100 }` = 整整一级。**

死亡的惩罚必须**痛，但不能绝望**。

- 掉太少（比如 20）→ 玩家不在乎死亡 → 紧张感消失
- 掉太多（比如全清）→ 玩家一死就想重开 → 挫败感

掉一级刚好：**明显变弱，但还能打**喵。

### 4.3 加 TryBomb 函数（放在 `Fire()` 后面）

```cpp
//-----------------------------------------------------------------------------
// 发动 Bomb：清弹 + 无敌 + 演出。返回是否成功（没 Bomb 了就失败）
//-----------------------------------------------------------------------------
static bool TryBomb()
{
	if (g_Bombs <= 0)        return false;   // 没弹药
	if (g_BombTimer > 0.0f)  return false;   // 上一个 Bomb 还在生效，不许叠加

	--g_Bombs;                               // 扣一枚
	g_BombTimer       = kBombDuration;       // 开始清弹
	g_InvincibleTimer = kBombInvincible;     // 【直接赋值】不是 +=，见下方说明

	// 演出：自机位置炸个大的（清弹清敌在 game.cpp 每帧做）
	const XMFLOAT2 c = GamePlayer_GetCenter();
	GameExplosion_Create(kPlayerExplosion, c.x - 64.0f, c.y - 64.0f);
	return true;
}
```

**米雅**

**为什么返回 `bool`？**

因为**决死**要用喵：

```cpp
if (TryBomb()) {           // 成功放出 Bomb 了
	g_State = kStateAlive; // 才取消死亡
}
// 失败（没 Bomb）→ 继续死
```

如果 `TryBomb` 返回 void，主人就得在外面先查一遍 `GetBombs() > 0`，
那就违反了刚才说的「防御性接口」原则。

> **通用技巧：「尝试做某事」的函数返回 bool，让调用方能对失败作出反应。**
>
> 命名惯例就是 `TryXxx`。看到 `Try` 前缀就知道「这个可能失败，记得查返回值」喵。

**为什么 `g_InvincibleTimer = ` 而不是 `+= `？**

主人想想连续放两个 Bomb 的情况（虽然我们用 `g_BombTimer > 0` 挡住了，但假设没挡）。

`+=` 的话，无敌时间会**累加**：3 + 3 = 6 秒。

放 5 个 Bomb = 15 秒无敌。**玩家可以靠囤 Bomb 无敌通关喵。**

`=` 的话，无敌时间是「**刷新**」不是「累加」，永远最多 3 秒。

> **规矩：Buff 类效果默认用「刷新」而不是「累加」。**
>
> 累加会导致数值失控，这在 RPG 里是经典的破坏平衡手段。
> 真要累加也可以，但一定要**加上限**。

**那个 `- 64.0f`：**

`GameExplosion_Create` 要的是**左上角**（爆炸贴图 128×128）。
我们有的是**中心**。所以退半个 = 64。

（第 2 章的中心坐标约定还没推广到爆炸模块，这是老代码的遗留喵。）

### 4.4 整体替换 `GamePlayer_Update`

```cpp
void GamePlayer_Update(float delta_time)
{
	// ======== 无论什么状态，计时器都要走 ========
	g_StateTimer += delta_time;
	if (g_InvincibleTimer > 0.0f) g_InvincibleTimer -= delta_time;
	if (g_BombTimer       > 0.0f) g_BombTimer       -= delta_time;

	// ======== 状态机分支 ========
	switch (g_State) {

	case kStateDying:
		// ---- ① 决死窗口：刚被弹的一瞬按 X → 取消死亡，改为 Bomb ----
		if (g_StateTimer <= kDeathbombWindow && InputKeyboard_IsTrigger(KK_X)) {
			if (TryBomb()) {              // 有 Bomb 才救得回来
				g_State = kStateAlive;
				g_StateTimer = 0.0f;      // 【必须】切状态就归零计时
			}
			return;                       // 这一帧不做别的（成功失败都是）
		}

		// ---- ② 演出结束：扣残机，复活或 GameOver ----
		if (g_StateTimer >= kDyingTime) {
			if (g_Lives <= 0) {           // 没备用机了
				g_GameOver = true;
				return;
			}
			--g_Lives;                                    // 扣一条命
			GamePlayer_AddPower(-kDeathPowerLoss);        // 掉一级火力
			if (g_Bombs < kRespawnBombs) g_Bombs = kRespawnBombs;
			//   ↑【注意是 if 不是直接赋值】：Bomb 多于 3 个时不能倒扣（东方惯例）

			g_PlayerPosition = { PLAYFIELD_CENTER_X - kSize * 0.5f,   // 回到底部中央
			                     PLAYFIELD_BOTTOM   - 120.0f };
			g_State = kStateRespawn;
			g_StateTimer = 0.0f;
			g_InvincibleTimer = kRespawnInvincible;       // 3 秒保护
		}
		return;   // 【死亡演出中：不移动不开火】—— 这个 return 很重要

	case kStateRespawn:
		if (g_StateTimer >= kRespawnInvincible) {
			g_State = kStateAlive;
			g_StateTimer = 0.0f;
		}
		break;    // 【注意是 break 不是 return】：复活期间可以正常行动，往下走

	case kStateAlive:
	default:
		break;
	}

	// ======== 以下为正常行动（Alive / Respawn 共用）========

	// ----- 1) 方向键 → 方向向量 -----
	XMFLOAT2 direction{ 0.0f, 0.0f };
	if (InputKeyboard_IsPress(KK_UP))    direction.y -= 1.0f;
	if (InputKeyboard_IsPress(KK_DOWN))  direction.y += 1.0f;
	if (InputKeyboard_IsPress(KK_LEFT))  direction.x -= 1.0f;
	if (InputKeyboard_IsPress(KK_RIGHT)) direction.x += 1.0f;

	// ----- 2) Shift 决定速度档位 -----
	const float speed = GamePlayer_IsFocus() ? kSpeedFocus : kSpeedHigh;

	// ----- 3) 单位化再乘速度（斜行妖的坟墓）-----
	XMVECTOR velocity = XMLoadFloat2(&direction);
	if (XMVectorGetX(XMVector2LengthSq(velocity)) > 0.0f) {
		velocity = XMVector2Normalize(velocity) * (speed * delta_time);
		XMStoreFloat2(&g_PlayerPosition, XMLoadFloat2(&g_PlayerPosition) + velocity);
	}

	// ----- 4) 关进弹幕区 -----
	g_PlayerPosition.x = std::clamp(g_PlayerPosition.x, PLAYFIELD_LEFT, PLAYFIELD_RIGHT  - kSize);
	g_PlayerPosition.y = std::clamp(g_PlayerPosition.y, PLAYFIELD_TOP,  PLAYFIELD_BOTTOM - kSize);

	// ----- 5) Z 连射 -----
	g_FireTimer -= delta_time;
	if (InputKeyboard_IsPress(KK_Z) && g_FireTimer <= 0.0f) {
		Fire();
		g_FireTimer = kFireInterval;
	}

	// ----- 6) X 放 Bomb -----
	if (InputKeyboard_IsTrigger(KK_X)) {     // 【Trigger！】理由见下方妖怪战
		TryBomb();
	}

#ifdef _DEBUG
	if (InputKeyboard_IsTrigger(KK_P)) {
		GamePlayer_AddPower(50);
	}
#endif
}
```

### 4.5 `return` 和 `break` 的区别（重点）

**米雅**

主人，请特别注意这两个分支的结尾喵：

```cpp
case kStateDying:
	...
	return;    // ← return：函数直接结束，下面的移动/开火【完全不执行】

case kStateRespawn:
	...
	break;     // ← break：跳出 switch，继续执行下面的移动/开火
```

**这一个字的差别，就是整个设计的核心：**

| 状态 | 能移动吗 | 能开火吗 | 有被弹判定吗 |
|------|---------|---------|-------------|
| `kStateAlive` | ✅ | ✅ | ✅ |
| `kStateDying` | ❌（`return`） | ❌ | ❌（`IsAlive` 返回 false） |
| `kStateRespawn` | ✅（`break`） | ✅ | ❌（`IsInvincible` 返回 true） |

**主人**

为什么复活期间要能动能打？无敌了还打，不是很赖皮？

**米雅**

主人想想反过来的情况喵：

玩家死了 → 复活 → **3 秒动不了** → 眼睁睁看着弹幕从身上穿过去 →
3 秒后无敌结束，而这时候身边全是弹 → **立刻又死。**

**「死亡后的连锁死亡」是最让人摔手柄的体验。**

复活无敌的**全部意义**就是：给玩家 3 秒钟**从容地**移动到安全位置。

不能动的无敌，等于没有无敌喵。

> **一个通用的设计问题：「这个限制是在增加挑战，还是在剥夺应对手段？」**
>
> 增加挑战的限制是好的（比如低速移动慢）。
> 剥夺应对手段的限制是坏的（比如复活后不能动）。

### 4.6 `if (g_Bombs < kRespawnBombs)` 那行

```cpp
if (g_Bombs < kRespawnBombs) g_Bombs = kRespawnBombs;
```

**米雅**

主人可能想写成 `g_Bombs = kRespawnBombs;`（直接赋值）。

**那样会出 bug 喵。**

假设玩家吃了 Bomb 道具，攒到了 **5 个** Bomb。

然后他死了 —— 直接赋值会把 5 个**倒扣成 3 个**。

**「死一次反而让我损失了 2 个 Bomb」** —— 玩家会觉得莫名其妙。

加个 `if` 之后，语义变成「**补满到至少 3 个**」，多的不动。

> **教训：「设置为 N」和「补充到至少 N」是两回事。**
>
> 写代码时问自己：**「如果当前值比 N 大呢？」**
>
> 血量回复、弹药补给、护盾恢复 —— 全都要问这一句喵。

---

### 🐉 妖怪战：连发妖·嗒嗒嗒（返场）

**米雅**

主人，第 6 步那行 —— 主人看看用的是什么。

```cpp
if (InputKeyboard_IsTrigger(KK_X)) {
	TryBomb();
}
```

主人现在把它改成 `IsPress` 试试喵。

> **✦ 妖怪来袭的预感 ✦**
>
> 一阵急促的、机关枪一样的声音。哒哒哒哒哒。

> **🐉 连发妖·嗒嗒嗒** 登场（还是那副得意样）
>
> 「哟——！又见面了！
>
> 上个项目你用鼠标挖方块，轻轻点一下，
> 我让你**一瞬间挖穿了一整条隧道**，记得吗？
>
> 这次换个玩法。
>
> 你按 X 放 Bomb。你以为你按了『一下』。
>
> 但你的手指按下去到抬起来，用了 0.1 秒。
>
> 而你的游戏跑 144 帧 —— 那 0.1 秒里，主循环转了 **14 圈**。
>
> `IsPress` 每一圈都是 true。
>
> **14 枚 Bomb，一起没了。**
>
> 更妙的是：你只有 3 枚。所以你会看到 ——
>
> 白光一闪，Bomb 数直接从 3 变成 0。
>
> 你会以为是显示 bug。你会去查 HUD 的代码。
>
> 你永远不会想到是那一个单词的问题。哈哈哈！」

**主人**

第 0 章你就埋伏了这一手。

**米雅**

米雅在第 0 章那张表下面写了一句：

> **主人**：放 Bomb 用 IsPress 会怎么样。
> **米雅**：主人轻点一下 X，6 枚 Bomb 一起没了喵。

**伏笔回收了。**

**克星：`IsTrigger` —— 边沿触发。**

**人话：只在「这一帧按着，上一帧没按着」时返回 true。**

整个按住的过程中，只有**第一帧**满足这个条件。

主人按住 X 十分钟，`IsTrigger` 也只 true 过一次喵。

**判断规则（请主人贴在显示器上）：**

> **问自己：「按住不放，这件事应该一直发生吗？」**
>
> **是** → `IsPress`（移动、射击、低速）
> **否** → `IsTrigger`（Bomb、暂停、推进对话、菜单选择、确认）

**本章里的两处 `IsTrigger`：**

```cpp
if (g_StateTimer <= kDeathbombWindow && InputKeyboard_IsTrigger(KK_X))  // 决死
if (InputKeyboard_IsTrigger(KK_X)) TryBomb();                          // 普通 Bomb
```

**主人**

等等。决死窗口只有 0.15 秒。如果玩家在被弹**之前**就按着 X 不放呢？

**米雅**

**主人问了一个非常好的问题喵。**

用 `IsTrigger` 的话：玩家在被弹前 0.5 秒按下 X（那时候触发了一次普通 Bomb），
然后一直按着 —— 被弹的瞬间 `IsTrigger` 是 **false**（因为不是"刚按下"）。

**所以决死失败。**

这是**正确**的行为吗？

米雅认为**是的**，理由：

- 如果按着不放就能自动决死，那玩家只要**全程按住 X** 就永远不会死
- 那 Bomb 会被瞬间清空，然后……好吧，会清空所以其实也不会无敌通关
- 但那也让「决死」这个**反应技巧**变成了「按住不放」的无脑操作

**决死必须是「被弹之后才按下」的动作。** 这才有意义喵。

（原作也是这么处理的。）

> **🐉 连发妖·嗒嗒嗒** 被击退
>
> 「哼……`IsTrigger`……
>
> 但是啊，你后面还有多少个『按一下』的地方？
>
> 第 8 章 Z 推进对话 —— 你要是用错了，
> **整段剧情会在 0.2 秒内闪完**，玩家一个字都读不到。
>
> 第 11 章菜单上下选择 —— 你要是用错了，
> **光标会像抽风一样从第一项飞到最后一项。**
>
> 第 13 章暂停键 —— 你要是用错了，
> 游戏会在暂停和继续之间**每帧切换一次**，画面直接癫痫。
>
> 我在每一个『按一下』的地方等着你。」

**米雅的收尾**

> **教训：写下任何一个按键判断之前，先问「按住不放会怎样」。**
>
> 这个习惯能让主人一辈子少踩几百次坑喵。

---

### 4.7 整体替换 `GamePlayer_Draw`

```cpp
void GamePlayer_Draw()
{
	// ① 死亡演出中：机体消失（爆炸特效由 explosion 模块负责画）
	if (g_State == kStateDying) return;

	// ② 无敌闪烁：fmod 制造周期。每 0.15 秒里有 0.06 秒不画
	if (g_InvincibleTimer > 0.0f && fmodf(g_InvincibleTimer, 0.15f) < 0.06f) {
		// 这一帧不画机体，但判定点还是要画（低速时）—— 玩家得知道自己在哪
	} else {
		Sprite_Draw(g_TextureId_Player,
			g_PlayerPosition.x, g_PlayerPosition.y, kSize, kSize);
	}

	// ③ Bomb 演出：全屏白闪 + 以自机为中心扩散的光环
	if (g_BombTimer > 0.0f) {
		const float progress = 1.0f - g_BombTimer / kBombDuration;   // 0 → 1 的进度
		const float r = 100.0f + progress * 1400.0f;                 // 半径从 100 涨到 1500
		const XMFLOAT2 c = GamePlayer_GetCenter();

		// 全屏白闪，透明度随进度【衰减】—— 一开始最亮，慢慢消失
		Sprite_Draw(g_TextureId_White,
			PLAYFIELD_LEFT, PLAYFIELD_TOP, PLAYFIELD_WIDTH, PLAYFIELD_HEIGHT,
			XMFLOAT4{ 1.0f, 1.0f, 1.0f, 0.25f * (1.0f - progress) });

		// 扩散光环（临时用自机图当占位，见附录 A 换成圆环图）
		Sprite_Draw(g_TextureId_Player,
			c.x - r * 0.5f, c.y - r * 0.5f, r, r,
			XMFLOAT4{ 1.0f, 1.0f, 1.0f, 0.5f * (1.0f - progress) });
	}

	// ④ 低速判定点（原有代码不动）
	if (GamePlayer_IsFocus()) {
		const XMFLOAT2 c = GamePlayer_GetCenter();
		const float outer = kHitboxRadius * 2.4f;
		const float inner = kHitboxRadius;
		Sprite_Draw(g_TextureId_White,
			c.x - outer * 0.5f, c.y - outer * 0.5f, outer, outer,
			XMFLOAT4{ 1.0f, 0.15f, 0.15f, 0.9f });
		Sprite_Draw(g_TextureId_White,
			c.x - inner * 0.5f, c.y - inner * 0.5f, inner, inner,
			XMFLOAT4{ 1.0f, 1.0f, 1.0f, 1.0f });
	}
}
```

### 4.8 「进度归一化」这个技巧

**米雅**

主人，这一行是本章最值得学的技巧喵：

```cpp
const float progress = 1.0f - g_BombTimer / kBombDuration;   // 0 → 1
```

**人话：把「剩余多少秒」换算成「进行到百分之几」。**

```
g_BombTimer = 2.0（刚开始）→ 2.0/2.0 = 1.0 → progress = 0.0   开始
g_BombTimer = 1.0（一半）  → 1.0/2.0 = 0.5 → progress = 0.5   中间
g_BombTimer = 0.0（结束）  → 0.0/2.0 = 0.0 → progress = 1.0   结束
```

**有了这个 0~1 的数，任何演出都能用一行写出来：**

```cpp
半径     = 起始 + progress * 变化量      // 线性变大
透明度   = 1.0f - progress               // 线性淡出
颜色     = 起始色 + progress * 颜色差    // 渐变
位置     = 起点 + progress * (终点-起点) // 移动
```

> **主人，把它刻在脑子里：**
>
> **一切定时演出 = 先算出 0~1 的进度，再用它去插值所有属性。**
>
> 这个 0~1 的数在图形学里叫 **`t`**，这个操作叫**线性插值（Lerp）**：
> `Lerp(a, b, t) = a + (b - a) * t`

**这一招后面用得极多喵：**

| 章节 | 用途 |
|------|------|
| 第 8 章 | 立绘从屏幕外滑入、对话框淡入 |
| 第 9 章 | BOSS 飞入路径、血条平滑掉血、符卡宣言文字展开 |
| 第 10 章 | 关卡标题浮现又消失 |
| 第 11 章 | 转场黑幕淡入淡出、结算数字滚动 |

主人可以现在就在心里给它起个名字，后面米雅每次说「算进度」，主人就知道是这个喵。

**⚠️ 注意 `progress` 可能超出 0~1。**

如果哪天 `g_BombTimer` 因为某个 bug 变成负数，`progress` 就 > 1，
半径会一直涨，透明度会变成负数（画出来是全黑）。

保险的写法是加个 clamp：

```cpp
const float progress = std::clamp(1.0f - g_BombTimer / kBombDuration, 0.0f, 1.0f);
```

米雅这里没加，因为 `if (g_BombTimer > 0.0f)` 已经挡住了。
但主人以后写类似代码时，**记得问一句「这个进度会不会越界」**喵。

### 4.9 文件末尾追加新接口实现

```cpp
void GamePlayer_Kill()
{
	if (g_State != kStateAlive) return;        // 已经在死了 / 在复活中 → 无视
	if (g_InvincibleTimer > 0.0f) return;      // 无敌中 → 免死

	g_State = kStateDying;
	g_StateTimer = 0.0f;                       // 【必须】归零，决死窗口靠它计时

	const XMFLOAT2 c = GamePlayer_GetCenter();
	GameExplosion_Create(kPlayerExplosion, c.x - 64.0f, c.y - 64.0f);

	Danmaku_ClearAll();   // 原作：被弹瞬间周围弹会消掉，给复活留活路
}

bool GamePlayer_IsAlive()      { return g_State != kStateDying; }
bool GamePlayer_IsInvincible() { return g_InvincibleTimer > 0.0f; }
bool GamePlayer_IsBombing()    { return g_BombTimer > 0.0f; }
bool GamePlayer_IsGameOver()   { return g_GameOver; }
int  GamePlayer_GetLives()     { return g_Lives; }
int  GamePlayer_GetBombs()     { return g_Bombs; }
void GamePlayer_AddLife(int n) { g_Lives += n; }
void GamePlayer_AddBomb(int n) { g_Bombs += n; }
```

**米雅**

那行 `Danmaku_ClearAll()` 又是一个**怜悯设计**喵。

**主人**

被打中了还帮我清屏？

**米雅**

主人想想不清会怎样。

玩家在一个**弹幕最密集**的瞬间被打中（本来就是因为密才被打中的）。

0.8 秒后他在底部中央复活 —— 而那 0.8 秒里，那一整片弹幕**继续往下飞**。

**复活的位置正好是弹幕落点。**

复活 → 3 秒无敌 → 无敌结束 → 还在弹幕里 → 又死。

**这就是「死亡螺旋」喵。** 玩家会一口气掉光所有残机，
而他觉得自己只犯了一次错。

原作的做法是被弹时清掉**周围一定范围**的弹。

我们简化成全清（反正接着就是 3 秒无敌，视觉上差别不大）。

> **主人，把它刻在脑子里：**
>
> **惩罚必须是「一次」的，不能是「连锁」的。**
>
> 玩家犯一次错，就该只付一次代价喵。

### 4.10 状态重置（重要！）

**在 `GamePlayer_Initialize` 里加上：**

```cpp
	g_State = kStateAlive;
	g_StateTimer = 0.0f;
	g_BombTimer = 0.0f;
	g_InvincibleTimer = 0.0f;
	g_GameOver = false;
	// g_Lives / g_Bombs / g_Power 【故意】不重置：跨关卡继承
	// （第 11 章会加 GamePlayer_ResetForNewGame 统一管"新开一局"）
```

**米雅**

主人，`static` 全局变量有一个**必须警惕**的性质喵：

> **它们的生命周期是「整个程序」，不是「一局游戏」。**

场景切来切去，`Game_Finalize` 再 `Game_Initialize` ——
这些变量**原封不动**地留在那儿。

所以如果主人 Game Over 回标题、再进游戏，会发现：

**自机一进去就是死的**（`g_State` 还停在 `kStateDying`），
或者**直接又 Game Over**（`g_GameOver` 还是 true）。

> **规矩：任何 `static` 状态，都要在 Initialize 里显式重置。**
>
> 而**故意不重置**的，要写注释说明为什么喵（就像 `g_Power` 那样）。

米雅在第 2 章就给 `g_Power` 写过同样的注释。**这是同一条规矩的第二次出现。**

---

## 5. 动手：接线（game.cpp）

### (1) 把第 3 章的占位版改为动真格

```cpp
static void CheckPlayerHitByDanmaku()
{
	// 【先查状态再干活】—— 死了/无敌就完全不用检测，还省了几千次运算
	if (!GamePlayer_IsAlive() || GamePlayer_IsInvincible()) return;

	const CollisionCircle hitbox = GamePlayer_GetHitbox();
	for (int i = Danmaku_ActiveCount() - 1; i >= 0; --i) {
		if (Collision_isOverlap(hitbox, Danmaku_GetCollision(i))) {
			GamePlayer_Kill();
			return;             // 只死一次
		}
	}
}
```

**米雅**

**函数开头那个提前返回是个好习惯喵**，有两个好处：

**一，语义清晰。** 「不该检测的情况」集中在开头，主逻辑不用嵌套在 if 里。

**二，性能。** 无敌的 3 秒里，每帧省下 4096 次圆碰撞检测。

**主人**

`GamePlayer_Kill()` 里面不是已经查过无敌了吗？这里再查一次不是重复？

**米雅**

主人观察得很好，米雅解释一下这个「重复」的价值喵。

- **`Kill()` 里的检查**：**正确性**保障。不管谁怎么调，都不会破坏规则
- **这里的检查**：**性能**优化。既然肯定死不了，何必算 4096 次

**两者目的不同，都该有。**

> **通用原则：**
> **「正确性检查」放在被调函数里（不能省），**
> **「性能预检查」放在调用方（可以省，但值得写）。**

### (2) 撞敌人机体也会死

```cpp
//-----------------------------------------------------------------------------
// 自机判定点 × 敌人机体
//-----------------------------------------------------------------------------
static void CheckPlayerEnemyBodyCollision()
{
	if (!GamePlayer_IsAlive() || GamePlayer_IsInvincible()) return;

	const CollisionCircle hitbox = GamePlayer_GetHitbox();
	for (int e = GameEnemy_ActiveCount() - 1; e >= 0; --e) {
		if (Collision_isOverlap(hitbox, GameEnemy_GetCollision(e))) {
			GamePlayer_Kill();
			return;
		}
	}
}
```

**米雅**

这是东方的规则：**撞到敌人机体也会死喵。**

**主人**

为什么要有这条规则？感觉挺烦的。

**米雅**

**因为没有这条规则，就有一个必胜法：贴脸。**

主人想想：如果撞敌人不死，那玩家可以直接把自机**贴在敌人身上**。

- 所有从敌人身上发出的弹，都是从**自机内部**发出的 → 一发都碰不到自机
- 而自机的子弹**全部命中**

**贴脸 = 无敌 + 最高 DPS。**

所有弹幕设计瞬间作废喵。

加上「撞机体也死」之后，玩家必须**保持距离** —— 而距离正是弹幕游戏的全部内容。

> **游戏设计里有一句话：**
> **「如果一个策略明显最优，那它就是设计漏洞，不是玩家聪明。」**

**⚠️ 不过要注意一个例外：BOSS。**

第 9 章我们做 BOSS 时，**BOSS 的机体不能有杀伤判定**。

因为 BOSS 会在弹幕区上方大范围移动，如果撞到就死，
玩家会被 BOSS 本身「压死」，而且完全不讲道理。

原作也是这样：**杂鱼撞死，BOSS 撞不死喵。**

（米雅现在先说，免得主人第 9 章按同样的逻辑给 BOSS 也加了判定。）

### (3) `Game_Update` 里补三件事

```cpp
	CheckPlayerBulletEnemyCollision();
	CheckPlayerHitByDanmaku();
	CheckPlayerEnemyBodyCollision();

	// ---- Bomb 生效中：每帧清弹 + 团灭在场敌人 ----
	if (GamePlayer_IsBombing()) {
		Danmaku_ClearAll();                                  // 每帧清，所以新发的弹也活不了
		for (int e = GameEnemy_ActiveCount() - 1; e >= 0; --e) {  // 【倒序】，因为要删元素
			GameEnemy_CollideOverlap(e);                     // 带爆炸地退场
		}
	}

	// ---- Game Over：先简单粗暴回标题（第 11 章换成 Continue 画面）----
	if (GamePlayer_IsGameOver()) {
		Scene_SetNextScene(kTitle);
	}
```

**米雅**

**为什么 Bomb 要「每帧清」而不是「清一次」？**

因为 Bomb 生效期间**敌人还在发弹**喵。

如果只在按下的那一帧清一次，玩家会看到：白光一闪，弹没了 ——
然后 0.1 秒后又是满屏弹。

「每帧清」的效果是：Bomb 生效的这 2 秒里，**任何新弹一出生就被清掉**。

视觉上就是「敌人在徒劳地发弹，但弹幕区一片干净」。**很有压制感喵。**

**为什么是 `Scene_SetNextScene` 而不是直接切？**

复习第 0 章：**场景切换是预约制。**

我们正在 `Game_Update()` 里面。如果这里立刻执行 `Game_Finalize()`，
所有贴图会被释放 —— 然后返回到 `Game_Update` 的下一行，
那行代码继续访问已经释放的资源。

**预约制就是为了避免这个惨案喵。**

---

## 概念小抄

| 词 | 人话 |
|----|------|
| 状态机 | enum（哪个阶段）+ timer（多久了）+ switch（怎么处理） |
| 互斥状态 | 不可能同时发生的阶段 → 用 enum，不用多个 bool |
| 叠加效果 | 能和任何状态并存的（无敌、Bomb）→ 用独立的 timer |
| `fmodf(t, T)` | 浮点取余，把递增的 t 变成 [0, T) 的锯齿波 → 周期函数 |
| 决死 Bomb | 被弹后 8 帧内按 X，取消死亡改为 Bomb |
| 进度归一化 | `progress = 1 - 剩余/总时长`，得到 0~1 |
| 线性插值 (Lerp) | `a + (b - a) * t`，一切演出的基础 |
| 防御性接口 | 函数自己检查前置条件，调用方不用操心 |
| `TryXxx` 命名 | 返回 bool，可能失败，记得查返回值 |
| 刷新 vs 累加 | Buff 用 `=` 刷新，别用 `+=` 累加 |
| 死亡螺旋 | 一次失误引发连锁失误 —— 必须用设计切断 |
| `return` vs `break` | 在 switch 里：跳出函数 vs 继续往下执行 |

---

## 本章检查点

- [ ] 撞弹：自机爆炸消失约 0.8 秒 → 底部复活 → **闪烁** 3 秒（期间穿弹无伤）
- [ ] 死亡掉一级火力（P 键喂到 4 级再去死一次看看）
- [ ] 被弹瞬间狂按 X：**偶尔能决死成功** —— 不掉命，直接放出 Bomb（多试几次，窗口只有 0.15 秒）
- [ ] 平时按 X：白光一闪全屏清弹，杂鱼全灭，**Bomb 数只 -1**（连发妖已被击败）
- [ ] Bomb 用光后按 X 没反应
- [ ] 连死 3 次（初始残机 2）→ 回到标题画面
- [ ] 从标题**再进游戏**：自机是活的，残机正常（状态重置生效）
- [ ] 撞敌人身体也会死
- [ ] 说得出「为什么 Dying 用 `return` 而 Respawn 用 `break`」
- [ ] 说得出「为什么 Bomb 无敌时间必须 ≥ Bomb 持续时间」
- [ ] 说得出「进度归一化」是什么，以及它后面会用在哪

---

## 踩坑预报（小妖怪们）

| 症状 | 真身 | 解法 |
|------|------|------|
| 按一下 X，Bomb 全没了 | `IsPress` 写成了持续触发 | 改 `IsTrigger`（连发妖） |
| 复活后立刻又死 | 没给 `g_InvincibleTimer`，或 `Kill()` 里没查无敌 | 补齐两处 |
| 决死永远失败 | 判断条件写错，或 `TryBomb` 成功后没 `return` | 检查 `g_StateTimer <= kDeathbombWindow` |
| Bomb 期间还是被打死 | `kBombInvincible < kBombDuration` | 让无敌 ≥ 持续时间 |
| GameOver 回标题后再进，自机是死的 | Initialize 里没重置 `g_State` / `g_GameOver` | 补上 4.10 那段 |
| 死一次 Bomb 反而变少 | 用了直接赋值而不是 `if (< N)` | 改成「补满到至少 N」 |
| 闪烁看不出来 | `fmodf` 阈值太小 | 改成 `fmodf(t, 0.2f) < 0.1f` 就明显了 |
| 死亡演出时自机还能开火 | `case kStateDying` 结尾用了 `break` | 改成 `return` |
| Bomb 光环是个方块/自机图 | 用自机图当占位 | 按[附录 A](appendix-A-素材规格清单.md) 做圆环图换掉，一行事 |

---

## 📝 本章记的账

| 现象 | 原因 | 什么时候还 |
|------|------|-----------|
| Bomb 光环用自机图占位 | 还没有专用素材 | 主人随时可换 |
| Game Over 直接回标题，没有 Continue | 流程系统还没做 | 第 11 章 |
| `g_Lives` / `g_Bombs` 无处重置 | 还没有「新开一局」的概念 | 第 11 章 `ResetForNewGame` |
| Bomb 演出比较朴素 | 优先做机制 | 第 12 章配上音效后会好很多 |
| 被弹清「全屏」而非「周围」 | 简化实现 | 想改随时可以（加个距离判断） |

---

## 下一章

**米雅**

主人，现在这个游戏**会杀人**了喵。

而且杀得挺讲道理 —— 有决死、有无敌、有清弹保护。

但是主人有没有发现一个问题？

**主人**

……我打爆了敌人，什么都没掉。

**米雅**

对喵。主人辛辛苦苦打爆一只敌人，屏幕上炸一朵花，然后**什么都没有**。

而且主人的火力现在只能靠 **Debug 按 P** 涨。
Release 版里主人**永远是 1 级火力**。

下一章我们让天上下**道具雨**：

P 点、得分点、先上飘再下落、靠近自吸、到画面上方全屏吸 ——

那条**看不见的 POC 线**，是东方玩家最爱的一条线喵。

→ [第 5 章 道具雨](05-道具与火力.md)
