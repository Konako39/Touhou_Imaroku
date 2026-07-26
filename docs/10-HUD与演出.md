# 第 10 章 仪表盘与演出 —— HUD、擦弹与关卡标题

> 「分数在右边跳动，命悬一线的证据在左边飞舞喵。」

---

**米雅**

主人，上一章结尾米雅提了一句「右边那一千像素还是空的」。

主人这一路做过来，有没有觉得那块地方**很碍眼**？

**主人**

……说实话，有。分数一直在涨，但我看不到，挺没成就感的。

**米雅**

**成就感看不见 = 没有成就感喵。**

主人打爆一只 BOSS，收取了一张符卡加了十万分 —— 但屏幕上什么都没变。

那十万分只存在于一个玩家看不到的 `long long` 变量里。

**这一章我们把它变成【看得见的数字】。**

而且好消息是：主人第 8 章做的 `font` 模块，让这一章变得**非常轻松喵**。

这一章基本就是「摆盘」—— 把数据漂亮地摆到屏幕上。

---

## 顺便加两个演出系统

**米雅**

除了摆盘，这一章还有两个「让游戏更像东方」的东西。

**一，擦弹（Graze）。**

**主人**

擦弹是什么？

**米雅**

**敌弹擦过判定点【附近】（碰到大圈但没碰到小圈）时，Graze +1 并加分。**

**人话：子弹从你身边飞过，差一点点打中你 —— 加分。**

**主人**

……鼓励我作死？

**米雅**

**完全正确喵。这就是它的全部意义。**

主人回想第 0 章米雅说的那句话：

> **「紧张感来自视觉，成就感来自判定。」**

擦弹系统把这两者**焊死成一个闭环**：

- 弹越贴近你，你越紧张（视觉）
- 弹越贴近你，你分越高（奖励）

于是「作死」变成了「高分技术」。

高手打东方，会**故意贴着弹幕飞** —— 那不是在炫技，那是在**刷分**。

**这是东方「引诱你作死」的核心设计，必须还原喵。**

**二，关卡标题浮现。**

进关时「第一面 月夜の巡礼」在弹幕区中央淡入淡出。

纯粹的仪式感 —— 但**仪式感是「作品感」的来源**。

---

## 本章动手地图

| 步骤 | 为了…… | 请您现在做 |
|------|--------|------------|
| A | 敌弹能被「擦」到 | **改** `Src/Gameplay/danmaku.h/.cpp`：加 `grazed` 旗子和检测 |
| B | 有地方记 Graze 数 | **改** `Src/Gameplay/score.h/.cpp` |
| C | 有仪表盘和标题演出 | **新建** `Src/Gameplay/hud.h` 和 `hud.cpp` |
| D | 接线 + 每帧擦弹检测 | **改** `Src/Scene/game.cpp` |

> **开工前确认主人现在的状态**（第 9 章检查点）：
> BOSS 会入场、对话、切符卡、收取判定、STAGE CLEAR。
> 是这样就没问题喵。

**本章做完主人会看到：**
右侧完整仪表盘实时跳动；贴着弹雨飞行时 Graze 数字疯涨、分数噌噌加；
进关时关卡标题优雅浮现又隐去。

**游戏第一次「看起来是个完整的东方」。**

---

## 1. 原理一：擦弹判定 —— 同心的两个圆

**米雅**

主人还记得第 2 章判定点是怎么画的吗？

**红色外圈 + 白色内芯。**

**这两个圈，正好对应擦弹系统的两个判定喵：**

```
        ╭──────────╮
       ╱   擦弹圈    ╲       半径 40：碰到 = Graze（加分）
      │   ╭────╮     │
      │   │死亡│     │       半径 6：碰到 = 死
      │   │ 圈 │     │
      │   ╰────╯     │
       ╲            ╱
        ╰──────────╯
```

所以**每发弹相对玩家有三种状态**：

| 状态 | 条件 | 结果 |
|------|------|------|
| 没碰着 | 离得远 | 什么都不发生 |
| **擦着了** | 进了 40px 圈，没进 6px 圈 | **Graze +1，加分** |
| 撞上了 | 进了 6px 圈 | 死 |

**主人**

那怎么判断「进了大圈但没进小圈」？

**米雅**

**这里有一个很妙的地方喵：我们【不需要】显式判断「没进小圈」。**

