//=============================================================================
// game.cpp 正式游玩场景
//=============================================================================
#include "game.h"
#include "player.h"
#include "bullet.h"
#include "enemy.h"
#include "explosion.h"
#include "collision.h"
#include "direct3d.h"
#include "input_keyboard.h"
#include "scene.h"
#ifdef _DEBUG
#include "DEBUG.h"
#endif
#include "playfield.h"
#include "textureManager.h"
#include "sprite.h"
#include <DirectXMath.h>
// XMFLOAT4 在这里定义
#include "danmaku.h"
#include "item.h"
#include "score.h"
#include "background.h"
#include "stage.h"
#include "dialogue.h"
#include "boss.h"
#include "font.h"
#include "../Hud/hud.h"

// 本局累计时间（秒），从进入游戏场景开始算
static float g_AccumulatedTime{};
static int g_TexWhiteId{ TEXTURE_INVALID_ID };
// 关卡流程：开场对话 → 道中 → BOSS → 过关
enum GamePhase { kPhaseOpening, kPhaseRoad, kPhaseBoss, kPhaseClear };
static GamePhase g_GamePhase{ kPhaseOpening };
static float g_ClearTimer{ 0.0f };




extern bool BossFireEvery(int slot, float interval, float dt);
// boss.cpp 提供的节拍器 这个函数在别的 .cpp 里定义


// ---- 第一关 开场剧本（灵梦独角戏）----
static const wchar_t* kReimuFiles[]{
	L"Assets/Images/Character/Reimu/Reimu_Normal.png",    // 0 号表情：普通
	L"Assets/Images/Character/Reimu/Reimu_AngrySmall.png",     // 1 号表情：不爽
};

static const DialogueLine kStage1Opening[]{
	{ kSideLeft, 0, L"博麗霊夢", L"また異変……結界の様子がおかしいわね。" },
	{ kSideLeft, 1, L"博麗霊夢", L"まあいいわ。誰の仕業だろうと、ぶっ飛ばせば分かること。" },
};

static const DialogueScript kStage1OpeningScript{
	kReimuFiles, 2,      // 左侧：灵梦 2 张差分
	kReimuFiles, 0,          // 右侧：没人（独白）
	kStage1Opening, 2,
};

//=============================================================================
// 第一关 BOSS 定义
//=============================================================================

static constexpr float kBPi = 3.14159265f;

//-----------------------------------------------------------------------------
// 非符 1：自机狙 5-way + 慢速弹环
//-----------------------------------------------------------------------------
static void Stage1BossNonspell1(float x, float y, float t, float dt)
{
	if (BossFireEvery(0, 0.9f, dt)) {
		Danmaku_FireNWay(
			KBulletSmall,
			{ 1.0f, 0.4f, 0.4f, 1.0f },
			x,
			y,
			Danmaku_AngleToPlayer(x, y),
			10.0f * kBPi / 180.0f,
			5,
			320.0f
		);
	}

	if (BossFireEvery(1, 2.2f, dt)) {
		Danmaku_FireRing(
			KBulletMid,
			{ 0.4f, 0.7f, 1.0f, 1.0f },
			x,
			y,
			t,
			22,
			170.0f
		);
	}
}

//-----------------------------------------------------------------------------
// 符卡 1：双向螺旋 + 大玉自机狙
//-----------------------------------------------------------------------------
static void Stage1BossSpell1(float x, float y, float t, float dt)
{
	if (BossFireEvery(0, 0.05f, dt)) {

		// 顺时针
		Danmaku_FireRing(
			KBulletSmall,
			{ 0.9f, 0.5f, 1.0f, 1.0f },
			x,
			y,
			t * 2.4f,
			3,
			240.0f,
			0.0f,
			0.25f
		);

		// 逆时针
		Danmaku_FireRing(
			KBulletSmall,
			{ 0.5f, 0.9f, 1.0f, 1.0f },
			x,
			y,
			-t * 2.4f,
			3,
			240.0f,
			0.0f,
			-0.25f
		);
	}

	if (BossFireEvery(1, 1.6f, dt)) {
		Danmaku_Fire(
			KBulletLarge,
			{ 1.0f, 0.3f, 0.3f, 1.0f },
			x,
			y,
			Danmaku_AngleToPlayer(x, y),
			300.0f
		);
	}
}

//-----------------------------------------------------------------------------
// 符卡 2：减速开花弹 + 2-way 自机狙
//-----------------------------------------------------------------------------
static void Stage1BossSpell2(float x, float y, float t, float dt)
{
	if (BossFireEvery(0, 0.8f, dt)) {
		Danmaku_FireRing(
			KBulletMid,
			{ 1.0f, 0.8f, 0.3f, 1.0f },
			x,
			y,
			t * 1.7f,
			26,
			380.0f,
			-180.0f,
			0.0f
		);
	}

	if (BossFireEvery(1, 0.5f, dt)) {
		Danmaku_FireNWay(
			KBulletSmall,
			{ 1.0f, 0.4f, 0.4f, 1.0f },
			x,
			y,
			Danmaku_AngleToPlayer(x, y),
			24.0f * kBPi / 180.0f,
			2,
			340.0f
		);
	}
}

