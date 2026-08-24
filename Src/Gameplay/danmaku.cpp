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
	float telegraph_time{};                        // 触发前预告持续时间
	bool triggered{};                              // 是否已经触发
	bool wrong_answer{};						   // 是否是奖励弹幕（错误答案卡片的能力）
};

static constexpr int kBulletMax{ 4096 };
//不算多 只要内存分配合理 连续 这里constexpr是编译期就分配完的连续内存
static EnemyBullet g_Bullets[kBulletMax]{};
static int g_Count{};
static int g_TextureId{ TEXTURE_INVALID_ID };

//每个弹种的显示直径/判定直径
struct KindInfo { float size;float radius;int tx, ty, tw, th; };
static constexpr KindInfo kkind[KBulletKindMax]{
	{18.0f,5.0f,	0,16,16,16},//显示18 判定只有5
	{28.0f,8.0f,	0,32,16,16},
	{52.0f,18.0f,	1216,0,64,64},
};

void Danmaku_Initialize()
{
	g_TextureId = Texture_Load(L"Assets/Images/Danmaku/shot_01.png");
	g_Count = 0;
}
void Danmaku_Finalize() {
	Texture_Release(g_TextureId);
	g_TextureId = TEXTURE_INVALID_ID;
	g_Count = 0;
}
void Danmaku_ClearAll() {
	g_Count = 0;
}

void Danmaku_ClearToScore(bool play_sound)
{
	if (g_Count <= 0) return;
	if (play_sound) Sfx_Play(kSfxBreak, 0.70f); // 一次清屏只响一次
	for (int i = 0; i < g_Count; ++i) {
		GameItem_CreateClearPoint(g_Bullets[i].x, g_Bullets[i].y, 0.28f);
	}
	g_Count = 0; // 全部位置读取完后一次清池
}

void Danmaku_Destroy(int index)
// 所有特殊能力共用这一条删除函数
{
	if (index < 0 || index >= g_Count) return; 
	g_Bullets[index] = g_Bullets[--g_Count];
	// 尾元素覆盖当前位置的那种删除
}

void Danmaku_Fire(BulletKind kind, const XMFLOAT4& color,
	float x, float y, float angle, float speed, float accel, float turn) {
	if (g_Count >= kBulletMax)
	{
#ifdef _DEBUG
		static bool s_warned = false; // 只警告一次
		if (!s_warned) {
			OutputDebugStringA("!!! 弹池满了 (4096) !!!\n");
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
	b.telegraph_time = 0.0f;
	b.triggered = false;
	b.wrong_answer = false;
}

void Danmaku_FireTurnOnce(
	BulletKind kind, const XMFLOAT4& color,
	float x, float y, float angle, float speed,
	float trigger_age, float turn_rad, float telegraph_time)
{
	const int before = g_Count;                    // 记录创建前数量
	Danmaku_Fire(kind, color, x, y, angle, speed); // 先走统一的池满保护与初始化
	if (g_Count == before) return;                 // 池满时没有创建，不能访问尾元素

	EnemyBullet& b = g_Bullets[g_Count - 1];
	b.behavior = kBehaviorTurnOnce;
	b.trigger_age = std::max(trigger_age, 0.0f);
	b.behavior_value = turn_rad;
	b.telegraph_time = std::max(telegraph_time, 0.0f);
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
	for (int i = 0; i < g_Count; ++i) {
		EnemyBullet& b = g_Bullets[i];
		b.age += delta_time; // 先推进年龄，便于本帧判断触发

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
		const bool warning =
			b.behavior != kBehaviorStraight &&
			!b.triggered &&
			remain > 0.0f &&
			remain <= b.telegraph_time;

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
	
}


int Danmaku_ActiveCount(){ return g_Count;}

CollisionCircle Danmaku_GetCollision(int index) {
	const EnemyBullet& b = g_Bullets[index];
	return {b.x,b.y,kkind[b.kind].radius};
}

//擦弹 返回擦弹总数
int Danmaku_CheckGraze(const CollisionCircle& graze_circle)
{
	int count = 0;
	for (int i = 0; i < g_Count;) {
		EnemyBullet& b = g_Bullets[i]; 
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
