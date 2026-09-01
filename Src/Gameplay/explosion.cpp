//=============================================================================
// explosion.cpp —— 爆炸特效（序列帧）
// 谁调用：
//   GameEnemy_CollideOverlap → GameExplosion_Create
//   Game_Update / Draw → Update / Draw
// 内部再调用：FlipBookAnimation_*（切图动画）
//=============================================================================
#include "explosion.h"
#include "animationFlip.h"
#include "textureManager.h"
#include <Windows.h> 

struct Explosion
{
	ExplosionType type{};
	float x{};
	float y{};
	bool is_active{};
	int flipbook_id{ -1 }; // 对应 FlipBook 动画池里的下标
};

// 每种爆炸：单帧宽高、总帧数、一行几列、每帧多久换
struct ExplosionInfo
{
	int pattern_width;
	int pattern_height;
	int pattern_count;
	int pattern_column_count_max;
	float pattern_update_time;
	int pattern_row_offset;
	float draw_size;
};

// 与敌弹池同规格；弹幕出生特效不再另外限制每帧数或同时存在数。
static constexpr int kExplosionPoolMax{ 8192 };
static Explosion g_Explosions[kExplosionPoolMax]{};
static int g_Count{};
static int g_TextureIds[kExplosionMax]{
	TEXTURE_INVALID_ID, TEXTURE_INVALID_ID, TEXTURE_INVALID_ID
};

static constexpr ExplosionInfo kInfo[kExplosionMax]{
	{ 64, 64, 14, 14, 0.02f, 0, 128.0f },
	{ 64, 64, 14, 14, 0.02f, 0, 128.0f },
	{ 64, 64, 12, 12, 0.03f, 5,  64.0f },
};

static const wchar_t* kTextureFiles[kExplosionMax]{
	L"Assets/Images/BoomFX.png",
	L"Assets/Images/BoomFX.png",
	L"Assets/Images/Dan.png",
};

void GameExplosion_Initialize()
{
	for (int i = 0; i < kExplosionMax; ++i) {
		g_TextureIds[i] = Texture_Load(kTextureFiles[i]);
	}
	g_Count = 0;
}

void GameExplosion_Finalize()
{
	for (int i = 0; i < kExplosionMax; ++i) {
		Texture_Release(g_TextureIds[i]);
		g_TextureIds[i] = TEXTURE_INVALID_ID;
	}
	g_Count = 0;
	// 清空并重置序列帧池（避免留下上一局的动画）
	FlipAnimation_Finalize();
	FlipAnimation_Initialize();
}

void GameExplosion_Create(ExplosionType type, float x, float y)
{
	if (g_Count >= kExplosionPoolMax) return;

	Explosion& e = g_Explosions[g_Count];
	e.type = type;
	e.x = x;
	e.y = y;
	e.is_active = true;
	// 创建一套序列帧；播完后 IsFinished 会变 true
	e.flipbook_id = FlipBookAnimation_Create(
		g_TextureIds[type],
		kInfo[type].pattern_width,
		kInfo[type].pattern_height,
		kInfo[type].pattern_count,
		kInfo[type].pattern_column_count_max,
		kInfo[type].pattern_update_time,
		kInfo[type].pattern_row_offset);
	++g_Count;
}

void GameExplosion_Update(float delta_time)
{
	// 先推进所有序列帧
	FlipBookAnimation_Update(delta_time);

	// 播完的爆炸从列表里拿掉
	for (int i = g_Count - 1; i >= 0; --i) {
		if (!FlipBookAnimation_IsFinished(g_Explosions[i].flipbook_id)) {
			continue;
		}
		g_Explosions[i] = g_Explosions[--g_Count];
	}
}

void GameExplosion_Draw()
{
	for (int i = 0; i < g_Count; ++i) {
		const float draw_size = kInfo[g_Explosions[i].type].draw_size;
		FlipBookAnimation_Draw(
			g_Explosions[i].flipbook_id,
			g_Explosions[i].x,
			g_Explosions[i].y,
			draw_size, draw_size);
	}
}


int GameExplosion_ActiveCount()
{
	return g_Count;
}
