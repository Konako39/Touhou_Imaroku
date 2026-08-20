//=============================================================================
// player.cpp —— 自机 高低速 / 判定点 / 散射集中 / 火力分级
//=============================================================================
#include "player.h"
#include "playfield.h"
#include "sprite.h"
#include "textureManager.h"
#include "direct3d.h"
#include "input_keyboard.h"
#include "bullet.h"
#include <DirectXMath.h>
#include <algorithm>     // std::clamp / std::min
#include <cmath>
#include "explosion.h"
#include "danmaku.h"
#include "boss.h"
#include "sfx.h"

using namespace DirectX;

static int g_TextureId_Player{ TEXTURE_INVALID_ID };
static int g_TextureId_White{ TEXTURE_INVALID_ID };  // 判定点用白图（白图染色大法）
static XMFLOAT2 g_PlayerPosition{};                   // 贴图左上角
static bool g_FireEnabled{ true };

static constexpr float kSize{ 72.0f };          // 显示宽高
static constexpr float kSpeedHigh{ 550.0f };   // 高速：像素/秒
static constexpr float kSpeedFocus{ 230.0f };   // 低速
static constexpr float kFireInterval{ 0.06f };  // 连射间隔（秒）→ 约 16.7 发/秒
static constexpr float kHitboxRadius{ 4.0f };   // 判定点半径为4

static constexpr float kPi{ 3.14159265f };
static constexpr float kAngleUp{ -kPi * 0.5f }; // 正上方 = -π/2
static constexpr float kDeg2Rad{ kPi / 180.0f };// 度 到 弧度的换算系数

static int g_Power{ 0 };                        // 火力 0~400
static constexpr int kPowerMax{ 400 };

static float g_FireTimer{ 0.0f };               // 距下次可开火还剩几秒


//----玩家角色生死状态机----
enum PlayerState {
	kStateAlive,	//活着
	kStateDying,	//死亡演出 前一点时间有决死
	kStateRespawn,	//复活
};
static PlayerState g_State{ kStateAlive };
static float g_StateTimer{ 0.0f };	//当前状态已存活秒数

static int g_Lives{ 2 };
static int g_Bombs{ 3 };
static bool g_GameOver{false};

static float g_BombTimer{ 0.0f };		//Boom时间计时器
static float g_InvincibleTimer{ 0.0f };	//无敌时间计时器

static constexpr float kDyingTime{ 0.8f };			//死亡演出时长
static constexpr float kDeathbombWindow{ 0.3f };	//决死允许时长
static constexpr float kRespawnInvincible{ 3.0f };	//复活后无敌时长
static constexpr float kBombDuration{ 2.0f };       // Bomb 清弹持续
static constexpr float kBombInvincible{ 3.0f };     // Bomb 附带无敌（必须 ≥ Duration）
static constexpr int   kDeathPowerLoss{ 100 };      // 死亡掉多少火力（100 = 一级）
static constexpr int   kRespawnBombs{ 3 };          // 复活后 Bomb 补满到几枚

XMFLOAT2 GamePlayer_GetCenter()
{
	// 左上角 + 半个宽高 = 中心
	return { g_PlayerPosition.x + kSize * 0.5f, g_PlayerPosition.y + kSize * 0.5f };
}

CollisionCircle GamePlayer_GetHitbox()
{
	const XMFLOAT2 c = GamePlayer_GetCenter();
	return { c.x, c.y, kHitboxRadius };    // 圆心 = 机体中心
}

bool GamePlayer_IsFocus()
{
	return InputKeyboard_IsPress(KK_LEFTSHIFT);   // 持续性状态 → 用 IsPress
}

int GamePlayer_GetPower() { return g_Power; }

void GamePlayer_AddPower(int amount)
{
	// 加超过 400 停在 400，减到负数停在 0
	g_Power = std::clamp(g_Power + amount, 0, kPowerMax);
}


void GamePlayer_SetFireEnabled(bool enabled) {
	g_FireEnabled = enabled;
}


