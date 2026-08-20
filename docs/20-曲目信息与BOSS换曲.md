# 第 20 章 完善四：一首曲子的三张名片 —— 曲目数据、开战事件与信息条交接

> 「音乐文件让耳朵听见，曲名和作者让玩家知道自己正在听谁喵。」

---

**主人**

道中与开场已经对齐。接下来在 BOSS 对话结束时直接写一句 `Sound_PlayBGM` 就行了吗？

**米雅**

能响，但先问两个问题：

- BOSS 模块应该知道每一关的音乐文件路径吗？
- HUD 应该每帧猜“是不是刚刚换曲”吗？

都不应该。关卡数据保存曲目资料；Boss 只在第 0 阶段开始时发出一次事件；Game 领取事件后换音乐并通知信息条。这样音频、流程和表现彼此知道得刚刚好。

本章把音乐文件、曲名和作者变成关卡数据。示例名称与路径都是占位，不替主人选择最终曲目。

---

## 本章动手地图

| 步骤 | 为了…… | 请主人现在做 |
|---|---|---|
| A | 一关同时描述道中曲与 BOSS 曲 | **改** `Src/Scene/stagedata.h/.cpp` |
| B | 显示正在播放的曲名与作者 | **新建** `Src/Hud/music_banner.h/.cpp` |
| C | 让信息条拥有完整生命周期 | **改** `Src/Scene/game.cpp` |
| D | 道中开始时同时显示曲目信息 | **改**第 19 章的 `BeginRoad` |
| E | 准确知道 BOSS 战何时开始 | **改** `Src/Gameplay/boss.h/.cpp` |
| F | 在唯一事件上换曲 | **改** `kPhaseBoss` |

> **开工前确认主人现在的状态**：道中 BGM 只在 `BeginRoad` 启动；BOSS 对话结束时会进入 `StartPhase(0)`。

---

## 0. 素材格式先确认

当前 `sound.cpp` 的 `LoadWavFile` 只接受 PCM WAV：

```cpp
out.format.wFormatTag == WAVE_FORMAT_PCM
```

因此：

- `Assets/Sounds/bgm_stage1.wav` 可以直接播放；
- `Assets/Sounds/tunetank-....mp3` 不能交给 `Sound_PlayBGM`；
- 新增 BOSS 曲时请使用 PCM WAV；
- 暂时没有独立曲目时，可先让多项数据指向同一个 `bgm_stage1.wav` 验证换曲流程。

音乐授权与最终曲目由你自己决定；教程只规定数据怎样接进程序。

> **文件格式属于播放能力，曲目选择属于主人作品的内容。两者不要混在一起。**

---

## 1. 把关卡音乐从一个路径扩成两份完整信息

修改：

- `Src/Scene/stagedata.h`
- `Src/Scene/stagedata.cpp`

**米雅**

先把“路径、曲名、作者”绑成一个结构，避免三张平行数组靠索引勉强对齐。然后 `StageInfo` 持有两份 `MusicInfo`：道中与 BOSS。

### 1.1 修改 `stagedata.h`

在 `StageInfo` 之前加入：

```cpp
struct MusicInfo
{
	const wchar_t* file;                           // 播放层使用的 PCM WAV 路径
	const wchar_t* title;                          // HUD 显示的曲名
	const wchar_t* author;                         // HUD 显示的作曲/编曲名
};
```

然后在 `StageInfo` 中找到：

```cpp
const wchar_t* bgm;
```

替换为：

```cpp
MusicInfo road_music;                         // 道中开始时使用
MusicInfo boss_music;                         // BOSS 第 0 阶段开始时使用
```

最终结构体应是：

```cpp
struct StageInfo
{
	const wchar_t* title_no;                      // “第一面”等编号文字
	const wchar_t* title_name;                    // 本关标题
	const wchar_t* bg_far;                        // 远景路径
	const wchar_t* bg_near;                       // 近景路径，可为空
	float scroll_far;                             // 远景滚动速度
	float scroll_near;                            // 近景滚动速度
	MusicInfo road_music;                         // 道中曲完整资料
	MusicInfo boss_music;                         // BOSS 曲完整资料
	const DialogueScript* opening;                // 开场对话，可为空
	const BossDef* boss;                          // 本关 BOSS 数据
};
```

