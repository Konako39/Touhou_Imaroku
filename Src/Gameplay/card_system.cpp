#include "card_system.h"
#include "textureManager.h"
#include <algorithm>     // std::clamp
#include <random>  // std::mt19937 随机数
#include "player.h"
#include <cmath>
#include "sprite.h"
#include "danmaku.h"
#include "playfield.h" 
#include "sfx.h"
#include "input_keyboard.h" // C 键释放八卦炉
#include "score.h" 
#include "font.h" 
#include "direct3d.h" // 覆盖层需要完整屏幕尺寸
#include "boss.h"
#include "settings.h"
#include "game.h"


//================ 卡片参数 ================
static constexpr float kHomingTurnRate{ 5.2f };          // 追踪参数实际使用点仍在 bullet.cpp
static constexpr float kBarrierOrbitRadius{ 72.0f };     // 阴阳玉绕行半径
static constexpr float kBarrierOrbitSpeed{ 1.4f };       // 阴阳玉每秒公转弧度
static constexpr float kBarrierHitRadius{ 18.0f };       // 单颗阴阳玉挡弹半径
static constexpr float kShieldCooldownSeconds{ 30.0f };  // 魔法护盾恢复时间
static constexpr int kDanmakuEnergyNeed{ 100 };          // 自动清屏所需擦弹数
static constexpr float kMindsEyeRadius{ 150.0f };        // 心眼作用半径
static constexpr float kMindsEyeMoveScale{ 0.75f };      // 圈内敌弹移动倍率：减速 25%
static constexpr float kFocusMaxSeconds{ 10.0f };        // 聚精会神满层时间
static constexpr float kFocusBonusPerSecond{ 0.01f };    // 每秒增加 1% 伤害
static constexpr float kCloseNearDistance{ 120.0f };     // 近战满加成距离
static constexpr float kCloseFarDistance{ 600.0f };      // 近战零加成距离
static constexpr float kCloseMaxBonus{ 0.50f };          // 贴脸最大增加 50%
static constexpr float kTimeStopCooldownSeconds{ 30.0f };// 时间暂停恢复时间
static constexpr float kTimeStopDurationSeconds{ 1.0f }; // 世界冻结时长

static constexpr int kHakkeroNeed{ 200 };                 // 发射所需擦弹数
static constexpr float kHakkeroDuration{ 4.0f };           // 魔炮总持续时间
static constexpr float kHakkeroBaseDamagePerSecond{ 400.0f }; // 基础 DPS：三面×3，四面×5
static constexpr float kHakkeroHitboxWidth{ 360.0f };         // 玩家正前方矩形总宽
static constexpr int kHakkeroVisualSegments{ 13 };            // 一串辉光由多少段组成
static constexpr float kHakkeroNearVisualWidth{ 360.0f };     // 玩家附近较窄
static constexpr float kHakkeroFarVisualWidth{ 780.0f };      // 屏幕上方较宽
static constexpr float kHakkeroFadeInSeconds{ 0.12f };     // 起炮展开时间
static constexpr float kHakkeroFadeOutSeconds{ 0.30f };    // 收炮消失时间
static constexpr float kHakkeroShakePixels{ 10.0f };       // 持续震屏最大像素
static constexpr float kHakkeroFlashAlpha{ 0.18f };        // 全屏暖白闪烁强度

static constexpr int kWrongAnswerInterval{ 2 };          // 标记生成间隔秒数
static constexpr long long kWrongAnswerScore{ 50000LL };  // 撞标记弹奖励分
static constexpr int kLuckyCharmPercent{ 12 };            // 好运护符转化概率百分比
static constexpr float kYashaDamageScale{ 1.20f };        // 夜叉伤害倍率
static constexpr float kYashaBombExtraSeconds{ 1.0f };    // 夜叉 Bomb 额外时长
static constexpr float kSuperBombScale{ 2.0f };           // 本关第一枚 Bomb 时长倍率

static constexpr int kSuperPowerBonus{ 200 };             // 超级火力把基础上限增加多少
static constexpr float kBellDeathbombSeconds{ 0.75f };    // 原 0.3 秒-放宽到 x 秒
static constexpr float kZakoDamageScale{ 1.30f };         // 非 BOSS 最终伤害乘 1.30
static constexpr int kGoldenPowerNeed{ 20 };              // 满 Power 后拾取 x 个 P 道具换 1 Boom

static constexpr float kTideDurationSeconds{ 10.0f };     // Bomb 成功后潮汐持续十秒
static constexpr float kTideMoveScale{ 0.50f };           // 潮汐期间弹幕移速倍速

static bool g_Active[kCardCount]{}; // 每个编号只占一个开关
static int g_PendingCount{};        // 未激活卡只记录抽取次数
static int g_CardTextureIds[kCardCount]{}; // 卡面纹理
static float g_FocusSeconds{};    // 本次连续低速已经维持几秒
static float g_DamageRemainder{}; // 未满 1 点的伤害留到后续命中兑现
static int g_ShotAtlas{ TEXTURE_INVALID_ID };
static int g_BarrierOrbTexture{ TEXTURE_INVALID_ID }; // 蓝色阴阳玉独立裁片，便于旋转
static int g_WhiteOverlay{ TEXTURE_INVALID_ID }; // 遮罩
static float g_AbilityTime{};          // 阴阳玉绕行使用的连续时间
static float g_ShieldCooldown{};       // 0 表示护盾可用
static float g_ShieldBreakFlash{};     // 护盾破碎后的短促视觉反馈
static bool g_FreeBombAvailable{};     // 每关最多消费一次
static bool g_FirstBombAvailable{};    // 超级炸弹只增强本关第一枚