//开火，P等级和是否集中决定弹型
static void Fire()
{
	Sfx_Play(kSfxShot, 0.25f);
	const XMFLOAT2 c = GamePlayer_GetCenter();     // 机体中心
	const float x = c.x;                           // 水平中心
	const float y = g_PlayerPosition.y;            // 头顶（左上角的 Y 就是顶边）
	const int level = 1 + std::min(g_Power / 100, 3);  // Power 0~400 → 等级 1~4
	// 整数除法：0~99→0, 100~199→1
	// min(…, 3) 封顶，Power=400 时也是 3
	// +1 → 最低 1 级

// ---- 主炮 2 发：任何等级、任何模式都有 ----
	GamePlayerBullet_Create(x - 10.0f, y, kAngleUp, 1600.0f, 8);  // 左炮口
	GamePlayerBullet_Create(x + 10.0f, y, kAngleUp, 1600.0f, 8);  // 右炮口
	// 参数依次是：中心x, 中心y, 角度(-π/2=正上), 速度1600px/s, 伤害8

	if (GamePlayer_IsFocus()) {
		// ==== 集中射击：全部平行向上，火力堆在一条竖线上 ====
		// 每高一级多一对，往两侧铺开，但【角度都是正上】—— 这是"集中"的定义
		// y + 10/20/30：越外侧的炮口越靠后，视觉上像个箭头，好看
		if (level >= 2) {
			GamePlayerBullet_Create(x - 24.0f, y + 10.0f, kAngleUp, 1500.0f, 6);
			GamePlayerBullet_Create(x + 24.0f, y + 10.0f, kAngleUp, 1500.0f, 6);
		}
		if (level >= 3) {
			GamePlayerBullet_Create(x - 38.0f, y + 20.0f, kAngleUp, 1500.0f, 6);
			GamePlayerBullet_Create(x + 38.0f, y + 20.0f, kAngleUp, 1500.0f, 6);
		}
		if (level >= 4) {
			GamePlayerBullet_Create(x - 52.0f, y + 30.0f, kAngleUp, 1500.0f, 5);
			GamePlayerBullet_Create(x + 52.0f, y + 30.0f, kAngleUp, 1500.0f, 5);
		}
	}
	else {
		// ==== 散射：一级多一对，张角逐对加大 ====
		const float spread = 12.0f * kDeg2Rad;     // 12 度换成弧度 ≈ 0.209
		// 位置都在中心，靠角度散开
		if (level >= 2) {
			GamePlayerBullet_Create(x, y, kAngleUp - spread, 1500.0f, 5);  // 偏左 12°
			GamePlayerBullet_Create(x, y, kAngleUp + spread, 1500.0f, 5);  // 偏右 12°
		}
		if (level >= 3) {
			GamePlayerBullet_Create(x, y, kAngleUp - spread * 2.0f, 1500.0f, 5);  // 偏 24°
			GamePlayerBullet_Create(x, y, kAngleUp + spread * 2.0f, 1500.0f, 5);
		}
		if (level >= 4) {
			GamePlayerBullet_Create(x, y, kAngleUp - spread * 3.0f, 1500.0f, 4);  // 偏 36°
			GamePlayerBullet_Create(x, y, kAngleUp + spread * 3.0f, 1500.0f, 4);
		}
	}
}

static bool TryBomb() {
	if (g_Bombs <= 0)	return false;
	if (g_BombTimer > 0.0f) return false;//上一个b还在持续

	--g_Bombs;
	Sfx_Play(kSfxBomb);
	g_BombTimer = kBombDuration;
	g_InvincibleTimer = kBombDuration;

	//演出
	const XMFLOAT2 c = GamePlayer_GetCenter();
	GameExplosion_Create(kPlayerExplosion, c.x - 64.0f, c.y - 64.0f);
	return true;
}


void GamePlayer_Initialize(float startX, float startY)
{
	g_FireEnabled = true;
	g_State = kStateAlive;
	g_StateTimer = 0.0f;
	g_BombTimer = 0.0f;
	g_InvincibleTimer = 0.0f;
	g_GameOver = false;
	//hbp不重置
	//static的变量的生命周期是整个程序

	g_TextureId_Player = Texture_Load(L"Assets/Images/Player.png");
	g_TextureId_White = Texture_Load(L"Assets/Images/white.png");  // 判定点用
	g_PlayerPosition = { startX, startY };
	g_FireTimer = 0.0f;
	// g_Power整局重开时再清
}

void GamePlayer_Finalize()
{
	Texture_Release(g_TextureId_Player);
	Texture_Release(g_TextureId_White);
	g_TextureId_Player = TEXTURE_INVALID_ID; 
	g_TextureId_White = TEXTURE_INVALID_ID;
}

