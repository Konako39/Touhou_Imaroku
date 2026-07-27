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
#include "danmaku.h"
// XMFLOAT4 在这里定义

// 本局累计时间（秒），从进入游戏场景开始算
static float g_AccumulatedTime{};
static int g_TexWhiteId{ TEXTURE_INVALID_ID };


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
			GameEnemy_CollideOverlap(e);
			GamePlayerBullet_Overlap(b);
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
	// 玩家出生在屏幕中间偏一点
	GamePlayer_Initialize(PLAYFIELD_CENTER_X-36.0f,PLAYFIELD_BOTTOM-120.0f);
	GamePlayerBullet_Initialize();
	GameEnemy_Initialize();
	GameExplosion_Initialize();
	Danmaku_Initialize();
	g_AccumulatedTime = 0.0f;

#ifdef _DEBUG
	// Debug 版可画碰撞圆（目前 Draw 里没开调用）
	CollisionDebug_Initialize();
#endif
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

#ifdef _DEBUG
	CollisionDebug_Finalize();
#endif
}

void Game_Update(float delta_time)
{
	g_AccumulatedTime += delta_time;

	// 先各自更新位置 / 生成，再检测碰撞
	GamePlayer_Update(delta_time);
	GamePlayerBullet_Update(delta_time);
	GameEnemy_Update(delta_time);
	Danmaku_Update(delta_time);
	GameExplosion_Update(delta_time);

	//碰撞检测 放到末尾 因为要一帧位置变化结束后再检测碰撞
	CheckPlayerBulletEnemyCollision();
	CheckPlayerHitByDanmaku();
	CheckPlayerEnemyBodyCollision();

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
	Sprite_Draw(g_TexWhiteId, PLAYFIELD_LEFT, PLAYFIELD_TOP,// 左上角
		PLAYFIELD_WIDTH, PLAYFIELD_HEIGHT,// 拉伸到多大
		DirectX::XMFLOAT4{ 0.04f, 0.04f, 0.07f, 1.0f });  // 比区外更暗，同样偏蓝)
	//弹幕区的背景
	GameEnemy_Draw();
	GamePlayerBullet_Draw();
	GamePlayer_Draw();
	Danmaku_Draw();//画到自机上面
	GameExplosion_Draw();
}

float Game_GetAccumulatedTime()
{
	return g_AccumulatedTime;
}
