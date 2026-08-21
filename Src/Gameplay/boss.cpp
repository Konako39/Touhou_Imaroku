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
static int g_TexId{ TEXTURE_INVALID_ID };
static int g_TexWhite{ TEXTURE_INVALID_ID };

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
	if (!g_Def || g_TexId == TEXTURE_INVALID_ID) return 0.0f;

	const DirectX::XMUINT2 texture_size = Texture_GetSize(g_TexId);
	// 读取源图像素尺寸
	if (texture_size.y == 0) return g_Def->size;

	const float aspect =
		// 计算源图宽高比
		static_cast<float>(texture_size.x) /
		static_cast<float>(texture_size.y); 
	return g_Def->size * aspect; 
	// size 表示显示高度，据此求宽度
}


static void StartPhase(int phase)
{
	//换阶段出符卡宣言的音乐
	Sfx_Play(kSfxSpell);

	g_Phase = phase;
	g_Hp = g_Def->phases[phase].hp;
	g_PhaseTime = 0.0f;
	g_PhaseFailed = false;      // 新阶段，收取重新开始，这里重置为false
	ResetFireTimers();          // 节拍器清零
	g_MoveTimer = 1.0f;         // 1 秒后开始游走

	if (phase == 0) {
		g_BattleStartedEvent = true;
		// 只由第一阶段投递一次换曲通知 后续阶段不触发（暂时）
	}
}

void Boss_Start(const BossDef* def)
{
	g_Def = def;
	g_TexId = Texture_Load(def->texture_file);
	g_TexWhite = Texture_Load(L"Assets/Images/white.png");
	g_BattleStartedEvent = false;
	//初始是false

	// 从弹幕区上方【正外侧】出发
	g_X = PLAYFIELD_CENTER_X;
	g_Y = PLAYFIELD_TOP - 150.0f;      // 在区外，画框会挡住她
	g_TargetX = PLAYFIELD_CENTER_X;
	g_TargetY = kHomeY;
	g_BonusPopTimer = 0.0f;
	EnterState(kBossEnter);
}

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
	Texture_Release(g_TexId);
	Texture_Release(g_TexWhite);
	g_TexId = g_TexWhite = TEXTURE_INVALID_ID;
	g_State = kBossIdle;
	g_Def = nullptr;
	g_BattleStartedEvent = false;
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

		g_MoveTimer = 2.0f + static_cast<float>(std::rand() % 1500) / 1000.0f;  // 2.0~3.5 秒
	}

	// 指数缓动飘过去
	g_X += (g_TargetX - g_X) * kMoveEase * dt;
	g_Y += (g_TargetY - g_Y) * kMoveEase * dt;
}

//-----------------------------------------------------------------------------
// 阶段结束（打掉血 or 时间到）
//-----------------------------------------------------------------------------
static void FinishPhase(bool by_damage)
{
	const BossPhase& ph = g_Def->phases[g_Phase];

	Danmaku_ClearAll();  // 清屏
	GameItem_CreateScatter(kItemPowerSmall, g_X, g_Y, 4);
	GameItem_CreateScatter(kItemPoint, g_X, g_Y, 4);
	//掉点宝

	// 符卡收取：【是符卡】+【打掉的】+【全程没死没 Bomb】
	if (ph.spell_name && by_damage && !g_PhaseFailed) {
		Score_Add(ph.capture_bonus);
		g_BonusPopValue = ph.capture_bonus;
		g_BonusPopTimer = 2.5f;
	}

	if (g_Phase + 1 >= g_Def->phase_count) {
		// ---- 最后一管：大爆炸 ----
		GameExplosion_Create(kEnemyExplosion, g_X - 64.0f, g_Y - 64.0f);
		GameItem_CreateScatter(kItemPowerBig, g_X, g_Y, 2);
		GameItem_CreateScatter(kItemPoint, g_X, g_Y, 6);
		Score_Add(10000);
		EnterState(kBossExplode);
	}
	else {
		EnterState(kBossInterlude);
	}
}

