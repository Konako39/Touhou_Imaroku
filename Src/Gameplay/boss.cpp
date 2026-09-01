//-----------------
//BOSS状态机
//-----------------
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
#include "sfx.h"
#include "direct3d.h"
#include <algorithm>
#include "../Gameplay/fight_pose.h" 

using namespace DirectX;


enum BossState
{
	kBossIdle,       // 没有 BOSS ,还在等待
	kBossEnter,      // 入场飞行中
	kBossPreTalk,    // 战前对话
	kBossFight,      // 阶段战斗中
	kBossInterlude,  // 阶段间幕间（清屏/掉宝/符卡宣言准备）
	kBossExplode,    // 击破大爆炸演出
	kBossPostTalk,   // 战后对话
	kBossDone,       // 全部完结
};

static BossState g_State(kBossIdle);
static float g_Timer{ 0.0f };	//当前状态持续秒数
static const BossDef* g_Def{ nullptr };

static float g_X{}, g_Y{};	//BOSS中心
static float g_TargetX{}, g_TargetY{};//移动目标点
static float g_MoveTimer{ 0.0f };	//距下次游走时间计数

static int g_TexId[kFlightPoseMax]{
	TEXTURE_INVALID_ID,
	TEXTURE_INVALID_ID,
	TEXTURE_INVALID_ID,
};
static FlightPose g_FlightPose{ kFlightNeutral }; // 当前战斗姿态

static int g_TexWhite{ TEXTURE_INVALID_ID };
static int g_TexSpellCardMarker{ TEXTURE_INVALID_ID };
static int g_CutinTex{ TEXTURE_INVALID_ID };

static constexpr float kCutinInSeconds{ 0.35f }; //进入需要秒数
static constexpr float kCutinHoldSeconds{ 0.75f }; //进入后保持多少秒
static constexpr float kCutinOutSeconds{ 0.45f }; //退出需要秒数
//总时长
static constexpr float kCutinTotal{kCutinInSeconds+kCutinHoldSeconds+kCutinOutSeconds };
static float g_CutinTime{ kCutinTotal };
// 等于总时长表示当前不播放

static int g_Phase{ 0 };               // 当前阶段号
static int g_Hp{ 0 };
static float g_PhaseTime{ 0.0f };      // 本阶段已进行秒数
static bool g_PhaseFailed{ false };    // 本阶段玩家死过/Bomb 过（符卡收取泡汤）
static float g_BonusPopTimer{ 0.0f };  // "收取成功"飘字剩余时间
static bool g_BattleStartedEvent{ false };
//boss开战通知
static long long g_BonusPopValue{ 0 };

// BOSS 定位：舞台上方黄金位置
static constexpr float kHomeY = PLAYFIELD_TOP + 190.0f;
static constexpr float kEnterEase = 3.5f;         // 入场缓动系数
static constexpr float kMoveEase = 2.5f;         // 游走缓动系数
static constexpr float kBodyRadiusRatio = 0.35f;  // 碰撞半径 = 尺寸 × 比例

// 符卡收取领取hp和player的事件通知
static bool g_SpellCapturedEvent{};

// ---- 弹幕函数,各路弹幕各自计算 ----
static float g_FireAcc[4]{};

bool BossFireEvery(int slot, float interval, float dt)
{
	if (slot < 0 || slot >= 4) return false;

	g_FireAcc[slot] += dt;              // 累加时间
	if (g_FireAcc[slot] >= interval) {
		g_FireAcc[slot] -= interval;  //归零会有误差 dt可能会一次加到interval以上
		return true;
	}
	return false;
}

static bool Cutin_IsActive()
{
	return g_CutinTex != TEXTURE_INVALID_ID
		&& g_CutinTime < kCutinTotal; // 有立绘且时间尚未走到结尾
}

//4阶段完了重启
static void ResetFireTimers()
{
	for (int i = 0; i < 4; ++i) g_FireAcc[i] = 0.0f;
}

