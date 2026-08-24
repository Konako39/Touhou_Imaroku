# 第 28 章：防御与 Bomb 管线 —— 阴阳玉、护盾、心眼与三种奖励规则

**米雅**

这一章看起来有六张卡，实际上只经过三条窄管线：

1. 敌弹移动与碰撞：结界防御、心眼；
2. 玩家被击：魔法护盾；
3. Bomb 与符卡结算：免费炸弹、符卡能量、超级炸弹。

把同类规则接在同一个入口，比给每张卡到处打补丁更可靠。

---

## 本章动手地图

| 步骤 | 为了…… | 请您现在做 |
|---|---|---|
| A | 阴阳玉能画、能挡同一个位置 | 卡片模块计算两个轨道中心 |
| B | 护盾拦截一次真正的被击 | `GamePlayer_Kill` 增加统一前置判断 |
| C | 圈内敌弹减速 25% | 只缩放位移时间，不永久改 speed |
| D | 免费 Bomb 不扣库存、不毁收卡 | 记录本次 Bomb 的上下文 |
| E | 第一枚 Bomb 变长、夜叉再加一秒 | 统一计算本次总时长 |
| F | 成功收卡发残机与 Bomb | BOSS 发出一次性成功事件 |

---

## 1. 新增防御与 Bomb 接口

在 `card_system.h` 末尾增加：

```cpp
#include "collision.h" // 防御接口用圆形碰撞描述敌弹

bool Card_BarrierBlocks(const CollisionCircle& bullet); // 两颗阴阳玉是否碰到这发弹
float Card_GetEnemyBulletMoveScale(float x, float y); // 心眼返回 1.0 或 0.75
bool Card_TryPreventPlayerHit(); // 护盾准备好时消费护盾并拦截被击
bool Card_TryUseFreeBomb(); // 返回 true 表示本次不扣 Bomb 且不毁收卡
float Card_ConsumeBombDuration(float base_seconds); // 消费“本关第一枚”并给出总时长
void Card_OnSpellCaptured(); // BOSS 的一次性事件在 Game 层转交到这里
void Card_DrawWorld(); // 在自机附近绘制阴阳玉、护盾与心眼圈
```

打开 `card_system.cpp`，include 区增加：

```cpp
#include "sprite.h"         // 绘制图集裁片和透明圆
#include "danmaku.h"        // 后续能力共用清屏接口
#include "playfield.h"      // 心眼圈与后续光炮都以弹幕区为边界
```

全局变量区增加：

```cpp
static int g_ShotAtlas{ TEXTURE_INVALID_ID }; // 复用现有敌弹图集，不新增素材
static int g_BarrierOrbTexture{ TEXTURE_INVALID_ID }; // 从图集裁出的蓝色阴阳玉，可直接整图旋转
static float g_AbilityTime{};          // 阴阳玉绕行使用的连续时间
static float g_ShieldCooldown{};       // 0 表示护盾可用，最大 30 秒
static float g_ShieldBreakFlash{};     // 护盾破碎后的短促视觉反馈
static bool g_FreeBombAvailable{};     // 每关最多消费一次
static bool g_FirstBombAvailable{};    // 超级炸弹只增强本关第一枚
```

第 24 章的 `Card_Initialize` 已经有“循环加载 17 张卡面”，不能用下面代码覆盖它。在那个循环结束后增加：

```cpp
	g_ShotAtlas = Texture_Load(L"Assets/Images/Danmaku/Shot_01.png"); // 圆弹与阴阳玉都在现有图里
	g_BarrierOrbTexture = Texture_Load(L"Assets/Images/Player/orb_blue.png"); // 蓝色阴阳玉
```

同样，在 `Card_Finalize` 释放 17 张卡面的循环之后增加：

```cpp
	Texture_Release(g_ShotAtlas); // TextureManager 会处理共享引用计数
	g_ShotAtlas = TEXTURE_INVALID_ID; // 避免退出后误用旧编号
	Texture_Release(g_BarrierOrbTexture);
	g_BarrierOrbTexture = TEXTURE_INVALID_ID;
```

这样正式卡面和能力特效图集都保留，各自只加载、释放一次。

在 `Card_ResetRun()` 末尾增加：

```cpp
	g_AbilityTime = 0.0f; // 新局重新开始轨道动画
	g_ShieldCooldown = 0.0f; // 新局获得护盾时应立即可用
	g_ShieldBreakFlash = 0.0f; // 不保留上一局破碎闪光
```

