#pragma once
#include "collision.h"
#include "item.h"
#include <algorithm> 
#include <DirectXMath.h>

//=============================================================================
// enemy 敌人池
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
	kMoveFromLeft,       // 从弹幕区左边进入，横穿到右边；x_ratio 在这里表示高度比例
	kMoveFromRight,      // 从弹幕区右边进入，横穿到左边；x_ratio 在这里表示高度比例
	kMoveFastDown,       // 快速直落
	kMoveStage4HookLeft,     // 第四面：从上方俯冲后向左勾出
	kMoveStage4HookRight,    // 第四面：从上方俯冲后向右勾出
	kMoveStage4WaveFromLeft, // 第四面：从左侧沿熔流般的波形横穿
	kMoveStage4WaveFromRight,// 第四面：从右侧沿熔流般的波形横穿
	kMoveStage4Anchor,       // 第四面：快速落位、悬停摆动、随后撤离
};

// 射击模式库
enum EnemyShot
{
	kShotNone,       // 和平主义（纯撞人的干扰型杂鱼）
	kShotAimed,      // 单发自机狙
	kShotAimed3Way,  // 3-way 自机狙
	kShotRing,       // 全方位弹环
	kShotSpiral,     // 高速旋转螺旋（中型怪专属压制火力）
	kShotPatternAimedFan,     // Pattern：扇形
	kShotPatternFlower,       // Pattern：花形
	kShotPatternGapCurtain,   // Pattern：缺口弹墙
	kShotPatternSpeedColumn,  // Pattern：速度列
	kShotStage2OpeningTriple, // 第二面开场大怪：转向环、停走环、自机扇三段循环
	kShotStage2TurnFlower,    // 第二面中怪：转向环 + 花形
	kShotStage2StopFan,       // 第二面中怪：停走环 + 自机扇
	kShotStage2CurtainFan,    // 第二面中怪：缺口弹墙 + 自机扇
	kShotStage2SpeedFlower,   // 第二面中怪：速度列 + 花形
	kShotStage3LightRing,     // 第三面杂鱼：较疏的旋转圆环
	kShotStage3Petal,         // 第三面杂鱼：较疏的双色花形
	kShotStage3Prism,         // 第三面杂鱼：规律摆动的双色弹带
	kShotStage3AimedFan,      // 第三面杂鱼：低频三向自机狙
	kShotStage3SpeedColumn,   // 第三面杂鱼：三档速度列
	kShotStage3TurnFan,       // 第三面大怪：转向环叠加高速自机扇
	kShotStage3StopBloom,     // 第三面大怪：停走环与花形交替
	kShotStage3CurtainCross,  // 第三面大怪：缺口弹墙叠加切线扇
	kShotStage3Final,         // 第三面关底大怪：三种组成高速轮换
	kShotStage4FormationFan, // 第四面：按飞行队形变化的一次性齐射
	kShotStage4RainGate,      // 第四面：顶部双速雨帘，缺口按小节移动
	kShotStage4MirrorWall,    // 第四面：左右领队互为镜像的斜墙
	kShotStage4StemSweep,     // 第四面：多枚正弦弹组成两束花茎
	kShotStage4DropHold,      // 第四面：悬滴预告后在强拍整齐下落
	kShotStage4Counterflow,   // 第四面：从左右边界交叉的对流弹列
	kShotStage4River,         // 第四面终段：V/倒V双速花河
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
	int pattern_variant{}; // 第四面领队的乐句变体；旧关卡省略时保持0
};

void GameEnemy_Initialize();
void GameEnemy_Finalize();
void GameEnemy_Create(const EnemySpawnDesc& desc);   // 一个参数：整张出生单
void GameEnemy_ClearAll();                            // 道中定时结束时直接清空，不结算掉落
void GameEnemy_Update(float delta_time);
void GameEnemy_Draw();

int  GameEnemy_ActiveCount();
CollisionCircle GameEnemy_GetCollision(int index);

// 扣血；HP 归零自动走击破流程（爆炸/掉落/加分）
void GameEnemy_ApplyDamage(int index, int damage);

// Bomb 等强制全灭时用（带爆炸与掉落）
void GameEnemy_CollideOverlap(int index);

// 找离 (x,y) 最近的活敌人；找到就写入 out_center 并返回 true
bool GameEnemy_FindNearest(float x, float y, DirectX::XMFLOAT2& out_center);