### 1.2 修改 `stagedata.cpp` 的三关数据

搜索：

```cpp
static const StageInfo kStages[kStageCount]
```

把整个数组替换为：

```cpp
static const StageInfo kStages[kStageCount]{
	{                                                // 第 0 项：第一关
		L"第一面",                                    // 关卡编号文字
		L"月夜の巡礼 ～ Night Bird",                   // 关卡标题
		L"Assets/Images/bg_stage1.png",               // 远景路径
		L"Assets/Images/bg_cloud.png",                // 近景路径
		60.0f, 180.0f,                                // 远景与近景滚动速度
		{                                             // 第一关道中曲资料
			L"Assets/Sounds/bgm_stage1.wav",           // PCM WAV 路径
			L"【第一面道中曲名】",                       // 占位曲名
			L"【作曲者名】"                              // 占位作者
		},
		{                                             // 第一关 BOSS 曲资料
			L"Assets/Sounds/bgm_stage1.wav",           // 有独立 BOSS WAV 后替换
			L"【第一面 BOSS 曲名】",                    // 占位曲名
			L"【作曲者名】"                              // 占位作者
		},
		&kStage1OpeningScript,                       // 第一关开场对话
		&kStage1Boss                                 // 第一关 BOSS 数据
	},
	{                                                // 第 1 项：第二关
		L"第二面",                                    // 关卡编号文字
		L"霧の湖の封鎖線 ～ Lake Sider",               // 关卡标题
		L"Assets/Images/bg_stage2.png",               // 远景路径，发布前确认存在
		L"Assets/Images/bg_cloud.png",                // 近景路径
		90.0f, 240.0f,                                // 远景与近景滚动速度
		{                                             // 第二关道中曲资料
			L"Assets/Sounds/bgm_stage1.wav",           // 临时复用现有 PCM WAV
			L"【第二面道中曲名】",                       // 占位曲名
			L"【作曲者名】"                              // 占位作者
		},
		{                                             // 第二关 BOSS 曲资料
			L"Assets/Sounds/bgm_stage1.wav",           // 临时复用现有 PCM WAV
			L"【第二面 BOSS 曲名】",                    // 占位曲名
			L"【作曲者名】"                              // 占位作者
		},
		nullptr,                                     // 当前没有开场对话
		&kStage2Boss                                 // 第二关 BOSS 数据
	},
	{                                                // 第 2 项：最终关
		L"最終面",                                    // 关卡编号文字
		L"永夜の果て ～ Imperishable",                // 关卡标题
		L"Assets/Images/bg_stage3.png",               // 远景路径，发布前确认存在
		nullptr,                                     // 最终关当前没有近景
		140.0f, 0.0f,                                // 远景速度与停用的近景速度
		{                                             // 最终关道中曲资料
			L"Assets/Sounds/bgm_stage1.wav",           // 临时复用现有 PCM WAV
			L"【最終面道中曲名】",                       // 占位曲名
			L"【作曲者名】"                              // 占位作者
		},
		{                                             // 最终 BOSS 曲资料
			L"Assets/Sounds/bgm_stage1.wav",           // 临时复用现有 PCM WAV
			L"【最終 BOSS 曲名】",                      // 占位曲名
			L"【作曲者名】"                              // 占位作者
		},
		nullptr,                                     // 当前没有开场对话
		&kStage3Boss                                 // 最终关 BOSS 数据
	},
};
```

先用现有 WAV 让流程编译运行。之后替换 `file/title/author` 三项即可，不需要改 `game.cpp`。

每一关的数据按这个顺序读，不要把两组大括号当成“神秘的六行文字”：

```text
关卡标题与背景
→ 两个滚动速度
→ { 道中 WAV, 道中曲名, 道中作者 }
→ { BOSS WAV, BOSS 曲名, BOSS 作者 }
→ 开场对话
→ BOSS 定义
```