把 `Card_BeginStage()` 扩展为：

```cpp
	g_FreeBombAvailable = Card_Has(kCardFreeBomb); // 进入新关时补回一次免费机会
	g_FirstBombAvailable = Card_Has(kCardSuperBomb); // 进入新关时登记第一枚增强
```

在 `Card_UpdateAbilities` 开头增加：

```cpp
	g_AbilityTime += dt; // 暂停与选卡时本函数不调用，所以视觉也会冻结
	if (g_ShieldCooldown > 0.0f) { // 只有破盾后才需要倒计时
		g_ShieldCooldown = std::max(0.0f, g_ShieldCooldown - dt); // 30 秒后精确回到 0
	}
	if (g_ShieldBreakFlash > 0.0f) { // 破碎闪光只持续很短时间
		g_ShieldBreakFlash = std::max(0.0f, g_ShieldBreakFlash - dt); // 不允许变负
	}
```

---

## 2. 结界防御：位置、画面与碰撞共用同一个公式

在 `card_system.cpp` 增加私有辅助函数：

```cpp
static DirectX::XMFLOAT2 GetBarrierCenter(int index) // index 只会是 0 或 1
{
	const DirectX::XMFLOAT2 player = GamePlayer_GetCenter(); // 轨道永远围绕真实玩家中心
	const float angle = g_AbilityTime * 1.4f + index * 3.14159265f; // 两颗相差半圈
	return { player.x + cosf(angle) * 72.0f, player.y + sinf(angle) * 72.0f }; // 半径 72
}

bool Card_BarrierBlocks(const CollisionCircle& bullet) // 每发敌弹最多检查两次圆碰撞
{
	if (!Card_Has(kCardBarrier)) return false; // 没卡时零额外循环
	for (int i = 0; i < 2; ++i) { // 两颗阴阳玉共享同一套规则
		const DirectX::XMFLOAT2 orb = GetBarrierCenter(i); // 画面与判定读取同一中心
		const CollisionCircle guard{ orb.x, orb.y, 18.0f }; // 判定略小于显示尺寸
		if (Collision_isOverlap(guard, bullet)) return true; // 命中任意一颗就挡下
	}
	return false; // 两颗都没碰到，敌弹继续存在
}
```

### 给敌弹池一个安全的单发删除接口

在 `danmaku.h` 增加：

```cpp
void Danmaku_Destroy(int index); // 交换删除指定敌弹，调用者必须倒序遍历
```

在 `danmaku.cpp` 的 `Danmaku_ClearAll` 后增加：

```cpp
void Danmaku_Destroy(int index) // 所有特殊能力共用这一条删除出口
{
	if (index < 0 || index >= g_Count) return; // 坏下标不能碰对象池
	g_Bullets[index] = g_Bullets[--g_Count]; // 尾元素覆盖当前位置，O(1) 删除
}
```

在 `game.cpp` 的碰撞辅助函数区增加：

```cpp
static void CheckCardBarrierCollision() // 与玩家是否无敌无关，阴阳玉始终能挡弹
{
	for (int i = Danmaku_ActiveCount() - 1; i >= 0; --i) { // 删除时必须倒序
		if (!Card_BarrierBlocks(Danmaku_GetCollision(i))) continue; // 没碰就保留
		Danmaku_Destroy(i); // 碰到阴阳玉的敌弹立即回收到池中
	}
}
```

在碰撞层中，把它放在 `CheckPlayerHitByDanmaku();` 之前：

```cpp
	CheckCardBarrierCollision(); // 阴阳玉先拦截，剩下的弹才有资格碰玩家
```

---

## 3. 魔法护盾：真正被击时才消费

在 `card_system.cpp` 增加：

```cpp
bool Card_TryPreventPlayerHit() // 目前只处理魔法护盾，时间暂停第 30 章接在后面
{
	if (Card_Has(kCardMagicShield) && g_ShieldCooldown <= 0.0f) { // 有卡且已经冷却完成
		g_ShieldCooldown = 30.0f; // 消费后从完整 30 秒开始恢复
		g_ShieldBreakFlash = 0.35f; // 用短闪代替昂贵的粒子碎片系统
		Danmaku_ClearAll(); // 第 29 章开头会升级为“转分数 + breaking.mp3”的奖励清弹
		return true; // 告诉玩家模块“这次不进入死亡状态”
	}
	return false; // 没卡或仍在冷却时，交给后续防御与死亡规则
}
```