因为如果它进了小圈，玩家**已经死了**，游戏进入死亡演出，
`CheckPlayerIsAlive()` 返回 false，擦弹检测直接跳过。

所以逻辑上是：

- 每帧先检测擦弹（进大圈就 +1）
- 再检测死亡（进小圈就死）

**如果一发弹同时进了大圈和小圈**，那这一帧：先记 Graze，再判死亡。

**玩家死了，但那发弹的 Graze 也记上了** —— 这符合原作的手感：
「擦着擦着一头撞上去」也算擦了一下喵。

### 1.1 每发弹只能擦一次

**主人**

如果一发弹在大圈里飞了 5 帧，那不是加 5 次 Graze？

**米雅**

**主人抓到关键了。这就是为什么要 `grazed` 旗子喵。**

一发弹进入擦弹圈可能停留好几帧。如果每帧都算，
一发弹就能贡献几十点 Graze —— **数字会毫无意义地暴涨。**

给每发弹一个 `bool grazed`：

- 第一次进圈：`grazed = false` → 记一次 → 置 `true`
- 之后每帧：`grazed = true` → 跳过

**每发弹一辈子只贡献一次 Graze。**

> **主人，把它刻在脑子里：**
>
> **「持续接触但只该触发一次」的事，用一个一次性旗子。**
>
> 这是一个极其常用的模式喵：
> - 成就系统（一个成就只解锁一次）
> - 首次击杀奖励
> - 触发器（踩到机关只触发一次）
> - 教程提示（只弹一次）
>
> **它和第 4 章的「边沿触发」是同一个思想的两种形态**：
> 边沿触发管的是「输入」，一次性旗子管的是「碰撞/事件」。

---

## 2. 原理二：HUD 的对齐哲学

**米雅**

主人，米雅要说一句可能有点武断的话喵：

> **HUD 好不好看，八成取决于【对齐】。**

**主人**

就这？不是配色、字体、图标？

**米雅**

那些是那 20%。**对齐是那 80%。**

主人回想一下见过的「很廉价」的游戏 UI —— 十有八九是**对不齐**：

数字忽左忽右、行距忽大忽小、标签和数值不在一条基线上。

**人眼对「没对齐」极度敏感**，哪怕说不出哪里不对，也会觉得「不专业」。

**我们的对齐策略：**

```cpp
static constexpr float kPanelX = 980.0f;    // 所有行统一左边距
static constexpr float kLineH  = 44.0f;     // 统一行高
```

- **所有行**共用同一个左边距 `kPanelX`
- **数字**用 `Font_DrawNumber`（等宽），标签用 `Font_Draw`
- 数值统一从 `kPanelX + 180` 开始

**主人**

为什么数字要等宽？

**米雅**

**因为分数每帧都在变喵。**

如果数字不等宽，`123` 和 `888` 的宽度不同 ——
分数跳动时，整行会**左右抖动**，像在抽搐。

等宽数字保证每一位占一样的宽度，**数字变化时纹丝不动**。

复习第 8 章：`Font_DrawNumber` 里的 `advance = digit_height * 0.62f` 就是干这个的。

> **主人，把它刻在脑子里：**
>
> **会变化的数字，必须等宽。** 分数、时间、血量、计数器 —— 全部。
>
> 这就是为什么所有游戏的分数字体都是等宽的喵。

---

## 3. 动手：给弹加擦弹旗

**(1)** `danmaku.h` 末尾加声明：

```cpp
// 擦弹检测：把与 graze_circle 重叠、且【从未被擦过】的弹标记为已擦，
// 返回本帧新擦到的弹数（加分逻辑由调用方处理）
int Danmaku_CheckGraze(const CollisionCircle& graze_circle);
```

**(2)** `danmaku.cpp` 的 `EnemyBullet` 结构体加成员：

```cpp
	bool grazed{};       // 已被擦过（每发弹只贡献一次 Graze）
```

`Danmaku_Fire` 里初始化：

```cpp
	b.grazed = false;    // 【必须】重置，池子是回收利用的
```

文件末尾加实现：

```cpp
int Danmaku_CheckGraze(const CollisionCircle& graze_circle)
{
	int count = 0;
	for (int i = 0; i < g_Count; ++i) {
		EnemyBullet& b = g_Bullets[i];
		if (b.grazed) continue;                                  // 擦过了，跳过
		const CollisionCircle c{ b.x, b.y, kKind[b.kind].radius };
		if (Collision_isOverlap(graze_circle, c)) {
			b.grazed = true;                                     // 标记
			++count;
		}
	}
	return count;
}
```

