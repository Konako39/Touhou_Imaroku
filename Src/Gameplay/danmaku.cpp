//============================
//敌弹引擎
//============================


#include "playfield.h"
#include "danmaku.h"
#include "sprite.h"
#include "textureManager.h"
#include "player.h"
#include <cmath>
#include <algorithm>
#include "settings.h"
#include "card_system.h"
#include "item.h"
#include "sfx.h" 
#include "bullet.h"
#include <cstdlib>
#include "font.h" 
#include "explosion.h"

using namespace DirectX;

//一发敌弹存“角度+速率”
//turn和accel就可以每帧微调做出螺旋，加减速等变化弹

struct EnemyBullet {
	float x{}, y{};
	float angle{};//弧度 也就是飞行方向
	float speed{};
	float accel{};//每秒速度变化量 加速减速弹
	float turn{};//每秒角度变化量 螺旋弹那种
	float age{};//已经存活秒数
	bool grazed{};//是否已被擦弹
	BulletKind kind{}; //弹种 大小和判定半径
	XMFLOAT4 color{1,1,1,1};
	BulletBehavior behavior{ kBehaviorStraight }; // 特殊行为
	float trigger_age{};                           // 触发时刻
	float behavior_value{};                        // 状态值 转角或重启速度
	float behavior_value2{};                       // 第二状态值（速度上限/脱离速度）
	float behavior_value3{};                       // 第三状态值（脱离角偏移）
	float behavior_value4{};                       // 第四状态值（弹尾速度上限/正弦相位）
	float behavior_timer{};                        // 弹尾生成节拍器
	float behavior_origin_x{}, behavior_origin_y{};// 轨道行为的固定中心
	float behavior_radius{};                       // 轨道半径
	BulletKind behavior_kind{ KBulletSmall };       // 母弹留下的弹种
	XMFLOAT4 behavior_color{ 1, 1, 1, 1 };          // 母弹留下的弹色
	float telegraph_time{};                        // 触发前预告持续时间
	float collision_start_age{};                   // 延迟弹的判定启用时刻
	bool triggered{};                              // 是否已经触发
	bool wrong_answer{};						   // 是否是奖励弹幕（错误答案卡片的能力）
	bool clear_score_eligible{ true };              // Bomb/能力清弹时是否转成分数
};

static constexpr int kBulletMax{ 8192 };
//不算多 只要内存分配合理 连续 这里constexpr是编译期就分配完的连续内存
static EnemyBullet g_Bullets[kBulletMax]{};
static int g_Count{};
static int g_TextureId{ TEXTURE_INVALID_ID };
static int g_FlashTextureId{ TEXTURE_INVALID_ID };
static float g_FlashRemaining{};
static float g_FlashDuration{};
static XMFLOAT4 g_FlashColor{ 1, 1, 1, 0 };

static constexpr float kTwoPi{ 6.28318530f };

static float Random01()
{
	return static_cast<float>(std::rand() % 10000) / 9999.0f;
}

//每个弹种的显示直径/判定直径
struct KindInfo { float size;float radius;int tx, ty, tw, th; };
static constexpr KindInfo kkind[KBulletKindMax]{
	{18.0f,5.0f,	0,16,16,16},//显示18 判定只有5
	{28.0f,8.0f,	0,32,16,16},
	{52.0f,18.0f,	1216,0,64,64},
	{36.0f,5.0f,	576,448,32,32},//白色人形弹：只更换裁片，判定沿用普通小弹
};

void Danmaku_Initialize()
{
	g_TextureId = Texture_Load(L"Assets/Images/Danmaku/shot_01.png");
	g_FlashTextureId = Texture_Load(L"Assets/Images/white.png");
	g_Count = 0;
	g_FlashRemaining = 0.0f;
	g_FlashDuration = 0.0f;
}
void Danmaku_Finalize() {
	Texture_Release(g_TextureId);
	Texture_Release(g_FlashTextureId);
	g_TextureId = TEXTURE_INVALID_ID;
	g_FlashTextureId = TEXTURE_INVALID_ID;
	g_Count = 0;
	g_FlashRemaining = 0.0f;
	g_FlashDuration = 0.0f;
}
void Danmaku_ClearAll() {
	g_Count = 0;
	g_FlashRemaining = 0.0f;
}