一次只改一关并编译。如果提示“初始化值过多/过少”，优先对照 `StageInfo` 的字段顺序和这一关的两层音乐大括号。

---

## 2. 新建曲目信息条模块

新建：

```text
Src/Hud/music_banner.h
Src/Hud/music_banner.cpp
```

并把它们加入 Visual Studio 的 `Src/Hud` 筛选器。若工程的附加包含目录还没有 `Src/Hud`，调用处使用 `../Hud/music_banner.h`；当前 `game.cpp` 已经用同样方式包含 `hud.h`。

### 2.0 先理解为什么要同时保留 Current 与 Outgoing

如果信息条只有一个实例，换曲时把旧文字直接换成新文字，就无法同时画“旧条正在离开”和“新条正在进入”。

```text
g_Current    新曲：左侧外 → 固定位置
g_Outgoing   旧曲：固定位置 → 右侧外
```

两者不是两个长期常驻 HUD，而是一次交接所需的两份短期状态。

### 2.1 `music_banner.h`

```cpp
#pragma once                                      // 防止头文件重复包含

void MusicBanner_Initialize();                    // 加载白图并清空两条状态
void MusicBanner_Finalize();                      // 释放白图并清空状态
void MusicBanner_Update(float delta_time);        // 推进入场和退场计时
void MusicBanner_Draw();                          // 在 HUD 上方绘制两条状态

// 新信息从左侧飞入；已有信息会同时向右飞出。
void MusicBanner_Show(                            // 宣布新的当前曲目信息
	const wchar_t* title,                           // 要显示的曲名
	const wchar_t* author);                         // 要显示的作者
void MusicBanner_Clear();                         // 黑场换关时直接清空旧信息
```

### 2.2 `music_banner.cpp`