**米雅**

主人注意这个函数的**职责边界**喵：

**它只管「标记 + 数数」，不管「加分」。**

加分是调用方（`game.cpp`）的事。

**为什么这么分？**

因为 `danmaku.cpp` 是「弹幕引擎」—— 它不该知道什么是「分数」。

如果米雅在这里写 `Score_Add(500)`，那 `danmaku.cpp` 就要 include `score.h`，
弹幕引擎就和计分系统**耦合**了。

将来主人想复用这个弹幕引擎做别的游戏（那个游戏可能没有分数）——
就得先把 Score 的依赖拆掉。

> **主人，把它刻在脑子里：**
>
> **底层模块只提供【事实】，不做【决策】。**
>
> `CheckGraze` 提供事实：「擦到了 3 发」。
> `game.cpp` 做决策：「那就加 1500 分」。
>
> **规则（加多少分）会变，事实（擦到几发）不会变。**
> 让易变的东西待在上层喵。

---

## 4. 动手：计分模块记 Graze

`score.h` 加：

```cpp
void Score_AddGraze(int n);
int  Score_GetGraze();
```

`score.cpp` 加：

```cpp
static int g_Graze{ 0 };

void Score_AddGraze(int n) { g_Graze += n; }
int  Score_GetGraze()      { return g_Graze; }
```

并在 `Score_Reset` 里加：

```cpp
	g_Graze = 0;
```

**米雅**

主人注意 `Score_Reset` 里要加这一行喵。

`g_Graze` 是新变量，如果忘了在 Reset 里清零，
下一局的 Graze 会**从上一局的数字接着涨**。

> **规矩（第三次出现了）：新加一个 static 状态，立刻去它的 Reset 函数里清零。**
>
> 第 2 章的 `g_Power`、第 4 章的 `g_State`、现在的 `g_Graze` ——
> **同一条规矩，第三次。** 主人应该已经形成肌肉记忆了喵。

---

## 5. 动手：新建 hud.h

```cpp
#pragma once

//=============================================================================
// hud —— 右侧仪表盘 + 关卡标题演出
// 谁调用：game.cpp（Update/Draw；进关时 ShowStageTitle）
//=============================================================================

void Hud_Initialize();
void Hud_Finalize();
void Hud_Update(float delta_time);
void Hud_Draw();   // 注意：要在画框之后调用（画在 HUD 区）

// 关卡标题浮现演出（"第一面""月夜の巡礼"淡入淡出约 4 秒）
void Hud_ShowStageTitle(const wchar_t* stage_no, const wchar_t* stage_name);
```

---

## 6. 动手：新建 hud.cpp