void Danmaku_ClearToScore(bool play_sound)
{
	if (g_Count <= 0) return;
	if (play_sound) Sfx_Play(kSfxBreak, 0.70f); // 一次清屏只响一次
	static constexpr int kClearPointVisualMax{ 256 };
	static int eligible_indices[kBulletMax]{};
	int eligible_count = 0;
	for (int i = 0; i < g_Count; ++i) {
		if (g_Bullets[i].clear_score_eligible) {
			eligible_indices[eligible_count++] = i;
		}
	}
	const int visual_count = std::min(eligible_count, kClearPointVisualMax);
	for (int i = 0; i < visual_count; ++i) {
		const int group_begin = i * eligible_count / visual_count;
		const int group_end = (i + 1) * eligible_count / visual_count;
		const int source_rank = (group_begin + group_end - 1) / 2;
		const int source = eligible_indices[source_rank];
		GameItem_CreateClearPoint(
			g_Bullets[source].x, g_Bullets[source].y, 0.28f,
			group_end - group_begin);
	}
	g_Count = 0; // 全部位置读取完后一次清池
	g_FlashRemaining = 0.0f;
}

void Danmaku_Destroy(int index)
// 所有特殊能力共用这一条删除函数
{
	if (index < 0 || index >= g_Count) return; 
	g_Bullets[index] = g_Bullets[--g_Count];
	// 尾元素覆盖当前位置的那种删除
}

static void Danmaku_FireInternal(BulletKind kind, const XMFLOAT4& color,
	float x, float y, float angle, float speed, float accel, float turn,
	bool spawn_effect) {
	if (g_Count >= kBulletMax)
	{
#ifdef _DEBUG
		static bool s_warned = false; // 只警告一次
		if (!s_warned) {
			OutputDebugStringA("!!! 弹池满了 (8192) !!!\n");
			s_warned = true;
		}
#endif
		return;
	}
	EnemyBullet& b = g_Bullets[g_Count++];
	b.grazed = false;
	b.x = x;
	b.y = y;
	b.angle = angle;
	b.speed = speed;
	b.accel = accel;
	b.turn = turn;
	b.age = 0.0f; 
	b.kind = kind;
	b.color = color;
	b.behavior = kBehaviorStraight; // 普通 Fire 恢复默认行为
	b.trigger_age = 0.0f;
	b.behavior_value = 0.0f;
	b.behavior_value2 = 0.0f;
	b.behavior_value3 = 0.0f;
	b.behavior_value4 = 0.0f;
	b.behavior_timer = 0.0f;
	b.behavior_origin_x = x;
	b.behavior_origin_y = y;
	b.behavior_radius = 0.0f;
	b.behavior_kind = KBulletSmall;
	b.behavior_color = { 1, 1, 1, 1 };
	b.telegraph_time = 0.0f;
	b.collision_start_age = 0.0f;
	b.triggered = false;
	b.wrong_answer = false;
	b.clear_score_eligible = true;
	if (spawn_effect) {
		GameExplosion_Create(kDanmakuSpawnExplosion, x - 32.0f, y - 32.0f);
	}
}

void Danmaku_Fire(BulletKind kind, const XMFLOAT4& color,
	float x, float y, float angle, float speed, float accel, float turn,
	float collision_delay) {
	const int before = g_Count;
	Danmaku_FireInternal(kind, color, x, y, angle, speed, accel, turn, true);
	if (g_Count != before) {
		g_Bullets[g_Count - 1].collision_start_age = std::max(collision_delay, 0.0f);
	}
}

void Danmaku_FireQuiet(BulletKind kind, const XMFLOAT4& color,
	float x, float y, float angle, float speed, float accel, float turn,
	float collision_delay) {
	const int before = g_Count;
	Danmaku_FireInternal(kind, color, x, y, angle, speed, accel, turn, false);
	if (g_Count != before) {
		g_Bullets[g_Count - 1].collision_start_age = std::max(collision_delay, 0.0f);
	}
}

static void FireTurnOnceInternal(
	BulletKind kind, const XMFLOAT4& color,
	float x, float y, float angle, float speed,
	float trigger_age, float turn_rad, float telegraph_time,
	float collision_delay, bool spawn_effect)
{
	const int before = g_Count;
	Danmaku_FireInternal(kind, color, x, y, angle, speed, 0.0f, 0.0f, spawn_effect);
	if (g_Count == before) return;                 // 池满时没有创建，不能访问尾元素

	EnemyBullet& b = g_Bullets[g_Count - 1];
	b.behavior = kBehaviorTurnOnce;
	b.trigger_age = std::max(trigger_age, 0.0f);
	b.behavior_value = turn_rad;
	b.telegraph_time = std::max(telegraph_time, 0.0f);
	b.collision_start_age = std::max(collision_delay, 0.0f);
}

