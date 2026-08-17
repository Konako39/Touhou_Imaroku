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
// 返回本帧新擦到的弹数（加分逻辑由调用方处理）
int Danmaku_CheckGraze(const CollisionCircle& graze_circle);