打开 `player.cpp`，把 `GamePlayer_Kill()` 开头整理为：

```cpp
void GamePlayer_Kill() // 所有敌弹、敌机与 BOSS 身体命中最终都会来到这里
{
	if (g_State != kStateAlive) return; // 已死亡或复活中不能重复触发
	if (g_InvincibleTimer > 0.0f) return; // 原无敌规则保持最高优先级
	if (Card_TryPreventPlayerHit()) return; // 卡片成功防住时，不播放死亡音效也不判收卡失败
	Sfx_Play(kSfxPlayerDie); // 确认真正死亡后才播放声音
```

后面的死亡代码保持原样。顺便把旧函数最前面那行提前播放的 `Sfx_Play` 删除，避免无敌时也发出死亡音。

---

## 4. 心眼：缩放本帧位移，不污染原速度

在 `card_system.cpp` 增加：

```cpp
float Card_GetEnemyBulletMoveScale(float x, float y) // 只返回这一帧的移动倍率
{
	if (!Card_Has(kCardMindsEye)) return 1.0f; // 没卡完全保持原速度
	const DirectX::XMFLOAT2 player = GamePlayer_GetCenter(); // 读取自机中心
	const float dx = x - player.x; // 敌弹到自机的水平差
	const float dy = y - player.y; // 敌弹到自机的垂直差
	const float radius = 150.0f; // 圈的显示与判定都使用 150
	return dx * dx + dy * dy <= radius * radius ? 0.75f : 1.0f; // 圈内减速 25%
}
```

打开 `danmaku.cpp`，include 区增加：

```cpp
#include "card_system.h" // 敌弹移动读取心眼的临时倍率
```

在 `Danmaku_Update` 中，把两行位移替换为：

```cpp
		const float move_scale = Card_GetEnemyBulletMoveScale(b.x, b.y); // 进入圈内才是 0.9
		b.x += cosf(b.angle) * b.speed * delta_time * move_scale; // 只缩放本帧水平位移
		b.y += sinf(b.angle) * b.speed * delta_time * move_scale; // 只缩放本帧垂直位移
```

不要写 `b.speed *= 0.75f`。那会每帧连乘，速度会迅速趋近于零，离开圈也恢复不了。

---

## 5. 免费、超级与夜叉 Bomb 共用一次启动结算

### 5.1 卡片模块提供 Bomb 上下文

在 `card_system.cpp` 增加：

```cpp
bool Card_TryUseFreeBomb() // TryBomb 只在真正准备启动时调用
{
	if (!g_FreeBombAvailable) return false; // 没卡或本关已经用过
	g_FreeBombAvailable = false; // 先消费，避免同帧重复调用
	return true; // 本次不扣库存，也不让符卡失败
}

float Card_ConsumeBombDuration(float base_seconds) // 每次成功启动 Bomb 只调用一次
{
	float seconds = base_seconds; // 普通 Bomb 从原时长开始
	if (g_FirstBombAvailable) { // 超级炸弹增强第一枚实际启动的 Bomb
		seconds *= 2.0f; // 消弹与无敌共用 BombTimer，因此一起变为两倍
		g_FirstBombAvailable = false; // 本关后续 Bomb 恢复正常
	}
	if (Card_Has(kCardYasha)) seconds += 1.0f; // 夜叉固定在最终时长上再加一秒
	return seconds; // 玩家模块保存这次独立总时长
}
```

### 5.2 玩家模块记录“这一次”是否免费

在 `player.cpp` 的 Bomb 变量区增加：

```cpp
static float g_BombTotalDuration{ kBombDuration }; // 本次 Bomb 的真实总时长
static bool g_CurrentBombIsFree{}; // 只在当前 Bomb 持续期间保留上下文
```

在 `player.h` 增加：

```cpp
bool GamePlayer_CurrentBombKeepsCapture(); // 免费 Bomb 持续期间返回 true
```

把 `TryBomb()` 替换为：