void Danmaku_FireTurnOnce(
	BulletKind kind, const XMFLOAT4& color,
	float x, float y, float angle, float speed,
	float trigger_age, float turn_rad, float telegraph_time,
	float collision_delay)
{
	FireTurnOnceInternal(kind, color, x, y, angle, speed,
		trigger_age, turn_rad, telegraph_time, collision_delay, true);
}

void Danmaku_FireTurnOnceQuiet(
	BulletKind kind, const XMFLOAT4& color,
	float x, float y, float angle, float speed,
	float trigger_age, float turn_rad, float telegraph_time,
	float collision_delay)
{
	FireTurnOnceInternal(kind, color, x, y, angle, speed,
		trigger_age, turn_rad, telegraph_time, collision_delay, false);
}

void Danmaku_FireDelayedScatter(
	BulletKind kind, const XMFLOAT4& color,
	float x, float y, float delay,
	float min_speed, float max_speed,
	float telegraph_time,
	bool collidable_while_holding)
{
	const int before = g_Count;
	Danmaku_Fire(kind, color, x, y, 0.0f, 0.0f);
	if (g_Count == before) return;

	EnemyBullet& b = g_Bullets[g_Count - 1];
	b.behavior = kBehaviorDelayedScatter;
	b.trigger_age = std::max(delay, 0.0f);
	b.behavior_value = std::max(0.0f, std::min(min_speed, max_speed));
	b.behavior_value2 = std::max(b.behavior_value, std::max(min_speed, max_speed));
	b.telegraph_time = std::max(telegraph_time, 0.0f);
	b.collision_start_age = collidable_while_holding
		? 0.0f
		: b.trigger_age + 0.16f;
}

void Danmaku_FireDelayedAim(
	BulletKind kind, const XMFLOAT4& color,
	float x, float y, float delay, float release_speed,
	float telegraph_time)
{
	const int before = g_Count;
	Danmaku_Fire(kind, color, x, y, 0.0f, 0.0f);
	if (g_Count == before) return;

	EnemyBullet& b = g_Bullets[g_Count - 1];
	b.behavior = kBehaviorDelayedAim;
	b.trigger_age = std::max(delay, 0.0f);
	b.behavior_value = std::max(release_speed, 0.0f);
	b.telegraph_time = std::max(telegraph_time, 0.0f);
	b.collision_start_age = b.trigger_age + 0.12f;
}

void Danmaku_FireOrbitRelease(
	BulletKind kind, const XMFLOAT4& color,
	float center_x, float center_y,
	float start_angle, float radius, float angular_speed,
	float orbit_seconds, float release_speed,
	float release_angle_offset,
	float telegraph_time,
	bool collidable_while_orbiting,
	float collision_delay,
	bool clear_score_eligible)
{
	const float safe_radius = std::max(radius, 0.0f);
	const float bullet_x = center_x + cosf(start_angle) * safe_radius;
	const float bullet_y = center_y + sinf(start_angle) * safe_radius;
	const int before = g_Count;
	Danmaku_Fire(kind, color, bullet_x, bullet_y, start_angle, 0.0f);
	if (g_Count == before) return;

	EnemyBullet& b = g_Bullets[g_Count - 1];
	b.behavior = kBehaviorOrbitRelease;
	b.trigger_age = std::max(orbit_seconds, 0.0f);
	b.behavior_value = angular_speed;
	b.behavior_value2 = std::max(release_speed, 0.0f);
	b.behavior_value3 = release_angle_offset;
	b.behavior_origin_x = center_x;
	b.behavior_origin_y = center_y;
	b.behavior_radius = safe_radius;
	b.telegraph_time = std::max(telegraph_time, 0.0f);
	b.collision_start_age = collidable_while_orbiting
		? std::max(collision_delay, 0.0f)
		: b.trigger_age + 0.14f;
	b.clear_score_eligible = clear_score_eligible;
}

int Danmaku_CountOrbitingBullets(
	float center_x, float center_y, float radius,
	float position_tolerance, float radius_tolerance)
{
	const float safe_position_tolerance = std::max(position_tolerance, 0.0f);
	const float safe_radius_tolerance = std::max(radius_tolerance, 0.0f);
	int count = 0;
	for (int i = 0; i < g_Count; ++i) {
		const EnemyBullet& b = g_Bullets[i];
		if (b.behavior != kBehaviorOrbitRelease || b.triggered) continue;
		if (fabsf(b.behavior_origin_x - center_x) > safe_position_tolerance
			|| fabsf(b.behavior_origin_y - center_y) > safe_position_tolerance
			|| fabsf(b.behavior_radius - radius) > safe_radius_tolerance) {
			continue;
		}
		++count;
	}
	return count;
}

