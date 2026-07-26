//=============================================================================
// enemy.cpp —— 敌机生成、移动、被击毁
// 谁调用：Game_Initialize / Update / Draw / Finalize
//         CheckPlayerBulletEnemyCollision（碰撞）
//=============================================================================
#include "enemy.h"
#include "direct3d.h"
#include "sprite.h"
#include "textureManager.h"
#include "game.h"
#include "explosion.h"
#include <cmath>
#include <cstdlib>
#include <ctime>
#include "playfield.h"
#include "danmaku.h"

// 中型怪的三段行为
enum EnemyState
{
	EnemyState_Spawn,   // 入场：直线飞一段
	EnemyState_Normal,  // 正常：左右飞 + 上下波浪
	EnemyState_Return,  // 返航：先后退再冲出画面
};

// 每种敌人外观/碰撞/速度等“模板数据”
struct EnemySpriteInfo
{
	int textureId;
	float speed;
	CollisionCircle collisionCircle; // 相对自身左上角的本地碰撞圆
	float width;
	float height;
};

// 场景里一只具体敌人的状态
struct Enemy
{
	EnemyType type{};
	float x{};
	float y{};
	float base_y{};      // 波浪中心线（生成时的 Y）
	float create_time{}; // 出生那一刻的 Game 累计时间
	float fire_tiemr{};//距离下次开火的剩余秒数
	bool is_dead{};
	EnemyState state{};
};

static constexpr int kEnemyMax{ 128 };
static constexpr int kEnemyTypeMax{ 2 };
static constexpr float kSpawnInterval{ 5.0f }; // 每隔几秒生成一波

static Enemy g_Enemies[kEnemyMax]{};
static int g_Count{};//只有前count个是活的
static float g_SpawnTimer{};

// 下标对应 EnemyType_NormalMonster / ZigzagMonster
// 每一行 = { 贴图ID, 速度px/s, 碰撞圆{相对x, 相对y, 半径}, 显示宽, 显示高 }
static EnemySpriteInfo g_Info[kEnemyTypeMax]{
	{ TEXTURE_INVALID_ID, 100.0f, {48.0f, 48.0f, 36.0f}, 96.0f, 96.0f },
	{ TEXTURE_INVALID_ID, 250.0f, {36.0f, 36.0f, 26.0f}, 72.0f, 72.0f },
};

//-----------------------------------------------------------------------------
// 按类型更新一只敌人的坐标
//-----------------------------------------------------------------------------
static void UpdateEnemyPosition(Enemy& enemy, float delta_time)
{
	const EnemySpriteInfo& info = g_Info[enemy.type];
	//取敌人数据

	// 普通怪：一直向下飞
	if (enemy.type == EnemyType_NormalMonster) {
		enemy.y += info.speed * delta_time;
		return;
	}

	// 中型怪：用“出生后经过的时间”驱动状态切换
	const float time = Game_GetAccumulatedTime() - enemy.create_time;

	switch (enemy.state) {
	case EnemyState_Spawn:
		enemy.y += info.speed * delta_time;
		if (time >= 2.0f) enemy.state = EnemyState_Normal;
		break;
	case EnemyState_Normal:
		enemy.x = enemy.base_y + sinf(time * 2.0f) * 150.0f; 
		// sinf里面的是频率 sin波形运动频率 150是大小 运动多远
		// base_y 暂时借用作"基准 X"
		if (time >= 6.0f) enemy.state = EnemyState_Return;
		break;
	case EnemyState_Return:
		enemy.y -= info.speed * delta_time; //向上退出弹幕区销毁
		break;
	}
}

void GameEnemy_Initialize()
{
	g_Info[0].textureId = Texture_Load(L"Assets/Images/Enemy.png");
	g_Info[1].textureId = Texture_Load(L"Assets/Images/Enemy.png");
	g_Count = 0;
	g_SpawnTimer = 0.0f;
	std::srand(static_cast<unsigned>(std::time(nullptr))); // 给随机出生高度用
}

void GameEnemy_Finalize()
{
	for (int i = 0; i < kEnemyTypeMax; ++i) {
		Texture_Release(g_Info[i].textureId);
		g_Info[i].textureId = TEXTURE_INVALID_ID;
	}
	g_Count = 0;
}

void GameEnemy_Create(EnemyType type, float x, float y)
{
	if (g_Count >= kEnemyMax) return;

	Enemy& e = g_Enemies[g_Count++];//&取引用然后自增
	e.type = type;
	e.x = x;
	e.y = y;
	e.base_y = x;
	e.fire_tiemr = 1.0f;//默认1秒后开火
	e.is_dead = false;
	e.create_time = Game_GetAccumulatedTime();
	e.state = EnemyState_Spawn;
}

