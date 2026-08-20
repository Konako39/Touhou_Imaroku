# 第 21 章 完善五：符卡前的一次亮相 —— BOSS 立绘渐入、停留与退出

> 「演出遮住了玩家的眼睛，就要替玩家把战斗的秒表也按住喵。」

---

**主人**

符卡切换时，我想让 BOSS 大立绘从右边进来，停一会儿再退出。直接在 `Boss_Draw` 里看 `spell_name` 不为空就画，可以吗？

**米雅**

那会在整个符卡期间每帧都画立绘，永远不会退出。演出和音乐信息条一样，需要自己的状态与时间：

```text
未播放 → 渐入 → 停留 → 渐出 → 未播放
```

而且它遮挡战场时，BOSS 若在下面继续游走、计时和发弹，立绘退出的一刻玩家会突然面对已经展开的弹幕。本章因此同时处理表现状态和战斗冻结。

---

## 本章动手地图

| 步骤 | 为了…… | 请主人现在做 |
|---|---|---|
| A | 战斗小图与符卡大立绘各用各的素材 | **改** `boss.h` 与 `stagedata.cpp` |
| B | 让覆盖层拥有独立绘制顺序 | 在 `boss.h` 声明 `Boss_DrawOverlay` |
| C | 记录 Cut-in 的纹理、阶段和时间 | **改** `boss.cpp` 状态区 |
| D | 只在符卡阶段启动演出 | **改** `StartPhase` |
| E | 演出期间冻结符卡计时和弹幕 | **改** `Boss_Update` |
| F | 等比例绘制进入、停留和退出 | 实现 `Boss_DrawOverlay` |
| G | 放到 HUD 后、暂停前 | **改** `game.cpp` 绘制顺序 |

> **开工前确认主人现在的状态**：第 20 章已经能在 `StartPhase(0)` 投递一次开战事件；第 17 章已经有按源图比例计算宽度的经验。

---

## 1. 给 `BossDef` 增加符卡立绘文件

修改：

- `Src/Gameplay/boss.h`
- `Src/Scene/stagedata.cpp`

**米雅**

战斗小图和宣言立绘用途不同，不能让一张大人形图既承担弹幕区机体又承担全屏演出。`BossDef` 只保存路径，具体怎样进退仍由 Boss 模块统一实现。

### 1.1 修改 `boss.h`

搜索：

```cpp
struct BossDef {
```

在 `texture_file` 后加入：

```cpp
	const wchar_t* cutin_file; // 符卡宣言大立绘路径；nullptr 表示关闭演出
```

最终开头应是：

```cpp
struct BossDef
{
	const wchar_t* name;                          // BOSS 显示名
	const wchar_t* texture_file;                  // 弹幕区中的战斗小图
	const wchar_t* cutin_file;                    // 符卡宣言大立绘，可为空
	float size;                                   // 战斗小图的显示高度
	// 后续字段保持原样……
```

### 1.2 修改三份 BOSS 数据

打开 `Src/Scene/stagedata.cpp`。

三份 `BossDef` 原本都是：

```cpp
L"BOSS 名", L"战斗贴图", 128.0f,
```

在战斗贴图与 `128.0f` 之间加入立绘路径。例如第一关改成：

```cpp
static const BossDef kStage1Boss{
	L"夜雀",                                      // BOSS 名称
	L"Assets/Images/Character/1DBOSS_EMO/emo_jiti.png", // 战斗小图
	L"Assets/Images/Character/1DBOSS_EMO/emo_Normal.png", // 符卡大立绘
	128.0f,                                        // 战斗小图显示高度
	kStage1BossPhases, 3,                          // 阶段数组与阶段数
	&kStage1PreScript, &kStage1PostScript,         // 战前与战后对话
};
```

第二、三关先同样使用 `emo_Normal.png` 也能跑通。准备好各自立绘后，只替换 `cutin_file`，不要改演出代码。

---

## 2. 声明独立的覆盖层绘制接口