```cpp
static bool TryBomb() // 普通按 X 与决死 Bomb 共用这一入口
{
	if (g_BombTimer > 0.0f) return false; // 上一枚还在时不能重复启动
	const bool use_free = Card_TryUseFreeBomb(); // 免费机会优先，避免浪费库存
	if (!use_free && g_Bombs <= 0) return false; // 没免费机会也没库存才失败
	if (!use_free) --g_Bombs; // 普通 Bomb 才扣一枚库存
	g_CurrentBombIsFree = use_free; // 保存到整个持续期，供收卡规则查询
	g_BombTotalDuration = Card_ConsumeBombDuration(kBombDuration); // 结算超级与夜叉时长
	g_BombTimer = g_BombTotalDuration; // 倒计时从本次真实总长开始
	g_InvincibleTimer = g_BombTotalDuration; // 无敌与消弹持续期一致
	Sfx_Play(kSfxBomb); // 确认成功启动后再播放音效
	const XMFLOAT2 c = GamePlayer_GetCenter(); // 取得演出中心
	GameExplosion_Create(kPlayerExplosion, c.x - 64.0f, c.y - 64.0f); // 保留原爆炸反馈
	return true; // 告诉决死窗口 Bomb 已成功
}
```

把 Bomb 绘制进度中的分母 `kBombDuration` 改为：

```cpp
		const float progress = 1.0f - g_BombTimer / g_BombTotalDuration; // 每次按真实总长归一化
```

在文件末尾增加：

```cpp
bool GamePlayer_CurrentBombKeepsCapture() // 只有当前这枚免费 Bomb 享受保护
{
	return GamePlayer_IsBombing() && g_CurrentBombIsFree; // Bomb 结束后自动返回 false
}
```

在 `game.cpp` 的 Bomb 清场段，把失败通知改为：

```cpp
		if (!GamePlayer_CurrentBombKeepsCapture()) { // 免费 Bomb 是规则明确的例外
			Boss_NotifyPlayerFail(); // 普通 Bomb 与超级 Bomb 仍然导致收取失败
		}
```

---

## 6. 符卡能量：用一次性事件发奖励

在 `boss.h` 增加：

```cpp
bool Boss_TakeSpellCaptured(); // 成功收取时只允许 Game 领取一次
```

在 `boss.cpp` 全局变量区增加：

```cpp
static bool g_SpellCapturedEvent{}; // 事件像一封未领取的信
```

在 `Boss_Start` 与 `Boss_ForceEnd` 中都把它重置：

```cpp
	g_SpellCapturedEvent = false; // 新 BOSS 或强制结束都丢弃旧事件
```

在 `FinishPhase` 的收卡成功分支里增加：

```cpp
		g_SpellCapturedEvent = true; // 与分数同一条件，保证“成功收取”定义只有一份
```

在 `boss.cpp` 增加领取函数：

```cpp
bool Boss_TakeSpellCaptured() // Game 每帧查询也只会成功一次
{
	if (!g_SpellCapturedEvent) return false; // 没有新事件
	g_SpellCapturedEvent = false; // 领取立刻撕信，防止每帧重复奖励
	return true; // 这一帧确实成功收卡
}
```

在 `card_system.cpp` 增加：

```cpp
void Card_OnSpellCaptured() // 卡片规则不需要知道 Boss 内部阶段
{
	if (!Card_Has(kCardSpellEnergy)) return; // 没卡时不发额外奖励
	GamePlayer_AddLife(1); // 夜叉形态会在 AddLife 入口拒绝残机
	GamePlayer_AddBomb(1); // Bomb 始终可以增加一枚
}
```

在 `game.cpp` 的 `Boss_Update(delta_time);` 后增加：

```cpp
		if (Boss_TakeSpellCaptured()) { // 每个成功符卡只进入一次
			Card_OnSpellCaptured(); // Game 只转交事件，不重复判断成功条件
		}
```

---

## 7. 绘制阴阳玉、护盾与心眼圈

在 `card_system.cpp` 增加：