static int g_DanmakuEnergy{};      // 0~99，达到 100 后自动清屏并扣掉 100
static int g_HakkeroEnergy{};      // 0~200，满后等待玩家按 C
static float g_HakkeroBeamTime{};  // 大于 0 时绘制光炮并持续清弹

static int g_HakkeroFrameBaseDamage{};       // 这一帧每个命中目标都收到多少基础伤害
static float g_HakkeroDamageRemainder{};     // 不足 1 点留给后续帧

static float g_TimeStopCooldown{}; // 0 表示本次已经准备好
static float g_TimeStopRemaining{}; // 大于 0 时世界冻结
static float g_WrongAnswerTimer{ static_cast<float>(kWrongAnswerInterval) }; // 距离下一次随机标记奖励弹的秒数

static int g_GoldenPowerCount{};    // 已在满 Power 状态额外拾取多少个 P 道具
static float g_TideRemaining{};     // 大于 0 时，全屏敌弹使用潮汐减速倍率

static CardId g_Choices[3]{ kCardNone, kCardNone, kCardNone }; 
// 当前摆出的三张卡
static int g_ChoiceCount{};
// 实际有效张数，防止最后卡池不足三张
static int g_ChoiceCursor{};
// 玩家当前指向第几张
static float g_ChoiceAnim{};
// 0 在屏幕下方，1 到达目标位置

static std::mt19937 g_Rng{ std::random_device{}() };
// 随机引擎

static CardId g_CardDeck[kCardCount]{};
// 创建并洗烂一副卡
static int g_CardDeckCount{};
static int g_CardDeckCursor{};
// 从第几张开始拿牌

// 把当前没有获得的卡装进牌库并洗一次。
// 之后只会按顺序发牌，所有能力卡出现之前不会再次出现。
static void ShuffleCardDeck()
{
	g_CardDeckCount = 0;
	for (int i = 0; i < kCardCount; ++i) {
		if (!g_Active[i]) {
			g_CardDeck[g_CardDeckCount++] = static_cast<CardId>(i);
		}
	}

	std::shuffle(g_CardDeck, g_CardDeck + g_CardDeckCount, g_Rng);
	// 打乱
	g_CardDeckCursor = 0;
}


static const CardDefinition kDefinitions[kCardCount]{
	{ L"追尾",         L"自機弾が追尾、最終ダメージは50%",           L"Assets/Images/card/card_homing.png",          false }, // 1 追踪
	{ L"結界防御",     L"二つの陰陽玉が敵弾を防ぐ",               L"Assets/Images/card/card_barrier.png",         false }, // 2 结界防御
	{ L"無償ボム",     L"各面1回、取得を維持したまま無料ボム",     L"Assets/Images/card/card_free_bomb.png",       false }, // 3 免费炸弹
	{ L"魔法障壁",     L"被弾を一度防ぐ、再展開は30秒後",         L"Assets/Images/card/card_magic_shield.png",    true  }, // 4 魔法护盾
	{ L"弾幕充填",     L"100かすりで敵弾を得点化して全消去",      L"Assets/Images/card/card_danmaku_energy.png",  true  }, // 5 弹幕能量
	{ L"心眼",         L"範囲内の敵弾を25%減速",                  L"Assets/Images/card/card_minds_eye.png",       false }, // 6 心眼
	{ L"精神統一",     L"低速中、毎秒+1%、最大+10%、解除でリセット",L"Assets/Images/card/card_focus_power.png",     true  }, // 7 聚精会神
	{ L"スペル充填",   L"スペル取得で残機・ボムを各1個得る",      L"Assets/Images/card/card_spell_energy.png",    false }, // 8 符卡能量
	{ L"近接魔法使い", L"ボスに近いほど攻撃力が上昇、最大+50%",   L"Assets/Images/card/card_close_magician.png",  false }, // 9 近战魔法使
	{ L"招財風船",     L"どこにいても全アイテムを回収する",       L"Assets/Images/card/card_lucky_balloon.png",   false }, // 10 招财气球
	{ L"時止め",       L"被弾を無効化して1秒停止、再使用は30秒後",L"Assets/Images/card/card_time_stop.png",       true  }, // 11 时间暂停
	{ L"ミニ八卦炉",   L"200かすり後、Cで4秒間の超光砲",         L"Assets/Images/card/card_mini_hakkero.png",    true  }, // 12 迷你八卦炉
	{ L"誤答",         L"2秒ごとに安全弾を指定、接触で5万点・全消去",L"Assets/Images/card/card_wrong_answer.png",    true  }, // 13 错误答案
	{ L"幸運の護符",   L"かすり時12%で敵弾を味方弾に変換",        L"Assets/Images/card/card_lucky_charm.png",     false }, // 14 好运护符
	{ L"シャトル",     L"左右の画面端を通り抜けられる",           L"Assets/Images/card/card_shuttle.png",         false }, // 15 穿梭机
	{ L"夜叉形態",     L"残機0・最大Power・攻撃+20%・ボム+1秒",   L"Assets/Images/card/card_yasha.png",           false }, // 16 夜叉形态
	{ L"超ボム",       L"各面最初のボム持続時間が2倍",            L"Assets/Images/card/card_super_bomb.png",      false }, // 17 超级炸弹
	{ L"超火力",	   L"Power上限+200、第5・第6段階を解放",       L"Assets/Images/card/card_super_firepower.png",false },// 18 超级火力
	{ L"破魔鈴",	   L"決死ボムの受付時間を0.75秒に延長",	  L"Assets/Images/card/card_exorcism_bell.png",false },	   // 19 破魔铃
	{ L"雑魚退散",	   L"ボス以外へのダメージ+30%",              L"Assets/Images/card/card_zako_buster.png",	  false }, // 20 杂鱼退散
	{ L"黄金幻想",	   L"最大PowerでPを20個拾うとボム+1",        L"Assets/Images/card/card_golden_fantasy.png",	  true },
	{ L"潮汐",		   L"ボム後10秒間、すべての敵弾速度を50%にする",L"Assets/Images/card/card_tide.png",	  true },	       // 22 潮汐
};

