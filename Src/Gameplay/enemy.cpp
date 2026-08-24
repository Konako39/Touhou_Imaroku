//=============================================================================
// enemy.cpp —— 敌人池：移动模式库 × 射击模式库 × HP
//=============================================================================
#include "enemy.h"
#include "playfield.h"
#include "danmaku.h"
#include "score.h"
#include "sprite.h"
#include "textureManager.h"
#include "explosion.h"
#include <cmath>
#include "sfx.h"
#include <algorithm> 
#include <DirectXMath.h>
#include "pattern.h"
#include "../Gameplay/fight_pose.h" 
#include "card_system.h"
using namespace DirectX;

static constexpr float kPi{ 3.14159265f };
static constexpr float kDeg2Rad{ kPi / 180.0f };

// 体型模板
struct KindInfo
{
	int textureId[kFlightPoseMax];
	float size;      // 显示宽高
	float radius;    // 碰撞半径
	float speed;     // 基础移速（像素/秒）
	int   score;     // 击破得分
};
static KindInfo g_Kind[kEnemyKindMax]{
	{
		{ TEXTURE_INVALID_ID, TEXTURE_INVALID_ID, TEXTURE_INVALID_ID }, // 杂鱼三图
		72.0f, 26.0f, 180.0f, 100
		// 尺寸、判定、速度、HP
	},
	{	// 中型怪三图
		{ TEXTURE_INVALID_ID, TEXTURE_INVALID_ID, TEXTURE_INVALID_ID }, 
		96.0f, 36.0f, 130.0f, 1000
	},
};

static const wchar_t* kEnemyTextureFiles
[kEnemyKindMax][kFlightPoseMax]{
{
	L"Assets/Images/Enemy/zako_neutral.png",
	L"Assets/Images/Enemy/zako_left.png",
	L"Assets/Images/Enemy/zako_right.png",
},
{
	L"Assets/Images/Enemy/mid_neutral.png",
	L"Assets/Images/Enemy/mid_left.png",
	L"Assets/Images/Enemy/mid_right.png",
},
};

struct Enemy
{
	EnemyKind kind{};
	EnemyMove move{};
	EnemyShot shot{};
	float x{}, y{};       // 【中心】坐标（本章起敌人也统一用中心！第 1 章的账还了）
	float base_x{};       // 蛇行/悬停的基准 X（名字终于对了）
	FlightPose pose{ kFlightNeutral }; // 当前显示哪一张静态图
	float previous_x{};        // 上一帧 X，用于计算下一帧敌人是朝哪边

	float age{};          // 出生以来的秒数 —— 【驱动一切行为】
	float fire_timer{};
	int hp{};
	ItemType drop{};
	int drop_count{};
	bool is_dead{};
};

static constexpr int kEnemyMax{ 128 };
static Enemy g_Enemies[kEnemyMax]{};
static int g_Count{};

void GameEnemy_Initialize()
{
	for (int kind = 0; kind < kEnemyKindMax; ++kind) {
		for (int pose = 0; pose < kFlightPoseMax; ++pose) {
			g_Kind[kind].textureId[pose] =
				Texture_Load(kEnemyTextureFiles[kind][pose]);
		}
	}
	g_Count = 0;

}

void GameEnemy_Finalize()
{
	for (int kind = 0; kind < kEnemyKindMax; ++kind) {
		for (int pose = 0; pose < kFlightPoseMax; ++pose) {
			Texture_Release(g_Kind[kind].textureId[pose]);
			g_Kind[kind].textureId[pose] = TEXTURE_INVALID_ID;
		}
	}
	g_Count = 0;
}

void GameEnemy_Create(const EnemySpawnDesc& desc)
{
	if (g_Count >= kEnemyMax) return;          // 池满保护

	Enemy& e = g_Enemies[g_Count++];
	e.kind = desc.kind;
	e.move = desc.move;
	e.shot = desc.shot;

	// 比例 → 屏幕坐标
	e.x = PLAYFIELD_LEFT + desc.x_ratio * PLAYFIELD_WIDTH;
	e.y = PLAYFIELD_TOP - g_Kind[desc.kind].size;   // 从上边界外探入 飞进来的感觉

	e.base_x = e.x;          // 记住基准 X，蛇行和悬停以它为中心线
	e.pose = kFlightNeutral; // 新敌人从普通状态开始
	e.previous_x = e.x;      // 首帧位移从出生位置计算
	e.age = 0.0f;            
	e.fire_timer = 0.8f;     // 进场 0.8 秒后才开火
	e.hp = desc.hp;
	e.drop = desc.drop;
	e.drop_count = desc.drop_count;
	e.is_dead = false;       // 重置
}