```cpp
#include "music_banner.h"                        // 本模块公开声明
#include "font.h"                                // 绘制曲名、作者与 MUSIC 标签
#include "sprite.h"                              // 绘制信息条底板
#include "textureManager.h"                      // 加载共享白图
#include "direct3d.h"                            // SCREEN_WIDTH
#include <DirectXMath.h>                          // XMFLOAT4 颜色
#include <algorithm>                              // std::clamp / std::min

using namespace DirectX;                         // 简写 XMFLOAT4

namespace                                         // 实现细节只在本 cpp 可见
{
	struct Banner                                   // 一条曲目信息的动画状态
	{
		const wchar_t* title{ nullptr };             // StageData 中长期有效的曲名指针
		const wchar_t* author{ nullptr };            // StageData 中长期有效的作者指针
		float timer{ 0.0f };                         // 进入或退出经过的秒数
		bool active{ false };                        // false 时不更新也不绘制
	};

	Banner g_Current{};                             // 正在进入或停留的新信息
	Banner g_Outgoing{};                            // 切曲时向右飞出的旧信息
	int g_WhiteTexture{ TEXTURE_INVALID_ID };        // 底板使用的共享白图

	constexpr float kEnterSeconds{ 0.52f };          // 新条飞入用时
	constexpr float kExitSeconds{ 0.42f };           // 旧条飞出用时
	constexpr float kStartX{ -760.0f };              // 新条起点在屏幕左侧外
	constexpr float kHoldX{ 990.0f };                // 进入后停在右侧 HUD 上方
	constexpr float kY{ 30.0f };                     // 信息条顶部 Y
	constexpr float kWidth{ 760.0f };                // 信息条宽度
	constexpr float kHeight{ 82.0f };                // 信息条高度

	float EaseOutCubic(float t)
	{
		t = std::clamp(t, 0.0f, 1.0f);              // 进度只能在 0~1
		const float inv = 1.0f - t;                 // 计算剩余进度
		return 1.0f - inv * inv * inv;              // 开始快、接近终点时减速
	}

	float EaseInCubic(float t)
	{
		t = std::clamp(t, 0.0f, 1.0f);              // 进度只能在 0~1
		return t * t * t;                            // 开始慢、离开时加速
	}

	void DrawBanner(const Banner& banner, float x, float alpha)
	{
		if (!banner.active) return;                  // 空状态不提交绘制

		Sprite_Draw(                                 // 第一层：深色总底板
			g_WhiteTexture,                           // 使用白图染色
			x, kY,                                    // 本帧动画 X 与固定 Y
			kWidth, kHeight,                          // 信息条宽高
			XMFLOAT4{ 0.035f, 0.035f, 0.09f, 0.90f * alpha });

		Sprite_Draw(                                 // 第二层：左侧强调色条
			g_WhiteTexture,                           // 仍复用白图
			x, kY,                                    // 贴住总底板左边
			7.0f, kHeight,                            // 窄条宽度与总高度
			XMFLOAT4{ 0.85f, 0.45f, 1.0f, alpha });

		Font_Draw(                                   // 第三层：栏目标签
			L"MUSIC",                                // 固定文字
			x + 28.0f, kY + 10.0f,                   // 底板内边距
			18.0f,                                    // 小字号
			XMFLOAT4{ 0.65f, 0.68f, 0.86f, alpha });

		Font_Draw(                                   // 第四层：当前曲名
			banner.title ? banner.title : L"",        // 空指针安全降级为空文字
			x + 120.0f, kY + 7.0f,                   // 曲名位置
			28.0f,                                    // 曲名字号
			XMFLOAT4{ 1.0f, 0.96f, 1.0f, alpha });

		Font_Draw(                                   // 第五层：作者信息
			banner.author ? banner.author : L"",      // 空指针安全降级
			x + 122.0f, kY + 45.0f,                  // 位于曲名下方
			20.0f,                                    // 作者字号更小
			XMFLOAT4{ 0.72f, 0.75f, 0.9f, alpha });
	}
}

void MusicBanner_Initialize()
{
	g_WhiteTexture = Texture_Load(L"Assets/Images/white.png"); // 领取白图引用
	g_Current = Banner{};                          // 清空新条状态
	g_Outgoing = Banner{};                         // 清空旧条状态
}

void MusicBanner_Finalize()
{
	Texture_Release(g_WhiteTexture);                // 归还本模块白图引用
	g_WhiteTexture = TEXTURE_INVALID_ID;            // 清空失效编号
	g_Current = Banner{};                          // 丢弃当前信息
	g_Outgoing = Banner{};                         // 丢弃退场信息
}

void MusicBanner_Show(const wchar_t* title, const wchar_t* author)
{
	if (g_Current.active) {                         // 已有曲目信息正在显示
		g_Outgoing = g_Current;                     // 复制为独立的退场状态
		g_Outgoing.timer = 0.0f;                    // 退场动画从 0 秒开始
	}

	g_Current.title = title;                       // 新曲名来自长期有效的 StageData
	g_Current.author = author;                     // 保存新作者指针
	g_Current.timer = 0.0f;                        // 入场动画从 0 秒开始
	g_Current.active = true;                       // 允许更新和绘制
}

void MusicBanner_Clear()
{
	g_Current = Banner{};                          // 黑场换关时无需播放退场
	g_Outgoing = Banner{};                         // 同时清掉可能尚未完成的旧条
}

void MusicBanner_Update(float delta_time)
{
	if (g_Current.active                            // 当前条确实存在
		&& g_Current.timer < kEnterSeconds) {        // 且尚未完成入场
		g_Current.timer = std::min(                  // 推进但不越过总时长
			g_Current.timer + delta_time,             // 加上本帧真实时间
			kEnterSeconds);                           // 上限固定在入场终点
	}

	if (g_Outgoing.active) {                        // 旧条正在退场
		g_Outgoing.timer += delta_time;              // 推进退场时间
		if (g_Outgoing.timer >= kExitSeconds) {      // 已经飞出完成
			g_Outgoing = Banner{};                    // 清空，不再更新绘制
		}
	}
}

void MusicBanner_Draw()
{
	if (g_Outgoing.active) {                        // 先画离开的旧条
		const float t = g_Outgoing.timer / kExitSeconds; // 退场 0~1 进度
		const float eased = EaseInCubic(t);          // 越离开越快
		const float x = kHoldX +                     // 从固定停留点出发
			(SCREEN_WIDTH + 40.0f - kHoldX) * eased;  // 移到屏幕右侧外
		DrawBanner(g_Outgoing, x, 1.0f - t);         // 同时逐渐透明
	}

	if (g_Current.active) {                         // 再画进入或停留的新条
		const float t = g_Current.timer / kEnterSeconds; // 入场 0~1 进度
		const float eased = EaseOutCubic(t);         // 接近终点时减速
		const float x = kStartX +                    // 从屏幕左侧外出发
			(kHoldX - kStartX) * eased;               // 移到固定停留点
		DrawBanner(g_Current, x, t);                 // 入场时逐渐显现
	}
}
```

