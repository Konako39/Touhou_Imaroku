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
#include "stagedata.h"
#include "sound.h"
#include "sfx.h"
#include "transition.h"
#include "settings.h"
#include "../Hud/music_banner.h"
#include "card_system.h"

// 本局累计时间（秒），从进入游戏场景开始算
static float g_AccumulatedTime{};
static int g_TexWhiteId{ TEXTURE_INVALID_ID };

// 关卡流程：开场对话 → 道中 → BOSS → 过关
enum GamePhase { 
	kPhaseOpening, 
	kPhaseRoad, 
	kPhaseBoss, 
	kPhaseResult, 
	kPhaseCardSelect, // 卡片三选一
	kPhaseGameOver };

static GamePhase g_GamePhase{ kPhaseOpening };
static int g_CurrentStage{ 1 };            // 当前第几关（跨 Initialize 保留）
static bool g_PendingNewRun{ true };       // 标题按开始时置真
static long long g_StageBonus{ 0 };        // 本关结算奖励

static bool g_Paused{ false };
static int g_PauseCursor{ 0 };   // 0=继续 1=回标题
static float g_PauseAnimTime{ 0.0f };// 动画效果的计时器


static float g_ClearTimer{ 0.0f };
static int g_PendingStage{ 1 };


//===================定义结束，函数开始======================

//--------------------------------------
// 装载第 n 关（新关开始/换关都走这里）
//--------------------------------------

static void SetupStage(int n)
{
	g_CurrentStage = n;
	Card_BeginStage();
	// 重置“每关一次”这个开关，卡片能力要用
	const StageInfo* info = StageData_Get(n);
	

	// ---- 清战场（清理上一关的残留，斩杀幽影妖）----
	Danmaku_ClearAll();
	Boss_ForceEnd();
	Dialogue_ForceEnd();
	Sound_StopBGM();

	// ---- 换背景（Finalize后 再 Initialize）----
	Background_Finalize();
	Background_Initialize(info->bg_far, info->bg_near);
	Background_SetScrollSpeed(info->scroll_far, info->scroll_near);

	// ---- 开场只负责对话；道中音乐、标题和时刻表稍后一起启动 ----
	GamePlayer_SetFireEnabled(false);
	if (info->opening) {
		// 本关确实配置了开场对话
		Dialogue_Start(info->opening);
	}
	g_GamePhase = kPhaseOpening;

}

static void BeginRoad()
{
	const StageInfo* info = StageData_Get(g_CurrentStage);

	// 三者从同一帧的时间零点开始。
	Sound_PlayBGM(info->road_music.file); 
	MusicBanner_Show(info->road_music.title,
					 info->road_music.author);
	Stage_Start(g_CurrentStage);
	Hud_ShowStageTitle( info->title_no, info->title_name);
	//音乐和时刻表和标题和banner一起出现，对齐

	GamePlayer_SetFireEnabled(true);
	// 现在才允许射击
	g_GamePhase = kPhaseRoad;
	// 下一帧正式推进道中 opening状态结束后立马调用
}

static void ApplyPendingStage()
{
	SetupStage(g_PendingStage);
	// 全黑时读取已登记的关卡号
}
static void AdvanceAfterClear()
// 从这个唯一出口离开本关
{
	if (g_CurrentStage >= kStageCount) {
		// 最后一关已经没有下一关 进入全破结局
		Scene_SetNextScene(kResult);
		return;
	}
	g_PendingStage = g_CurrentStage + 1;
	// 登记下一关
	Transition_Start(ApplyPendingStage); 
	// 黑屏中装载
}