void Card_Initialize()
{
	for (int i = 0; i < kCardCount; ++i) { 
		g_CardTextureIds[i] = Texture_Load(kDefinitions[i].texture_file); 
	}
	g_ShotAtlas = Texture_Load(L"Assets/Images/Danmaku/Shot_01.png");
	// 心眼圈与护盾仍复用弹幕图集
	g_BarrierOrbTexture = Texture_Load(L"Assets/Images/Player/orb_blue.png");
	g_WhiteOverlay = Texture_Load(L"Assets/Images/white.png");
	// 用于时间暂停的黑白遮罩
}

void Card_Finalize() 
{
	for (int i = 0; i < kCardCount; ++i) { 
		Texture_Release(g_CardTextureIds[i]); 
		g_CardTextureIds[i] = TEXTURE_INVALID_ID; 
	}
	Texture_Release(g_ShotAtlas);
	g_ShotAtlas = TEXTURE_INVALID_ID;
	Texture_Release(g_BarrierOrbTexture);
	g_BarrierOrbTexture = TEXTURE_INVALID_ID;
	Texture_Release(g_WhiteOverlay);
	g_WhiteOverlay = TEXTURE_INVALID_ID;
}

void Card_ResetRun()
{
	for (int i = 0; i < kCardCount; ++i) g_Active[i] = false; 
	// 清除上一局能力
	ShuffleCardDeck();
	// 新局只洗这一次，之后从牌库顶部依次发牌
	g_PendingCount = 0;
	// 上一局没抽完的卡也重置
	g_ChoiceCount = 0;
	g_ChoiceCursor = 0;
	g_ChoiceAnim = 0.0f;
	g_FocusSeconds = 0.0f; // 新局不继承上一局的蓄力
	g_DamageRemainder = 0.0f; // 新局不继承不足一点的伤害尾数
	g_AbilityTime = 0.0f;
	g_ShieldCooldown = 0.0f; // 新局护盾立即可用
	g_ShieldBreakFlash = 0.0f;
	g_DanmakuEnergy = 0;
	g_HakkeroEnergy = 0;
	g_HakkeroBeamTime = 0.0f;
	g_TimeStopCooldown = 0.0f;
	g_TimeStopRemaining = 0.0f; 
	g_WrongAnswerTimer = static_cast<float>(kWrongAnswerInterval);
	g_HakkeroFrameBaseDamage = 0;
	g_HakkeroDamageRemainder = 0.0f;
	g_GoldenPowerCount = 0; 
	// 新局不继承上一局收集的溢出 Power
	g_TideRemaining = 0.0f; 
	// 新局不继承上一局 Bomb 的减速时间
}

void Card_BeginStage() 
{
	g_FreeBombAvailable = Card_Has(kCardFreeBomb); 
	// 进入新关时补回一次免费机会
	g_FirstBombAvailable = Card_Has(kCardSuperBomb); 
	// 进入新关时登记第一枚增强
	g_FocusSeconds = 0.0f;
	// 换关时聚精会神从零开始
	g_DamageRemainder = 0.0f;
	// 不把上一关最后一发的小数带给下一关
	g_TimeStopRemaining = 0.0f;
	// 换关一定解除冻结
	g_WrongAnswerTimer = static_cast<float>(kWrongAnswerInterval);

	g_HakkeroFrameBaseDamage = 0;
	g_HakkeroDamageRemainder = 0.0f;

	g_TideRemaining = 0.0f; 
	// 清掉上一关的潮汐计数

}

void Card_AddPending(int count) 
{
	if (count <= 0) return; 
	g_PendingCount = std::clamp(g_PendingCount + count, 0, 99); 
	// HUD 两位数封顶
}

int Card_GetPendingCount()
{
	return g_PendingCount;
}