仍在 `boss.h`，在：

```cpp
void Boss_Draw();
```

后加入：

```cpp
void Boss_DrawOverlay(); // 符卡覆盖层：世界和 HUD 之后、暂停之前绘制
```

战斗小机体仍由 `Boss_Draw` 负责。大立绘单独画，才能在 `game.cpp` 中放到正确图层。

---

## 3. 在 `boss.cpp` 建立 Cut-in 状态

修改 `Src/Gameplay/boss.cpp`。

Cut-in 不单独写枚举也能表示阶段：`g_CutinTime` 落在哪个时间区间，就属于渐入、停留或渐出。总时长表示“不在播放”。

### 3.1 include

加入：

```cpp
#include "direct3d.h"           // SCREEN_WIDTH / SCREEN_HEIGHT
#include <algorithm>             // std::min 推进计时，std::clamp 限制进度
```

如果第 17 章已经加入 `<algorithm>`，不要重复写第二次。

### 3.2 新增纹理和计时变量

在：

```cpp
static int g_TexId{ TEXTURE_INVALID_ID };
static int g_TexWhite{ TEXTURE_INVALID_ID };
```

后加入：

```cpp
static int g_CutinTex{ TEXTURE_INVALID_ID };       // 当前 BOSS 的符卡大立绘

static constexpr float kCutinInSeconds{ 0.35f };   // 从右侧进入所需秒数
static constexpr float kCutinHoldSeconds{ 0.75f }; // 完全显示的停留秒数
static constexpr float kCutinOutSeconds{ 0.45f };  // 向右退出所需秒数
static constexpr float kCutinTotal{
	kCutinInSeconds                                 // 总时长 = 进入
	+ kCutinHoldSeconds                            // + 停留
	+ kCutinOutSeconds                             // + 退出
};

static float g_CutinTime{ kCutinTotal };           // 等于总时长表示当前不播放
```

### 3.3 增加查询函数

放在 `ResetFireTimers` 之前：

```cpp
static bool Cutin_IsActive()
{
	return g_CutinTex != TEXTURE_INVALID_ID         // 必须有可用立绘
		&& g_CutinTime < kCutinTotal;                // 且时间尚未走到结尾
}
```

---

## 4. 加载与释放立绘纹理

### 4.1 `Boss_Start`

在：

```cpp
g_TexId = Texture_Load(def->texture_file);
g_TexWhite = Texture_Load(L"Assets/Images/white.png");
```

后加入：

```cpp
g_CutinTex = def->cutin_file                      // 数据是否提供立绘路径
	? Texture_Load(def->cutin_file)                // 有路径就加载并持有引用
	: TEXTURE_INVALID_ID;                          // 无路径则安全关闭演出
g_CutinTime = kCutinTotal;                        // Start 时尚未进入任何符卡
```

`cutin_file == nullptr` 时演出自动关闭，不会崩溃。

### 4.2 `Boss_ForceEnd`

把纹理释放部分改成：

```cpp
Texture_Release(g_TexId);
Texture_Release(g_TexWhite);
Texture_Release(g_CutinTex);
g_TexId = TEXTURE_INVALID_ID;                     // 清空战斗小图编号
g_TexWhite = TEXTURE_INVALID_ID;                  // 清空白图编号
g_CutinTex = TEXTURE_INVALID_ID;                  // 清空大立绘编号
g_CutinTime = kCutinTotal;                        // 强制结束任何未完成演出
```

后面的状态与 `g_Def` 清理保持原样。

### ✅ 小检查点 A

先只完成数据、加载与释放：进入一场 BOSS 战确认 `g_CutinTex` 有效，强制结束后回到 `TEXTURE_INVALID_ID`。此时 Cut-in 尚未播放是正常的。

---

## 5. 只有进入符卡时才启动 Cut-in

搜索：

```cpp
static void StartPhase(int phase)
```

当前函数一开始无条件：

```cpp
Sfx_Play(kSfxSpell);
```