void Danmaku_FireScatterTrailLeader(
	BulletKind leader_kind, const XMFLOAT4& leader_color,
	BulletKind trail_kind, const XMFLOAT4& trail_color,
	float x, float y, float angle, float speed,
	float trail_interval, float trail_delay,
	float trail_min_speed, float trail_max_speed,
	float leader_turn)
{
	const int before = g_Count;
	Danmaku_Fire(leader_kind, leader_color, x, y, angle, speed, 0.0f, leader_turn);
	if (g_Count == before) return;

	EnemyBullet& b = g_Bullets[g_Count - 1];
	b.behavior = kBehaviorScatterTrailLeader;
	b.behavior_value = std::max(trail_interval, 0.018f);
	b.behavior_value2 = std::max(trail_delay, 0.0f);
	b.behavior_value3 = std::max(0.0f, std::min(trail_min_speed, trail_max_speed));
	b.behavior_value4 = std::max(b.behavior_value3, std::max(trail_min_speed, trail_max_speed));
	b.behavior_kind = trail_kind;
	b.behavior_color = trail_color;
	b.behavior_timer = 0.0f;
	b.triggered = true;
}

void Danmaku_FireDirectedTrailLeader(
	BulletKind leader_kind, const XMFLOAT4& leader_color,
	BulletKind trail_kind, const XMFLOAT4& trail_color,
	float x, float y, float angle, float speed,
	float trail_interval, float trail_delay, float trail_speed,
	float leader_turn, float leader_collision_delay)
{
	const int before = g_Count;
	Danmaku_Fire(leader_kind, leader_color, x, y, angle, speed,
		0.0f, leader_turn, leader_collision_delay);
	if (g_Count == before) return;

	EnemyBullet& b = g_Bullets[g_Count - 1];
	b.behavior = kBehaviorDirectedTrailLeader;
	b.behavior_value = std::max(trail_interval, 0.018f);
	b.behavior_value2 = std::max(trail_delay, 0.0f);
	b.behavior_value3 = std::max(trail_speed, 0.0f);
	b.behavior_kind = trail_kind;
	b.behavior_color = trail_color;
	b.behavior_timer = 0.0f;
	b.triggered = true;
}

void Danmaku_FireHoldThenMove(
	BulletKind kind, const XMFLOAT4& color,
	float x, float y, float delay,
	float angle, float release_speed,
	bool collidable_while_holding, float telegraph_time)
{
	const int before = g_Count;
	Danmaku_Fire(kind, color, x, y, angle, 0.0f);
	if (g_Count == before) return;

	EnemyBullet& b = g_Bullets[g_Count - 1];
	b.behavior = kBehaviorDelayedMove;
	b.trigger_age = std::max(delay, 0.0f);
	b.behavior_value = std::max(release_speed, 0.0f);
	b.telegraph_time = std::max(telegraph_time, 0.0f);
	b.collision_start_age = collidable_while_holding
		? 0.0f
		: b.trigger_age + 0.12f;
}

void Danmaku_FireMoveToHold(
	BulletKind kind, const XMFLOAT4& color,
	float start_x, float start_y, float target_x, float target_y,
	float travel_seconds, bool collidable_while_moving,
	float telegraph_time)
{
	const float safe_time = std::max(travel_seconds, 0.01f);
	const float dx = target_x - start_x;
	const float dy = target_y - start_y;
	const float distance = sqrtf(dx * dx + dy * dy);
	const int before = g_Count;
	Danmaku_Fire(kind, color, start_x, start_y,
		atan2f(dy, dx), distance / safe_time);
	if (g_Count == before) return;

	EnemyBullet& b = g_Bullets[g_Count - 1];
	b.behavior = kBehaviorMoveToHold;
	b.trigger_age = safe_time;
	b.behavior_value = target_x;
	b.behavior_value2 = target_y;
	b.telegraph_time = std::max(telegraph_time, 0.0f);
	// 进入屏幕的边界弹先完整显示一小段时间，再开放判定。
	// 这样压迫墙仍然会在移动途中形成威胁，但不会在出生帧直接贴脸命中。
	b.collision_start_age = collidable_while_moving
		? std::max(telegraph_time, 0.0f)
		: safe_time;
}