bool Card_Has(CardId id)
{
	if (id < 0 || id >= kCardCount) return false;
	return g_Active[id];
}

void Card_Grant(CardId id) // 同一张卡再次获得也只保持一次
{
	if (id < 0 || id >= kCardCount) return; // 坏编号拒绝
	g_Active[id] = true;
}

const CardDefinition& Card_GetDefinition(CardId id)
{
	return kDefinitions[id];
}

int Card_GetTextureId(CardId id) // 通过编号取卡面
{
	if (id < 0 || id >= kCardCount) return TEXTURE_INVALID_ID; 
	// 空槽不访问数组
	return g_CardTextureIds[id]; 
	// 返回 TextureManager 管理的纹理编号
}

void Card_BeginChoice()
// 每消费一张 pending，就从已经洗好的牌库继续发三张
{
	for (int i = 0; i < 3; ++i) g_Choices[i] = kCardNone;
	g_ChoiceCount = 0;
	g_ChoiceCursor = 0; // 每轮从左边第一张开始
	g_ChoiceAnim = 0.0f; // 三张卡重新从底部升起

	if (g_CardDeckCursor >= g_CardDeckCount) {
		ShuffleCardDeck();
	}

	while (g_ChoiceCount < 3 && g_CardDeckCursor < g_CardDeckCount) {
		const CardId id = g_CardDeck[g_CardDeckCursor++];
		if (Card_Has(id)) continue;
		g_Choices[g_ChoiceCount++] = id;
	}

	if (g_ChoiceCount == 0) g_PendingCount = 0; // 全有后丢弃多余抽取次数
}

void Card_UpdateChoice(float dt) 
// 选卡时世界冻结，只有 UI 动画继续
{
	g_ChoiceAnim = std::min(1.0f, g_ChoiceAnim + dt * 3.0f);
	// 约三分之一秒升到位
}

void Card_MoveChoice(int direction)
// 循环光标
{
	if (g_ChoiceCount <= 0) return;
	g_ChoiceCursor = (g_ChoiceCursor + direction + g_ChoiceCount) % g_ChoiceCount;
}

bool Card_ConfirmChoice()
{
	if (g_ChoiceCount <= 0) return true; // 卡池耗尽时直接结束
	Card_Grant(g_Choices[g_ChoiceCursor]);
	// 授予玩家明确选中的能力

	g_PendingCount = std::max(0, g_PendingCount - 1);
	// 一次选择只消费一次机会

	if (g_PendingCount <= 0) return true;
	// 没有未抽卡，选卡流程结束

	Card_BeginChoice();
	// 还有卡就立刻重新发三张，而不是带旧候选

	return g_ChoiceCount <= 0;
	// 极端情况下卡池耗尽也允许离开
	// 能走到这里证明理论上还有一次选卡机会 卡池耗尽 返回也是true
}

CardId Card_GetChoice(int slot)
{
	if (slot < 0 || slot >= g_ChoiceCount) return kCardNone;
	return g_Choices[slot]; // 返回稳定编号
}

int Card_GetChoiceCount() { return g_ChoiceCount; } // UI 循环上限
int Card_GetChoiceCursor() { return g_ChoiceCursor; } // UI 高亮位置
float Card_GetChoiceAnimation() { return g_ChoiceAnim; } // UI 入场进度

// 八卦炉开炮
static void StartHakkero()
{
	g_HakkeroBeamTime = kHakkeroDuration;
	g_HakkeroFrameBaseDamage = 0;
	g_HakkeroDamageRemainder = 0.0f;

	Sfx_Play(kSfxHakkero, 2.5f);
	Danmaku_ClearToScore(true);
}


