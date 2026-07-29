//=============================================================================
// game.cpp —— 正式游玩场景（玩家、子弹、敌人、爆炸、碰撞）
//
// 谁调用：Scene_*（当前场景是 kGame 时）
// 我再调用：GamePlayer_ / GamePlayerBullet_ / GameEnemy_ / GameExplosion_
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

// 本局累计时间（秒），从进入游戏场景开始算
static float g_AccumulatedTime{};
static int g_TexWhiteId{ TEXTURE_INVALID_ID };


// ---- 第一关 开场剧本（灵梦独角戏）----
static const wchar_t* kReimuFiles[]{
	L"Assets/Images/Character/Reimu/Reimu_Normal.png",    // 0 号表情：普通
	L"Assets/Images/Character/Reimu/Reimu_AngrySmall.png",     // 1 号表情：不爽
};

static const DialogueLine kStage1Opening[]{
	{ kSideLeft, 0, L"博麗霊夢", L"また異変……結界の様子がおかしいわね。" },
	{ kSideLeft, 1, L"博麗霊夢", L"まあいいわ。誰の仕業だろうと、ぶっ飛ばせば分かること。" },
	{ kSideRight, 0, L"博麗霊夢", L"まあいいわ。誰の仕業だろうと、ぶっ飛ばせば分かること。" },

};

static const DialogueScript kStage1OpeningScript{
	kReimuFiles, 2,      // 左侧：灵梦 2 张差分
	nullptr, 0,          // 右侧：没人（独白）
	kStage1Opening, 3,
};




//-----------------------------------------------------------------------------
// 子弹打中敌人：双重循环检测圆形碰撞
// 谁调用：Game_Update 每帧末尾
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

void Game_Initialize()
{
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
	Dialogue_ForceEnd();   // 防止暂停/退出时立绘纹理泄漏

#ifdef _DEBUG
	CollisionDebug_Finalize();
#endif
}

void Game_Update(float delta_time)
{
	g_AccumulatedTime += delta_time;

	// 先各自更新位置 / 生成，再检测碰撞
	GamePlayer_Update(delta_time);		//玩家移动
	GamePlayerBullet_Update(delta_time); //子弹运算
	Danmaku_Update(delta_time);
	GameExplosion_Update(delta_time);
	GameItem_Update(delta_time);
	Background_Update(delta_time);

	if (Dialogue_IsActive()) {
		Dialogue_Update(delta_time);
		if (!Dialogue_IsActive()) {
			GamePlayer_SetFireEnabled(true);
		}//如果在对话中 检测到对话结束了就恢复火力
	}//下方是对话中不运行的部分，对话结束后再运行
	else {
		Stage_Update(delta_time);//先生成出来再让敌人动 不然差1帧
		GameEnemy_Update(delta_time);

		//碰撞检测 放到末尾 因为要一帧位置变化结束后再检测碰撞
		CheckPlayerBulletEnemyCollision();
		CheckPlayerHitByDanmaku();
		CheckPlayerEnemyBodyCollision();
	}

	//-----Bomb清敌人和弹-----
	if (GamePlayer_IsBombing()) {
		Danmaku_ClearAll();
		for (int e = GameEnemy_ActiveCount() - 1;e >= 0;--e) {
			GameEnemy_CollideOverlap(e);	//用玩家打到了那个函数 爆炸退场
		}
	}
	//-----GameOver-----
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
	GamePlayerBullet_Draw();
	GamePlayer_Draw();
	Danmaku_Draw();//画到自机上面
	GameExplosion_Draw();


	//-------------------对话框----------------------
	Dialogue_Draw();

	//-------------------画框-------------------
	//挡住飞出屏幕外的东西，毕竟不能碰到边缘马上删除
	const DirectX::XMFLOAT4 frame{0.10f,0.10f,0.16f,1.0f};

	Sprite_Draw(g_TexWhiteId, 0.0f, 0.0f,
		SCREEN_WIDTH, PLAYFIELD_TOP, frame);                          // 上条：整宽 × 36 高

	Sprite_Draw(g_TexWhiteId, 0.0f, PLAYFIELD_BOTTOM,
		SCREEN_WIDTH, SCREEN_HEIGHT - PLAYFIELD_BOTTOM, frame);       // 下条：从 1044 到 1080

	Sprite_Draw(g_TexWhiteId, 0.0f, 0.0f,
		PLAYFIELD_LEFT, SCREEN_HEIGHT, frame);                        // 左条：48 宽 × 整高

	Sprite_Draw(g_TexWhiteId, PLAYFIELD_RIGHT, 0.0f,
		SCREEN_WIDTH - PLAYFIELD_RIGHT, SCREEN_HEIGHT, frame);        // 右条：从 912 到 1920
}

float Game_GetAccumulatedTime()
{
	return g_AccumulatedTime;
}