void GameEnemy_Update(float delta_time)
{
	// ----- 计时生成：从画面上侧冒出来 -----
	g_SpawnTimer += delta_time;
	if (g_SpawnTimer >= kSpawnInterval) {
		g_SpawnTimer = 0.0f;
		const EnemyType type = static_cast<EnemyType>(std::rand() % kEnemyTypeMax);
		const EnemySpriteInfo& info = g_Info[type];
		//随机挑一个敌人
		
		const int range = static_cast<int>(PLAYFIELD_WIDTH - info.width);
		
		const float spawnX = PLAYFIELD_LEFT
			+ (range > 0 ? static_cast<float>(std::rand() % range) : 0.0f);

		GameEnemy_Create(type, spawnX, PLAYFIELD_TOP - info.height);
	}

	// ----- 敌机开火，移动；飞出边界就标记死亡 -----
	for (int i = 0; i < g_Count; ++i) {
		UpdateEnemyPosition(g_Enemies[i], delta_time);

		//---开火---
		Enemy& e = g_Enemies[i];
		const EnemySpriteInfo& info2 = g_Info[e.type];
		const float cx = e.x + info2.width * 0.5f;   // 炮口 = 敌人【中心】
		const float cy = e.y + info2.height * 0.5f;   // （敌人还是左上角存坐标，所以要加半个）
		e.fire_tiemr -= delta_time;//冷却时间
		if (e.fire_tiemr <= 0.0f) {
			if (e.type == EnemyType_NormalMonster) {
				// ----杂鱼：自机狙 红弹 小玉---
				Danmaku_FireNWay(
					KBulletSmall,
					{ 1.0f,0.3f,0.3f,1.0f },//红色
					cx, cy,					//炮口
					Danmaku_AngleToPlayer(cx, cy),//自机狙
					15.0f * 3.14159265f / 180.0f,//间隔15° 转成弧度
					3,							//3发
					260.0f);				//260px/s 速度
				e.fire_tiemr = 1.2f;		//冷却时间 下次开火1.2f以后
			}
			else {
				//----中型怪：全方位，青弹，悬停期间打,中玉
				if (e.state == EnemyState_Normal) {
				//存活时间当整圈偏转，每圈转一点让他转起来
					const float t = Game_GetAccumulatedTime() - e.create_time;
					Danmaku_FireRing(
						KBulletMid,
						{ 0.4f, 0.9f, 1.0f, 1.0f },        // 青色
						cx, cy,
						t * 0.7f,                          // 起始偏转随时间增长 = 旋转
														   // 0就是完全重合的弹环
						24,                                // 24 发均分 360°（每发间隔 15°）
						200.0f);
					e.fire_tiemr = 0.8f;
					//0.8秒的冷却 0.7的偏转 弧度就是约32° 0.7*0.8=0.56
					//一圈24发，每发间隔360/24=15°如果度数刚好15°会重合看不出来在转
					//如果是15/k 那就会形成k条清晰的螺旋臂

				}
				else {
					e.fire_tiemr = 0.3f;//0.3秒检查一次状态是否为normal
				}

			}
		
		}



		//出界判定 老代码
		const EnemySpriteInfo& info = g_Info[g_Enemies[i].type];
		if (g_Enemies[i].y > PLAYFIELD_BOTTOM + PLAYFIELD_MARGIN ||      // 从下边飞走了
			g_Enemies[i].y + info.height < PLAYFIELD_TOP - PLAYFIELD_MARGIN) { // 从上边飞走了
			g_Enemies[i].is_dead = true;                                  // 标记，不立刻删（下面统一压缩）
		}

	}

	// ----- 压缩数组：删掉死掉的 -----
	for (int i = g_Count - 1; i >= 0; --i) {
		if (g_Enemies[i].is_dead) {
			g_Enemies[i] = g_Enemies[--g_Count];
		}
	}
}

void GameEnemy_Draw()
{
	for (int i = 0; i < g_Count; ++i) {
		const EnemySpriteInfo& info = g_Info[g_Enemies[i].type];
		Sprite_Draw(info.textureId, g_Enemies[i].x, g_Enemies[i].y, info.width, info.height);
	}
}

CollisionCircle GameEnemy_GetCollision(int index)
{
	if (index < 0 || index >= g_Count) {
		return { 0.0f, 0.0f, 0.0f };
	}
	// 模板里是相对坐标 → 加上世界坐标变成屏幕上的圆
	CollisionCircle cc = g_Info[g_Enemies[index].type].collisionCircle;
	cc.x += g_Enemies[index].x;
	cc.y += g_Enemies[index].y;
	return cc;
}

void GameEnemy_CollideOverlap(int index)
{
	if (index < 0 || index >= g_Count) return;
	// 在敌人位置播爆炸动画，然后从列表移除
	GameExplosion_Create(kEnemyExplosion, g_Enemies[index].x, g_Enemies[index].y);
	g_Enemies[index] = g_Enemies[--g_Count];
}

int GameEnemy_ActiveCount()
{
	return g_Count;
}