void Card_UpdateAbilities(float dt)
{
	const bool world_was_stopped = Card_IsTimeStopped();
	if (g_TimeStopRemaining > 0.0f) {
		g_TimeStopRemaining = std::max(0.0f, g_TimeStopRemaining - dt); 
		// 时停 一秒后归零
	}
	if (g_TimeStopCooldown > 0.0f) { 
		g_TimeStopCooldown = std::max(0.0f, g_TimeStopCooldown - dt); 
		// 三十秒后准备好
	}

	// 时停只推进自身的结束/冷却时钟。其余作用于世界的能力与输入全部冻结，
	// 避免潮汐或八卦炉白白消耗，也避免在灰幕期间按 C/V 偷跑演出。
	g_HakkeroFrameBaseDamage = 0;
	if (world_was_stopped) return;

	g_AbilityTime += dt;

	if (g_TideRemaining > 0.0f) {
		g_TideRemaining = std::max(0.0f, g_TideRemaining - dt);
	}
	// 潮汐减速计时

	if (Card_Has(kCardWrongAnswer)) {
		g_WrongAnswerTimer -= dt;
		if (g_WrongAnswerTimer <= 0.0f) { 
			// 到达生成节点
			Danmaku_MarkRandomWrongAnswer(); // 当下没弹时跳过
			g_WrongAnswerTimer += static_cast<float>(kWrongAnswerInterval); 
			// 用加法保留多出来的小数，避免直接重置造成计时误差
		}
	}

	if (g_ShieldCooldown > 0.0f) {
		// 破盾后倒计时
		g_ShieldCooldown = std::max(0.0f, g_ShieldCooldown - dt); 
		// 30 秒后精确回到 0
	}
	if (g_ShieldBreakFlash > 0.0f) {
		g_ShieldBreakFlash = std::max(0.0f, g_ShieldBreakFlash - dt); 
		// 破盾后视觉反馈
	}
	if (Card_Has(kCardFocusPower) && GamePlayer_IsFocus()) {
		// 有卡且正在低速
		g_FocusSeconds = std::min(kFocusMaxSeconds, g_FocusSeconds + dt);
		// 每秒 1%，十秒封顶
	}
	else {
		g_FocusSeconds = 0.0f;
		// 松开低速或没有卡都立刻清零
	}

	if (g_HakkeroBeamTime > 0.0f) {
		const float active_dt = std::min(dt, g_HakkeroBeamTime);
		const int current_stage = Game_GetCurrentStage();
		const bool is_stage_four = current_stage == 4;
		const bool is_stage_three = current_stage == 3;
		const float stage_damage_scale =
			is_stage_four ? 5.0f : (is_stage_three ? 3.0f : 1.0f);
		const float exact_damage =
			kHakkeroBaseDamagePerSecond * stage_damage_scale * active_dt
			+ g_HakkeroDamageRemainder;

		g_HakkeroFrameBaseDamage =
			static_cast<int>(std::floor(exact_damage));
		g_HakkeroDamageRemainder =
			exact_damage - static_cast<float>(g_HakkeroFrameBaseDamage);

		g_HakkeroBeamTime = std::max(0.0f, g_HakkeroBeamTime - dt);
		Danmaku_ClearToScore(false);
	}

#ifdef _DEBUG
	if (InputKeyboard_IsTrigger(KK_V)) {
		StartHakkero();
	}
#endif

	if (Card_Has(kCardMiniHakkero) && g_HakkeroEnergy >= kHakkeroNeed &&
		g_HakkeroBeamTime <= 0.0f 
		&& InputKeyboard_IsTrigger(KK_C)) 
		// 有卡、能量满、光炮未在演出中、玩家按下 C
	{
		g_HakkeroEnergy = 0; 
		StartHakkero();
	}

}

void Card_OnGraze(int count)
{
	if (count <= 0) return;
	if (Card_Has(kCardDanmakuEnergy)) {
		// 自动清屏卡独立累计
		g_DanmakuEnergy += count;
		if (g_DanmakuEnergy >= kDanmakuEnergyNeed) {
			g_DanmakuEnergy %= kDanmakuEnergyNeed;
			Danmaku_ClearToScore(true);
			// 达标后敌弹转分，并播放一次 breaking.mp3
		}
	}
	if (Card_Has(kCardMiniHakkero)) {
		g_HakkeroEnergy = std::min(kHakkeroNeed, g_HakkeroEnergy + count); 
		// 满后停在 200
	}
}

bool Card_ShouldConvertGraze() // 每一发首次擦弹只掷一次
{
	if (!Card_Has(kCardLuckyCharm)) return false; // 没卡不消耗随机数
	std::uniform_int_distribution<int> chance(1, 100); // 生成 1~100 的整数
	return chance(g_Rng) <= kLuckyCharmPercent; // 转化概率由顶部参数统一管理
}

bool Card_IsHakkeroFiring() { return g_HakkeroBeamTime > 0.0f; } // 只读演出状态



// 计算最终伤害，返回整数，是乘算
int Card_ApplyOutgoingDamage(
	int base_damage, float target_x, float target_y, bool target_is_boss)
{
	if (base_damage <= 0) return 0;
	float multiplier = 1.0f;
	// 没有能力时保持原伤害

	if (Card_Has(kCardFocusPower)) { // 每一秒低速增加 1%
		multiplier *= 1.0f + g_FocusSeconds * kFocusBonusPerSecond;
		// 0~10 秒对应 1.00~1.10
	}

	if (target_is_boss && Card_Has(kCardCloseMagician)) {
		// 只对 BOSS 检查距离
		const DirectX::XMFLOAT2 player = GamePlayer_GetCenter();
		// 玩家中心

		const float dx = target_x - player.x; // 水平距离
		const float dy = target_y - player.y; // 垂直距离
		const float distance = sqrtf(dx * dx + dy * dy); // 欧氏距离

		const float near_ratio = std::clamp(
			// 120 内满额，600 外无加成
			(kCloseFarDistance - distance) /
			(kCloseFarDistance - kCloseNearDistance), 0.0f, 1.0f);

		multiplier *= 1.0f + near_ratio * kCloseMaxBonus;
			// 近战满额加成与距离都由顶部参数管理
	}

	if (Card_Has(kCardYasha)) multiplier *= kYashaDamageScale;
	// 夜叉形态固定再乘 20%
	if (!target_is_boss && Card_Has(kCardZakoBuster))multiplier *= kZakoDamageScale;
	// 杂鱼退散固定再乘 30%（非boss）

	const float exact = base_damage * multiplier + g_DamageRemainder;
	// 带回旧尾数
	const int result = static_cast<int>(floorf(exact));
	// 只取完整伤害，向下取整

	g_DamageRemainder = exact - static_cast<float>(result);
	// 小数保存起来 下一发用（exact会加上）

	return std::max(1, result);
	// 原伤害为正时，任何倍率组合都至少造成 1 点
}

