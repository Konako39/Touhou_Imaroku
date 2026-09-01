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
	float base_y{};       // 第四面横穿/锚定轨迹的基准 Y
	FlightPose pose{ kFlightNeutral }; // 当前显示哪一张静态图
	float previous_x{};        // 上一帧 X，用于计算下一帧敌人是朝哪边

	float age{};          // 出生以来的秒数 —— 【驱动一切行为】
	float fire_timer{};
	int fire_count{};     // 第四面领队只齐射1~3轮，不污染下一乐句
	int pattern_variant{};// 同一母题在不同乐句中的确定性变奏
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

	// 通常从上边界进入；横穿型则把 x_ratio 当成纵向位置使用。
	if (desc.move == kMoveFromLeft || desc.move == kMoveStage4WaveFromLeft) {
		e.x = PLAYFIELD_LEFT - g_Kind[desc.kind].size;
		e.y = PLAYFIELD_TOP + desc.x_ratio * PLAYFIELD_HEIGHT;
	}
	else if (desc.move == kMoveFromRight || desc.move == kMoveStage4WaveFromRight) {
		e.x = PLAYFIELD_RIGHT + g_Kind[desc.kind].size;
		e.y = PLAYFIELD_TOP + desc.x_ratio * PLAYFIELD_HEIGHT;
	}
	else {
		e.x = PLAYFIELD_LEFT + desc.x_ratio * PLAYFIELD_WIDTH;
		e.y = PLAYFIELD_TOP - g_Kind[desc.kind].size;
	}

	e.base_x = e.x;          // 记住基准 X，蛇行和悬停以它为中心线
	e.base_y = e.y;
	e.pose = kFlightNeutral; // 新敌人从普通状态开始
	e.previous_x = e.x;      // 首帧位移从出生位置计算
	e.age = 0.0f;            
	// 第四面按 96 BPM 编排：横穿编队在半拍内开火，锚定领队落在整拍。
	// 其他关卡保留原来的 0.8 秒进场保护，不改前三面的手感。
	if (desc.shot >= kShotStage4FormationFan && desc.shot <= kShotStage4River) {
		e.fire_timer = desc.move == kMoveStage4Anchor ? 0.625f : 0.250f;
	}
	else {
		e.fire_timer = 0.8f;
	}
	e.fire_count = 0;
	e.pattern_variant = desc.pattern_variant;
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

	case kMoveFromLeft:                  // ---- 左边进入，水平穿过整个弹幕区 ----
		e.x += spd * 1.55f * delta_time;
		break;

	case kMoveFromRight:                 // ---- 右边进入，水平穿过整个弹幕区 ----
		e.x -= spd * 1.55f * delta_time;
		break;

	case kMoveFastDown:                  // ---- 快速直落 ----
		e.y += spd * 1.45f * delta_time;
		break;

	case kMoveStage4HookLeft:
	case kMoveStage4HookRight:
	{
		// 绝对时间轨迹让同一编队保持清楚的平行轮廓：先俯冲，再迅速勾向屏外。
		const float direction = e.move == kMoveStage4HookLeft ? -1.0f : 1.0f;
		e.x = e.base_x + direction * 85.0f * e.age * e.age;
		e.y = e.base_y + spd * (e.age - 0.12f * e.age * e.age);
		break;
	}

	case kMoveStage4WaveFromLeft:
	case kMoveStage4WaveFromRight:
	{
		// 横向主运动保证路线可预判，纵向摆动只负责把编队画成一条“熔流”。
		const float direction = e.move == kMoveStage4WaveFromLeft ? 1.0f : -1.0f;
		e.x = e.base_x + direction * spd * 1.55f * e.age;
		e.y = e.base_y + sinf(e.age * 2.40f) * 72.0f + e.age * 22.0f;
		break;
	}

	case kMoveStage4Anchor:
	{
		constexpr float kArrivalSeconds{ 1.25f }; // 两拍落位
		const float target_y = PLAYFIELD_TOP + 205.0f;
		if (e.age < kArrivalSeconds) {
			const float u = std::clamp(e.age / kArrivalSeconds, 0.0f, 1.0f);
			const float smooth = u * u * (3.0f - 2.0f * u);
			e.y = e.base_y + (target_y - e.base_y) * smooth;
		}
		else if (e.age < 7.50f) {
			const float hover_time = e.age - kArrivalSeconds;
			e.x = e.base_x + sinf(hover_time * 1.15f) * 52.0f;
			e.y = target_y + sinf(hover_time * 2.30f) * 14.0f;
		}
		else {
			e.y -= spd * 1.55f * delta_time;
		}
		break;
	}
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
	const float timer_overshoot = std::max(-e.fire_timer, 0.0f);

	const EnemyShot fired_shot = e.shot;
	switch (fired_shot) {

	case kShotAimed:                     // ---- 单发自机狙 ----
		Danmaku_Fire(KBulletSmall, { 1.0f, 0.35f, 0.35f, 1.0f },   // 红
			e.x, e.y, Danmaku_AngleToPlayer(e.x, e.y), 280.0f);
		e.fire_timer = 0.5f;
		break;

	case kShotAimed3Way:                 // ---- 3-way 自机狙 ----
		Danmaku_FireNWay(KBulletSmall, { 1.0f, 0.55f, 0.2f, 1.0f }, // 橙
			e.x, e.y, Danmaku_AngleToPlayer(e.x, e.y),
			12.0f * kDeg2Rad, 3, 260.0f);
		e.fire_timer = 0.4f;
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

	case kShotStage2OpeningTriple:
	{
		// 每 0.75 秒换一种组成：转向环 → 停走环 → 自机扇。
		// 不增加新的弹幕系统，只组合 Pattern 里已经可靠工作的三种积木。
		const int composition = static_cast<int>((e.age - 0.8f) / 0.75f) % 3;
		if (composition == 0) {
			Pattern::TurnRing(
				e.x, e.y, 18, e.age * 0.35f, 205.0f,
				0.85f, 42.0f,
				{ 0.30f, 0.85f, 1.0f, 1.0f });
		}
		else if (composition == 1) {
			Pattern::StopGoRing(
				e.x, e.y, 14, -e.age * 0.28f,
				270.0f, 390.0f, 0.85f, 235.0f,
				{ 0.75f, 0.40f, 1.0f, 1.0f });
		}
		else {
			Pattern::AimedFan(
				e.x, e.y, 7, 9.0f, 300.0f,
				{ 1.0f, 0.45f, 0.20f, 1.0f });
		}
		e.fire_timer = 0.75f;
		break;
	}

	case kShotStage2TurnFlower:
		// 转向外环负责封位，错层花形负责填充；两者交替，轮廓不会糊成一团。
		if ((static_cast<int>(e.age / 0.62f) & 1) == 0) {
			Pattern::TurnRing(
				e.x, e.y, 20, e.age * 0.42f, 220.0f,
				0.90f, 36.0f,
				{ 0.25f, 0.80f, 1.0f, 1.0f });
		}
		else {
			Pattern::Flower(
				e.x, e.y, 9, 2, -e.age * 0.35f, 185.0f,
				{ 0.75f, 0.40f, 1.0f, 1.0f });
		}
		e.fire_timer = 0.62f;
		break;

	case kShotStage2StopFan:
		// 停走环制造节拍停顿，随后用高速自机扇穿过空隙。
		Pattern::StopGoRing(
			e.x, e.y, 16, -e.age * 0.30f,
			285.0f, 430.0f, 0.82f, 245.0f,
			{ 0.65f, 0.35f, 1.0f, 1.0f });
		Pattern::AimedFan(
			e.x, e.y, 5, 10.0f, 315.0f,
			{ 1.0f, 0.45f, 0.20f, 1.0f });
		e.fire_timer = 0.78f;
		break;

	case kShotStage2CurtainFan:
	{
		// 移动缺口弹墙限制横向走位，自机扇迫使玩家继续移动。
		const float gap_x = PLAYFIELD_CENTER_X + sinf(e.age * 0.85f) * 190.0f;
		Pattern::CurtainWithGap(
			PLAYFIELD_TOP + 12.0f, gap_x, 145.0f, 48.0f, 245.0f,
			{ 0.30f, 0.78f, 1.0f, 1.0f });
		Pattern::AimedFan(
			e.x, e.y, 7, 8.0f, 285.0f,
			{ 1.0f, 0.55f, 0.22f, 1.0f });
		e.fire_timer = 1.05f;
		break;
	}

	case kShotStage2SpeedFlower:
		// 花形负责铺场，五档速度列从花瓣之间追上来。
		Pattern::Flower(
			e.x, e.y, 8, 3, e.age * 0.38f, 165.0f,
			{ 0.55f, 0.45f, 1.0f, 1.0f });
		Pattern::SpeedRing(
			e.x, e.y, 5, Danmaku_AngleToPlayer(e.x, e.y),
			180.0f, 430.0f,
			{ 0.40f, 1.0f, 0.65f, 1.0f });
		e.fire_timer = 0.95f;
		break;

	case kShotStage3LightRing:
	{
		// 红蓝双环只错开半格，密度来自规则的双层叠加。
		const float offset = e.age * 0.55f;
		Danmaku_FireRing(
			KBulletSmall, { 0.32f, 0.76f, 1.0f, 1.0f },
			e.x, e.y, offset, 8, 180.0f);
		Danmaku_FireRing(
			KBulletSmall, { 1.0f, 0.35f, 0.62f, 1.0f },
			e.x, e.y, offset + kPi / 8.0f, 8, 225.0f);
		e.fire_timer = 1.05f;
		break;
	}

	case kShotStage3Petal:
	{
		// 五瓣花保持同一轮廓：蓝层慢、红层快，半瓣错位。
		const float offset = e.age * 0.36f;
		Danmaku_FireRing(
			KBulletMid, { 0.38f, 0.72f, 1.0f, 1.0f },
			e.x, e.y, offset, 5, 165.0f);
		Danmaku_FireRing(
			KBulletMid, { 1.0f, 0.38f, 0.68f, 1.0f },
			e.x, e.y, offset + kPi / 5.0f, 5, 215.0f);
		e.fire_timer = 1.35f;
		break;
	}

	case kShotStage3Prism:
	{
		// 固定朝下的四发弹带。整波只交替红蓝颜色，不再各自矄准交叉。
		const float sway = sinf(e.age * 1.10f) * 6.0f * kDeg2Rad;
		const int volley = static_cast<int>(e.age / 0.90f);
		const XMFLOAT4 color = (volley & 1)
			? XMFLOAT4{ 1.0f, 0.36f, 0.65f, 1.0f }
			: XMFLOAT4{ 0.35f, 0.72f, 1.0f, 1.0f };
		Danmaku_FireNWay(
			KBulletSmall, color,
			e.x, e.y, kPi * 0.5f + sway,
			7.0f * kDeg2Rad, 4, 245.0f);
		e.fire_timer = 0.90f;
		break;
	}

	case kShotStage3AimedFan:
	{
		const int volley = static_cast<int>(e.age / 0.72f);
		const XMFLOAT4 color = (volley & 1)
			? XMFLOAT4{ 1.0f, 0.42f, 0.55f, 1.0f }
			: XMFLOAT4{ 0.40f, 0.78f, 1.0f, 1.0f };
		Danmaku_FireNWay(
			KBulletSmall, color,
			e.x, e.y, Danmaku_AngleToPlayer(e.x, e.y),
			10.0f * kDeg2Rad, 3, 255.0f);
		e.fire_timer = 0.72f;
		break;
	}

	case kShotStage3SpeedColumn:
		Pattern::SpeedRing(
			e.x, e.y, 3, Danmaku_AngleToPlayer(e.x, e.y),
			180.0f, 390.0f,
			{ 0.52f, 0.82f, 1.0f, 1.0f });
		e.fire_timer = 1.10f;
		break;

	case kShotStage3TurnFan:
		// 双色反向微弯环：只有一个放射母题，红蓝形成稳定的螺旋缝隙。
		Danmaku_FireRing(
			KBulletSmall, { 0.28f, 0.72f, 1.0f, 1.0f },
			e.x, e.y, e.age * 0.42f, 12, 205.0f, 0.0f, 0.10f);
		Danmaku_FireRing(
			KBulletSmall, { 1.0f, 0.32f, 0.62f, 1.0f },
			e.x, e.y, -e.age * 0.42f + kPi / 12.0f,
			12, 235.0f, 0.0f, -0.10f);
		e.fire_timer = 1.00f;
		break;

	case kShotStage3StopBloom:
		// 同轴双速花：外层红弹穿过内层蓝弹，花瓣缝始终对齐可读。
		Danmaku_FireRing(
			KBulletMid, { 0.34f, 0.72f, 1.0f, 1.0f },
			e.x, e.y, e.age * 0.34f, 10, 165.0f);
		Danmaku_FireRing(
			KBulletSmall, { 1.0f, 0.34f, 0.64f, 1.0f },
			e.x, e.y, e.age * 0.34f + kPi / 10.0f, 10, 235.0f);
		e.fire_timer = 0.92f;
		break;

	case kShotStage3CurtainCross:
	{
		// 单一规则的交错弹帘：颜色交替，缺口整体慢速横移。
		const float gap_x = PLAYFIELD_CENTER_X + sinf(e.age * 0.62f) * 185.0f;
		constexpr float spacing = 50.0f;
		int column = 0;
		for (float bullet_x = PLAYFIELD_LEFT + 12.0f;
			bullet_x <= PLAYFIELD_RIGHT - 12.0f;
			bullet_x += spacing, ++column) {
			if (fabsf(bullet_x - gap_x) < 82.0f) continue;
			const XMFLOAT4 color = (column & 1)
				? XMFLOAT4{ 1.0f, 0.38f, 0.64f, 1.0f }
				: XMFLOAT4{ 0.34f, 0.76f, 1.0f, 1.0f };
			const float angle = kPi * 0.5f
				+ ((column & 1) ? 2.5f : -2.5f) * kDeg2Rad;
			Danmaku_Fire(KBulletSmall, color, bullet_x,
				PLAYFIELD_TOP + 12.0f, angle, 245.0f);
		}
		e.fire_timer = 1.05f;
		break;
	}

	case kShotStage3Final:
	{
		// 关底只保留红蓝同心放射花。高密度来自两层速度差，不混入其他弹型。
		const float offset = e.age * 0.38f;
		Danmaku_FireRing(
			KBulletSmall, { 0.30f, 0.70f, 1.0f, 1.0f },
			e.x, e.y, offset, 16, 180.0f);
		Danmaku_FireRing(
			KBulletSmall, { 1.0f, 0.32f, 0.58f, 1.0f },
			e.x, e.y, offset + kPi / 16.0f, 16, 250.0f);
		e.fire_timer = 0.82f;
		break;
	}

	case kShotStage4FormationFan:
	{
		// 飞行路线就是弹形：直落=花扇、横穿=斜帘、钩形=圆花、曲线=低频自机扇。
		const XMFLOAT4 color = (e.pattern_variant & 1)
			? XMFLOAT4{ 0.24f, 0.68f, 1.00f, 1.0f }
			: XMFLOAT4{ 0.28f, 1.00f, 0.62f, 1.0f };
		if (e.move == kMoveFastDown) {
			Danmaku_FireNWay(KBulletSmall, color, e.x, e.y,
				kPi * 0.5f + (e.pattern_variant - 1) * 0.045f,
				0.12f, 7, 252.0f);
		}
		else if (e.move == kMoveStage4WaveFromLeft
			|| e.move == kMoveStage4WaveFromRight) {
			const float angle_shift = (e.pattern_variant - 1) * 0.055f;
			const float inward = e.move == kMoveStage4WaveFromLeft
				? 0.48f + angle_shift : kPi - 0.48f - angle_shift;
			Danmaku_FireNWay(KBulletSmall, color, e.x, e.y,
				inward, 0.068f + e.pattern_variant * 0.007f, 7,
				272.0f + e.pattern_variant * 14.0f);
		}
		else if (e.move == kMoveStage4HookLeft
			|| e.move == kMoveStage4HookRight
			|| e.move == kMoveSineDown) {
			Danmaku_FireRing(KBulletSmall, color, e.x, e.y,
				e.pattern_variant * kPi / 12.0f, 10, 224.0f);
		}
		else {
			Danmaku_FireNWay(KBulletSmall, color, e.x, e.y,
				Danmaku_AngleToPlayer(e.x, e.y)
					+ (e.pattern_variant - 1) * 0.075f,
				0.115f + e.pattern_variant * 0.012f, 5,
				254.0f + e.pattern_variant * 18.0f);
		}
		e.fire_timer = 5.0f;
		break;
	}

	case kShotStage4RainGate:
	{
		// 领队统一画满屏雨门；不同乐句改变门序、列数和斜率。
		const int columns = 20 + std::min(e.pattern_variant, 2) * 2;
		const int gap_order[]{ 3, columns / 2, columns - 4, columns / 2 };
		const int order = (e.fire_count + (e.pattern_variant & 1) * 2) & 3;
		const int gap = gap_order[order];
		const float slant = (e.pattern_variant >= 2)
			? ((e.fire_count & 1) ? -0.075f : 0.075f) : 0.0f;
		for (int column = 0; column < columns; ++column) {
			if (abs(column - gap) <= 1) continue;
			const float bullet_x = PLAYFIELD_LEFT
				+ PLAYFIELD_WIDTH * (column + 0.5f) / columns;
			const XMFLOAT4 color = (column & 1)
				? XMFLOAT4{ 0.18f, 0.96f, 0.58f, 1.0f }
				: XMFLOAT4{ 0.24f, 0.64f, 1.00f, 1.0f };
			Danmaku_FireQuiet(
				column % 6 == 0 ? KBulletMid : KBulletSmall,
				color, bullet_x, PLAYFIELD_TOP - 32.0f,
				kPi * 0.5f + slant, 264.0f + (column & 1) * 18.0f,
				0.0f, 0.0f, 0.34f);
			if (((column + e.fire_count) & 1) == 0) {
				Danmaku_FireQuiet(
					KBulletSmall, { 0.86f, 1.00f, 0.92f, 1.0f },
					bullet_x + PLAYFIELD_WIDTH / columns * 0.28f,
					PLAYFIELD_TOP - 32.0f,
					kPi * 0.5f + slant, 326.0f, 0.0f, 0.0f, 0.34f);
			}
		}
		e.fire_timer = 0.625f;
		break;
	}

	case kShotStage4MirrorWall:
	{
		// 左右领队严格镜像；五个主歌变体逐次加线、收束、反奏、错半格、终止。
		const float side = e.base_x < PLAYFIELD_CENTER_X ? -1.0f : 1.0f;
		const int variant = std::max(e.pattern_variant, 0);
		const int line_count = 11 + std::min(variant, 4) * 2
			+ (variant >= 8 ? 4 : 0);
		const float half = (line_count - 1) * 0.5f;
		const float base = 0.78f + (variant == 1 ? -0.09f : 0.0f)
			+ (variant == 6 ? 0.10f : 0.0f);
		const float spread = variant == 7 ? 0.014f : 0.019f;
		for (int i = 0; i < line_count; ++i) {
			float centered = i - half;
			if ((variant == 3 && e.fire_count == 1) || variant == 8) centered += 0.5f;
			const XMFLOAT4 color = (i & 1)
				? XMFLOAT4{ 0.22f, 0.92f, 0.58f, 1.0f }
				: XMFLOAT4{ 0.78f, 1.00f, 0.88f, 1.0f };
			const float edge = fabsf(centered) / std::max(half, 1.0f);
			const float speed = variant == 2
				? 308.0f - edge * 72.0f
				: 222.0f + edge * (variant >= 4 ? 118.0f : 76.0f);
			Danmaku_FireQuiet(
				fabsf(centered) < 0.26f ? KBulletMid : KBulletSmall,
				color, e.x, e.y,
				kPi * 0.5f + side * (base + centered * spread),
				speed);
		}
		e.fire_timer = 0.625f;
		break;
	}

	case kShotStage4StemSweep:
	{
		// 36枚正弦弹同拍画出两束花茎；终符独占“母弹产珠”机制。
		for (int side = -1; side <= 1; side += 2) {
			const XMFLOAT4 color = side < 0
				? XMFLOAT4{ 0.18f, 0.92f, 0.56f, 1.0f }
				: XMFLOAT4{ 0.24f, 0.62f, 1.00f, 1.0f };
			for (int i = 0; i < 18; ++i) {
				const float centered = i - 8.5f;
				Danmaku_FireSineWaveQuiet(
					i % 6 == 0 ? KBulletMid : KBulletSmall,
					color, e.x + side * 28.0f, e.y,
					kPi * 0.5f + side * (0.34f + centered * 0.013f),
					188.0f + i * 8.5f,
					0.16f + (i % 3) * 0.018f,
					1.55f + std::clamp(e.pattern_variant, 0, 3) * 0.15f,
					side * (i * 0.22f + e.fire_count * 0.46f));
			}
		}
		e.fire_timer = 0.625f;
		break;
	}

	case kShotStage4DropHold:
	{
		// 两到三层悬滴先拼成花冠，再按棋盘方向倾落；不复用雨帘的单行门。
		const int rows = e.pattern_variant >= 2 ? 3 : 2;
		const int columns = 12;
		const int gap_centers[]{ 2, 6, 9 };
		const int step = (e.pattern_variant & 1)
			? 2 - e.fire_count % 3 : e.fire_count % 3;
		for (int row = 0; row < rows; ++row) {
			const int gap = (gap_centers[step] + row * 2) % columns;
			for (int column = 0; column < columns; ++column) {
				if (abs(column - gap) <= 1) continue;
				const float bullet_x = PLAYFIELD_LEFT
					+ PLAYFIELD_WIDTH * (column + 0.5f) / columns;
				const float bullet_y = PLAYFIELD_TOP + 78.0f + row * 74.0f;
				const XMFLOAT4 color = ((column + row) & 1)
					? XMFLOAT4{ 0.20f, 0.94f, 0.62f, 1.0f }
					: XMFLOAT4{ 0.82f, 1.00f, 0.92f, 1.0f };
				const float lean = ((column + row + e.fire_count) & 1) ? 0.13f : -0.13f;
				Danmaku_FireHoldThenMove(
					column % 5 == 0 ? KBulletMid : KBulletSmall,
					color, bullet_x, bullet_y,
					0.625f, kPi * 0.5f + lean,
					286.0f + row * 34.0f,
					false, 0.36f);
			}
		}
		e.fire_timer = 0.625f;
		break;
	}

	case kShotStage4Counterflow:
	{
		// 四句依次演化：平流、半格错层、移动安全带、合流；不复刻世界坐标。
		const int rows = e.pattern_variant == 0 ? 10 : 12;
		const float row_shift = (e.fire_count & 1) ? 30.0f : 0.0f;
		const int safe_row = 3 + (e.fire_count + e.pattern_variant) % 5;
		for (int row = 0; row < rows; ++row) {
			if (e.pattern_variant == 2 && abs(row - safe_row) <= 1) continue;
			const float bullet_y = PLAYFIELD_TOP + 116.0f + row * 60.0f + row_shift;
			const bool fast = ((row + (e.pattern_variant == 1 ? e.fire_count : 0)) & 1) != 0;
			const float speed = 286.0f + (fast ? 42.0f : 0.0f)
				+ e.pattern_variant * 10.0f;
			const XMFLOAT4 color = (row & 1)
				? XMFLOAT4{ 0.20f, 0.90f, 0.56f, 1.0f }
				: XMFLOAT4{ 0.80f, 1.00f, 0.92f, 1.0f };
			Danmaku_FireHoldThenMove(
				row % 4 == 0 ? KBulletMid : KBulletSmall,
				color, PLAYFIELD_LEFT - 32.0f, bullet_y,
				0.32f, 0.16f, speed, false, 0.28f);
			Danmaku_FireHoldThenMove(
				row % 4 == 2 ? KBulletMid : KBulletSmall,
				color, PLAYFIELD_RIGHT + 32.0f, bullet_y,
				0.32f, kPi - 0.16f, speed, false, 0.28f);
		}
		e.fire_timer = 0.625f;
		break;
	}

	case kShotStage4River:
	{
		// 终段改为确定性满屏花流：每轮种子不同，随机感强但可重复验收。
		const int variant = std::clamp(e.pattern_variant, 0, 5);
		const int bullet_count = 30 + variant * 5;
		unsigned int seed = 0x9E3779B9u
			^ static_cast<unsigned int>((variant + 1) * 0x45D9F3Bu)
			^ static_cast<unsigned int>((e.fire_count + 3) * 0x27D4EB2Du)
			^ (e.base_x < PLAYFIELD_CENTER_X ? 0x13579BDFu : 0x2468ACE0u);
		auto random01 = [&seed]() {
			seed = seed * 1664525u + 1013904223u;
			return static_cast<float>((seed >> 8) & 0x00FFFFFFu) / 16777216.0f;
		};
		for (int i = 0; i < bullet_count; ++i) {
			const float bullet_x = PLAYFIELD_LEFT + random01() * PLAYFIELD_WIDTH;
			const float angle = kPi * 0.5f + (random01() - 0.5f) * (0.34f + variant * 0.025f);
			const float speed = 226.0f + random01() * (112.0f + variant * 12.0f);
			const int palette = static_cast<int>(random01() * 3.0f);
			const XMFLOAT4 colors[]{
				{ 0.18f, 0.94f, 0.56f, 1.0f },
				{ 0.26f, 0.64f, 1.00f, 1.0f },
				{ 0.90f, 1.00f, 0.88f, 1.0f },
			};
			Danmaku_FireQuiet(
				i % 9 == 0 ? KBulletMid : KBulletSmall,
				colors[palette], bullet_x, PLAYFIELD_TOP - 32.0f,
				angle, speed, 0.0f, 0.0f, 0.38f);
		}
		e.fire_timer = 0.625f;
		break;
	}
	default: break;
	}

	if (fired_shot >= kShotStage4FormationFan && fired_shot <= kShotStage4River) {
		// 只校正第四面的乐曲编排；前三面的既有射速和手感保持原样。
		e.fire_timer = std::max(0.0f, e.fire_timer - timer_overshoot);
		++e.fire_count;
		int volley_limit = 1;
		switch (fired_shot) {
		case kShotStage4FormationFan: volley_limit = 1; break;
		case kShotStage4RainGate:    volley_limit = 4; break;
		case kShotStage4MirrorWall:  volley_limit = e.pattern_variant >= 5 ? 1 : 2; break;
		case kShotStage4StemSweep:   volley_limit = 2; break;
		case kShotStage4DropHold:    volley_limit = 3; break;
		case kShotStage4Counterflow: volley_limit = e.pattern_variant >= 3 ? 3 : 2; break;
		case kShotStage4River:
			volley_limit = e.pattern_variant == 0 ? 2
				: (e.pattern_variant >= 5 ? 4 : 3);
			break;
		default: break;
		}
		if (e.fire_count >= volley_limit) e.shot = kShotNone;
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

void GameEnemy_ClearAll()
{
	g_Count = 0;
}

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