//-----------------------------------------------------------------------------
// 子弹打中敌人：双重循环检测圆形碰撞
// CHECK
//-----------------------------------------------------------------------------
static void CheckPlayerBulletEnemyCollision()
{
	// 倒序遍历：Overlap / Destroy 可能会把数组元素挪到前面，倒序更安全
	for (int b = GamePlayerBullet_ActiveCount() - 1; b >= 0; --b) {
		for (int e = GameEnemy_ActiveCount() - 1; e >= 0; --e) {
			const CollisionCircle target = GameEnemy_GetCollision(e); // 算出敌人中心

			// 两个圆没重叠 → 看下一只敌人
			if (!Collision_isOverlap(
				GamePlayerBullet_GetCollision(b),
				target)) {
				continue;
			}
			// 打中了：敌人爆炸消失 + 这发子弹消失，然后换下一发子弹
			
			// 统一结算所有已激活增伤
			const int damage = Card_ApplyOutgoingDamage(GamePlayerBullet_GetDamage(b), target.x, target.y, false);
			// 最后的false 表示普通敌人

			GameEnemy_ApplyDamage(e, damage); // 敌人模块仍只接收最终整数伤害

			GamePlayerBullet_Overlap(b); // 子弹总是消失
			break;
		}
	}
}

static void CheckPlayerHitByDanmaku() {
	if (!GamePlayer_IsAlive() || GamePlayer_IsInvincible())
		return;

	const CollisionCircle hitbox = GamePlayer_GetHitbox(); 

	for (int i = Danmaku_ActiveCount() - 1; i >= 0; --i) {
		const CollisionCircle bullet = Danmaku_GetCollision(i); 
		if (!Collision_isOverlap(hitbox, bullet)) continue; 

		// ↓如果是奖励弹，直接走奖励逻辑
		if (Card_Has(kCardWrongAnswer) && Danmaku_IsWrongAnswer(i)) {
			Card_OnWrongAnswerHit(); 
			return;
		}

		// 其他情况用kill
		GamePlayer_Kill();
		return;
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

static void CheckCardBarrierCollision() 
// 阴阳玉挡弹
{
	for (int i = Danmaku_ActiveCount() - 1; i >= 0; --i) {
		// 删除时必须倒序
		if (!Card_BarrierBlocks(Danmaku_GetCollision(i))) continue;
		Danmaku_Destroy(i); // 碰到阴阳玉的弹幕回收
	}
}

static void CheckHakkeroDamage()
{
	const int base_damage = Card_GetHakkeroFrameBaseDamage();
	if (base_damage <= 0) return;

	// 倒序遍历：高伤害可能当场击破敌人，敌人池会交换删除
	for (int e = GameEnemy_ActiveCount() - 1; e >= 0; --e) {
		const CollisionCircle target = GameEnemy_GetCollision(e);
		if (!Card_HakkeroHits(target)) continue;

		const int damage = Card_ApplyOutgoingDamage(
			base_damage, target.x, target.y, false);
		GameEnemy_ApplyDamage(e, damage);
	}

	// BOSS 仍然走和普通自机弹相同的最终伤害出口
	if (Boss_InBattle()) {
		const CollisionCircle target = Boss_GetCollision();
		if (Card_HakkeroHits(target)) {
			const int damage = Card_ApplyOutgoingDamage(
				base_damage, target.x, target.y, true);
			Boss_ApplyDamage(damage);
		}
	}
}

// Draw辅助函数 三张卡出现的绘画
static void DrawCardChoice()
{
	using DirectX::XMFLOAT4;
	Sprite_Draw(g_TexWhiteId, 0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT,
		XMFLOAT4{ 0.02f, 0.01f, 0.06f, 0.82f });
	// 深色遮罩

	Font_Draw(L"CARD SELECT", 730.0f, 105.0f, 52.0f,
		XMFLOAT4{ 1.0f, 0.85f, 0.45f, 1.0f });
	Font_Draw(L"左右で選択　Zで決定", 744.0f, 174.0f, 27.0f,
		XMFLOAT4{ 0.78f, 0.78f, 0.92f, 1.0f });

	const float t = Card_GetChoiceAnimation();
	// 读取 0~1 的升起进度 update里面更新的0~1
	const float eased = 1.0f - (1.0f - t) * (1.0f - t);
	// 二次缓出：先快后慢
	const float card_w = 340.0f; // 512×768
	const float card_h = 510.0f;
	const float gap = 42.0f; // 三张之间保留清楚的空气

	const float total_w = card_w * 3.0f + gap * 2.0f; // 三张卡总宽
	const float start_x = (SCREEN_WIDTH - total_w) * 0.5f;
	// 整组在 1920 屏幕居中

	for (int i = 0; i < Card_GetChoiceCount(); ++i) {
		const CardId id = Card_GetChoice(i);
		const CardDefinition& def = Card_GetDefinition(id);
		const int texture_id = Card_GetTextureId(id);
		const bool selected = i == Card_GetChoiceCursor(); 
		// 当前卡需要明显高亮
		const float target_y = selected ? 270.0f : 300.0f; 
		// 选中卡额外抬高 30 像素
		const float y = 1120.0f + (target_y - 1120.0f) * eased; 
		// 从屏幕下方升入
		const float x = start_x + i * (card_w + gap); 
		// 三张卡等间距排列

		Sprite_Draw(g_TexWhiteId, x - 8.0f, y - 8.0f, card_w + 16.0f, card_h + 16.0f,
			selected ? XMFLOAT4{ 0.9f, 0.55f, 1.0f, 0.95f }
		: XMFLOAT4{ 0.22f, 0.18f, 0.30f, 0.90f });
		// 正式卡面外侧再加选中光框

		if (texture_id != TEXTURE_INVALID_ID) {
			Sprite_Draw(texture_id, x, y, card_w, card_h);
		}
		else {
			Sprite_Draw(g_TexWhiteId, x, y, card_w, card_h,
				XMFLOAT4{ 0.35f, 0.05f, 0.35f, 1.0f });
			// 丢图时显示紫色错误
		}

		const float name_w = Font_MeasureWidth(def.name, 32.0f);
		// 名称在卡面下方居中

		Font_Draw(def.name, x + (card_w - name_w) * 0.5f, y + card_h + 18.0f, 32.0f,
			XMFLOAT4{ 1.0f, 0.95f, 1.0f, 1.0f }); 

		const float desc_w = Font_MeasureWidth(def.description, 19.0f);
		// 说明同样居中
		Font_Draw(def.description, x + (card_w - desc_w) * 0.5f, y + card_h + 60.0f, 19.0f,
			XMFLOAT4{ 0.82f, 0.82f, 0.94f, 1.0f });
		
		Font_Draw(selected ? L"選択中" : L"", x + 118.0f, y + card_h + 94.0f, 27.0f,
			XMFLOAT4{ 1.0f, 0.82f, 0.35f, 1.0f });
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
			
			const int damage = Card_ApplyOutgoingDamage(GamePlayerBullet_GetDamage(b), bossCircle.x, bossCircle.y, true);
			// true 开启近战判定

			Boss_ApplyDamage(damage); // Boss 仍然只管理自己的 HP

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
		Sfx_Play(kSfxGraze, 0.5f);
		Score_AddGraze(n);
		Score_Add(500LL * n); // 每擦一发 +500
		//LL 后缀 = long long 防止 500*n溢出成 int
		Card_OnGraze(n);
		// 擦弹后调用卡片能力
	}
}

//============================函数定义结束========================

void Game_Initialize()
{
	g_Paused = false;
	g_GamePhase = kPhaseOpening;
	g_ClearTimer = 0.0f;
	g_PauseAnimTime = 0.0f;
	g_TexWhiteId = Texture_Load(L"Assets/Images/white.png");
	//Background_Initialize(L"Assets/Images/bg_stage1.png", L"Assets/Images/bg_cloud.png");
	// 玩家出生在屏幕中间偏一点

	Card_Initialize();
	Hud_Initialize();
	MusicBanner_Initialize();
	GamePlayer_Initialize(PLAYFIELD_CENTER_X-36.0f,PLAYFIELD_BOTTOM-120.0f);
	GamePlayerBullet_Initialize();
	GameEnemy_Initialize();
	GameExplosion_Initialize();
	Danmaku_Initialize();
	GameItem_Initialize();
	g_AccumulatedTime = 0.0f;
	GamePlayer_SetFireEnabled(false);


#ifdef _DEBUG
	// Debug 版可画碰撞圆（目前 Draw 里没开调用）
	CollisionDebug_Initialize();
#endif
	if (g_PendingNewRun) {
		g_PendingNewRun = false;
		g_CurrentStage = 1;//初始化的时候为1关
		Score_Reset();
		GamePlayer_ResetRun(); //因为从标题进来的 所以reset
		Card_ResetRun();
	}
	SetupStage(g_CurrentStage);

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
	MusicBanner_Finalize();
	Hud_Finalize();
	Card_Finalize();

#ifdef _DEBUG
	CollisionDebug_Finalize();
#endif
}

void Game_Update(float delta_time)
{

#ifdef _DEBUG                                     // 临时测试入口不进入 Release
	if (InputKeyboard_IsTrigger(KK_F1)) {           // F1 切换敌弹轮廓
		Settings_Edit().high_contrast_bullets =      // 通过 Edit 明确修改设置
			!Settings_Get().high_contrast_bullets;    // 取反当前值
	}
	if (InputKeyboard_IsTrigger(KK_F2)) {           // F2 切换自动射击
		Settings_Edit().auto_fire = !Settings_Get().auto_fire; // 取反当前值
	}
	if (InputKeyboard_IsTrigger(KK_F3)) {           // F3 切换低速键模式
		Settings_Edit().focus_toggle = !Settings_Get().focus_toggle; // 取反当前值
	}
	if (InputKeyboard_IsTrigger(KK_D1)) Card_Grant(kCardWrongAnswer);

	if (InputKeyboard_IsTrigger(KK_D2)) Card_Grant(kCardLuckyCharm);

	if (InputKeyboard_IsTrigger(KK_D3)) Card_Grant(kCardDanmakuEnergy);

	if (InputKeyboard_IsTrigger(KK_D4)) Card_Grant(kCardBarrier);

	if (InputKeyboard_IsTrigger(KK_D5)) Card_Grant(kCardMindsEye);

	if (InputKeyboard_IsTrigger(KK_D6)) Card_Grant(kCardMagicShield);


#endif

	// 暂停逻辑
	if (InputKeyboard_IsTrigger(KK_ENTER)) {
		if (g_Paused) {
			g_Paused = false;
			Sound_ResumeBGM();
		}
		else {
			g_Paused = true;
			Sound_PauseBGM();
		}
		g_PauseCursor = 0;
		g_PauseAnimTime = 0.0f;
	}
	if (g_Paused) {
		g_PauseAnimTime += delta_time;

		// 上下移动光标（只有两项，1 - x 就是另一个）
		// 1 - 0 = 1，1 - 1 = 0
		if (InputKeyboard_IsTrigger(KK_UP) || InputKeyboard_IsTrigger(KK_DOWN)) {
			g_PauseCursor = 1 - g_PauseCursor;
			Sfx_Play(kSfxOk, 0.4f);
		}
		if (InputKeyboard_IsTrigger(KK_Z)) {
			if (g_PauseCursor == 0) {
				g_Paused = false; // 继续游戏
				Sound_ResumeBGM();
			}
			else {
				Scene_SetNextScene(kTitle);
				// 放弃本局，回标题
			}
		}
		return;  //下面全部不更新
	}

	g_AccumulatedTime += delta_time;
	//这段放到暂停分支之后 暂停时不更新游戏

	if (g_GamePhase == kPhaseCardSelect) {
		Card_UpdateChoice(delta_time);
		// 卡片升起动画
		Hud_Update(delta_time); 
		// 最高分与 HUD 
		if (InputKeyboard_IsTrigger(KK_LEFT)) Card_MoveChoice(-1); 
		// 左移并循环
		if (InputKeyboard_IsTrigger(KK_RIGHT)) Card_MoveChoice(1); 
		// 右移并循环
		if (InputKeyboard_IsTrigger(KK_Z) && Card_ConfirmChoice()) { 
		// 确认且已抽完
			AdvanceAfterClear(); 
			//下一关
		}
		return; // 冻结背景、敌弹、BOSS、自机等等
	}

	// 卡片能力计时 因为有时停 所以要放在最前面
	Card_UpdateAbilities(delta_time); 
	if (Card_IsTimeStopped()) {
		Hud_Update(delta_time);
		return;
		// 只更新HUD，不进入任何世界 Update
	}

	// ---- 永远在跑的层（除抽卡暂停） ----
	GamePlayer_Update(delta_time);
	Hud_Update(delta_time);
	MusicBanner_Update(delta_time);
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
			BeginRoad();
		}
		break;

	case kPhaseRoad:
		Stage_Update(delta_time);
		GameEnemy_Update(delta_time);
		if (Stage_AllSpawned() && GameEnemy_ActiveCount() == 0) {
			Danmaku_ClearAll();
			GamePlayer_SetFireEnabled(false);
			Boss_Start(StageData_Get(g_CurrentStage)->boss);
			//按当前关取 BOSS生成
			g_GamePhase = kPhaseBoss;
		}
		break;

	case kPhaseBoss:
		Boss_Update(delta_time);

		if (Boss_TakeSpellCaptured()) { 
			Card_OnSpellCaptured(); 
			// 符卡收取了 通知事件，发奖励
			// 事件会在新符卡开始和符卡结束时重置
		}

		if (Boss_TakeBattleStarted()) {
			const StageInfo* info = StageData_Get(g_CurrentStage);
			Sound_PlayBGM(info->boss_music.file);
			MusicBanner_Show( info->boss_music.title,info->boss_music.author); 
		}//这一帧收到事件后，马上切曲+banner切换

		if (Boss_IsFinished()) {
			Boss_ForceEnd();
			// 结算：关卡奖 + 擦弹奖
			g_StageBonus = 10000LL * g_CurrentStage + 100LL * Score_GetGraze();
			Score_Add(g_StageBonus);
			g_GamePhase = kPhaseResult;
		}

		break;

	case kPhaseResult:
		if (InputKeyboard_IsTrigger(KK_Z)) {         // 结算画面按 Z 下一步
			if (Card_GetPendingCount() > 0) {
			//有卡片没选 先选择
				Card_BeginChoice();
				g_GamePhase = kPhaseCardSelect;
			}
			else {
				// 没卡才沿用下一关路线
				AdvanceAfterClear();
			}
		}
		break;

	case kPhaseCardSelect:
		// 这个 case 只当判断
		// 会在前面update进入的时候就截住运行对应逻辑
		break;

	case kPhaseGameOver:
		if (InputKeyboard_IsTrigger(KK_Z)) {

			GamePlayer_ContinueRun();
			Score_Reset();
			g_PendingStage = g_CurrentStage;
			// 记录要重开的当前关
			Transition_Start(ApplyPendingStage);
		}
		if (InputKeyboard_IsTrigger(KK_X)) {
			Scene_SetNextScene(kTitle);
		}
		break;
	}

	// ---- 碰撞层（对话或非战斗期自动没对象可撞）----
	CheckHakkeroDamage(); // 八卦炉碰撞伤害判定
	CheckPlayerBulletEnemyCollision();
	CheckGraze();// 先判断擦弹 再判断死没死
	CheckCardBarrierCollision();
	CheckPlayerHitByDanmaku();
	CheckPlayerEnemyBodyCollision();
	CheckPlayerBulletBossCollision();
	CheckPlayerBossBodyCollision();


	// Bomb 清场
	if (GamePlayer_IsBombing()) {
		Danmaku_ClearToScore(false);
		// 静音版清弹

		if(!GamePlayer_CurrentBombKeepsCapture())
		{
			Boss_NotifyPlayerFail();
			//不是卡的boom，收取失败
		}

		for (int e = GameEnemy_ActiveCount() - 1; e >= 0; --e) {
			GameEnemy_CollideOverlap(e);
		}
	}
	if (GamePlayer_IsGameOver() && g_GamePhase != kPhaseGameOver) {
		g_GamePhase = kPhaseGameOver;// 进 GameOver 阶段
	}

}