```cpp
//=============================================================================
// hud.cpp —— 仪表盘：对齐、对齐、还是对齐
//=============================================================================
#include "hud.h"
#include "playfield.h"
#include "player.h"
#include "score.h"
#include "font.h"
#include "sprite.h"
#include "textureManager.h"
#include <DirectXMath.h>
#include <algorithm>

using namespace DirectX;

static int g_TexWhite{ TEXTURE_INVALID_ID };

// ---- 面板布局常量：改数字 = 改排版 ----
static constexpr float kPanelX = 980.0f;    // 所有行统一左边距
static constexpr float kLineH  = 44.0f;     // 行高
static constexpr float kPanelY = 120.0f;    // 首行 Y
static constexpr float kLabelH = 26.0f;     // 标签字高
static constexpr float kNumH   = 30.0f;     // 数字字高

// 本局最高分（第 13 章改为读写文件）
static long long g_HiScore{ 100000 };

// 关卡标题演出
static const wchar_t* g_TitleNo{ nullptr };
static const wchar_t* g_TitleName{ nullptr };
static float g_TitleTimer{ 0.0f };
static constexpr float kTitleTotal = 4.0f;  // 总时长：1 秒入 + 2 秒停 + 1 秒出

void Hud_Initialize()
{
	g_TexWhite = Texture_Load(L"Assets/Images/white.png");
	g_TitleTimer = 0.0f;
	g_TitleNo = g_TitleName = nullptr;
}

void Hud_Finalize()
{
	Texture_Release(g_TexWhite);
	g_TexWhite = TEXTURE_INVALID_ID;
}

void Hud_ShowStageTitle(const wchar_t* stage_no, const wchar_t* stage_name)
{
	g_TitleNo = stage_no;
	g_TitleName = stage_name;
	g_TitleTimer = kTitleTotal;      // 一按下，倒计时开始
}

void Hud_Update(float delta_time)
{
	if (g_TitleTimer > 0.0f) g_TitleTimer -= delta_time;

	// 最高分实时刷新（超越的瞬间 HiScore 就开始跟着跑，原作同款爽点）
	if (Score_Get() > g_HiScore) g_HiScore = Score_Get();
}

//-----------------------------------------------------------------------------
// 一行"星星"：残机/Bomb 计数（白图小方块，附录 A 可换 star.png）
//-----------------------------------------------------------------------------
static void DrawStars(float x, float y, int count, const XMFLOAT4& color)
{
	for (int i = 0; i < count && i < 8; ++i) {   // 【i < 8】封顶，防止残机爆多时画出屏幕
		Sprite_Draw(g_TexWhite, x + i * 26.0f, y, 18.0f, 18.0f, color);
	}
}

void Hud_Draw()
{
	const XMFLOAT4 label { 0.7f, 0.7f, 0.85f, 1.0f };   // 标签：偏灰偏蓝
	const XMFLOAT4 value { 1.0f, 1.0f, 1.0f, 1.0f };    // 数值：纯白
	float y = kPanelY;                                  // ★用一个游标 y，逐行往下推

	// ---- HiScore / Score ----
	Font_Draw(L"HiScore", kPanelX, y, kLabelH, label);
	Font_DrawNumber(g_HiScore, 9, kPanelX + 180.0f, y, kNumH, value);   // 补零到 9 位
	y += kLineH;
	Font_Draw(L"Score", kPanelX, y, kLabelH, label);
	Font_DrawNumber(Score_Get(), 9, kPanelX + 180.0f, y, kNumH, value);
	y += kLineH * 1.5f;                                 // 空半行，分组

	// ---- 残机 / Bomb（星星行）----
	Font_Draw(L"Player", kPanelX, y, kLabelH, label);
	DrawStars(kPanelX + 180.0f, y + 4.0f, GamePlayer_GetLives(),
		XMFLOAT4{ 1.0f, 0.45f, 0.55f, 1.0f });          // 粉红星
	y += kLineH;
	Font_Draw(L"Bomb", kPanelX, y, kLabelH, label);
	DrawStars(kPanelX + 180.0f, y + 4.0f, GamePlayer_GetBombs(),
		XMFLOAT4{ 0.45f, 0.9f, 0.5f, 1.0f });           // 绿星
	y += kLineH * 1.5f;

	// ---- Power：数字 + 长条 ----
	Font_Draw(L"Power", kPanelX, y, kLabelH, label);
	Font_DrawNumber(GamePlayer_GetPower(), 3, kPanelX + 180.0f, y, kNumH, value);
	Font_Draw(L"/400", kPanelX + 240.0f, y, kLabelH, label);
	y += kLineH * 0.8f;
	const float pw = std::min(GamePlayer_GetPower() / 400.0f, 1.0f);   // 比例，封顶 1.0
	Sprite_Draw(g_TexWhite, kPanelX, y, 300.0f, 8.0f,
		XMFLOAT4{ 0.25f, 0.2f, 0.3f, 1.0f });           // 底槽（全长）
	Sprite_Draw(g_TexWhite, kPanelX, y, 300.0f * pw, 8.0f,
		XMFLOAT4{ 1.0f, 0.55f, 0.25f, 1.0f });          // 火力橙（按比例）
	y += kLineH;

	// ---- Graze ----
	Font_Draw(L"Graze", kPanelX, y, kLabelH, label);
	Font_DrawNumber(Score_GetGraze(), 1, kPanelX + 180.0f, y, kNumH, value);

	// ---- 关卡标题演出（画在弹幕区中央，浮于一切之上）----
	if (g_TitleTimer > 0.0f && g_TitleNo && g_TitleName) {
		const float t = kTitleTotal - g_TitleTimer;   // 已播秒数（0 → 4）

		// ★演出三段式：淡入 / 停留 / 淡出
		float a = 1.0f;
		if (t < 1.0f)      a = t;                     // 前 1 秒：0 → 1 淡入
		else if (t > 3.0f) a = (kTitleTotal - t);     // 后 1 秒：1 → 0 淡出
		// 中间 2 秒：a 保持 1（停留）

		const float cx = PLAYFIELD_CENTER_X;
		const float noW   = Font_MeasureWidth(g_TitleNo,   30.0f);
		const float nameW = Font_MeasureWidth(g_TitleName, 46.0f);

		Font_Draw(g_TitleNo, cx - noW * 0.5f, PLAYFIELD_CENTER_Y - 70.0f, 30.0f,
			//                 ↑居中：中心 - 半个宽
			XMFLOAT4{ 0.8f, 0.8f, 1.0f, a });
		Font_Draw(g_TitleName, cx - nameW * 0.5f, PLAYFIELD_CENTER_Y - 26.0f, 46.0f,
			XMFLOAT4{ 1.0f, 1.0f, 1.0f, a });
	}
}
```