float Card_GetProgress(CardId id)
// 所有 HUD 进度都统一成 0~1
{
	if (id == kCardFocusPower) return g_FocusSeconds / kFocusMaxSeconds;
	// x秒就是满层
	if (id == kCardMagicShield) return 1.0f - g_ShieldCooldown / kShieldCooldownSeconds; 
	// 护盾的冷却，满条表示可用
	if (id == kCardDanmakuEnergy) return g_DanmakuEnergy / static_cast<float>(kDanmakuEnergyNeed);
	// x 擦触发
	if (id == kCardMiniHakkero) return g_HakkeroEnergy / static_cast<float>(kHakkeroNeed);
	// 八卦炉 擦满
	if (id == kCardTimeStop) return 1.0f - g_TimeStopCooldown / kTimeStopCooldownSeconds; 
	// 时停冷却计时，满条可触发
	if (id == kCardWrongAnswer) return 1.0f - g_WrongAnswerTimer / static_cast<float>(kWrongAnswerInterval); 
	// 错误答案的奖励弹 满时生成标记
	if (id == kCardGoldenFantasy) return g_GoldenPowerCount / static_cast<float>(kGoldenPowerNeed); 
	// 满 Power 后拾取 x 个 P 道具换 1 Boom
	if (id == kCardTide) return g_TideRemaining / kTideDurationSeconds;
	// 潮汐减速剩余时间，满条表示正在减速

	return 0.0f;
}

static DirectX::XMFLOAT2 GetBarrierCenter(int index)
{
	const DirectX::XMFLOAT2 player = GamePlayer_GetCenter(); 
	// 轨道永远围绕玩家中心
	const float angle = g_AbilityTime * kBarrierOrbitSpeed + index * 3.14159265f;
	// 两颗相差半圈
	return { player.x + cosf(angle) * kBarrierOrbitRadius,
		player.y + sinf(angle) * kBarrierOrbitRadius }; 
	// 半径 72
}

bool Card_BarrierBlocks(const CollisionCircle& bullet) 
// 每发敌弹最多检查两次圆碰撞
{
	if (!Card_Has(kCardBarrier)) return false; 

	for (int i = 0; i < 2; ++i) { 
		const DirectX::XMFLOAT2 orb = GetBarrierCenter(i); 
		const CollisionCircle guard{ orb.x, orb.y, kBarrierHitRadius }; 

		if (Collision_isOverlap(guard, bullet)) return true; 
		// 命中任意一颗就挡下
	}
	return false;
}

bool Card_TryPreventPlayerHit()
// 玩家中弹，询问卡片系统是否有能力挡下
{
	if (Card_Has(kCardMagicShield) && g_ShieldCooldown <= 0.0f) {
		// 有卡且已经冷却完成
		g_ShieldCooldown = kShieldCooldownSeconds;
		// 消费后从完整 30 秒开始恢复
		g_ShieldBreakFlash = 0.35f;
		// 破盾后短暂闪烁

		Sfx_Play(kSfxBreak, 0.70f); 
		// 即使是敌机身体撞破护盾、场上没有弹，也必须听见破碎声
		Danmaku_ClearToScore(false); 
		// 弹幕转成延迟吸取的分数

		return true;// 不进入死亡逻辑
	}

		// 护盾没拦住才轮到时停↓
	if (Card_Has(kCardTimeStop) && g_TimeStopCooldown <= 0.0f) {
		g_TimeStopCooldown = kTimeStopCooldownSeconds; // 从触发瞬间开始冷却
		g_TimeStopRemaining = kTimeStopDurationSeconds; // 接下来冻结世界
		Danmaku_ClearToScore(true);
		return true;
	}

	return false; // 进入死亡逻辑
}

float Card_GetEnemyBulletMoveScale(float x, float y)
// 只返回这一帧弹幕的移动倍率
{
	float scale = 1.0f;
	// 没有任何减速卡时保持原速

	if (Card_Has(kCardTide) && g_TideRemaining > 0.0f) {
		// 潮汐减速
		scale *= kTideMoveScale;
	}
	if (Card_Has(kCardMindsEye)) { 
		// 心眼
		const DirectX::XMFLOAT2 player = GamePlayer_GetCenter();
		const float dx = x - player.x;
		const float dy = y - player.y;
		const float radius = kMindsEyeRadius;
		// 使用卡的作用半径
		if (dx * dx + dy * dy <= radius * radius) {
			// 在作用范围内
			scale *= kMindsEyeMoveScale;
		}
	}

	return scale;
}

bool Card_TryUseFreeBomb()
{
	if (!g_FreeBombAvailable) return false;
	// 没卡或本关已经用过
	g_FreeBombAvailable = false;
	return true; 
	// 本次不扣库存，也不让符卡失败
}

float Card_ConsumeBombDuration(float base_seconds)
{
	float seconds = base_seconds;
	// 普通 Bomb 从原时长开始

	if (g_FirstBombAvailable) {
		// 超级炸弹增强第一枚实际启动的 Bomb
		seconds *= kSuperBombScale;
		g_FirstBombAvailable = false; 
		// 本关后续 Bomb 恢复正常
	}

	if (Card_Has(kCardYasha)) seconds += kYashaBombExtraSeconds;
	// 夜叉固定在最终时长上再加一秒

	return seconds;
	//玩家模块来保存时长
}