static void EnterState(BossState s)
{
	g_State = s;
	g_Timer = 0.0f;
}

static float GetBossDrawWidth()
{
	if (!g_Def ) return 0.0f;

	const int texture_id = g_TexId[g_FlightPose];
	// 取得当前姿态纹理
	if (texture_id == TEXTURE_INVALID_ID) return 0.0f;

	const DirectX::XMUINT2 texture_size = Texture_GetSize(texture_id);


	if (texture_size.y == 0) return g_Def->size;

	// 纹理宽高比 = 宽度 ÷ 高度
	const float aspect =
		static_cast<float>(texture_size.x) /
		static_cast<float>(texture_size.y);
	return g_Def->size * aspect;
	// 固定高度，按比例求宽度
}


static void StartPhase(int phase)
{

	g_Phase = phase;
	g_Hp = g_Def->phases[phase].hp;
	g_PhaseTime = 0.0f;

	const BossPhase& next_phase = g_Def->phases[phase];
	if (next_phase.spell_name && g_CutinTex != TEXTURE_INVALID_ID) {
		Sfx_Play(kSfxSpell);
		g_CutinTime = 0.0f;
	}
	else {
		g_CutinTime= kCutinTotal;
		//非符卡保持演出关闭
	}

	g_PhaseFailed = false;      // 新阶段，收取重新开始，这里重置为false
	ResetFireTimers();          // 节拍器清零
	g_MoveTimer = 2.0f;         // 2 秒后开始游走

	if (phase == 0) {
		g_BattleStartedEvent = true;
		// 只由第一阶段投递一次换曲通知 后续阶段不触发（暂时）
	}
}

void Boss_Start(const BossDef* def)
{

	g_Def = def;

	g_TexId[kFlightNeutral] = Texture_Load(def->texture_neutral_file);
	g_TexId[kFlightLeft] =
		Texture_Load(def->texture_left_file);
	g_TexId[kFlightRight] = Texture_Load(def->texture_right_file);
	g_FlightPose = kFlightNeutral;

	g_TexWhite = Texture_Load(L"Assets/Images/white.png");
	g_TexSpellCardMarker = Texture_Load(L"Assets/Images/card/card_item.png");
	g_CutinTex = def->cutin_file ? Texture_Load(def->cutin_file) : TEXTURE_INVALID_ID; 
	g_CutinTime = kCutinTotal;// Start 时总时长

	g_BattleStartedEvent = false;
	g_SpellCapturedEvent = false;
	//初始是false

	// 从弹幕区上方【正外侧】出发
	g_X = PLAYFIELD_CENTER_X;
	g_Y = PLAYFIELD_TOP - 150.0f;      // 在区外，画框会挡住她
	g_TargetX = PLAYFIELD_CENTER_X;
	g_TargetY = kHomeY;
	g_BonusPopTimer = 0.0f;
	EnterState(kBossEnter);
}

#ifdef _DEBUG
void Boss_DebugStartPhase(int phase)
{
	if (!g_Def || g_Def->phase_count <= 0) return;
	phase = std::max(0, std::min(phase, g_Def->phase_count - 1));
	Dialogue_ForceEnd();
	Danmaku_ClearAll();
	g_X = PLAYFIELD_CENTER_X;
	g_Y = kHomeY;
	g_TargetX = g_X;
	g_TargetY = g_Y;
	StartPhase(phase);
	g_CutinTime = kCutinTotal;
	g_BattleStartedEvent = false;
	EnterState(kBossFight);
}
#endif

bool Boss_IsActive() { return g_State != kBossIdle && g_State != kBossDone; }
bool Boss_IsFinished() { return g_State == kBossDone; }
bool Boss_InBattle() { return g_State == kBossFight; }
bool Boss_TakeBattleStarted()
{
	if (!g_BattleStartedEvent) return false; 
	g_BattleStartedEvent = false; //通知了后立刻改为false
	return true;//这一帧将其切曲事件传递
}


