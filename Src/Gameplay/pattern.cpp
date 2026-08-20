#include "pattern.h"
#include "danmaku.h"
#include "playfield.h"

#include <algorithm> 
#include <cmath> 

using namespace DirectX;

namespace
{
	constexpr float kPi{ 3.14159265f };      // 半圈弧度
	constexpr float kDeg2Rad{ kPi / 180.0f };// 角度换弧度
}

void Pattern::AimedFan(float x, float y, int ways,
	float step_deg, float speed, const XMFLOAT4& color)
{
	const float aimed = Danmaku_AngleToPlayer(x, y); // 发射瞬间记录自机方向
	Danmaku_FireNWay(KBulletSmall, color, x, y,
		aimed, step_deg * kDeg2Rad, ways, speed);      // 角度必须换成弧度
}

void Pattern::Flower(float x, float y, int petals,
	int layers, float base_angle, float speed, const XMFLOAT4& color)
{
	const int safe_petals = std::max(petals, 1);     // 花瓣数也要防止 0 和负数
	const int safe_layers = std::max(layers, 1);     // 防止除以 0
	const float ring_step = 2.0f * kPi / safe_petals; // 相邻花瓣之间的角度

	for (int layer = 0; layer < safe_layers; ++layer) { // 每层画一个略微错开的圆环
		const float offset = base_angle                // 整朵花的旋转角
			+ layer * ring_step / safe_layers;          // 层与层之间错开一小格
		const float layer_speed = speed                // 外层稍快，飞行后花瓣被拉长
			+ layer * 28.0f;
		Danmaku_FireRing(KBulletMid, color, x, y,      // 每一层仍然只是 Ring
			offset, safe_petals, layer_speed);          // 组合
	}
}

void Pattern::CurtainWithGap(float y, float gap_x,
	float gap_width, float spacing, float speed, const XMFLOAT4& color)
{
	const float safe_spacing = std::max(spacing, 24.0f); // 防止弹距小到不可读
	for (float x = PLAYFIELD_LEFT; x <= PLAYFIELD_RIGHT; x += safe_spacing) {
		if (std::fabs(x - gap_x) < gap_width * 0.5f) continue; // 缺口内不发弹
		Danmaku_Fire(KBulletSmall, color, x, y,       // 每个发射点打一发
			kPi * 0.5f, speed);                        // π/2 在本项目坐标系里朝下
	}
}

void Pattern::SpeedRing(float x, float y, int count,
	float angle, float slow, float fast, const XMFLOAT4& color)
{
	for (int i = 0; i < count; ++i) {                // 同一方向叠多档速度
		const float t = (count == 1) ? 0.0f            // 只有一发时避免除以 0
			: static_cast<float>(i) / (count - 1);      // 0~1 的进度
		const float speed = slow + (fast - slow) * t;  // 慢速线性插值到快速
		Danmaku_Fire(KBulletSmall, color, x, y, angle, speed); // 发出这一档
	}
}

void Pattern::TurnRing(float x, float y, int count,
	float offset_rad, float speed,
	float trigger_age, float turn_deg,
	const XMFLOAT4& color)
{
	const int safe_count = std::max(count, 1);
	const float step = 2.0f * kPi / safe_count;

	for (int i = 0; i < safe_count; ++i) {
		Danmaku_FireTurnOnce(
			KBulletSmall, color,x, y,
			offset_rad + step * i,speed,
			trigger_age,
			turn_deg * kDeg2Rad,
			0.45f);
	}
}

void Pattern::StopGoRing(float x, float y, int count,
	float offset_rad, float start_speed,
	float deceleration, float restart_age,
	float restart_speed,
	const XMFLOAT4& color)
{
	const int safe_count = std::max(count, 1);
	const float step = 2.0f * kPi / safe_count;

	for (int i = 0; i < safe_count; ++i) {
		Danmaku_FireStopGo(
			KBulletMid, color, x, y, offset_rad + step * i,
			start_speed, deceleration,
			restart_age,
			restart_speed,
			0.50f); 
	}
}