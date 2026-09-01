#pragma once
#include "collision.h"
#include <DirectXMath.h>

//================================================
//敌弹引擎  弹幕池，弹幕数学工具箱
//================================================


//弹钟 决定显示大小和判定半径（贴图和颜色另配）

enum BulletKind {
	KBulletSmall,//小玉
	KBulletMid,//中玉
	KBulletLarge,//大玉
	KBulletDoll,//人形弹（Shot_01 图集）

	KBulletKindMax//计算上面有几种,要计算总数就代这个就行了
	//真是优雅的写法（👍）
};

enum BulletBehavior
{
	kBehaviorStraight,    // 原有直线/加速/持续转向弹
	kBehaviorTurnOnce,    // 到指定年龄后只转一次
	kBehaviorStopGo,      // 先减速到 0，到指定年龄后重新启动
	kBehaviorDelayedScatter, // 原地展示，预警后向随机方向散落
	kBehaviorDelayedAim,     // 原地展示，预警后锁定当时的自机位置
	kBehaviorOrbitRelease,   // 绕固定中心旋转，预警后脱离轨道
	kBehaviorScatterTrailLeader, // 大型母弹飞行时留下延迟散落弹尾
	kBehaviorDirectedTrailLeader,// 大型母弹飞行时留下延迟定向弹尾
	kBehaviorDelayedMove,       // 原地展示，预警后沿保存的方向启动
	kBehaviorMoveToHold,        // 飞到指定坐标后停住，用于构筑弹幕边界
	kBehaviorSineWave,       // 沿基准方向做正弦摆动，组成连续光带
	kBehaviorAssembleRelease, // 从场外聚成图案，停顿预警后按指定方向解放
};

void Danmaku_Initialize();
void Danmaku_Finalize();
void Danmaku_Update(float delta_time);
void Danmaku_Draw();

//清屏
void Danmaku_ClearAll();


// 原子发射 一发弹
void Danmaku_Fire(BulletKind kind, const DirectX::XMFLOAT4& color,
	float x, float y, float angle, float speed,
	float accel = 0.0f, float turn = 0.0f,
	float collision_delay = 0.0f);
//xy弹中心  angle=弧度（0是右，Pi/2=下） speed速度（像素/秒） accel加速度 turn角速度 这俩不填就是直线弹

// 大规模几何图形专用：不叠加逐弹出生爆光，避免遮住轮廓。
void Danmaku_FireQuiet(BulletKind kind, const DirectX::XMFLOAT4& color,
	float x, float y, float angle, float speed,
	float accel = 0.0f, float turn = 0.0f,
	float collision_delay = 0.0f);

// 到 x 秒时，一次性转过 多少度；触发前会闪亮并轻微放大。
void Danmaku_FireTurnOnce(
	BulletKind kind, const DirectX::XMFLOAT4& color,
	float x, float y, float angle, float speed,
	float trigger_age, float turn_rad,
	float telegraph_time = 0.45f,
	float collision_delay = 0.0f);

// 与 TurnOnce 相同，但不为每一发弹叠出生爆光；适合高密度几何。
void Danmaku_FireTurnOnceQuiet(
	BulletKind kind, const DirectX::XMFLOAT4& color,
	float x, float y, float angle, float speed,
	float trigger_age, float turn_rad,
	float telegraph_time = 0.45f,
	float collision_delay = 0.0f);

// 从初速度开始减速，到0后，经过重启秒数，以重启速度再开始。
void Danmaku_FireStopGo(
	BulletKind kind, const DirectX::XMFLOAT4& color,
	float x, float y, float angle,
	float start_speed, float deceleration,
	float restart_age, float restart_speed,
	float telegraph_time = 0.45f);

// 把弹定在指定位置；到 delay 秒时闪烁并向随机方向散落。
// 触发后保留短暂的无判定时间，避免玩家被在脚下生成的弹直接命中。
void Danmaku_FireDelayedScatter(
	BulletKind kind, const DirectX::XMFLOAT4& color,
	float x, float y, float delay,
	float min_speed, float max_speed,
	float telegraph_time = 0.45f,
	bool collidable_while_holding = false);

// 把弹定在指定位置；到 delay 秒时重新取当时的自机方向发射。
void Danmaku_FireDelayedAim(
	BulletKind kind, const DirectX::XMFLOAT4& color,
	float x, float y, float delay, float release_speed,
	float telegraph_time = 0.40f);

// 在固定中心的圆轨道上运动，然后以径向（0）或切向（±PI/2）脱离。
void Danmaku_FireOrbitRelease(
	BulletKind kind, const DirectX::XMFLOAT4& color,
	float center_x, float center_y,
	float start_angle, float radius, float angular_speed,
	float orbit_seconds, float release_speed,
	float release_angle_offset = 0.0f,
	float telegraph_time = 0.35f,
	bool collidable_while_orbiting = true,
	float collision_delay = 0.0f,
	bool clear_score_eligible = true);