### 6.1 「游标 y」这个排版技巧

**米雅**

主人注意整个 `Hud_Draw` 用了一个 `float y`，每画一行就 `y += kLineH` 喵。

**这比给每一行写死 Y 坐标好在哪？**

主人对比一下**写死**的版本：

```cpp
Font_Draw(L"HiScore", 980, 120, ...);
Font_Draw(L"Score",   980, 164, ...);   // 120 + 44
Font_Draw(L"Player",  980, 230, ...);   // 164 + 66
Font_Draw(L"Bomb",    980, 274, ...);   // 230 + 44
...
```

主人想在中间**插入一行**「难度」—— 下面所有行的 Y 都要**手动重算**。

而且那些 `230`、`274` 是**魔法数字**，三个月后主人完全看不懂它们的关系。

**游标版本**里，插一行就是插一行，下面自动顺延。

而且 `y += kLineH * 1.5f` 一眼能看出「这里空了半行」的**意图**。

> **主人，把它刻在脑子里：**
>
> **排版用「相对推进」，不用「绝对坐标」。**
>
> 一个游标变量 + 增量，胜过一堆算好的魔法数字。
>
> 这和 CSS 里 `flex` / `margin` 胜过 `absolute` 定位是同一个道理喵。

### 6.2 演出三段式

```cpp
if (t < 1.0f)      a = t;                     // 淡入
else if (t > 3.0f) a = (kTitleTotal - t);     // 淡出
// 中间：a = 1（停留）
```

**米雅**

主人，这是**所有「浮现类演出」的通用骨架**喵：

```
alpha
 1 ┤      ┌──────────┐
   │     ╱            ╲
   │    ╱              ╲
 0 ┤___╱                ╲___
   └───┼────────────────┼───→ 时间
       淡入   停留    淡出
      (1秒)  (2秒)   (1秒)
```

**淡入 → 停留 → 淡出，一个 timer 三段插值。**

主人算一下这三段：

| t 范围 | 公式 | a 的值 |
|--------|------|--------|
| 0 ~ 1 | `a = t` | 0 → 1（淡入） |
| 1 ~ 3 | （都不满足） | 1（停留） |
| 3 ~ 4 | `a = 4 - t` | 1 → 0（淡出） |

**主人，把它刻在脑子里：**

> **一切「浮现又消失」的演出 = 淡入 + 停留 + 淡出。**
>
> 关卡标题、成就弹窗、伤害数字、提示文字、
> 「符卡收取！」（第 9 章那个就是简化版）——全是它。

**这一招和第 4 章的「进度归一化」是一家人喵。**
进度归一化是「单调的 0→1」，三段式是「0→1→1→0」。

主人现在应该已经能徒手写出各种 alpha 曲线了。

**为什么居中要 `cx - 宽度 * 0.5`？**

因为文字要**水平居中**，而 `Font_Draw` 的 x 是**左上角**。

`Font_MeasureWidth` 先量出文字多宽，
`中心 - 半个宽度 = 左端应该在哪`。

这就是 `Font_MeasureWidth` 存在的第二个理由（第一个是第 9 章的右对齐）。

---

## 7. 动手：接线（game.cpp）

**(1)** include 加：

```cpp
#include "hud.h"
```

**(2)** `Game_Initialize` 加：

```cpp
	Hud_Initialize();
	Hud_ShowStageTitle(L"第一面", L"月夜の巡礼 ～ Night Bird");
```

`Game_Finalize` 加 `Hud_Finalize();`，
`Game_Update` 加 `Hud_Update(delta_time);`。

**米雅**

主人注意那个副标题 `L"月夜の巡礼 ～ Night Bird"` 喵。