static void FireSineWaveInternal(
	BulletKind kind, const XMFLOAT4& color,
	float x, float y, float base_angle, float speed,
	float angle_amplitude, float frequency,
	float phase, bool spawn_effect)
{
	const int before = g_Count;
	Danmaku_FireInternal(kind, color, x, y, base_angle, speed,
		0.0f, 0.0f, spawn_effect);
	if (g_Count == before) return;

	EnemyBullet& b = g_Bullets[g_Count - 1];
	b.behavior = kBehaviorSineWave;
	b.behavior_value = base_angle;
	b.behavior_value2 = angle_amplitude;
	b.behavior_value3 = frequency;
	b.behavior_value4 = phase;
	b.triggered = true;
}

void Danmaku_FireSineWave(
	BulletKind kind, const XMFLOAT4& color,
	float x, float y, float base_angle, float speed,
	float angle_amplitude, float frequency,
	float phase)
{
	FireSineWaveInternal(kind, color, x, y, base_angle, speed,
		angle_amplitude, frequency, phase, true);
}

void Danmaku_FireSineWaveQuiet(
	BulletKind kind, const XMFLOAT4& color,
	float x, float y, float base_angle, float speed,
	float angle_amplitude, float frequency,
	float phase)
{
	FireSineWaveInternal(kind, color, x, y, base_angle, speed,
		angle_amplitude, frequency, phase, false);
}

void Danmaku_FireAssembleRelease(
	BulletKind kind, const XMFLOAT4& color,
	float start_x, float start_y, float target_x, float target_y,
	float travel_seconds, float hold_seconds,
	float release_angle, float release_speed,
	float telegraph_time)
{
	const float safe_travel = std::max(travel_seconds, 0.01f);
	const float safe_hold = std::max(hold_seconds, 0.0f);
	const float dx = target_x - start_x;
	const float dy = target_y - start_y;
	const float distance = sqrtf(dx * dx + dy * dy);
	const int before = g_Count;
	Danmaku_FireInternal(kind, color, start_x, start_y,
		atan2f(dy, dx), distance / safe_travel,
		0.0f, 0.0f, false);
	if (g_Count == before) return;

	EnemyBullet& b = g_Bullets[g_Count - 1];
	b.behavior = kBehaviorAssembleRelease;
	b.trigger_age = safe_travel;
	b.behavior_value = target_x;
	b.behavior_value2 = target_y;
	b.behavior_value3 = safe_hold;
	b.behavior_value4 = std::max(release_speed, 0.0f);
	b.behavior_origin_x = release_angle;
	b.telegraph_time = std::max(telegraph_time, 0.0f);
	b.collision_start_age = safe_travel + safe_hold + 0.12f;
}

void Danmaku_Flash(const XMFLOAT4& color, float duration)
{
	const float safe_duration = std::max(duration, 0.0f);
	if (safe_duration <= 0.0f) return;
	g_FlashColor = color;
	g_FlashDuration = safe_duration;
	g_FlashRemaining = safe_duration;
}

void Danmaku_FireStopGo(
	BulletKind kind, const XMFLOAT4& color,
	float x, float y, float angle,
	float start_speed, float deceleration,
	float restart_age, float restart_speed,
	float telegraph_time)
{
	const int before = g_Count;
	Danmaku_Fire(
		kind, color, x, y, angle,
		start_speed,
		-std::fabs(deceleration),                 // 参数写正数，内部统一变成负加速度
		0.0f);
	if (g_Count == before) return;

	EnemyBullet& b = g_Bullets[g_Count - 1];
	b.behavior = kBehaviorStopGo;
	b.trigger_age = std::max(restart_age, 0.0f);
	b.behavior_value = std::max(restart_speed, 0.0f);
	b.telegraph_time = std::max(telegraph_time, 0.0f);
}




//-------------------------------------------
//----------------弹幕-----------------------

//------------自机狙-------------
float Danmaku_AngleToPlayer(float x, float y) {
	const XMFLOAT2 p = GamePlayer_GetCenter();
	return atan2f(p.y - y, p.x - x);//先y后x
	//传入俩距离 返回一个弧度
}


//-------N-Way扇形排开弹---------
void Danmaku_FireNWay(BulletKind kind, const XMFLOAT4& color,
	float x, float y, float center_angle, float step_rad, int n, float speed,
	float accel, float turn) {
	for (int i = 0;i < n;++i) {
	//第一发=中心+（i-(n-1)/2）x 间隔
		const float a = center_angle + (i - (n - 1) * 0.5f) * step_rad;
		//canter_angle表示中心角度 每一个弹幕应该朝两边展开多少单位
		Danmaku_Fire(kind, color, x, y, a, speed, accel, turn);
	}

}