void Boss_ForceEnd()
{
	for (int i = 0; i < kFlightPoseMax; ++i) {
		Texture_Release(g_TexId[i]);
		g_TexId[i] = TEXTURE_INVALID_ID;
	}
	g_FlightPose = kFlightNeutral;
	// 清掉上一位 BOSS 的姿态

	Texture_Release(g_TexWhite);
	Texture_Release(g_TexSpellCardMarker);
	Texture_Release(g_CutinTex);

	g_TexWhite = TEXTURE_INVALID_ID;
	g_TexSpellCardMarker = TEXTURE_INVALID_ID;
	g_CutinTex = TEXTURE_INVALID_ID;
	g_CutinTime = kCutinTotal;//强制结束演出
	g_State = kBossIdle;
	g_Def = nullptr;
	g_BattleStartedEvent = false;
	g_SpellCapturedEvent = false;
	// 强制结束时丢弃尚未消费的旧事件
}

void Boss_NotifyPlayerFail()
{
	if (g_State == kBossFight) 
		g_PhaseFailed = true;
	//  ↑只在战斗中记账。对话时死了不算（对话时本来也死不了）
}

//-----------------------------------------------------------------------------
// 阶段战斗中的默认游走：每几秒秒在上方区域随机挑个新落点，缓动飘过去
//-----------------------------------------------------------------------------
static void UpdateWander(float dt)
{
	g_MoveTimer -= dt;
	if (g_MoveTimer <= 0.0f) {
		// 只在弹幕区【中间 60%】的横向范围活动，不贴边
		const float bandL = PLAYFIELD_LEFT + PLAYFIELD_WIDTH * 0.2f;
		const float bandW = PLAYFIELD_WIDTH * 0.6f;

		g_TargetX = bandL + static_cast<float>(std::rand() % 1000) / 1000.0f * bandW;
		//                  ↑rand()%1000 得 0~999，÷1000 得 0.0~0.999 的小数
		g_TargetY = kHomeY + static_cast<float>(std::rand() % 120 - 60);  // 上下浮动 ±60

		g_MoveTimer = 4.0f + static_cast<float>(std::rand() % 3000) / 1000.0f;  // 4.0~7.0 秒
	}

	// 指数缓动飘过去
	g_X += (g_TargetX - g_X) * kMoveEase * dt;
	g_Y += (g_TargetY - g_Y) * kMoveEase * dt;
}

//-----------------------------------------------------------------------------
// 阶段结束（打掉血 or 时间到）
//-----------------------------------------------------------------------------
static void FinishPhase(bool captured)
{
	const BossPhase& ph = g_Def->phases[g_Phase];

	Danmaku_ClearAll();  // 清屏
	GameItem_CreateScatter(kItemPowerBig, g_X, g_Y, 1);
	GameItem_CreateScatter(kItemPoint, g_X, g_Y, 4);
	//掉点宝

	// 符卡收取：【是符卡】+【打掉的】+【全程没死没 Bomb】
	if (ph.spell_name && captured && !g_PhaseFailed) {
		g_SpellCapturedEvent = true;
		Score_Add(ph.capture_bonus);
		g_BonusPopValue = ph.capture_bonus;
		g_BonusPopTimer = 2.5f;
	}

	if (g_Phase + 1 >= g_Def->phase_count) {
		// ---- 最后一管：大爆炸 ----
		const bool giant_finale = g_Def->size >= 300.0f;
		const int opening_bursts = giant_finale ? 5 : 1;
		const float spread = giant_finale ? g_Def->size * 0.42f : 0.0f;
		for (int i = 0; i < opening_bursts; ++i) {
			const float ox = opening_bursts == 1 ? 0.0f
				: static_cast<float>(std::rand() % 2001 - 1000) / 1000.0f * spread;
			const float oy = opening_bursts == 1 ? 0.0f
				: static_cast<float>(std::rand() % 2001 - 1000) / 1000.0f * spread;
			GameExplosion_Create(kEnemyExplosion, g_X - 64.0f + ox, g_Y - 64.0f + oy);
		}
		if (giant_finale) {
			Danmaku_Flash({ 1.0f, 0.22f, 0.08f, 0.32f }, 0.55f);
		}
		GameItem_CreateScatter(kItemPowerBig, g_X, g_Y, 2);
		GameItem_CreateScatter(kItemPoint, g_X, g_Y, 6);
		Score_Add(10000);
		const int card_count = std::max(0, g_Def->card_drop_count);
		GameItem_CreateScatter(kItemCard, g_X, g_Y, card_count);
		//掉卡，因为每个boss不一样所以这里获取card_count
		EnterState(kBossExplode);
	}
	else {
		EnterState(kBossInterlude);
	}
}