删除这行。非符卡不应该播放符卡宣言音效。

然后在函数完成 `g_Phase = phase;`、HP/计时器/节拍器重置后加入：

```cpp
	const BossPhase& next_phase = g_Def->phases[phase];
	if (next_phase.spell_name                       // 当前阶段确实是符卡
		&& g_CutinTex != TEXTURE_INVALID_ID) {       // 而且立绘加载成功
		Sfx_Play(kSfxSpell);                         // 只在这里播放符卡音效
		g_CutinTime = 0.0f;                         // 从渐入区间起点开始
	}
	else {                                          // 非符卡或没有大立绘
		g_CutinTime = kCutinTotal;                   // 直接保持演出关闭
	}
```

第 20 章加入的开战事件仍保留在函数末尾：

```cpp
if (phase == 0) {
	g_BattleStartedEvent = true;
}
```

完整逻辑是：

- 第 0 阶段若为非符：不播放立绘，但仍发出 BOSS 开战/换曲事件；
- 后续 `spell_name != nullptr` 的阶段：播放符卡音效并把 Cut-in 计时清零；
- `spell_name == nullptr`：直接开始，不播大立绘。

---

## 6. 推进 Cut-in，但遮挡时不推进弹幕阶段

### 6.1 顶层推进 Cut-in 时间

在 `Boss_Update` 开头已有：

```cpp
g_Timer += dt;
```

紧接着加入：

```cpp
if (Cutin_IsActive()) {
	g_CutinTime = std::min(                        // 推进但不超过总时长
		g_CutinTime + dt,                           // 加上本帧真实时间
		kCutinTotal);                               // 到终点后自动视为不活跃
}
```

### 6.2 冻结 `kBossFight` 的阶段逻辑

在：

```cpp
case kBossFight:
{
```

紧接着加入：

```cpp
	if (Cutin_IsActive()) {
		break;                       // 不推进 PhaseTime、不游走、不调用 pattern
	}
```

最终结构应是：

```cpp
case kBossFight:
{
	if (Cutin_IsActive()) {                        // 演出仍遮挡战场
		break;                                      // 本帧冻结整个阶段逻辑
	}

	g_PhaseTime += dt;                             // 演出结束后才从 0 开始计时
	UpdateWander(dt);                              // BOSS 才恢复移动
	g_Def->phases[g_Phase].pattern(                // 弹幕回调才获得第一帧 dt
		g_X, g_Y, g_PhaseTime, dt);
	// 原有超时判断……
	break;
}
```

这样大立绘完全退出后，`g_PhaseTime` 才从 0 开始，第一拍弹幕不会藏在立绘下面。

### ✅ 小检查点 B

进入符卡后在监视窗口观察：`g_CutinTime` 增长时 `g_PhaseTime` 保持 0；前者到 `kCutinTotal` 后，后者才开始增加。

---

## 7. 实现右侧渐入、停留和退出

在 `boss.cpp` 中，把下面完整函数放在 `Boss_Draw` 之后、`Boss_GetCollision` 之前：