//--------全方位360°弹----------

void Danmaku_FireRing(BulletKind kind, const XMFLOAT4& color,
	float x, float y, float offset_rad, int n, float speed,
	float accel, float turn) {
	const float step = 6.28318530f / n;   // 2π / n。整圈均分成 n 份
	for (int i = 0 ; i < n; ++i) {
		Danmaku_Fire(kind, color, x, y, offset_rad + step * i, speed, accel, turn);
	}

}

//--------------------------------
//弹幕更新
//--------------------------------
void Danmaku_Update(float delta_time) {
	if (g_FlashRemaining > 0.0f) {
		g_FlashRemaining = std::max(0.0f, g_FlashRemaining - delta_time);
	}

	// 母弹会在 Update 中创建弹尾。只更新进入本帧时已经存在的弹，
	// 防止新弹在同一帧再次被当成母弹链式生成。
	const int update_count = g_Count;
	for (int i = 0; i < update_count; ++i) {
		EnemyBullet& b = g_Bullets[i];
		const float previous_x = b.x;
		const float previous_y = b.y;
		b.age += delta_time; // 先推进年龄，便于本帧判断触发

		if (b.behavior == kBehaviorSineWave) {
			b.angle = b.behavior_value
				+ sinf(b.age * b.behavior_value3 + b.behavior_value4)
				* b.behavior_value2;
		}

		// 延迟弹在触发前完全静止，只负责构成图案和预告。
		if (!b.triggered && b.behavior == kBehaviorDelayedScatter) {
			if (b.age < b.trigger_age) continue;
			b.angle = Random01() * kTwoPi;
			b.speed = b.behavior_value
				+ (b.behavior_value2 - b.behavior_value) * Random01();
			b.accel = 0.0f;
			b.triggered = true;
		}
		else if (!b.triggered && b.behavior == kBehaviorDelayedAim) {
			if (b.age < b.trigger_age) continue;
			const XMFLOAT2 player = GamePlayer_GetCenter();
			b.angle = atan2f(player.y - b.y, player.x - b.x);
			b.speed = b.behavior_value;
			b.accel = 0.0f;
			b.triggered = true;
		}
		else if (!b.triggered && b.behavior == kBehaviorDelayedMove) {
			if (b.age < b.trigger_age) continue;
			b.speed = b.behavior_value;
			b.accel = 0.0f;
			b.triggered = true;
		}
		else if (!b.triggered && b.behavior == kBehaviorMoveToHold) {
			if (b.age >= b.trigger_age) {
				b.x = b.behavior_value;
				b.y = b.behavior_value2;
				b.speed = 0.0f;
				b.accel = 0.0f;
				b.turn = 0.0f;
				b.triggered = true;
			}
		}
		else if (!b.triggered && b.behavior == kBehaviorAssembleRelease) {
			if (b.age >= b.trigger_age) {
				b.x = b.behavior_value;
				b.y = b.behavior_value2;
				b.speed = 0.0f;
				b.accel = 0.0f;
				b.turn = 0.0f;
				b.triggered = true;
			}
		}
		else if (!b.triggered && b.behavior == kBehaviorOrbitRelease) {
			b.angle += b.behavior_value * delta_time;
			b.x = b.behavior_origin_x + cosf(b.angle) * b.behavior_radius;
			b.y = b.behavior_origin_y + sinf(b.angle) * b.behavior_radius;
			if (b.age < b.trigger_age) continue;
			b.angle += b.behavior_value3;
			b.speed = b.behavior_value2;
			b.accel = 0.0f;
			b.turn = 0.0f;
			b.triggered = true;
		}

		if (b.behavior == kBehaviorAssembleRelease && b.triggered
			&& b.age >= b.trigger_age + b.behavior_value3) {
			b.angle = b.behavior_origin_x;
			b.speed = b.behavior_value4;
			b.accel = 0.0f;
			b.turn = 0.0f;
			b.behavior = kBehaviorStraight;
		}

		if (b.behavior == kBehaviorStopGo && !b.triggered) {
			// StopGo 在触发前只能减到 0，不能继续减成负数后倒飞。
			b.speed = std::max(0.0f, b.speed + b.accel * delta_time);
		}
		else {
			// 普通弹仍保留原来的正负加速度；负到倒飞的旧弹幕不会被破坏。
			b.speed += b.accel * delta_time;
		}

		if (!b.triggered && b.age >= b.trigger_age) {
			if (b.behavior == kBehaviorTurnOnce) {
				b.angle += b.behavior_value;            // 一次性加转角
				b.triggered = true;
			}
			else if (b.behavior == kBehaviorStopGo) {
				b.speed = b.behavior_value;              // 以保存的速度重新启动
				b.accel = 0.0f;                          // 重启后保持匀速
				b.triggered = true;
			}
		}

		b.angle += b.turn * delta_time; // 原有持续转向仍然有效

		const float move_scale = Card_GetEnemyBulletMoveScale(b.x, b.y); 
		// 进入圈内才是 0.9 是否有此能力在此函数里判断↑
		b.x += cosf(b.angle) * b.speed * delta_time * move_scale;
		b.y += sinf(b.angle) * b.speed * delta_time * move_scale; 

		if (b.behavior == kBehaviorScatterTrailLeader) {
			b.behavior_timer += delta_time;
			while (b.behavior_timer >= b.behavior_value) {
				b.behavior_timer -= b.behavior_value;
				const float fraction = delta_time > 0.0f
					? std::clamp(1.0f - b.behavior_timer / delta_time, 0.0f, 1.0f)
					: 1.0f;
				Danmaku_FireDelayedScatter(
					b.behavior_kind, b.behavior_color,
					previous_x + (b.x - previous_x) * fraction,
					previous_y + (b.y - previous_y) * fraction,
					b.behavior_value2,
					b.behavior_value3, b.behavior_value4, 0.32f);
			}
		}
		else if (b.behavior == kBehaviorDirectedTrailLeader) {
			b.behavior_timer += delta_time;
			while (b.behavior_timer >= b.behavior_value) {
				b.behavior_timer -= b.behavior_value;
				const float fraction = delta_time > 0.0f
					? std::clamp(1.0f - b.behavior_timer / delta_time, 0.0f, 1.0f)
					: 1.0f;
				Danmaku_FireHoldThenMove(
					b.behavior_kind, b.behavior_color,
					previous_x + (b.x - previous_x) * fraction,
					previous_y + (b.y - previous_y) * fraction,
					b.behavior_value2,
					b.angle, b.behavior_value3, false, 0.34f);
			}
		}
	}

	//出弹幕区边距回收
	for (int i = g_Count - 1;i >= 0;--i) {
		const EnemyBullet& b = g_Bullets[i];
		if(b.x<PLAYFIELD_LEFT - PLAYFIELD_MARGIN ||
			b.x > PLAYFIELD_RIGHT + PLAYFIELD_MARGIN ||
			b.y < PLAYFIELD_TOP - PLAYFIELD_MARGIN ||
			b.y > PLAYFIELD_BOTTOM + PLAYFIELD_MARGIN)
			g_Bullets[i] = g_Bullets[--g_Count];   // 交换删除
		}
}