```cpp
void Card_DrawWorld() // 这些效果属于玩家周围，应画在弹幕区内
{
	using DirectX::XMFLOAT4; // 缩短颜色书写
	const DirectX::XMFLOAT2 player = GamePlayer_GetCenter(); // 三种效果共用中心

	if (Card_Has(kCardMindsEye)) { // 用现有圆弹放大成低透明范围圈
		Sprite_Draw(g_ShotAtlas, player.x - 150.0f, player.y - 150.0f,
			300.0f, 300.0f, 1216, 0, 64, 64,
			XMFLOAT4{ 0.45f, 0.70f, 1.0f, 0.10f }); // 淡蓝圈不遮挡弹幕阅读
	}

	if (Card_Has(kCardMagicShield) && g_ShieldCooldown <= 0.0f) { // 可用时才显示完整泡泡
		Sprite_Draw(g_ShotAtlas, player.x - 58.0f, player.y - 58.0f,
			116.0f, 116.0f, 1216, 0, 64, 64,
			XMFLOAT4{ 0.35f, 0.75f, 1.0f, 0.24f }); // 蓝色透明气泡包住玩家
	}

	if (g_ShieldBreakFlash > 0.0f) { // 0.35 秒内画快速扩散的破碎闪
		const float p = 1.0f - g_ShieldBreakFlash / 0.35f; // 0 到 1 的破碎进度
		const float size = 116.0f + p * 100.0f; // 气泡快速向外扩张
		Sprite_Draw(g_ShotAtlas, player.x - size * 0.5f, player.y - size * 0.5f,
			size, size, 1216, 0, 64, 64,
			XMFLOAT4{ 0.65f, 0.90f, 1.0f, (1.0f - p) * 0.45f }); // 同时淡出
	}

	if (Card_Has(kCardBarrier)) { // 最后画阴阳玉，让它们压在子弹上更清楚
		for (int i = 0; i < 2; ++i) { // 两颗只差位置，绘制完全一致
			const DirectX::XMFLOAT2 orb = GetBarrierCenter(i); // 复用碰撞中心
			Sprite_DrawRotated(g_BarrierOrbTexture, orb.x, orb.y,
				48.0f, 48.0f, g_AbilityTime * 2.4f,
				XMFLOAT4{ 1.0f, 1.0f, 1.0f, 1.0f }); // 绕玩家公转时也持续自转
		}
	}
}
```

在 `Game_Draw` 中，把 `Card_DrawWorld();` 放在 `Danmaku_Draw();` 后、爆炸前。能力反馈会压在敌弹上，但仍被后面的画框裁住。

最后扩展 `Card_GetProgress`：

```cpp
	if (id == kCardMagicShield) return 1.0f - g_ShieldCooldown / 30.0f; // 满条表示可用
```

---

## 🐉 妖怪战：雪球妖·每帧减速

**雪球妖**

“圈里每帧 `speed *= 0.75f`，写起来多直观！”

**米雅**

10% 是“当下移动倍率”，不是“每帧永久损失 10% 速度”。本章只在位移公式末尾乘 `move_scale`，敌弹离开圈下一帧自然恢复，原始 speed 从未被污染。

---

## 概念小抄

| 词 | 人话 |
|---|---|
| 一次性事件 | 发生时置真，外部领取后立刻置假 |
| Bomb 上下文 | 记录“当前这枚是否免费、总时长多少”，不是只看玩家有什么卡 |
| 交换删除 | 用池尾覆盖被删元素，所以必须倒序遍历 |
| 临时倍率 | 只影响这一帧位移，不永久改写原速度 |
| 同源位置 | 阴阳玉绘制与碰撞都调用 `GetBarrierCenter`，不会画判分离 |

---

## 本章检查点

- [ ] 两颗蓝色阴阳玉相差半圈、慢速绕玩家公转，同时持续自转
- [ ] 敌弹碰阴阳玉消失，没碰到仍能击中玩家
- [ ] 护盾就绪时显示蓝色气泡，被击后扩散破碎且不死亡
- [ ] 护盾 HUD 30 秒从空恢复到满
- [ ] 心眼圈内敌弹减速 25%，离圈立刻恢复
- [ ] 每关第一次免费 Bomb 不扣库存、不让符卡失败
- [ ] 普通 Bomb、超级 Bomb 仍让符卡失败
- [ ] 超级 Bomb 只增强本关第一枚；夜叉每枚再加 1 秒
- [ ] 成功收卡才获得 1 残机和 1 Bomb

---

## 📝 本章记的账

- 护盾“破碎”采用扩散淡出，不引入新粒子系统；效果清楚且改动很小。
- 蓝色结界玉来自 `Shot_01.png` 的 `(1280,704,64,64)`，红色僚机玉来自同系列 `(1280,192,64,64)`；它们被原样裁成透明 PNG，因而能复用现有整图旋转接口。
- 免费 Bomb 默认优先于库存 Bomb；这是最不容易误操作浪费资源的规则。
- 超级 Bomb 的“第一枚”包含免费 Bomb；它增强的是本关第一次实际启动的 Bomb。

---

## 下一章

下一章把 Graze 从“只加分”升级成统一事件：百擦清屏、八卦炉蓄能光炮，以及概率把擦过的敌弹反射回去。

→ [第 29 章 擦弹能量回路](29-擦弹能量回路.md)