```cpp
void Boss_DrawOverlay()
{
	if (!Cutin_IsActive()) return;                  // 没在演出时不提交任何绘制
	if (!g_Def) return;                             // BOSS 数据无效时安全退出

	const BossPhase& phase = g_Def->phases[g_Phase]; // 读取当前阶段数据
	if (!phase.spell_name) return;                  // 非符卡不画宣言立绘

	float alpha = 1.0f;                             // 本帧立绘和遮罩透明度
	float x = 0.0f;                                 // 本帧立绘左上角 X

	const DirectX::XMUINT2 tex_size =               // 读取大立绘源图尺寸
		Texture_GetSize(g_CutinTex);
	if (tex_size.y == 0) return;                    // 防止计算宽高比时除零

	const float draw_h = 820.0f;                    // 统一用显示高度控制立绘大小
	const float draw_w = draw_h                     // 依据源图宽高比反求宽度
		* static_cast<float>(tex_size.x)
		/ static_cast<float>(tex_size.y);
	const float hold_x =                            // 完全进入后的停留 X
		SCREEN_WIDTH - draw_w - 110.0f;
	const float outside_x = SCREEN_WIDTH + 40.0f;   // 完全位于屏幕右侧外
	const float y = SCREEN_HEIGHT - draw_h + 40.0f; // 让人物底部靠近屏幕底边

	if (g_CutinTime < kCutinInSeconds) {            // 区间一：从右侧渐入
		float t = g_CutinTime / kCutinInSeconds;     // 换成 0~1 入场进度
		t = std::clamp(t, 0.0f, 1.0f);              // 限制合法范围
		const float eased = 1.0f                     // EaseOut：开始快、末尾慢
			- (1.0f - t) * (1.0f - t) * (1.0f - t);
		alpha = t;                                   // 进入同时从透明变不透明
		x = outside_x +                              // 从屏幕外出发
			(hold_x - outside_x) * eased;             // 移到停留位置
	}
	else if (g_CutinTime <                          // 区间二：完全停留
		kCutinInSeconds + kCutinHoldSeconds) {
		alpha = 1.0f;                                // 保持完全不透明
		x = hold_x;                                  // 保持固定位置
	}
	else {                                          // 区间三：向右渐出
		float t =                                    // 只计算退出区间内的进度
			(g_CutinTime - kCutinInSeconds - kCutinHoldSeconds) /
			kCutinOutSeconds;
		t = std::clamp(t, 0.0f, 1.0f);              // 限制到 0~1
		alpha = 1.0f - t;                            // 退出同时逐渐透明
		x = hold_x +                                 // 从停留点出发
			(outside_x - hold_x) * (t * t * t);       // EaseIn 加速飞向右侧外
	}

	// 压暗战场，让立绘和符卡名清楚；强度保持轻，不完全遮住画面。
	Sprite_Draw(                                    // 第一层：轻微压暗战场
		g_TexWhite,                                 // 复用 BOSS 持有的白图
		0.0f, 0.0f,                                 // 从窗口左上角开始
		SCREEN_WIDTH, SCREEN_HEIGHT,                 // 覆盖整个窗口
		DirectX::XMFLOAT4{ 0.02f, 0.015f, 0.05f, 0.26f * alpha });

	// 保留原始宽高比，不把人形立绘压成正方形。
	Sprite_Draw(                                    // 第二层：符卡大立绘
		g_CutinTex,                                 // 当前 BOSS 的 cutin_file
		x, y,                                       // 本帧动画位置
		draw_w, draw_h,                             // 保持源图宽高比
		DirectX::XMFLOAT4{ 1.0f, 1.0f, 1.0f, alpha });

	Font_Draw(                                      // 第三层：当前符卡名
		phase.spell_name,                           // 数据中的符卡名称
		PLAYFIELD_LEFT + 80.0f,                    // 放在弹幕区左侧
		PLAYFIELD_CENTER_Y - 40.0f,                // 垂直接近中央
		40.0f,                                      // 符卡名字号
		DirectX::XMFLOAT4{ 1.0f, 0.88f, 0.45f, alpha });
}
```

这里使用纹理真实宽高计算 `draw_w`。即使换成另一张 1024×1536 立绘，也不会被压扁。

### ✅ 小检查点 C

暂时把三段时长各放大到 2 秒，分别观察进入、停留、退出区间。确认方向和透明度正确后再恢复教程占位值，这比盯着 0.35 秒猜状态容易。

---

## 8. 把覆盖层放到正确绘制位置

修改 `Src/Scene/game.cpp`。

在 `Game_Draw` 中找到：

```cpp
Hud_Draw();
MusicBanner_Draw();
```

在它们之后、暂停菜单之前加入：

```cpp
Boss_DrawOverlay();             // HUD 与曲目信息之后、暂停菜单之前
```

最终大致顺序是：