//-----------------------------------------------------------------------------
// 移动模式库：全部由 age 驱动
//-----------------------------------------------------------------------------
static void UpdateMove(Enemy& e, float delta_time)
{
	const float spd = g_Kind[e.kind].speed;

	switch (e.move) {

	case kMoveDown:                      // ---- 匀速直落 ----
		e.y += spd * delta_time;
		break;

	case kMoveDownStopLeave:             // ---- 落下 → 悬停 → 撤离 ----
		if (e.age < 1.5f) {
			e.y += spd * delta_time;                     // 阶段1：进场（1.5 秒）
		}
		else if (e.age < 6.5f) {
			e.x = e.base_x + sinf(e.age * 1.5f) * 40.0f; // 阶段2：悬停微摆（5 秒）
		}
		else {
			e.y -= spd * 1.5f * delta_time;              // 阶段3：撤离
		}
		break;

	case kMoveSineDown:                  // ---- 边落边蛇行 ----
		e.y += spd * 0.6f * delta_time;                  // 下落慢一点（0.6 倍）
		e.x = e.base_x + sinf(e.age * 2.5f) * 120.0f;    // 左右各摆 120px
		break;

	case kMoveCurveLeft:                 // ---- 下落中弧线向左飘走 ----
		e.y += spd * delta_time;
		e.x -= e.age * 130.0f * delta_time;   // 横速随时间增大→ 轨迹是弧线不是斜线
		break;

	case kMoveCurveRight:                // ---- 同上向右 ----
		e.y += spd * delta_time;
		e.x += e.age * 130.0f * delta_time;
		break;
	}
}

//-----------------------------------------------------------------------------
// 射击模式库：每种模式 = 弹形 + 冷却
//-----------------------------------------------------------------------------
static void UpdateShot(Enemy& e, float delta_time)
{
	if (e.shot == kShotNone) return;     // 和平主义者，直接走人

	e.fire_timer -= delta_time;
	if (e.fire_timer > 0.0f) return;     // 冷却中

	switch (e.shot) {

	case kShotAimed:                     // ---- 单发自机狙 ----
		Danmaku_Fire(KBulletSmall, { 1.0f, 0.35f, 0.35f, 1.0f },   // 红
			e.x, e.y, Danmaku_AngleToPlayer(e.x, e.y), 280.0f);
		e.fire_timer = 0.15f;
		break;

	case kShotAimed3Way:                 // ---- 3-way 自机狙 ----
		Danmaku_FireNWay(KBulletSmall, { 1.0f, 0.55f, 0.2f, 1.0f }, // 橙
			e.x, e.y, Danmaku_AngleToPlayer(e.x, e.y),
			12.0f * kDeg2Rad, 3, 260.0f);
		e.fire_timer = 0.17f;             
		break;

	case kShotRing:                      // ---- 全方位弹环 ----
		Danmaku_FireRing(KBulletMid, { 0.4f, 0.9f, 1.0f, 1.0f },   // 青
			e.x, e.y, e.age * 0.9f, 20, 190.0f);   // 起始角随 age 增长 → 每圈转一点
		e.fire_timer = 0.4f;
		break;

	case kShotSpiral:                    // ---- 高速旋转螺旋 ----
		//每 0.07 秒发 4 发十字，起始角快速旋转  视觉上是四条旋臂
		Danmaku_FireRing(KBulletSmall, { 0.8f, 0.4f, 1.0f, 1.0f }, // 紫
			e.x, e.y, e.age * 3.0f, 4, 230.0f);
		e.fire_timer = 0.03f;            // 每秒约 14 次 x 4 发
		break;

	case kShotPatternAimedFan:                     // 扇形
		Pattern::AimedFan(
			e.x, e.y,                                 // 从当前敌人的中心发射
			5,                                        // 一轮共 x 发
			11.0f,                                    // 相邻两发相差 x 度
			280.0f,                                   // 每发速度为 x 像素/秒
			{ 1.0f, 0.45f, 0.25f, 1.0f });           // RGBA：不透明橙色
		e.fire_timer = 0.85f;                       // x 秒后才允许发下一轮
		break;                                      // 结束本分支，不能落入下一项

	case kShotPatternFlower:
		Pattern::Flower(
			e.x, e.y,                              // 花心
			8,                                     // 每层 x 个方向
			3,                                     // x 层
			e.age * 0.45f,                         // 整体缓慢旋转
			175.0f,                                // 第一层速度
			{ 0.75f, 0.45f, 1.0f, 1.0f });         // 紫色
		e.fire_timer = 1.35f;
		break;

	case kShotPatternGapCurtain:
	{
		const float gap_x = PLAYFIELD_CENTER_X   // 缺口左右往返
			+ sinf(e.age * 0.7f) * 210.0f;
		Pattern::CurtainWithGap(
			PLAYFIELD_TOP + 12.0f,                 // 弹墙从弹幕区顶部生成
			gap_x,                                 // 缺口中心
			150.0f,                                // 缺口宽度
			54.0f,                                 // 相邻弹的水平间距
			235.0f,                                // 向下速度
			{ 0.35f, 0.8f, 1.0f, 1.0f });          // 蓝色
		e.fire_timer = 1.60f;
		break;
	}

	case kShotPatternSpeedColumn:
		Pattern::SpeedRing(
			e.x, e.y,
			4,                                     // 同方向 4 档速度
			Danmaku_AngleToPlayer(e.x, e.y),       // 发射瞬间瞄准
			170.0f,                                // 最慢
			410.0f,                                // 最快
			{ 0.45f, 1.0f, 0.65f, 1.0f });         // 绿色
		e.fire_timer = 0.90f;
		break;

	default: break;
	}
}