void Card_OnSpellCaptured() 
{
	if (!Card_Has(kCardSpellEnergy)) return;
	GamePlayer_AddLife(1);
	GamePlayer_AddBomb(1);
}

// 绘制八卦炉光炮
static void DrawHakkeroGlowDisc(float center_x, float center_y, float size,
	const DirectX::XMFLOAT4& color)
{
	Sprite_Draw(g_ShotAtlas,
		center_x - size * 0.5f,
		center_y - size * 0.5f,
		size, size,
		1216, 0, 64, 64,
		color);
}

// 画卡片相关的世界特效
void Card_DrawWorld()
{
	using DirectX::XMFLOAT4;
	const DirectX::XMFLOAT2 player = GamePlayer_GetCenter(); 

	if (Card_Has(kCardMindsEye)) {
		Sprite_Draw(g_ShotAtlas, player.x - kMindsEyeRadius, player.y - kMindsEyeRadius,
			kMindsEyeRadius * 2.0f, kMindsEyeRadius * 2.0f, 1216, 0, 64, 64,
			XMFLOAT4{ 0.45f, 0.70f, 1.0f, 0.10f }); 
		// 淡蓝圈
	}

	if (Card_Has(kCardMagicShield) && g_ShieldCooldown <= 0.0f) {
		Sprite_Draw(g_ShotAtlas, player.x - 58.0f, player.y - 58.0f,
			116.0f, 116.0f, 1216, 0, 64, 64,
			XMFLOAT4{ 0.35f, 0.75f, 1.0f, 0.24f }); 
		// 蓝色透明气泡包住玩家
	}

	if (g_ShieldBreakFlash > 0.0f) { 
		// 0.35 秒内画快速扩散的破碎闪
		const float p = 1.0f - g_ShieldBreakFlash / 0.35f;
		const float size = 116.0f + p * 100.0f;
		// 快速放大 向外扩张
		Sprite_Draw(g_ShotAtlas, player.x - size * 0.5f, player.y - size * 0.5f,
			size, size, 1216, 0, 64, 64,
			XMFLOAT4{ 0.65f, 0.90f, 1.0f, (1.0f - p) * 0.45f }); // 淡出
	}

	if (Card_Has(kCardBarrier)) { // 阴阳玉
		for (int i = 0; i < 2; ++i) { 
			const DirectX::XMFLOAT2 orb = GetBarrierCenter(i); 

			Sprite_DrawRotated(g_BarrierOrbTexture, orb.x, orb.y,
				48.0f, 48.0f, g_AbilityTime * 2.4f,
				XMFLOAT4{ 1.0f, 1.0f, 1.0f, 1.0f }); 
		}
	}

	// 绘制八卦炉光炮
	if (g_HakkeroBeamTime > 0.0f) {
		const float age = kHakkeroDuration - g_HakkeroBeamTime;

		// 0.12 秒展开、最后 0.30 秒收束，避免突然整块出现和消失。
		const float fade_in = std::clamp(
			age / kHakkeroFadeInSeconds, 0.0f, 1.0f);
		const float fade_out = std::clamp(
			g_HakkeroBeamTime / kHakkeroFadeOutSeconds, 0.0f, 1.0f);
		const float envelope = std::min(fade_in, fade_out);

		const float flicker =
			0.92f + 0.05f * sinf(age * 27.0f) + 0.03f * sinf(age * 43.0f);

		const float outer_size = PLAYFIELD_WIDTH * 0.82f * flicker;
		const float gold_size = PLAYFIELD_WIDTH * 0.67f * flicker;
		const float body_size = PLAYFIELD_WIDTH * 0.50f * flicker;
		const float core_size = PLAYFIELD_WIDTH * 0.29f * flicker;

			const float bottom_y = player.y + 10.0f;
			const float top_y = PLAYFIELD_TOP - 70.0f;

			for (int i = 0; i < kHakkeroVisualSegments; ++i) {
				const float t = i / static_cast<float>(kHakkeroVisualSegments - 1);
				// t=0 在玩家附近，t=1 在屏幕最远端。

				const float y = bottom_y + (top_y - bottom_y) * t;
				const float width = (kHakkeroNearVisualWidth
					+ (kHakkeroFarVisualWidth - kHakkeroNearVisualWidth) * t) * flicker;

				// 越远摆动越明显；炮口附近保持稳定，像能量被八卦炉约束住。
				const float wave =
					sinf(age * 18.0f + t * 8.0f) * (3.0f + 10.0f * t);
				const float x = player.x + wave;

				DrawHakkeroGlowDisc(x, y, width,
					XMFLOAT4{ 1.00f, 1.00f, 1.00f, 0.075f * envelope });
				DrawHakkeroGlowDisc(x, y, width * 0.78f,
					XMFLOAT4{ 1.00f, 1.00f, 1.00f, 0.13f * envelope });
				DrawHakkeroGlowDisc(x, y, width * 0.56f,
					XMFLOAT4{ 1.00f, 1.00f, 1.00f, 0.24f * envelope });
				DrawHakkeroGlowDisc(x, y, width * 0.30f,
					XMFLOAT4{ 1.00f, 1.00f, 1.00f, 0.40f * envelope });
			}

			const float muzzle = kHakkeroNearVisualWidth * flicker;
			DrawHakkeroGlowDisc(player.x, player.y, muzzle,
				XMFLOAT4{ 1.00f, 1.00f, 1.00f, 0.20f * envelope });
			DrawHakkeroGlowDisc(player.x, player.y, muzzle * 0.58f,
				XMFLOAT4{ 1.00f, 1.00f, 1.00f, 0.78f * envelope });
	}

}

