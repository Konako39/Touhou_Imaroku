#pragma once
#include "collision.h"

// 敌机种类
enum EnemyType
{
	EnemyType_NormalMonster = 0, // 直线向左飞
	EnemyType_ZigzagMonster = 1, // 波形移动 + 状态机
};

void GameEnemy_Initialize();
void GameEnemy_Finalize();
void GameEnemy_Create(EnemyType type, float x, float y);
void GameEnemy_Update(float delta_time);
void GameEnemy_Draw();

int GameEnemy_ActiveCount();
CollisionCircle GameEnemy_GetCollision(int index);

// 被子弹打中：生成爆炸并删除这只敌人
void GameEnemy_CollideOverlap(int index);