void Game_Draw()
{
	// 绘制顺序：先远的，后近的（后画的盖在上面）

	const DirectX::XMFLOAT2 shake = Card_GetShakeOffset();
	// 每帧只算一次震动
	Sprite_SetDrawOffset(shake.x, shake.y);
	// 背景、对象、字、ui等等 一起偏移

	//------------------游戏滚动背景------------------
	Background_Draw();

	//------------------弹幕区的对象------------------
	GameItem_Draw();
	GameEnemy_Draw();
	Boss_Draw();
	GamePlayerBullet_Draw();
	GamePlayer_Draw();
	Danmaku_Draw();//画到自机上面
	Card_DrawWorld(); //卡片的世界特效压住弹幕
	GameExplosion_Draw();


	//-------------------对话框----------------------
	Dialogue_Draw();


	//-------------------过关显字-------------------
	if (g_GamePhase == kPhaseResult) {
		Font_Draw(L"STAGE CLEAR!", PLAYFIELD_CENTER_X - 130.0f, PLAYFIELD_CENTER_Y - 60.0f,
			44.0f, DirectX::XMFLOAT4{ 1.0f, 0.9f, 0.4f, 1.0f });
		Font_Draw(L"Clear Bonus", PLAYFIELD_CENTER_X - 100.0f, PLAYFIELD_CENTER_Y + 6.0f,
			28.0f, DirectX::XMFLOAT4{ 0.8f, 0.8f, 1.0f, 1.0f });
		Font_DrawNumber(g_StageBonus, 1, PLAYFIELD_CENTER_X + 60.0f, PLAYFIELD_CENTER_Y + 6.0f,
			28.0f, DirectX::XMFLOAT4{ 1.0f, 1.0f, 1.0f, 1.0f });
		Font_Draw(L"Press Z", PLAYFIELD_CENTER_X - 55.0f, PLAYFIELD_CENTER_Y + 60.0f,
			24.0f, DirectX::XMFLOAT4{ 1.0f, 1.0f, 1.0f, 0.7f });
	}
	if (g_GamePhase == kPhaseGameOver) {
		Sprite_Draw(g_TexWhiteId, PLAYFIELD_LEFT, PLAYFIELD_TOP,
			PLAYFIELD_WIDTH, PLAYFIELD_HEIGHT,
			DirectX::XMFLOAT4{ 0.0f, 0.0f, 0.0f, 0.6f });   // 压暗全场
		Font_Draw(L"Game Over", PLAYFIELD_CENTER_X - 110.0f, PLAYFIELD_CENTER_Y - 60.0f,
			44.0f, DirectX::XMFLOAT4{ 1.0f, 0.3f, 0.3f, 1.0f });
		Font_Draw(L"Continue?  Z=つづける  X=タイトル", PLAYFIELD_CENTER_X - 190.0f,
			PLAYFIELD_CENTER_Y + 10.0f, 28.0f, DirectX::XMFLOAT4{ 1, 1, 1, 1 });
	}

	//-------------------画框-------------------
	//挡住飞出屏幕外的东西，毕竟不能碰到边缘马上删除
	const DirectX::XMFLOAT4 frame{ 0.10f,0.10f,0.16f,1.0f };

	Sprite_Draw(g_TexWhiteId, 0.0f, 0.0f,
		SCREEN_WIDTH, PLAYFIELD_TOP, frame);                    // 上条：整宽 × 36 高

	Sprite_Draw(g_TexWhiteId, 0.0f, PLAYFIELD_BOTTOM,
		SCREEN_WIDTH, SCREEN_HEIGHT - PLAYFIELD_BOTTOM, frame);// 下条：从 1044 到 1080

	Sprite_Draw(g_TexWhiteId, 0.0f, 0.0f,
		PLAYFIELD_LEFT, SCREEN_HEIGHT, frame);                // 左条：48 宽 × 整高

	Sprite_Draw(g_TexWhiteId, PLAYFIELD_RIGHT, 0.0f,
		SCREEN_WIDTH - PLAYFIELD_RIGHT, SCREEN_HEIGHT, frame);// 右条：从 912 到 1920

	// 遮挡块画完了。这里是 宇宙超级大狗屎代码

	// HUD
	Hud_Draw();

	// Music信息栏 压在hud上
	MusicBanner_Draw();

	// boss立绘
	Boss_DrawOverlay();

	// 黑白遮罩
	Card_DrawScreenOverlay();

	// 选卡
	if (g_GamePhase == kPhaseCardSelect) {
		// HUD 画完后再覆盖，保证选卡层最高
		DrawCardChoice();
	}

	//暂停菜单
	if (g_Paused) {
		using DirectX::XMFLOAT4;

		Sprite_Draw(g_TexWhiteId, 0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, XMFLOAT4{ 0.02f, 0.02f, 0.06f, 0.68f });
		//压暗窗口

		const float panel_x = PLAYFIELD_CENTER_X - 210.0f;
		const float panel_y = PLAYFIELD_CENTER_Y - 160.0f;
		//定位到弹幕区中心

		Sprite_Draw(g_TexWhiteId, panel_x, panel_y, 420.0f, 320.0f, XMFLOAT4{ 0.08f, 0.06f, 0.16f, 0.92f });
		//绘制panel

		const float title_float = sinf(g_PauseAnimTime * 2.2f) * 4.0f;
		Font_Draw(
			L"PAUSE",
			PLAYFIELD_CENTER_X - 82.0f,
			panel_y + 38.0f + title_float,
			48.0f,
			XMFLOAT4{ 1.0f, 0.96f, 1.0f, 1.0f });
		//浮动

		const wchar_t* labels[2]{ L"つづける", L"タイトルへ" };
		for (int i = 0; i < 2; ++i) {
			const bool selected = g_PauseCursor == i;
			const float y = panel_y + 145.0f + i * 64.0f;
			const float bob = selected
				? sinf(g_PauseAnimTime * 5.0f) * 4.0f
				: 0.0f;
			//选中行左右浮动

			if (selected) {
				Sprite_Draw(
					g_TexWhiteId, panel_x + 42.0f + bob, y - 7.0f,
					336.0f, 50.0f, XMFLOAT4{ 0.35f, 0.22f, 0.52f, 0.88f });
				//先画panel

				Font_Draw(
					L"▶", panel_x + 62.0f + bob, y, 28.0f,
					XMFLOAT4{ 1.0f, 0.9f, 0.45f, 1.0f });
				//箭头
			}

			Font_Draw(
				labels[i],
				panel_x + 120.0f + bob, y, 32.0f,
				selected
				? XMFLOAT4{ 1.0f, 0.95f, 0.62f, 1.0f }
			: XMFLOAT4{ 0.65f, 0.67f, 0.78f, 1.0f });
		}
	}
	Sprite_ResetDrawOffset();
	// 偏移量归0
}

float Game_GetAccumulatedTime()
{
	return g_AccumulatedTime;
}

void Game_RequestNewRun() { g_PendingNewRun = true; }