void Boss_Update(float dt)
{
	if (g_State == kBossIdle || g_State == kBossDone) return;
	g_Timer += dt;
	if (g_BonusPopTimer > 0.0f) g_BonusPopTimer -= dt;
	//那个收取成功的字的剩余时间计算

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
	{               //这个 case 里有变量声明 大括号
		g_PhaseTime += dt;
		UpdateWander(dt);

		// 本阶段的弹幕函数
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
		if (fmodf(g_Timer, 0.25f) < dt) {  // 每 0.25 秒触发一次
			GameExplosion_Create(kEnemyExplosion,
				g_X - 64.0f + static_cast<float>(std::rand() % 160 - 80),  // 随机偏移
				g_Y - 64.0f + static_cast<float>(std::rand() % 160 - 80));
		}
		if (g_Timer >= 1.2f) {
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

	case kBossPostTalk:
		if (!Dialogue_IsActive()) {
			GamePlayer_SetFireEnabled(true);
			EnterState(kBossDone);
		}
		break;

	default: break;
	}
}


void Boss_Draw()
{
	if (g_State == kBossIdle || g_State == kBossDone) return;

	// ---- 机体（击破演出中闪烁淡出）----
	if (g_State != kBossExplode || fmodf(g_Timer, 0.1f) < 0.05f) {
		const float draw_h = g_Def->size;
		const float draw_w = GetBossDrawWidth();
		// 根据源图比例计算显示宽度
		Sprite_Draw( g_TexId,
			g_X - draw_w * 0.5f, g_Y - draw_h * 0.5f,
			draw_w,draw_h);
	}

	// ---- 战斗 UI：血条/名字/符卡名/剩余时间 ----
	if (g_State == kBossFight) {
		const BossPhase& ph = g_Def->phases[g_Phase];

		// 血条：弹幕区顶部通栏。底槽深红，上面按血量比例盖亮红
		const float barX = PLAYFIELD_LEFT + 12.0f;
		const float barW = PLAYFIELD_WIDTH - 24.0f;
		const float barY = PLAYFIELD_TOP + 10.0f;
		const float ratio = ph.hp > 0 ? (float)g_Hp / ph.hp : 0.0f;

		Sprite_Draw(g_TexWhite, barX, barY, barW, 8.0f,
			XMFLOAT4{ 0.35f, 0.05f, 0.05f, 0.85f });            // 底槽（永远整条）
		Sprite_Draw(g_TexWhite, barX, barY, barW * ratio, 8.0f, // ★宽度 = 比例
			XMFLOAT4{ 1.0f, 0.25f, 0.30f, 0.95f });             // 亮红（会缩短）

		// 剩余阶段数：血条左下的小星星
		const int remain = g_Def->phase_count - g_Phase - 1;
		for (int i = 0; i < remain; ++i) {
			Sprite_Draw(g_TexWhite, barX + i * 20.0f, barY + 14.0f, 12.0f, 12.0f,
				XMFLOAT4{ 0.5f, 0.9f, 1.0f, 0.9f });
		}

		// BOSS 名（左上）与符卡名（右上）
		Font_Draw(g_Def->name, barX, barY + 32.0f, 24.0f,
			XMFLOAT4{ 1.0f, 1.0f, 1.0f, 0.9f });
		if (ph.spell_name) {
			const float w = Font_MeasureWidth(ph.spell_name, 28.0f);
			Font_Draw(ph.spell_name, PLAYFIELD_RIGHT - 12.0f - w, barY + 32.0f, 28.0f,
				//                    ↑右对齐：右边界 - 边距 - 文字宽
				XMFLOAT4{ 1.0f, 0.85f, 0.3f, 0.95f });
		}

		// 剩余秒数（右上角大数字，最后 10 秒变红）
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
		g_Hp = 0; // 卡在0 不然血条比例会是负数 上面画血条就出毛病了
		Sfx_Play(kSfxEnemyDie);
		FinishPhase(true);
	}
}