//-----------------------------------------------------------------------------
// 击破：爆炸 + 掉落 + 加分（Bomb 全灭也走这里）
//-----------------------------------------------------------------------------
static void KillEnemy(int index)
{
	Sfx_Play(kSfxEnemyDie, 0.5f);

	Enemy& e = g_Enemies[index];

	GameExplosion_Create(kEnemyExplosion, e.x - 64.0f, e.y - 64.0f);  // 爆炸图 128px，退半个

	if (e.drop_count == 1) {
		GameItem_Create(e.drop, e.x, e.y);                    // 1 个：不用散开
	}
	else if (e.drop_count > 1) {
		GameItem_CreateScatter(e.drop, e.x, e.y, e.drop_count);  // 多个：喷一把
	}
	// drop_count == 0 就什么都不掉

	Score_Add(g_Kind[e.kind].score);

	g_Enemies[index] = g_Enemies[--g_Count];   //最后删除 不然道具会从别的怪身上掉出来 因为是交换删除
}

void GameEnemy_Update(float delta_time)
{
	// ---- 第一遍：推进 age、移动、射击 ----
	for (int i = 0; i < g_Count; ++i) {
		Enemy& e = g_Enemies[i];
		e.age += delta_time;
		UpdateMove(e, delta_time);

		const float moved_x = e.x - e.previous_x;
		// 根据上一帧的 X 位移量决定下一帧显示哪张图
		if (moved_x < -0.25f) {
			e.pose = kFlightLeft; 
		}
		else if (moved_x > 0.25f) {
			e.pose = kFlightRight; 
		}
		else {
			e.pose = kFlightNeutral; 
		}
		e.previous_x = e.x;
		// 保存给下一帧比较

		UpdateShot(e, delta_time);

		// ---- 出界标记----
		const float m = PLAYFIELD_MARGIN + g_Kind[e.kind].size;
		if (e.y > PLAYFIELD_BOTTOM + m || e.y < PLAYFIELD_TOP - m * 2.0f ||
			e.x < PLAYFIELD_LEFT - m || e.x > PLAYFIELD_RIGHT + m) {
			// 刚出生时本来就在上边界外，别把自己删了
			if (!(e.age < 2.0f && e.y < PLAYFIELD_TOP)) {
				e.is_dead = true;
			}
			if (e.age > 60.0f) 
				e.is_dead = true;
			//不知道发生什么事了你才能超过60秒 反正不对 杀了
		}
	}

	// ---- 第二遍：压缩数组 倒序 + 交换删除----
	for (int i = g_Count - 1; i >= 0; --i) {
		if (g_Enemies[i].is_dead) {
			g_Enemies[i] = g_Enemies[--g_Count];
		}
	}
}

void GameEnemy_Draw()
{
	for (int i = 0; i < g_Count; ++i) {
		const Enemy& e = g_Enemies[i];
		const float s = g_Kind[e.kind].size;
		Sprite_Draw(g_Kind[e.kind].textureId[e.pose],
			e.x - s * 0.5f, e.y - s * 0.5f, s, s);   // 中心 → 左上角
	}
}

int GameEnemy_ActiveCount() { return g_Count; }

CollisionCircle GameEnemy_GetCollision(int index)
{
	if (index < 0 || index >= g_Count) return { 0, 0, 0 };
	const Enemy& e = g_Enemies[index];
	return { e.x, e.y, g_Kind[e.kind].radius };   // 中心坐标直接当圆心
}

void GameEnemy_ApplyDamage(int index, int damage)
{
	if (index < 0 || index >= g_Count) return;
	g_Enemies[index].hp -= damage;
	if (g_Enemies[index].hp <= 0) {
		KillEnemy(index);            // 血空了就走击破流程
	}
}

void GameEnemy_CollideOverlap(int index)
{
	if (index < 0 || index >= g_Count) return;
	KillEnemy(index);                // Bomb 全杀
}

bool GameEnemy_FindNearest(float x, float y, XMFLOAT2& out_center)
{
	float best_d2 = FLT_MAX;                         // 当前最小距离平方，开局设成无限大
	bool found = false;                              // 记录到底有没有敌人

	for (int i = 0; i < g_Count; ++i) {         // 扫描敌人池里的有效区间
		if (g_Enemies[i].is_dead) continue; 
		const CollisionCircle c = GameEnemy_GetCollision(i); // 用判定圆中心做目标点
		const float dx = c.x - x;                      // 水平距离
		const float dy = c.y - y;                      // 垂直距离
		const float d2 = dx * dx + dy * dy;            // 比较平方，省掉 sqrt
		if (d2 >= best_d2) continue;                   // 没有更近的就跳过
		best_d2 = d2;                                  // 记住新的最近距离
		out_center = { c.x, c.y };
		found = true;                                  // 至少找到一只
	}
	return found;                                    // 空场时返回 false
}