信息条进入后会停在右侧 HUD 上方，直到下一首曲子开始。切换时：

```text
旧条：当前位置 → 屏幕右侧外
新条：屏幕左侧外 → 固定位置
```

两者在同一段时间内同时更新和绘制。

### ✅ 小检查点 A

先把新文件加入工程并只调用 `MusicBanner_Show(L"TEST", L"AUTHOR")`。确认新条能从左飞到固定位置，再调用第二次，确认旧条和新条同时存在。单独验证模块后再接音乐事件。

---

## 3. 把信息条接入 Game 生命周期

只修改 `Src/Scene/game.cpp`。

### 3.1 include

在现有：

```cpp
#include "../Hud/hud.h"
```

之后加入：

```cpp
#include "../Hud/music_banner.h" // Game 负责把流程事件传给曲目信息条
```

### 3.2 Initialize / Finalize

在 `Game_Initialize` 的：

```cpp
Hud_Initialize();
```

之后加入：

```cpp
MusicBanner_Initialize();         // HUD 就绪后初始化曲目信息条
```

在 `Game_Finalize` 的：

```cpp
Hud_Finalize();
```

之前加入：

```cpp
MusicBanner_Finalize();           // HUD 释放前归还信息条白图
```

### 3.3 Update

在 `Game_Update` 的“永远在跑的层”中，`Hud_Update(delta_time);` 后加入：

```cpp
MusicBanner_Update(delta_time);   // 只在未暂停的游戏帧推进进退场
```

因为暂停分支在这之前已经 `return`，暂停时信息条也会冻结。

### 3.4 Draw

在 `Game_Draw` 中找到：

```cpp
Hud_Draw();
```

紧接着加入：

```cpp
MusicBanner_Draw();               // HUD 之后、暂停遮罩之前绘制
```

信息条会压在 HUD 之上，但仍会被后面的暂停遮罩盖住。

### 3.5 黑场换关时清掉已经停止的旧信息

第 19 章的 `SetupStage` 会在黑场调用 `Sound_StopBGM()`。紧接着加入：

```cpp
MusicBanner_Clear();              // 黑场已换关，不需要在新对话上显示旧曲
```

这样上一关 BOSS 曲已经停止后，不会在下一关开场对话期间仍显示旧曲名。BOSS 战内的道中曲→BOSS 曲切换仍使用 `MusicBanner_Show`，所以旧出新入动画不受影响。

---

## 4. 道中开始时显示道中曲

仍在 `game.cpp`，搜索第 19 章新增的：

```cpp
static void BeginRoad()
```

把里面原来的：

```cpp
Sound_PlayBGM(info->bgm);
```

替换为：

```cpp
Sound_PlayBGM(info->road_music.file);             // 道中零点播放配置的 WAV
MusicBanner_Show(                                 // 同一时刻宣布曲目信息
	info->road_music.title,                         // 显示道中曲名
	info->road_music.author);                       // 显示作者
```

其他 `Stage_Start`、`Hud_ShowStageTitle` 和状态切换保持原位置。

---

## 5. 让 Boss 模块发出“一次性开战事件”

不能在 `game.cpp` 里猜“对话是不是刚结束”。真正知道何时从 `kBossPreTalk` 进入 `kBossFight` 的是 `boss.cpp`，所以由它发一个只能领取一次的事件。

**主人**

为什么叫 `Take`，不叫 `IsBattleStarted`？

**米雅**

