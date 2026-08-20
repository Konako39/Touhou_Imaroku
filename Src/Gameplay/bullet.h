#pragma once
#include "collision.h"

//=============================================================================
// 玩家子弹池：任意角度发射（散射/集）
// 谁调用：
//   player.cpp 开火 → GamePlayerBullet_Create
//   game.cpp   → Update / Draw / 碰撞查询
//=============================================================================

void GamePlayerBullet_Initialize();
void GamePlayerBullet_Finalize();

// 从 (x,y)（子弹【中心】）向 angle（弧度，-π/2 = 正上）方向
// 以 speed（像素/秒）发射，damage = 命中一次扣多少血
void GamePlayerBullet_Create(float x, float y, float angle, float speed, int damage);
void GamePlayerBullet_CreateHoming(float x, float y, float angle, float speed, int damage, float turn_rate);

void GamePlayerBullet_Update(float delta_time);
void GamePlayerBullet_Draw();

int  GamePlayerBullet_ActiveCount();               // 现在有几发（碰撞循环要用）
CollisionCircle GamePlayerBullet_GetCollision(int index);  // 第 index 发的碰撞圆
int  GamePlayerBullet_GetDamage(int index);        // 第 index 发的伤害
void GamePlayerBullet_Overlap(int index);          // 命中后调用（内部销毁）
void GamePlayerBullet_Destroy(int index);          // 直接销毁