//-----画出弹幕-----
void Danmaku_Draw() {
	for (int i = 0;i < g_Count;++i) {
		const EnemyBullet& b = g_Bullets[i];
		const KindInfo& k = kkind[b.kind];
		float scale = 1.0f;
		XMFLOAT4 draw_color = b.color;
		const float remain = b.trigger_age - b.age;
		const float assemble_remain =
			b.behavior == kBehaviorAssembleRelease && b.triggered
			? b.trigger_age + b.behavior_value3 - b.age
			: -1.0f;
		const bool warning =
			b.behavior != kBehaviorStraight &&
			((!b.triggered && remain > 0.0f && remain <= b.telegraph_time)
				|| (b.behavior == kBehaviorAssembleRelease
					&& assemble_remain > 0.0f
					&& assemble_remain <= b.telegraph_time));

		if (warning) {
			const float pulse = 0.5f + 0.5f * sinf(b.age * 28.0f);
			scale += 0.18f * pulse;// 放大
			draw_color.x = std::min(1.0f, draw_color.x + 0.35f * pulse);
			draw_color.y = std::min(1.0f, draw_color.y + 0.35f * pulse);
			draw_color.z = std::min(1.0f, draw_color.z + 0.35f * pulse);
		}

		const float size = k.size * scale;
		//上面处理弹幕行为，警告，变形变色

		if (b.wrong_answer) { // 标记必须比普通弹明显且持续可见
			const float pulse = 1.0f + 0.18f * sinf(b.age * 8.0f);
			// 缓慢呼吸
			const float mark_size = (k.size + 24.0f) * pulse; 
			// 光圈比弹体更大
			Sprite_Draw(g_TextureId, b.x - mark_size * 0.5f, b.y - mark_size * 0.5f,
				mark_size, mark_size, 1216, 0, 64, 64,
				XMFLOAT4{ 1.0f, 0.82f, 0.12f, 0.52f });
				// 复用护盾已经验证过的圆形辉光裁片，透明角保证标记是圆形

			Font_Draw(L"!", b.x - 4.0f, b.y - mark_size * 0.75f, 26.0f,
				XMFLOAT4{ 1.0f, 0.95f, 0.45f, 1.0f });
		}

		// 弹幕绘制
		Sprite_Draw(
			g_TextureId,
			b.x - size * 0.5f,
			b.y - size * 0.5f,
			size, size,
			k.tx, k.ty, k.tw, k.th,
			draw_color);

		if (Settings_Get().high_contrast_bullets) {
			// 只在选项开启时多画一层
			const float outline_size = size + 6.0f;
			// 轮廓比原弹直径大 6 像素
			Sprite_Draw(
				g_TextureId,
				b.x - outline_size * 0.5f,
				b.y - outline_size * 0.5f,
				outline_size, outline_size,
				k.tx, k.ty, k.tw, k.th,
				XMFLOAT4{ 0.02f, 0.02f, 0.04f, 0.85f }); 
			// 深色半透明轮廓
		}

	}

	if (g_FlashRemaining > 0.0f
		&& g_FlashDuration > 0.0f
		&& g_FlashTextureId != TEXTURE_INVALID_ID) {
		const float progress = g_FlashRemaining / g_FlashDuration;
		XMFLOAT4 flash = g_FlashColor;
		flash.w *= progress * progress; // 亮起来快，淡出柔和
		Sprite_Draw(g_FlashTextureId,
			PLAYFIELD_LEFT, PLAYFIELD_TOP,
			PLAYFIELD_WIDTH, PLAYFIELD_HEIGHT,
			flash);
	}
	
}