`Is...` 听起来像一个持续状态：战斗开始后每帧都可能为 true。这里需要的是一封只收一次的信。`Take` 返回 true 后立刻清掉事件，调用方不会每帧重新播放 BOSS 曲。

```text
Boss：第 0 阶段开始 → 投递事件
Game：下一行领取事件 → 换曲并显示信息条
再次领取 → false
```

修改：

- `Src/Gameplay/boss.h`
- `Src/Gameplay/boss.cpp`

### 5.1 `boss.h`

在查询接口后加入：

```cpp
// BOSS 第 0 阶段刚开始时返回 true 一次，领取后自动清除。
bool Boss_TakeBattleStarted(); // true 不是持续状态，而是一次性事件
```

### 5.2 `boss.cpp` 增加事件变量

在：

```cpp
static float g_BonusPopTimer{ 0.0f };
```

附近加入：

```cpp
static bool g_BattleStartedEvent{ false }; // 尚未被 Game 领取的开战通知
```

### 5.3 在 `Boss_Start` 重置

在 `Boss_Start` 中加入：

```cpp
g_BattleStartedEvent = false;     // 新 BOSS 不能继承上一场未领取事件
```

### 5.4 第 0 阶段开始时发出

在 `StartPhase(int phase)` 的末尾加入：

```cpp
if (phase == 0) {
	g_BattleStartedEvent = true;    // 只由第一阶段投递一次换曲通知
}
```

后续符卡 `phase == 1/2/...` 不会重复触发 BOSS 换曲。

### 5.5 实现领取函数

放在 `Boss_InBattle()` 等查询函数后：

```cpp
bool Boss_TakeBattleStarted()
{
	if (!g_BattleStartedEvent) return false;        // 没有待领取事件
	g_BattleStartedEvent = false;                   // 领取时立刻消费
	return true;                                    // 这一帧通知 Game 执行动作
}
```

在 `Boss_ForceEnd` 中也加入：

```cpp
g_BattleStartedEvent = false;     // 强制结束时丢弃尚未领取的旧事件
```

避免中途回标题后留下旧事件。

---

## 6. BOSS 对话结束、战斗开始时换曲

回到 `Src/Scene/game.cpp`。

在 `case kPhaseBoss` 中，紧接着：

```cpp
Boss_Update(delta_time);
```

加入：

```cpp
if (Boss_TakeBattleStarted()) {
	const StageInfo* info =                        // 取得当前关 BOSS 曲资料
		StageData_Get(g_CurrentStage);
	Sound_PlayBGM(info->boss_music.file);           // 从曲首播放 BOSS WAV
	MusicBanner_Show(                               // 同时开始新旧信息条交接
		info->boss_music.title,                      // 新条显示 BOSS 曲名
		info->boss_music.author);                    // 新条显示作者
}
```

最终顺序是：

```cpp
case kPhaseBoss:
	Boss_Update(delta_time);                        // 可能在本帧投递开战事件

	if (Boss_TakeBattleStarted()) {
		const StageInfo* info =                      // 领取后查询本关数据
			StageData_Get(g_CurrentStage);
		Sound_PlayBGM(info->boss_music.file);         // 播放 BOSS 曲
		MusicBanner_Show(
			info->boss_music.title,                    // 显示曲名
			info->boss_music.author);                  // 显示作者
	}

	if (Boss_IsFinished()) {
		// 原有结算代码……
	}
	break;
```

`Boss_Update` 在对话淡出完成时调用 `StartPhase(0)`，事件随即变成 true；紧接着 `game.cpp` 领取事件、切曲并启动信息条。这一拍不会提前到对话中。

---

## 7. 验证“旧出新入”而不是两条叠在一起

为了快速测试，可以暂时让 `boss_music.file` 仍指向 `bgm_stage1.wav`，但曲名写成明显不同的字符串。

运行第一关：

1. 开场对话结束，道中曲信息从屏幕左侧飞入右上方；
2. 道中结束，信息条保持不动；
3. BOSS 入场和对话期间，道中曲继续；
4. 对话完全结束，BOSS 曲从开头播放；
5. 旧道中曲信息向右飞出；
6. 新 BOSS 曲信息同时从左飞入；
7. 不会出现旧条突然消失一帧后新条才开始移动。