**「中文标题 ～ 英文副名」是东方的招牌格式。**

原作每一关都有这么一个名字，比如「东方红魔乡」的第一关是
「梦幻夜行绘卷 ～ Mystic Flier」。

**这种小格式模仿，是「同人味」的重要来源。** 主人可以自己取一个喜欢的喵。

**(3)** 擦弹检测：加一个函数（其他 Check 系列旁）：

```cpp
//-----------------------------------------------------------------------------
// 擦弹：判定点同心的大圈碰弹但没死 → Graze+1、加分
//-----------------------------------------------------------------------------
static void CheckGraze()
{
	if (!GamePlayer_IsAlive() || GamePlayer_IsInvincible()) return;

	CollisionCircle gz = GamePlayer_GetHitbox();   // 拿到判定点（半径 6）
	gz.radius = 40.0f;                             // ★把半径【放大】到擦弹圈

	const int n = Danmaku_CheckGraze(gz);
	if (n > 0) {
		Score_AddGraze(n);
		Score_Add(500LL * n);                      // 每擦一发 +500
		//        ↑500LL：LL 后缀 = long long 字面量，防止 500*n 溢出成 int
	}
}
```

**米雅**

主人看这个函数多优雅喵 —— **它复用了判定点，只是把半径换掉。**

```cpp
CollisionCircle gz = GamePlayer_GetHitbox();   // 同一个圆心
gz.radius = 40.0f;                             // 不同的半径
```

**同心多圈判定。** 一个圆心，多种半径，多种交互：

| 半径 | 用途 |
|------|------|
| 6 | 死亡判定 |
| 40 | 擦弹判定 |
| 100 | 道具磁吸（第 5 章） |

**主人**

那个 `500LL` 的 `LL` 是必须的吗？

**米雅**

主人问得好。`n` 是 int，`500` 也是 int，`500 * n` 的结果是 **int**。

假设玩家一帧擦了 5 发，`500 * 5 = 2500`，没问题。

但 `Score_Add` 收的是 `long long`。如果哪天分数计算变复杂了，
`int * int` 溢出会在**转成 long long 之前**就发生。

`500LL` 让这个乘法从一开始就是 `long long` 运算，**永不溢出。**

> **这是第 5 章「分数用 long long」那条规矩的延伸喵：**
>
> **不光变量要用大类型，参与它运算的字面量也要。**
>
> 养成习惯：给分数相关的字面量都加 `LL` 后缀。

**在 `Game_Update` 里，`CheckPlayerHitByDanmaku();` 【之前】调用 `CheckGraze();`。**

```cpp
	CheckGraze();                  // ★先擦
	CheckPlayerHitByDanmaku();     // 后死
```

**米雅**

**顺序很重要喵。先擦后死。**

理由：同一帧里一发弹如果既进了擦弹圈又进了死亡圈，
先擦的话，**这发弹的 Graze 记上了，然后玩家死**。

符合原作手感：「擦着擦着一头撞上去，那下 Graze 也算」。

如果反过来（先死），玩家一死 `IsAlive` 变 false，`CheckGraze` 直接跳过 ——
那发弹的 Graze 就没了。

**这是一个很微妙的手感细节，但高手能感觉到喵。**

**(4)** `Game_Draw` 里，`Hud_Draw()` 加在**画框四块矩形之后**（最后一行）：

```cpp
	// ---- 画框 ----（原有四块）
	...
	Hud_Draw();   // ★仪表盘 + 关卡标题（最顶层）
```

**米雅**

**HUD 必须在画框【之后】，也就是【最顶层】喵。**

复习第 3 章那条原则：**图层顺序按信息重要性排。**

HUD 是「元信息」—— 它不属于游戏世界，它是关于游戏世界的信息。

**它永远不能被任何游戏对象遮挡。**

所以它画在最后，压在所有东西上面（包括画框、包括立绘）。

**但关卡标题是个例外**：它画在弹幕区中央，是**游戏世界内**的演出。

米雅把它放在 `Hud_Draw` 里只是图方便（都用 font 模块）——
严格来说它该画在游戏层。不过因为标题出现时场上还没弹，所以没关系喵。

---

## 概念小抄

