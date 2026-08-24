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

	KBulletKindMax//计算上面有几种,要计算总数就代这个就行了
	//真是优雅的写法（👍）
};

enum BulletBehavior
{
	kBehaviorStraight,    // 原有直线/加速/持续转向弹
	kBehaviorTurnOnce,    // 到指定年龄后只转一次
	kBehaviorStopGo,      // 先减速到 0，到指定年龄后重新启动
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
	float accel = 0.0f,float turn=0.0f);
//xy弹中心  angle=弧度（0是右，Pi/2=下） speed速度（像素/秒） accel加速度 turn角速度 这俩不填就是直线弹

// 到 x 秒时，一次性转过 多少度；触发前会闪亮并轻微放大。
void Danmaku_FireTurnOnce(
	BulletKind kind, const DirectX::XMFLOAT4& color,
	float x, float y, float angle, float speed,
	float trigger_age, float turn_rad,
	float telegraph_time = 0.45f);

// 从初速度开始减速，到0后，经过重启秒数，以重启速度再开始。
void Danmaku_FireStopGo(
	BulletKind kind, const DirectX::XMFLOAT4& color,
	float x, float y, float angle,
	float start_speed, float deceleration,
	float restart_age, float restart_speed,
	float telegraph_time = 0.45f);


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