void GamePlayer_Update(float delta_time)
{
	//-----计时器-----
	g_StateTimer += delta_time;
	if (g_InvincibleTimer > 0.0f) g_InvincibleTimer -= delta_time;
	if (g_BombTimer > 0.0f) g_BombTimer -= delta_time;
	//-----状态机-----
	switch (g_State) {
	case kStateDying:
		//如果进入死亡，但窗口期小于决死并按下X
		if (g_StateTimer <= kDeathbombWindow && InputKeyboard_IsTrigger(KK_X)) {
			if (TryBomb()) {
				g_State = kStateAlive;
				g_StateTimer = 0.0f;	//切到存活重置计时
			}
			return;
		}
		//演出结束 扣残机，复活或者gameover
		if (g_StateTimer >= kDyingTime) {
			if (g_Lives <= 0) {
				g_GameOver = true;
				return;
			}
			--g_Lives;
			GamePlayer_AddPower(-kDeathPowerLoss);
			//扣命掉火力
			if (g_Bombs < kRespawnBombs)
				g_Bombs = kRespawnBombs;

			g_PlayerPosition = { PLAYFIELD_CENTER_X - kSize * 0.5f,
			PLAYFIELD_BOTTOM - 120.0f };

			g_State = kStateRespawn;
			g_StateTimer = 0.0f;
			g_InvincibleTimer = kRespawnInvincible;
		}
		return;
		//死亡演出中，不允许走到下面去，玩家无法操控角色
	case kStateRespawn:
		if (g_StateTimer >= kRespawnInvincible) {
			g_State = kStateAlive;
			g_StateTimer = 0.0f;
		}
		break;//复活期间允许走到下面去，玩家操控角色

	case kStateAlive:
	default:
		break;

	}

	// -----玩家行动/Alive和Respawn公用-----

	// ----- 1) 方向键 → 方向向量 -----
	XMFLOAT2 direction{ 0.0f, 0.0f };
	if (InputKeyboard_IsPress(KK_UP))    direction.y -= 1.0f;// 减= 上
	if (InputKeyboard_IsPress(KK_DOWN))  direction.y += 1.0f;
	if (InputKeyboard_IsPress(KK_LEFT))  direction.x -= 1.0f;
	if (InputKeyboard_IsPress(KK_RIGHT)) direction.x += 1.0f;
	// 用是 += / -= 而不是 = ：同时按左右会互相抵消成 0

	// ----- 2) Shift 决定速度档位 -----
	const float speed = GamePlayer_IsFocus() ? kSpeedFocus : kSpeedHigh;

	// ----- 3) 单位化再乘速度-----
	XMVECTOR velocity = XMLoadFloat2(&direction);            // 转成 SIMD 向量
	if (XMVectorGetX(XMVector2LengthSq(velocity)) > 0.0f) {  // 长度平方 > 0 = 有按方向键
		velocity = XMVector2Normalize(velocity) * (speed * delta_time);
		//         把长度Normalize            再乘上速度
		XMStoreFloat2(&g_PlayerPosition,
			XMLoadFloat2(&g_PlayerPosition) + velocity);     // 位置 += 位移
		//Store 把2存到1里
	}

	// ----- 4) 限制位置到弹幕区 -----
	g_PlayerPosition.x = std::clamp(g_PlayerPosition.x, PLAYFIELD_LEFT, PLAYFIELD_RIGHT - kSize);
	g_PlayerPosition.y = std::clamp(g_PlayerPosition.y, PLAYFIELD_TOP, PLAYFIELD_BOTTOM - kSize);

	// ----- 5) Z 连射-----
	g_FireTimer -= delta_time; 
	if (g_FireEnabled && InputKeyboard_IsPress(KK_Z) && g_FireTimer <= 0.0f) {
		// 启用开火了且按着 Z 且冷却好了
		Fire();
		g_FireTimer = kFireInterval;                         // 重置冷却
	}
	// ----- 6) X 放 B
	if (InputKeyboard_IsTrigger(KK_X)) {
		TryBomb();
	}

#ifdef _DEBUG
	// 调试：按 P 加火力
	// #ifdef _DEBUG 里的代码只在 Debug 配置编译，Release 里完全不存在
	if (InputKeyboard_IsTrigger(KK_P)) { // Trigger：一次一格，不连发
		GamePlayer_AddPower(50);
	}
	// K无敌
	if (InputKeyboard_IsTrigger(KK_K)) {
		g_InvincibleTimer = 9999.0f;    // 无限无敌，调弹幕时不会被打断
	}
#endif
}

