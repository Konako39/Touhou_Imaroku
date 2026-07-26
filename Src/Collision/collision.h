#pragma once

//=============================================================================
// 圆形碰撞：判断两个圆是否重叠
// 谁用：game.cpp 里子弹 vs 敌人
//=============================================================================

struct CollisionCircle
{
	float x{};      // 圆心 X（屏幕坐标）
	float y{};      // 圆心 Y
	float radius{}; // 半径
};

// true = 两个圆重叠（发生碰撞）
bool Collision_isOverlap(const CollisionCircle& a, const CollisionCircle& b);