---

## 🐉 妖怪战：复读妖·每帧开战

> **复读妖·每帧开战** 把“BOSS 正在战斗”误当成“BOSS 刚刚开战”。
>
> 「只要 `Boss_InBattle()` 为 true，我每帧都让 `Sound_PlayBGM` 销毁并重建 Voice。
>
> 玩家听见的不是音乐，而是同一个开头音节被每秒重播几十次；信息条也永远停在入场第一帧。」

**主人**

持续状态适合回答“现在能不能碰撞”，一次事件才适合触发“播放一首曲子”。

**米雅**

正解喵。凡是“只做一次”的副作用，都不要直接挂在持续为真的条件上。

> **🐉 复读妖·每帧开战** 认输
>
> 「事件被 `Take` 走后立刻清空，我只剩唯一一帧可以行动了。」

---

## 概念小抄

| 概念 | 一句话记忆 |
|---|---|
| 组合数据 | 路径、曲名、作者属于同一首曲，应放在同一结构中 |
| 内容与能力 | 教程接入 WAV 数据，不替主人选择最终音乐 |
| Current / Outgoing | 两份短期状态让新旧信息能同时交接 |
| 缓动 | 0~1 进度经过函数变形，只改变运动感觉，不改变起终点 |
| 持续状态 | 回答“现在是否在战斗”，可能连续多帧为 true |
| 一次性事件 | 回答“这一帧是否刚开始”，领取后自动清除 |
| 事件所有者 | 真正知道 `StartPhase(0)` 的 Boss 负责投递 |
| 副作用接收者 | Game 领取后负责播放音乐与通知 HUD |
| 指针生命周期 | Banner 只保存 StageData 的长期字符串，不能指向局部数组 |

---

## 本章检查点

- [ ] `StageInfo` 同时保存 `road_music` 和 `boss_music`
- [ ] 每份音乐数据都包含 WAV 路径、显示曲名和作者
- [ ] 没有把当前不支持的 MP3 路径直接传给 `Sound_PlayBGM`
- [ ] 道中 BGM 启动时，道中曲信息从屏幕左侧飞入
- [ ] 信息条进入后停在右侧 HUD 上方，不遮挡弹幕区
- [ ] BOSS 入场和战前对话期间仍播放道中曲
- [ ] BOSS 第 0 阶段真正开始时才切换 BOSS 曲
- [ ] `Boss_TakeBattleStarted` 每场 BOSS 只返回一次 true
- [ ] 换曲时旧条飞出的同时，新条飞入
- [ ] 暂停时 BGM 与信息条动画同时冻结，恢复后继续
- [ ] 换关时上一关 BOSS 曲在黑场停止，新关道中曲等开场对话结束才开始

---

## 📝 本章记的账

| 暂时保留的东西 | 为什么现在保留 | 什么时候处理 |
|---|---|---|
| 多项音乐暂时指向同一个 WAV | 先验证流程、事件和信息条 | 主人准备独立 PCM WAV 后只换数据 |
| 曲名与作者是字符串指针 | StageData 在程序期间一直有效 | 若运行时动态加载元数据，再改为拥有字符串 |
| 信息条一直停留到下一次换曲 | 满足当前“常驻上方”的需求 | 需要自动隐藏时给 Current 增加 Hold/Exit 状态 |
| `MUSIC` 标签与配色固定 | 先建立组件结构 | 后续统一 HUD 皮肤时集中修改 DrawBanner |

---

## 下一章

**主人**

音乐的交接有一次性事件了。BOSS 从非符切到符卡时，也需要一个只播放一次的立绘演出。

**米雅**

下一章会复用同样的思想：阶段数据只提供立绘路径；Boss 状态机在进入符卡时启动 Cut-in；覆盖层独立绘制。我们还会专门处理“演出遮住画面时，弹幕计时是否还在偷偷推进”。

→ [第 21 章 BOSS 符卡立绘](21-BOSS符卡立绘.md)