void Boss_Update(float dt)
{
	if (g_State == kBossIdle || g_State == kBossDone) return;
	const float previous_x = g_X;
	g_Timer += dt;
	if (g_BonusPopTimer > 0.0f) g_BonusPopTimer -= dt;
	//那个收取成功的字的剩余时间计算

	if (Cutin_IsActive()) {
		g_CutinTime = std::min(g_CutinTime + dt,kCutinTotal);
	}//如果活动，计算立绘计时器

	switch (g_State) {

	case kBossEnter:
		// 指数缓动入场：先快后慢，1.8 秒后视为就位
		g_X += (g_TargetX - g_X) * kEnterEase * dt;
		g_Y += (g_TargetY - g_Y) * kEnterEase * dt;
		if (g_Timer >= 1.8f) {                   // 用时间判断，不用距离，不然无限了
			if (g_Def->pre_talk) {
				Dialogue_Start(g_Def->pre_talk);
				GamePlayer_SetFireEnabled(false);
				EnterState(kBossPreTalk);
			}
			else {
				GamePlayer_SetFireEnabled(true);
				StartPhase(0);
				EnterState(kBossFight);
			}
		}
		break;

	case kBossPreTalk:
		if (!Dialogue_IsActive()) {              // 对话自己会结束
			GamePlayer_SetFireEnabled(true);
			StartPhase(0);
			EnterState(kBossFight);
		}
		break;

	case kBossFight:
	{    //这个 case 

		if (Cutin_IsActive()) break;
		//如果在立绘演出的时候，不推演之后的逻辑

		g_PhaseTime += dt;
		if (!g_Def->stationary) UpdateWander(dt);
		// 部分 BOSS 可通过定义表关闭随机游走

		// 本阶段的弹幕函数
		g_Def->phases[g_Phase].pattern(g_X, g_Y, g_PhaseTime, dt);

		if (g_PhaseTime >= g_Def->phases[g_Phase].time_limit) {
			// 普通符超时失败；耐久符坚持到时间结束即视作成功。
			FinishPhase(g_Def->phases[g_Phase].survival);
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
	{
		const bool giant_finale = g_Def->size >= 300.0f;
		const float explosion_duration = giant_finale ? 2.6f : 1.2f;
		const float explosion_interval = giant_finale ? 0.14f : 0.25f;
		const float spread = giant_finale ? g_Def->size * 0.48f : 80.0f;
		if (fmodf(g_Timer, explosion_interval) < dt) {
			GameExplosion_Create(kEnemyExplosion,
				g_X - 64.0f + static_cast<float>(std::rand() % 2001 - 1000) / 1000.0f * spread,
				g_Y - 64.0f + static_cast<float>(std::rand() % 2001 - 1000) / 1000.0f * spread);
		}
		if (g_Timer >= explosion_duration) {
			if (g_Def->post_talk) {
				Dialogue_Start(g_Def->post_talk);
				GamePlayer_SetFireEnabled(false);
				EnterState(kBossPostTalk);
			}
			else {
				EnterState(kBossDone);
			}
		}
		break;
	}

	case kBossPostTalk:
		if (!Dialogue_IsActive()) {
			GamePlayer_SetFireEnabled(true);
			EnterState(kBossDone);
		}
		break;

	default: break;
	}

	//用x位移计算下一帧的状态
	const float moved_x = g_X - previous_x;
	if (moved_x < -0.20f) {
		g_FlightPose = kFlightLeft;
	}
	else if (moved_x > 0.20f) {
		g_FlightPose = kFlightRight;
	}
	else {
		g_FlightPose = kFlightNeutral;
	}

}


void Boss_Draw()
{
	if (g_State == kBossIdle || g_State == kBossDone) return;

	// 符卡气氛层：很淡的场景色与呼吸残像。它们画在判定物之前，
	// 只负责让六张终符拥有连续的“胎动”舞台，不遮挡弹缝。
	if (g_State == kBossFight && g_Def->phases[g_Phase].aura != kBossAuraNone) {
		const BossPhase& ph = g_Def->phases[g_Phase];
		XMFLOAT4 aura{ 1.0f, 0.30f, 0.12f, 1.0f };
		switch (ph.aura) {
		case kBossAuraHeartbeat:  aura = { 1.0f, 0.30f, 0.50f, 1.0f }; break;
		case kBossAuraUmbilical:  aura = { 0.72f, 0.22f, 1.0f, 1.0f }; break;
		case kBossAuraPrismatic: {
			const float hue = g_PhaseTime * 0.55f;
			aura = {
				0.62f + 0.35f * sinf(hue),
				0.62f + 0.35f * sinf(hue + 2.094f),
				0.62f + 0.35f * sinf(hue + 4.188f), 1.0f };
			break;
		}
		case kBossAuraInverted:   aura = { 0.18f, 0.82f, 1.0f, 1.0f }; break;
		case kBossAuraInfinity:   aura = { 0.42f, 0.28f, 1.0f, 1.0f }; break;
		case kBossAuraApocalypse: aura = { 1.0f, 0.12f, 0.16f, 1.0f }; break;
		default: break;
		}

		const float progress = ph.time_limit > 0.0f
			? std::clamp(g_PhaseTime / ph.time_limit, 0.0f, 1.0f) : 0.0f;
		const float pulse_speed = ph.aura == kBossAuraApocalypse
			? 4.5f + progress * 8.0f : 4.5f;
		const float pulse = 0.5f + 0.5f * sinf(g_PhaseTime * pulse_speed);
		Sprite_Draw(g_TexWhite, PLAYFIELD_LEFT, PLAYFIELD_TOP,
			PLAYFIELD_WIDTH, PLAYFIELD_HEIGHT,
			XMFLOAT4{ aura.x, aura.y, aura.z, 0.018f + pulse * 0.022f });

		const int aura_texture = g_TexId[kFlightNeutral];
		if (aura_texture != TEXTURE_INVALID_ID) {
			const float draw_h = g_Def->size;
			const float draw_w = GetBossDrawWidth();
			const float rotation = sinf(g_PhaseTime * 0.42f) * 0.10f;
			Sprite_DrawRotated(aura_texture, g_X, g_Y,
				draw_w * (1.10f + pulse * 0.05f), draw_h * (1.10f + pulse * 0.05f),
				rotation, XMFLOAT4{ aura.x, aura.y, aura.z, 0.10f });
			Sprite_DrawRotated(aura_texture, g_X, g_Y,
				draw_w * (1.26f + pulse * 0.08f), draw_h * (1.26f + pulse * 0.08f),
				-rotation, XMFLOAT4{ aura.z, aura.x, aura.y, 0.045f });
		}
	}

	// ---- 机体（击破演出中闪烁淡出）----
	if (g_State != kBossExplode || fmodf(g_Timer, 0.1f) < 0.05f) {
		float draw_h = g_Def->size;
		float draw_w = GetBossDrawWidth();
		XMFLOAT4 body_color{ 1.0f, 1.0f, 1.0f, 1.0f };
		if (g_State == kBossExplode && g_Def->size >= 300.0f) {
			const float progress = std::clamp(g_Timer / 2.6f, 0.0f, 1.0f);
			const float swell = 1.0f + progress * 0.12f;
			draw_h *= swell;
			draw_w *= swell;
			body_color = {
				1.0f,
				0.72f + 0.28f * (1.0f - progress),
				0.62f + 0.38f * (1.0f - progress),
				1.0f - progress * 0.82f };
		}
		// 根据源图比例计算显示宽度
		Sprite_Draw(g_TexId[g_FlightPose],
			g_X - draw_w * 0.5f, g_Y - draw_h * 0.5f,
			draw_w, draw_h, body_color);
	}

	// ---- 战斗 UI：血条/名字/符卡名/剩余时间 ----
	if (g_State == kBossFight) {
		const BossPhase& ph = g_Def->phases[g_Phase];

		// 血条：弹幕区顶部通栏。底槽深红，上面按血量比例盖亮红
		const float barX = PLAYFIELD_LEFT + 12.0f;
		const float barW = PLAYFIELD_WIDTH - 24.0f;
		const float barY = PLAYFIELD_TOP + 10.0f;
		const float ratio = ph.survival
			? std::max(0.0f, 1.0f - g_PhaseTime / std::max(ph.time_limit, 0.001f))
			: (ph.hp > 0 ? static_cast<float>(g_Hp) / ph.hp : 0.0f);

		Sprite_Draw(g_TexWhite, barX, barY, barW, 8.0f,
			XMFLOAT4{ 0.35f, 0.05f, 0.05f, 0.85f });            // 底槽（永远整条）
		Sprite_Draw(g_TexWhite, barX, barY, barW * ratio, 8.0f, // ★宽度 = 比例
			XMFLOAT4{ 1.0f, 0.25f, 0.30f, 0.95f });             // 亮红（会缩短）

		// 血条下方显示当前及后续符卡数量，使用透明背景的红色斜卡资源。
		int remaining_spell_cards = 0;
		for (int phase = g_Phase; phase < g_Def->phase_count; ++phase) {
			if (g_Def->phases[phase].spell_name) ++remaining_spell_cards;
		}
		for (int i = 0; i < remaining_spell_cards; ++i) {
			Sprite_Draw(g_TexSpellCardMarker,
				barX + i * 26.0f, barY + 12.0f, 24.0f, 24.0f);
		}

		// BOSS 名（左上）与符卡名（右上）
		Font_Draw(g_Def->name, barX, barY + 40.0f, 24.0f,
			XMFLOAT4{ 1.0f, 1.0f, 1.0f, 0.9f });
		if (ph.spell_name) {
			const float w = Font_MeasureWidth(ph.spell_name, 28.0f);
			Font_Draw(ph.spell_name, PLAYFIELD_RIGHT - 12.0f - w, barY + 40.0f, 28.0f,
				//                    ↑右对齐：右边界 - 边距 - 文字宽
				XMFLOAT4{ 1.0f, 0.85f, 0.3f, 0.95f });
		}

		// 剩余秒数（右上角大数字，最后 10 秒变红）
		const int remainSec = static_cast<int>(ph.time_limit - g_PhaseTime) + 1;
		const XMFLOAT4 timeColor = remainSec <= 10
			? XMFLOAT4{ 1.0f, 0.3f, 0.3f, 1.0f }
		: XMFLOAT4{ 1.0f, 1.0f, 1.0f, 0.9f };
		Font_DrawNumber(remainSec, 2, PLAYFIELD_RIGHT - 70.0f, barY + 74.0f, 34.0f, timeColor);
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

void Boss_DrawOverlay()
{
	if (!Cutin_IsActive()) return; 
	if (!g_Def) return;
	const BossPhase& phase = g_Def->phases[g_Phase]; 
	if (!phase.spell_name) return;

	float alpha = 1.0f; // 本帧立绘和遮罩透明度
	float x = 0.0f;// 本帧立绘左上角 X

	const DirectX::XMUINT2 tex_size = Texture_GetSize(g_CutinTex);
	if (tex_size.y == 0) return;

	const float draw_h = 820.0f;
	const float draw_w = draw_h
		* static_cast<float>(tex_size.x)
		/ static_cast<float>(tex_size.y);
	const float hold_x = SCREEN_WIDTH - draw_w - 110.0f;
	// 完全进入后的停留 X
	const float outside_x = SCREEN_WIDTH + 40.0f;   
	// 完全位于屏幕右侧外
	const float y = SCREEN_HEIGHT - draw_h + 40.0f; 
	// 让人物底部靠近屏幕底边


	//开始进入的时候
	if (g_CutinTime < kCutinInSeconds) {
		float t = g_CutinTime / kCutinInSeconds;
		t = std::clamp(t, 0.0f, 1.0f);
		const float eased = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
		// 开始快、末尾慢
		alpha = t; // 进入同时从透明变不透明                               
		x = outside_x + (hold_x - outside_x) * eased;
		// 移到停留位置
	}
	//完全进入的时候 停留
	else if (g_CutinTime < kCutinInSeconds + kCutinHoldSeconds) {
		alpha = 1.0f;
		x = hold_x;
	}
	//渐变退出的时候
	else {
		float t = (g_CutinTime - kCutinInSeconds - kCutinHoldSeconds) / kCutinOutSeconds;
		t = std::clamp(t, 0.0f, 1.0f);
		alpha = 1.0f - t;
		x = hold_x + (outside_x - hold_x) * (t * t * t); 
		//  加速飞向右侧外
	}

	// 压暗战场，让立绘和符卡名清楚
	Sprite_Draw( 
		g_TexWhite,0.0f, 0.0f,
		SCREEN_WIDTH, SCREEN_HEIGHT,
		DirectX::XMFLOAT4{ 0.02f, 0.015f, 0.05f, 0.26f * alpha });

	// 符卡立绘，保留原始宽高比，不把人形立绘压成正方形
	Sprite_Draw(
		g_CutinTex,x, y,
		draw_w, draw_h,
		DirectX::XMFLOAT4{ 1.0f, 1.0f, 1.0f, alpha });

	// 符卡名字
	Font_Draw(
		phase.spell_name,PLAYFIELD_LEFT + 80.0f,PLAYFIELD_CENTER_Y - 40.0f,
		40.0f,
		DirectX::XMFLOAT4{ 1.0f, 0.88f, 0.45f, alpha });
}


CollisionCircle Boss_GetCollision()
{
	if (!Boss_InBattle()) return { 0.0f, 0.0f, 0.0f };   // 不在战斗 = 半径 0 = 撞不到
	return { g_X, g_Y, g_Def->size * kBodyRadiusRatio };
}

void Boss_ApplyDamage(int damage)
{
	if (!Boss_InBattle()) return;
	// 符卡宣言期间相位计时尚未开始；此时若能吃到残留/自动射击伤害，
	// 会让实际击破点比 BGM 设计落点提前一截。
	if (Cutin_IsActive()) return;
	if (g_Def->phases[g_Phase].survival) return;
	g_Hp -= damage;
	if (g_Hp <= 0) {
		g_Hp = 0; // 卡在0 不然血条比例会是负数 上面画血条就出毛病了
		Sfx_Play(kSfxEnemyDie);
		FinishPhase(true);
	}
}

bool Boss_TakeSpellCaptured()
{
	if (!g_SpellCapturedEvent) return false;
	g_SpellCapturedEvent = false;
	return true;
}
