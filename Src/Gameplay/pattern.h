#pragma once
#include <DirectXMath.h>

using namespace DirectX;

namespace Pattern
{
	void AimedFan(float x, float y, int ways,       // 朝玩家张开的扇形
		float step_deg, float speed,
		const DirectX::XMFLOAT4& color);

	void Flower(float x, float y, int petals,       // 多层错位圆环组成花瓣
		int layers, float base_angle,
		float speed, const DirectX::XMFLOAT4& color);

	void CurtainWithGap(float y, float gap_x,       // 横向弹墙，中间留安全缺口
		float gap_width, float spacing,
		float speed, const DirectX::XMFLOAT4& color);

	void SpeedRing(float x, float y, int count,      // 同方向、不同速度的分层圆环
		float angle, float slow, float fast,
		const DirectX::XMFLOAT4& color);

	void TurnRing(float x, float y, int count,
		float offset_rad, float speed,
		float trigger_age, float turn_deg,
		const DirectX::XMFLOAT4& color);			//转圈环

	void StopGoRing(float x, float y, int count,
		float offset_rad, float start_speed,
		float deceleration, float restart_age,
		float restart_speed,
		const DirectX::XMFLOAT4& color);			//停走环
}