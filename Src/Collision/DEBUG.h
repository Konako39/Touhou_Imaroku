#pragma once
#ifndef COLLISION_DEBUG_H
#define COLLISION_DEBUG_H

#include "collision.h"

//=============================================================================
// 碰撞圆可视化（仅 _DEBUG 编译用）
// Game_Initialize 会初始化；要在 Game_Draw 里手动 CollisionDebug_Draw 才看得见
//=============================================================================

bool CollisionDebug_Initialize();
void CollisionDebug_Finalize();

void CollisionDebug_Draw(const CollisionCircle& circle);

#endif // !COLLISION_DEBUG_H
