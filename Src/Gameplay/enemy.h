#pragma once
#include "collision.h"
#include "item.h"

//=============================================================================
// enemy —— 敌人池：脚本给出生单，这里负责演
//=============================================================================

// 敌人体型 决定贴图/大小/碰撞
enum EnemyKind
{
	kEnemyZako,     // 杂鱼妖精 72px
	kEnemyMid,      // 中型怪 96px

	kEnemyKindMax
};

// 移动模式库
enum EnemyMove
{
	kMoveDown,           // 匀速直落
	kMoveDownStopLeave,  // 落下 → 悬停数秒 → 向上撤离（中型怪定番）
	kMoveSineDown,       // 边落边左右蛇行
	kMoveCurveLeft,      // 下落中越来越向左，弧线飘走
	kMoveCurveRight,     // 同上向右
};

// 射击模式库
enum EnemyShot
{
	kShotNone,       // 和平主义（纯撞人的干扰型杂鱼）
	kShotAimed,      // 单发自机狙
	kShotAimed3Way,  // 3-way 自机狙
	kShotRing,       // 全方位弹环
	kShotSpiral,     // 高速旋转螺旋（中型怪专属压制火力）
};

// 一份"出生单"：脚本表的一行就是它
struct EnemySpawnDesc
{
	EnemyKind kind;
	float x_ratio;       // 出生X = PLAYFIELD_LEFT + 比例 × 宽（0~1）
	EnemyMove move;
	EnemyShot shot;
	int hp;
	ItemType drop;       // 击破掉什么
	int drop_count;      // 掉几个（0 = 不掉）
};

void GameEnemy_Initialize();
void GameEnemy_Finalize();
void GameEnemy_Create(const EnemySpawnDesc& desc);   // 一个参数：整张出生单
void GameEnemy_Update(float delta_time);
void GameEnemy_Draw();

int  GameEnemy_ActiveCount();
CollisionCircle GameEnemy_GetCollision(int index);

// 扣血；HP 归零自动走击破流程（爆炸/掉落/加分）
void GameEnemy_ApplyDamage(int index, int damage);

// Bomb 等强制全灭时用（带爆炸与掉落）
void GameEnemy_CollideOverlap(int index);