// 计算八卦炉发射时的屏幕抖动偏移
DirectX::XMFLOAT2 Card_GetShakeOffset()
{
	if (!Card_IsHakkeroFiring()) return { 0.0f, 0.0f };

	const float age = kHakkeroDuration - g_HakkeroBeamTime;
	const float fade_in = std::clamp(
		age / kHakkeroFadeInSeconds, 0.0f, 1.0f);
	const float fade_out = std::clamp(
		g_HakkeroBeamTime / kHakkeroFadeOutSeconds, 0.0f, 1.0f);
	const float envelope = std::min(fade_in, fade_out);

	const float rumble = 0.82f + 0.18f * sinf(age * 31.0f);
	const float strength = kHakkeroShakePixels * envelope * rumble;

	return {
		sinf(age * 83.0f) * strength,
		cosf(age * 67.0f) * strength
	};
}

bool Card_IsTimeStopped()
{
	return g_TimeStopRemaining > 0.0f;
}

void Card_OnWrongAnswerHit()
{
	Score_Add(kWrongAnswerScore);
	Danmaku_ClearToScore(true); 
}

void Card_DrawScreenOverlay()
{
	using DirectX::XMFLOAT4;

	// timestop 绘制时停 时间停止的地方 遮罩
	if (Card_IsTimeStopped()) {
		Sprite_Draw(g_WhiteOverlay, 0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT,
			XMFLOAT4{ 0.72f, 0.72f, 0.72f, 0.18f });
		Sprite_Draw(g_WhiteOverlay, 0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT,
			XMFLOAT4{ 0.02f, 0.02f, 0.03f, 0.46f });
	}

	if (Card_IsHakkeroFiring()) {
		const float age = kHakkeroDuration - g_HakkeroBeamTime;
		const float fade_in = std::clamp(
			age / kHakkeroFadeInSeconds, 0.0f, 1.0f);
		const float fade_out = std::clamp(
			g_HakkeroBeamTime / kHakkeroFadeOutSeconds, 0.0f, 1.0f);
		const float envelope = std::min(fade_in, fade_out);

		// 高频但幅度很小：能感到能量闪动，不会频繁整屏爆白。
		const float flicker = 0.72f + 0.28f * sinf(age * 29.0f) * sinf(age * 29.0f);
		const float alpha = kHakkeroFlashAlpha * envelope * flicker
			* Settings_Get().flash_strenght;

		Sprite_Draw(g_WhiteOverlay,
			0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT,
			XMFLOAT4{ 1.0f, 1.0f, 1.0f, alpha });
	}

}

// 返回八卦炉本帧造成的伤害
int Card_GetHakkeroFrameBaseDamage()
{
	return g_HakkeroFrameBaseDamage;
}

bool Card_HakkeroHits(const CollisionCircle& target)
{
	const DirectX::XMFLOAT2 player = GamePlayer_GetCenter();
	const float half_width = kHakkeroHitboxWidth * 0.5f;

	const float left = player.x - half_width;
	const float right = player.x + half_width;
	const float top = PLAYFIELD_TOP;
	const float bottom = player.y;

	return target.x + target.radius >= left
		&& target.x - target.radius <= right
		&& target.y + target.radius >= top
		&& target.y - target.radius <= bottom;
	// 计算八卦炉的伤害碰撞范围 高度就是屏幕高度
}

int Card_GetPowerMaxBonus()
{
	return Card_Has(kCardSuperFirepower) ? kSuperPowerBonus : 0;
	// 有卡 +火力上限，没卡 +0
}

float Card_GetDeathbombWindow(float base_time)
{
	if (!Card_Has(kCardExorcismBell)) return base_time;

	return std::max(base_time, kBellDeathbombSeconds); 
	// 有卡时放宽
}

void Card_OnPowerItemCollected()
{
	if (!Card_Has(kCardGoldenFantasy)) return;
	if (GamePlayer_GetPower() < GamePlayer_GetPowerMax()) return;

	++g_GoldenPowerCount;
	// 一枚道具记一次
	if (g_GoldenPowerCount < kGoldenPowerNeed) return;
	// 未满 20，继续积累

	g_GoldenPowerCount -= kGoldenPowerNeed; 
	GamePlayer_AddBomb(1);
}

void Card_OnBombStarted()
{
	if (!Card_Has(kCardTide)) return;  
	g_TideRemaining = kTideDurationSeconds; 
	// 每次成功 Bomb 都把持续时间刷新为十秒
}