```text
背景 → 世界对象/BOSS小机体 → 弹幕/爆炸 → 对话 → 边框/HUD
→ 曲目信息 → 符卡立绘覆盖层 → 暂停菜单 → 全局转场黑幕
```

全局转场由 `Application_Draw` 最后绘制，因此仍能遮住符卡立绘。

---

## 🐉 妖怪战：帷幕妖·幕后开火

> **帷幕妖·幕后开火** 躲在大立绘后面转动 `g_PhaseTime`。
>
> 「主人看见的是宣言和角色立绘，我看见的却是 Pattern 已经被调用四十多帧。
>
> 等演出退出，第一轮弹早已飞到屏幕中央；倒计时也白白少了一秒半。」

**主人**

只禁止 Draw 还不够，真正需要冻结的是阶段 Update。

**米雅**

没错喵。遮住表现不等于暂停逻辑。`Cutin_IsActive()` 必须在增加 `g_PhaseTime`、移动 BOSS 和调用 Pattern 之前拦住整个战斗分支。

> **🐉 帷幕妖·幕后开火** 认输
>
> 「演出时间仍前进，战斗时间却停在 0……两只秒表终于被主人分开了。」

---

## 概念小抄

| 概念 | 一句话记忆 |
|---|---|
| Cut-in 状态 | 一只计时器落在进入、停留、退出三个区间之一 |
| 哨兵时间 | `g_CutinTime == kCutinTotal` 表示当前没有演出 |
| 条件启动 | 只有 `spell_name` 非空且立绘有效时才从 0 开始 |
| 双时钟 | 演出时间继续推进，符卡战斗时间保持冻结 |
| 覆盖层接口 | 大立绘与战斗小图分开 Draw，才能控制图层顺序 |
| 宽高比 | 固定显示高度，再用源宽/源高计算显示宽度 |
| 安全降级 | `cutin_file == nullptr` 时直接跳过演出，战斗仍能开始 |
| 绘制顺序 | 世界 → HUD → Cut-in → 暂停 → 全局黑幕 |

---

## 本章检查点

- [ ] `BossDef` 的战斗贴图与符卡大立绘是两个独立路径
- [ ] 进入非符阶段不会播放符卡 Cut-in
- [ ] 进入符卡时先播放 `kSfxSpell`
- [ ] 大立绘从屏幕右侧外渐入，停留，再向右渐隐退出
- [ ] 立绘使用源图宽高比，人形没有被压成正方形
- [ ] Cut-in 期间 `g_PhaseTime` 保持 0，BOSS 不游走也不发弹
- [ ] Cut-in 完全退出后，符卡计时和第一拍弹幕才开始
- [ ] 暂停菜单能盖住 Cut-in；全局转场黑幕能盖住所有内容
- [ ] BOSS 结束或中途回标题时，`g_CutinTex` 被释放

---

## 📝 本章记的账

| 暂时保留的东西 | 为什么现在保留 | 什么时候处理 |
|---|---|---|
| 三位 BOSS 可暂时共用一张大立绘 | 先验证状态与图层 | 主人准备素材后只替换 `cutin_file` |
| Cut-in 固定显示高度 820 | 当前窗口下先验证比例 | 做分辨率适配时改成屏幕高度比例 |
| 演出期间完全冻结 BOSS | 避免遮挡下偷跑计时和弹幕 | 想保留特定背景运动时建立明确白名单 |
| 压暗层强度写在 Draw 中 | 当前只有一种演出皮肤 | 多种演出时提到数据或 UI 主题中 |

---

## 下一章

**主人**

演出大立绘保住比例了，战斗中的玩家、杂鱼和 BOSS 也该根据飞行方向换图了。但我不想再做序列帧。

**米雅**

下一章只建立三种离散飞行状态：中立、左飞、右飞。玩家用输入判断；敌人与 BOSS 用真实水平位移判断。没有 FPS、没有帧索引、没有序列帧播放器。

→ [第 22 章 角色飞行状态图](22-角色飞行状态图.md)