| 词 | 人话 |
|----|------|
| Graze（擦弹） | 弹从判定点附近飞过（进大圈没进小圈）加分 |
| 同心多圈判定 | 一个圆心，多种半径 → 死亡/擦弹/吸道具 |
| 一次性旗子 | 每对象一个 bool，防止持续接触重复触发 |
| 等宽数字 | 每位占一样宽，变化时不抖动 |
| 对齐 | HUD 好看的 80% |
| 布局常量 | `kPanelX/kLineH`，改数字就改排版 |
| 游标排版 | 用 `y += 行高` 逐行推进，不写死 Y |
| 演出三段式 | 淡入 → 停留 → 淡出，一个 timer 三段插值 |
| 底层提供事实 | `CheckGraze` 数数，`game.cpp` 决定加多少分 |
| `500LL` | long long 字面量，防溢出 |

---

## 本章检查点

- [ ] 右侧出现完整仪表盘：HiScore、Score（9 位补零）、残机粉星、Bomb 绿星、Power 数字 + 橙条、Graze
- [ ] 分数超过 HiScore 的瞬间，**两行数字开始同步跳**
- [ ] 贴着弹幕飞：Graze 疯涨，每发 +500 分；**同一发弹擦不出第二次**
- [ ] 死亡掉残机星、放 Bomb 掉绿星、吃 P 橙条增长 —— 面板与游戏**实时同步**
- [ ] 进关时弹幕区中央「第一面 / 月夜の巡礼」**淡入 → 停留 → 淡出**
- [ ] 帧率稳定（数字全走缓存的 0~9 字符，零动态开销）
- [ ] 数字变化时**不左右抖动**（等宽生效）
- [ ] 说得出「为什么每发弹要有 `grazed` 旗子」
- [ ] 说得出「为什么擦弹检测要在死亡检测之前」
- [ ] 说得出「演出三段式」的三段分别是什么

---

## 踩坑预报（小妖怪们）

| 症状 | 真身 | 解法 |
|------|------|------|
| Graze 一次涨几十 | `grazed` 旗子没生效，每帧都算 | 检查 `Danmaku_Fire` 里重置、`CheckGraze` 里置真 |
| 数字没对齐 / 抖动 | 把数字拼进字符串给 `Font_Draw` | 用 `Font_DrawNumber`（等宽，且不撑爆缓存） |
| 标题演出被画框盖住 | `Hud_Draw` 不是 `Game_Draw` 最后一行 | 挪到最后 |
| 面板文字挤成一团 | 在每行写了魔法数字 | 只调 `kPanelX/kLineH/kPanelY` |
| 残机爆多时星星画出屏幕 | `DrawStars` 没封顶 | 已有 `i < 8`，检查有没有抄漏 |
| 新一局 Graze 没清零 | `Score_Reset` 漏了 `g_Graze` | 补上 |
| 擦着弹一头撞死却没记 Graze | 死亡检测在擦弹之前 | 调整顺序：先 `CheckGraze` |
| HiScore 不涨 | `Hud_Update` 没被调用 | 检查 `Game_Update` |

---

## 📝 本章记的账

| 现象 | 原因 | 什么时候还 |
|------|------|-----------|
| HiScore 写死 100000，不保存 | 还没有文件读写 | 第 13 章存高分文件 |
| 星星是白方块 | 还没有 star.png | 主人随时可换（改 `DrawStars` 一行） |
| 关卡标题画在 HUD 层（严格说该在游戏层） | 图方便 | 出现时场上无弹，无影响 |
| Graze 加分是固定 500 | 原作会随关卡/难度变 | 主人可自行调 |
| 第 6 章记的「配色两处硬编码」还没还 | 本章没做 theme.h | 主人想统一可现在建 |

---

## 下一章

**米雅**

主人，现在这个游戏**看起来完整了**喵。

有仪表盘、有擦弹、有关卡标题、有一整关的流程。

**主人**

但只有一关。

**米雅**

对喵。而且这一关的所有东西 —— BOSS、对话、关卡标题、脚本 ——
现在都**硬编码在 `game.cpp` 里**。

想做第二关，难道要把 `game.cpp` 复制一份？

**主人**

……那肯定不对。

**米雅**

下一章我们把「一关」**数据化**：关卡号、背景、脚本、BOSS、标题、音乐 ——
全部变成一张表里的一行。

然后 —— **三关连成一游**：关卡结算、通关结局、Game Over、Continue。

主人做完下一章，就有一个**能从头玩到尾、能通关、能失败重来**的完整游戏了喵。

那时候，它就不再是「练习」，而是「**作品**」。

→ [第 11 章 三关成一游](11-三关流程.md)