// 查询指定固定轨道上仍在旋转的弹数；供必须在清弹后重建的结界使用。
int Danmaku_CountOrbitingBullets(
	float center_x, float center_y, float radius,
	float position_tolerance = 2.0f,
	float radius_tolerance = 2.0f);

// 大型母弹沿路留下小弹；小弹先停留，再以随机方向统一解放。
void Danmaku_FireScatterTrailLeader(
	BulletKind leader_kind, const DirectX::XMFLOAT4& leader_color,
	BulletKind trail_kind, const DirectX::XMFLOAT4& trail_color,
	float x, float y, float angle, float speed,
	float trail_interval, float trail_delay,
	float trail_min_speed, float trail_max_speed,
	float leader_turn = 0.0f);

// 母弹沿路留下小弹；小弹先停留，再沿生成时的母弹切线整齐启动。
void Danmaku_FireDirectedTrailLeader(
	BulletKind leader_kind, const DirectX::XMFLOAT4& leader_color,
	BulletKind trail_kind, const DirectX::XMFLOAT4& trail_color,
	float x, float y, float angle, float speed,
	float trail_interval, float trail_delay, float trail_speed,
	float leader_turn = 0.0f,
	float leader_collision_delay = 0.0f);

// 从屏幕边缘精确飞到目标点，到达后保持静止；移动弹会先获得 telegraph_time 秒无判定预警。
void Danmaku_FireMoveToHold(
	BulletKind kind, const DirectX::XMFLOAT4& color,
	float start_x, float start_y, float target_x, float target_y,
	float travel_seconds, bool collidable_while_moving = true,
	float telegraph_time = 0.30f);

// 在指定位置停留 delay 秒后，再沿指定方向移动。
void Danmaku_FireHoldThenMove(
	BulletKind kind, const DirectX::XMFLOAT4& color,
	float x, float y, float delay,
	float angle, float release_speed,
	bool collidable_while_holding = false,
	float telegraph_time = 0.34f);

// 正弦光带弹：角度在 base_angle 两侧周期摆动。
void Danmaku_FireSineWave(
	BulletKind kind, const DirectX::XMFLOAT4& color,
	float x, float y, float base_angle, float speed,
	float angle_amplitude, float frequency,
	float phase = 0.0f);

// 大规模连续光带用的无出生爆光版本。
void Danmaku_FireSineWaveQuiet(
	BulletKind kind, const DirectX::XMFLOAT4& color,
	float x, float y, float base_angle, float speed,
	float angle_amplitude, float frequency,
	float phase = 0.0f);

// 从 start 飞到 target，停留并闪烁预告后，以指定角度解放。
// 聚拢和停留期间默认无判定，适合先展示完整构图再开始躲避。
void Danmaku_FireAssembleRelease(
	BulletKind kind, const DirectX::XMFLOAT4& color,
	float start_x, float start_y, float target_x, float target_y,
	float travel_seconds, float hold_seconds,
	float release_angle, float release_speed,
	float telegraph_time = 0.45f);

// 在弹幕区叠一层短促的颜色闪光，用于统一变向/解放的节拍。
void Danmaku_Flash(const DirectX::XMFLOAT4& color, float duration);


//自机狙 从xy看向自机的角度
float Danmaku_AngleToPlayer(float x,float y);

//组合发射
void Danmaku_FireNWay(BulletKind kind, const DirectX::XMFLOAT4& color,
	float x, float y, float center_angle, float step_rad, int n, float speed,
	float accel = 0.0f, float turn = 0.0f);
//N-Way扇形：center_anger中心 相邻step_rad 发n发

//360°均分n发，offset_rad为整圈起始偏转
void Danmaku_FireRing(BulletKind kind, const DirectX::XMFLOAT4& color,
	float x, float y, float offset_rad, int n, float speed,
	float accel = 0.0f, float turn = 0.0f);


//判定
int Danmaku_ActiveCount();
CollisionCircle Danmaku_GetCollision(int index);
bool Danmaku_IsCollidable(int index);

// 把当前弹池中从 begin_index 到末尾的弹设为是否参与 Bomb/能力清弹计分。
// 适合会被符卡自动补回的常驻结界，防止反复清除同一结构刷分。
void Danmaku_SetClearScoreEligibleFrom(int begin_index, bool eligible);

// 擦弹检测：把与 graze_circle 重叠、且从未被擦过的弹标记为已擦，
// 返回本帧新擦到的弹数（加分逻辑调用方处理）
int Danmaku_CheckGraze(const CollisionCircle& graze_circle);

//删除指定弹幕
void Danmaku_Destroy(int index);

// 可见清弹：敌弹转点并可播放一次破碎音
void Danmaku_ClearToScore(bool play_sound = true); 

void Danmaku_MarkRandomWrongAnswer();
// 随机标记一发当前存在的敌弹
bool Danmaku_IsWrongAnswer(int index);
// 碰撞层查询指定敌弹是否安全