int Danmaku_ActiveCount(){ return g_Count;}

void Danmaku_SetClearScoreEligibleFrom(int begin_index, bool eligible)
{
	const int first = std::clamp(begin_index, 0, g_Count);
	for (int i = first; i < g_Count; ++i) {
		g_Bullets[i].clear_score_eligible = eligible;
	}
}

CollisionCircle Danmaku_GetCollision(int index) {
	const EnemyBullet& b = g_Bullets[index];
	return {b.x,b.y,kkind[b.kind].radius};
}

bool Danmaku_IsCollidable(int index)
{
	if (index < 0 || index >= g_Count) return false;
	return g_Bullets[index].age >= g_Bullets[index].collision_start_age;
}

//擦弹 返回擦弹总数
int Danmaku_CheckGraze(const CollisionCircle& graze_circle)
{
	int count = 0;
	for (int i = 0; i < g_Count;) {
		EnemyBullet& b = g_Bullets[i]; 
		if (!Danmaku_IsCollidable(i)) {
			++i;
			continue;
		}
		if (b.grazed) { 
			++i;
			continue;
		}// 已擦过的跳过

		const CollisionCircle c{ b.x, b.y, kkind[b.kind].radius };

		if (!Collision_isOverlap(graze_circle, c)) {// 没进入擦弹圈
			++i; // 保留并前进
			continue; // 不触发任何擦弹效果
		}

		b.grazed = true; 
		// 登记首次擦弹
		++count;

		if (Card_ShouldConvertGraze()) {
			// 好运护符独立掷一次 12%
			GamePlayerBullet_CreateHoming(
				// 从敌弹当前位置发出友方追踪弹
				b.x, b.y, -1.57079633f, 900.0f, 8, 6.0f);
			Danmaku_Destroy(i); 
			continue;
		}
		++i;
		// 没转化，保留这发已经擦过的敌弹
	}
	return count;
}

void Danmaku_MarkRandomWrongAnswer()
// 每十秒由卡片计时器调用一次
{
	if (g_Count <= 0) return; 
	const int start = std::rand() % g_Count;
	//随机起点
	for (int offset = 0; offset < g_Count; ++offset) {
		const int index = (start + offset) % g_Count;
		// 从随机点循环向后找
		if (g_Bullets[index].wrong_answer) continue; 
		g_Bullets[index].wrong_answer = true;
		// 找到后标记这一发为奖励弹
		return;
	}
}

bool Danmaku_IsWrongAnswer(int index) 
{
	if (index < 0 || index >= g_Count) return false; 
	return g_Bullets[index].wrong_answer;
}
