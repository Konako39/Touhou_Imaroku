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

using namespace DirectX;

static int g_TextureId_Player{ TEXTURE_INVALID_ID };
static int g_TextureId_White{ TEXTURE_INVALID_ID };  // 判定点用白图（白图染色大法）
static XMFLOAT2 g_PlayerPosition{};                   // 贴图左上角

static constexpr float kSize{ 72.0f };          // 显示宽高
static constexpr float kSpeedHigh{ 550.0f };   // 高速：像素/秒
static constexpr float kSpeedFocus{ 250.0f };   // 低速：约高速的 45%
static constexpr float kFireInterval{ 0.06f };  // 连射间隔（秒）→ 约 16.7 发/秒
static constexpr float kHitboxRadius{ 6.0f };   // 判定点半径

static constexpr float kPi{ 3.14159265f };
static constexpr float kAngleUp{ -kPi * 0.5f }; // 正上方 = -π/2
static constexpr float kDeg2Rad{ kPi / 180.0f };// 度 到 弧度的换算系数

static int g_Power{ 0 };                        // 火力 0~400
static constexpr int kPowerMax{ 400 };

static float g_FireTimer{ 0.0f };               // 距下次可开火还剩几秒




XMFLOAT2 GamePlayer_GetCenter()
{
	// 左上角 + 半个宽高 = 中心
	return { g_PlayerPosition.x + kSize * 0.5f, g_PlayerPosition.y + kSize * 0.5f };
}

CollisionCircle GamePlayer_GetHitbox()
{
	const XMFLOAT2 c = GamePlayer_GetCenter();
	return { c.x, c.y, kHitboxRadius };    // 圆心 = 机体中心，半径 = 6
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





//开火，P等级和是否集中决定弹型
static void Fire()
{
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

void GamePlayer_Initialize(float startX, float startY)
{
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
	g_FireTimer -= delta_time;                               // 
	if (InputKeyboard_IsPress(KK_Z) && g_FireTimer <= 0.0f) {// 按着 Z 且冷却好了
		Fire();
		g_FireTimer = kFireInterval;                         // 重置冷却
	}

#ifdef _DEBUG
	// 调试：按 P 加火力
	// #ifdef _DEBUG 里的代码只在 Debug 配置编译，Release 里完全不存在
	if (InputKeyboard_IsTrigger(KK_P)) { // Trigger：一次一格，不连发
		GamePlayer_AddPower(50);
	}
#endif
}

void GamePlayer_Draw()
{
	// 画出自机
	Sprite_Draw(g_TextureId_Player,g_PlayerPosition.x, g_PlayerPosition.y, kSize, kSize);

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