// ---- BOSS的阶段表 ----
static const BossPhase kStage1BossPhases[]{
	{ nullptr,                 2200, 30.0f,      0, Stage1BossNonspell1 },
	{ L"夜符「星屑のロンド」",   2800, 45.0f, 100000, Stage1BossSpell1    },
	{ L"散符「満天の星の葬列」", 3200, 50.0f, 150000, Stage1BossSpell2    },
};

// ---- 战前/战后对话（复用第 8 章的立绘差分表 kReimuFiles）----
static const wchar_t* kBoss1Files[]{
	L"Assets/Images/Character/1DBOSS_EMO/emo_Normal.png",
	L"Assets/Images/Character/1DBOSS_EMO/emo_Agury.png",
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
	L"夜雀", L"Assets/Images/Character/1DBOSS_EMO/emo_jiti.png", 128.0f,
	kStage1BossPhases, 3,
	&kStage1PreScript, &kStage1PostScript,
};

//===================定义结束，函数开始======================

//-----------------------------------------------------------------------------
// 子弹打中敌人：双重循环检测圆形碰撞
// CHECK
//-----------------------------------------------------------------------------
static void CheckPlayerBulletEnemyCollision()
{
	// 倒序遍历：Overlap / Destroy 可能会把数组元素挪到前面，倒序更安全
	for (int b = GamePlayerBullet_ActiveCount() - 1; b >= 0; --b) {
		for (int e = GameEnemy_ActiveCount() - 1; e >= 0; --e) {
			// 两个圆没重叠 → 看下一只敌人
			if (!Collision_isOverlap(
				GamePlayerBullet_GetCollision(b),
				GameEnemy_GetCollision(e))) {
				continue;
			}
			// 打中了：敌人爆炸消失 + 这发子弹消失，然后换下一发子弹
			GameEnemy_ApplyDamage(e, GamePlayerBullet_GetDamage(b));  // 扣血，可能没死
			GamePlayerBullet_Overlap(b);                              // 子弹总是消失
			break;
		}
	}
}

static void CheckPlayerHitByDanmaku() {
	if (!GamePlayer_IsAlive() || GamePlayer_IsInvincible())
		return;

	const CollisionCircle hitbox = GamePlayer_GetHitbox();
	for (int i = Danmaku_ActiveCount() - 1;i >= 0;--i) {
		if (Collision_isOverlap(hitbox, Danmaku_GetCollision(i))) {
			GamePlayer_Kill();
			return;
		}
	}

}
//撞到敌人也GG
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


//-----------------------------------------------------------------------------
// 自机弹 X BOSS
//-----------------------------------------------------------------------------
static void CheckPlayerBulletBossCollision()
{
	if (!Boss_InBattle()) return;//没在战斗就不管了

	const CollisionCircle bossCircle = Boss_GetCollision();

	for (int b = GamePlayerBullet_ActiveCount() - 1; b >= 0; --b) {   // 倒序
		if (Collision_isOverlap(GamePlayerBullet_GetCollision(b), bossCircle)) {
			Boss_ApplyDamage(GamePlayerBullet_GetDamage(b));
			GamePlayerBullet_Overlap(b);                 // 子弹消失
		}
	}
}

//-----------------------------------------------------------------------------
// 自机判定点 X BOSS 机体
//-----------------------------------------------------------------------------
static void CheckPlayerBossBodyCollision()
{
	if (!Boss_InBattle()) return;
	if (!GamePlayer_IsAlive() || GamePlayer_IsInvincible()) return;
	if (Collision_isOverlap(GamePlayer_GetHitbox(), Boss_GetCollision())) {
		GamePlayer_Kill();
	}
}

//-----------------------------------------------------------------------------
// 擦弹：Graze+1、加分
//-----------------------------------------------------------------------------
static void CheckGraze()
{
	if (!GamePlayer_IsAlive() || GamePlayer_IsInvincible()) return;

	CollisionCircle gz = GamePlayer_GetHitbox();   // 拿到玩家的原判定点
	gz.radius = 40.0f;                             // 把半径放大到擦弹圈

	const int n = Danmaku_CheckGraze(gz);//传入函数里进行判断
	if (n > 0) {
		Score_AddGraze(n);
		Score_Add(500LL * n);                      // 每擦一发 +500
		//LL 后缀 = long long 防止 500*n溢出成 int
	}
}

//============================函数定义结束========================