void GamePlayer_Draw()
{
	//死亡演出中，机体消失
	if (g_State == kStateDying)return;

	//无敌闪烁 每0.15秒里0.06秒不画
	if (g_InvincibleTimer > 0.0f && fmodf(g_InvincibleTimer, 0.15f) < 0.06f) {
		//不画机体，但要画判定点
	}
	else {
		// 画出自机
		Sprite_Draw(g_TextureId_Player, g_PlayerPosition.x, g_PlayerPosition.y, kSize, kSize);
	}

	//B演出 全屏白闪，自机中心扩散的光环
	if (g_BombTimer > 0.0f) {
		const float progress = 1.0f - g_BombTimer / kBombDuration;//0到1的进度
		const float r = 100.0f + progress * 1400.0f;	//半径从100到1500 进度来控制
		const XMFLOAT2 c = GamePlayer_GetCenter();
		
		//全屏白闪，透明度随进度衰减
		Sprite_Draw(g_TextureId_White,
			PLAYFIELD_LEFT, PLAYFIELD_TOP, PLAYFIELD_WIDTH, PLAYFIELD_HEIGHT,
			XMFLOAT4{ 1.0f, 1.0f, 1.0f, 0.25f * (1.0f - progress) });
		
		//扩散光环
		Sprite_Draw(g_TextureId_Player,
			c.x - r * 0.5f, c.y - r * 0.5f, r, r,
			XMFLOAT4{ 1.0f, 1.0f, 1.0f, 0.5f * (1.0f - progress) });
	
	}

	// ----- 低速时才显示判定点：红色外圈 + 白色内芯 -----
	if (GamePlayer_IsFocus()) {
		const XMFLOAT2 c = GamePlayer_GetCenter();
		const float outer = kHitboxRadius * 2.4f;  // 外圈 14.4px：略大于真实判定，视觉才醒目
		const float inner = kHitboxRadius;         // 内芯 6px：这才是真实判定大小

		// 先画大的红圈（在下层）
		Sprite_Draw(g_TextureId_White,
			c.x - outer * 0.5f, c.y - outer * 0.5f,  // 中心 → 左上角，退半个 写的中心重载没颜色
			outer, outer,
			XMFLOAT4{ 1.0f, 0.15f, 0.15f, 0.9f });   // 红，略透明

		// 后画小的白圆盖在上层     后画的压住先画的
		Sprite_Draw(g_TextureId_White,
			c.x - inner * 0.5f, c.y - inner * 0.5f,
			inner, inner,
			XMFLOAT4{ 1.0f, 1.0f, 1.0f, 1.0f });     // 纯白，不透明
	}
}

void GamePlayer_Kill() {
	Sfx_Play(kSfxPlayerDie);
	if (g_State != kStateAlive) return; //已经在死了/在复活中
	if (g_InvincibleTimer > 0.0f) return;

	g_State = kStateDying;
	g_StateTimer = 0.0f;

	const XMFLOAT2 c = GamePlayer_GetCenter();
	GameExplosion_Create(kPlayerExplosion, c.x - 64.0f, c.y - 64.0f);

	Danmaku_ClearAll();   // 清屏消弹
	Boss_NotifyPlayerFail(); //收取失败通知

}

void GamePlayer_ResetRun()//新开一局
{
	g_Lives = 2;
	g_Bombs = 3;
	g_Power = 0;
	g_GameOver = false;
}

void GamePlayer_ContinueRun()
{
	g_Lives = 2;
	g_Bombs = 3;
	g_GameOver = false;
	g_State = kStateAlive;
	g_StateTimer = 0.0f;
	g_PlayerPosition = { PLAYFIELD_CENTER_X - kSize * 0.5f, PLAYFIELD_BOTTOM - 120.0f };
	g_InvincibleTimer = kRespawnInvincible;   // 续关也给无敌
}



bool GamePlayer_IsAlive() { return g_State != kStateDying; }
bool GamePlayer_IsInvincible() { return g_InvincibleTimer > 0.0f; }//是否无敌
bool GamePlayer_IsBombing() { return g_BombTimer > 0.0f; }
bool GamePlayer_IsGameOver() { return g_GameOver; }
int  GamePlayer_GetLives() { return g_Lives; }
int  GamePlayer_GetBombs() { return g_Bombs; }
void GamePlayer_AddLife(int n) { g_Lives += n; }
void GamePlayer_AddBomb(int n) { g_Bombs += n; }