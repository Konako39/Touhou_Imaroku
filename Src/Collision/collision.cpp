//=============================================================================
// collision.cpp —— 圆与圆碰撞检测（不画开方，比较半径平方更快）
//=============================================================================
#include "collision.h"

bool Collision_isOverlap(const CollisionCircle& a, const CollisionCircle& b)
{
	const float dx = a.x - b.x;
	const float dy = a.y - b.y;
	const float r = a.radius + b.radius;
	// 距离平方 < (半径和)平方 → 重叠
	return (dx * dx + dy * dy) < (r * r);
}