void Game_Initialize()
{
	g_GamePhase = kPhaseOpening;
	g_ClearTimer = 0.0f;
	g_TexWhiteId = Texture_Load(L"Assets/Images/white.png");
	Background_Initialize(L"Assets/Images/bg_stage1.png", L"Assets/Images/bg_cloud.png");
	// 玩家出生在屏幕中间偏一点

	GamePlayer_Initialize(PLAYFIELD_CENTER_X-36.0f,PLAYFIELD_BOTTOM-120.0f);
	GamePlayerBullet_Initialize();
	GameEnemy_Initialize();
	GameExplosion_Initialize();
	Danmaku_Initialize();
	GameItem_Initialize();
	g_AccumulatedTime = 0.0f;
	Dialogue_Start(&kStage1OpeningScript);
	GamePlayer_SetFireEnabled(false);


#ifdef _DEBUG
	// Debug 版可画碰撞圆（目前 Draw 里没开调用）
	CollisionDebug_Initialize();
#endif

	Stage_Start(1);

	Hud_Initialize();
	Hud_ShowStageTitle(L"01", L"月夜の巡礼 ～ Night Bird");

}

void Game_Finalize()
{
	Texture_Release(g_TexWhiteId);    // 归还引用计数
	g_TexWhiteId = TEXTURE_INVALID_ID; // 【重要】把变量也置回无效值
	GameExplosion_Finalize();
	GamePlayer_Finalize();
	GamePlayerBullet_Finalize();
	GameEnemy_Finalize();
	Danmaku_Finalize();
	GameItem_Finalize();
	Background_Finalize();
	Boss_ForceEnd();
	Dialogue_ForceEnd();   // 防止暂停/退出时立绘纹理泄漏

#ifdef _DEBUG
	CollisionDebug_Finalize();
#endif
}

void Game_Update(float delta_time)
{
	g_AccumulatedTime += delta_time;

	// ---- 永远在跑的层 ----
	GamePlayer_Update(delta_time);
	GamePlayerBullet_Update(delta_time);
	GameExplosion_Update(delta_time);
	GameItem_Update(delta_time);
	Background_Update(delta_time);
	Danmaku_Update(delta_time);    // 敌弹现在永远在跑（对话时也让残弹飞完）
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
		// 道中放完 且 清场干净 → BOSS 登场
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

	// ---- 碰撞层（对话或非战斗期自动没对象可撞）----
	CheckPlayerBulletEnemyCollision();
	CheckGraze();//先判断擦弹 再判断死没死
	CheckPlayerHitByDanmaku();
	CheckPlayerEnemyBodyCollision();
	CheckPlayerBulletBossCollision();
	CheckPlayerBossBodyCollision();

	// Bomb 清场
	if (GamePlayer_IsBombing()) {
		Danmaku_ClearAll();
		Boss_NotifyPlayerFail();   //收取失败
		for (int e = GameEnemy_ActiveCount() - 1; e >= 0; --e) {
			GameEnemy_CollideOverlap(e);
		}
	}
	if (GamePlayer_IsGameOver()) {
		Scene_SetNextScene(kTitle);
	}

	// Enter → 切到暂停场景
	if (InputKeyboard_IsTrigger(KK_ENTER)) {
		Scene_SetNextScene(kPause);
	}
}

void Game_Draw()
{
	// 绘制顺序：先远的，后近的（后画的盖在上面）

	//------------------游戏滚动背景------------------
	Background_Draw();

	//------------------弹幕区的对象------------------
	GameItem_Draw();
	GameEnemy_Draw();
	Boss_Draw();
	GamePlayerBullet_Draw();
	GamePlayer_Draw();
	Danmaku_Draw();//画到自机上面
	GameExplosion_Draw();


	//-------------------对话框----------------------
	Dialogue_Draw();


	//-------------------过关显字-------------------
	if (g_GamePhase == kPhaseClear) {
		Font_Draw(L"STAGE CLEAR!", PLAYFIELD_CENTER_X - 130.0f, PLAYFIELD_CENTER_Y - 40.0f,
			44.0f, DirectX::XMFLOAT4{ 1.0f, 0.9f, 0.4f, 1.0f });
	}

	//-------------------画框-------------------
	//挡住飞出屏幕外的东西，毕竟不能碰到边缘马上删除
	const DirectX::XMFLOAT4 frame{0.10f,0.10f,0.16f,1.0f};

	Sprite_Draw(g_TexWhiteId, 0.0f, 0.0f,
		SCREEN_WIDTH, PLAYFIELD_TOP, frame);                    // 上条：整宽 × 36 高

	Sprite_Draw(g_TexWhiteId, 0.0f, PLAYFIELD_BOTTOM,
		SCREEN_WIDTH, SCREEN_HEIGHT - PLAYFIELD_BOTTOM, frame);// 下条：从 1044 到 1080

	Sprite_Draw(g_TexWhiteId, 0.0f, 0.0f,
		PLAYFIELD_LEFT, SCREEN_HEIGHT, frame);                // 左条：48 宽 × 整高

	Sprite_Draw(g_TexWhiteId, PLAYFIELD_RIGHT, 0.0f,
		SCREEN_WIDTH - PLAYFIELD_RIGHT, SCREEN_HEIGHT, frame);// 右条：从 912 到 1920

	//遮挡块画完了。这里是 宇宙超级大狗屎代码

	//HUD
	Hud_Draw();
}

float Game_GetAccumulatedTime()
{
	return g_AccumulatedTime;
}
