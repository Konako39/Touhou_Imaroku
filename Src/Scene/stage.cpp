//----------------------
//关卡时刻表
//----------------------

#include "stage.h"
#include "enemy.h"


struct StageEvent
{
	float time;
	EnemySpawnDesc desc;
};

//=========================关卡脚本=========================

// 第一关
static constexpr int kStage1ZakoHp{ 20 };
static constexpr int kStage1ArmedZakoHp{ 30 };
static constexpr int kStage1LateZakoHp{ 60 };       // 第三段以后，确保进场后再被击破
static constexpr int kStage1LateArmedZakoHp{ 80 };  // 第三段以后的主射手
static constexpr int kStage1MidHp{ 420 };
static constexpr int kStage1HardMidHp{ 580 };

static const StageEvent kStage1[]{
	// 光剣とアリス：约 161.5 BPM。按乐句安排主题，不按每一拍更换花样。
	// 0.00~7.18 秒只播放前奏与关卡标题；同一主题重复、镜像后再进入下一段。

	// 第一段：两队紧凑横穿。只掉 P，先让玩家进入射击节奏。
	{  7.18f, { kEnemyZako, 0.350f, kMoveFromLeft, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{  7.30f, { kEnemyZako, 0.390f, kMoveFromLeft, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{  7.42f, { kEnemyZako, 0.430f, kMoveFromLeft, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{  7.54f, { kEnemyZako, 0.470f, kMoveFromLeft, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{  7.66f, { kEnemyZako, 0.510f, kMoveFromLeft, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{  7.78f, { kEnemyZako, 0.550f, kMoveFromLeft, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{  7.90f, { kEnemyZako, 0.590f, kMoveFromLeft, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 10.15f, { kEnemyZako, 0.410f, kMoveFromLeft, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 10.27f, { kEnemyZako, 0.450f, kMoveFromLeft, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 10.39f, { kEnemyZako, 0.490f, kMoveFromLeft, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 10.51f, { kEnemyZako, 0.530f, kMoveFromLeft, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 10.63f, { kEnemyZako, 0.570f, kMoveFromLeft, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 10.75f, { kEnemyZako, 0.610f, kMoveFromLeft, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 10.87f, { kEnemyZako, 0.650f, kMoveFromLeft, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 12.01f, { kEnemyZako, 0.320f, kMoveCurveRight, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 12.01f, { kEnemyZako, 0.680f, kMoveCurveLeft,  kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 12.19f, { kEnemyZako, 0.400f, kMoveCurveRight, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 12.19f, { kEnemyZako, 0.600f, kMoveCurveLeft,  kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },

	// 第二段：同一组交叉弧线重复三次；只调整开火位置，队形不乱换。
	{ 13.87f, { kEnemyZako, 0.260f, kMoveCurveRight, kShotAimed, kStage1ArmedZakoHp, kItemPoint, 1 } },
	{ 13.87f, { kEnemyZako, 0.740f, kMoveCurveLeft,  kShotAimed, kStage1ArmedZakoHp, kItemPoint, 1 } },
	{ 14.05f, { kEnemyZako, 0.310f, kMoveCurveRight, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 14.05f, { kEnemyZako, 0.690f, kMoveCurveLeft,  kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 14.23f, { kEnemyZako, 0.360f, kMoveCurveRight, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 14.23f, { kEnemyZako, 0.640f, kMoveCurveLeft,  kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 14.41f, { kEnemyZako, 0.410f, kMoveCurveRight, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 14.41f, { kEnemyZako, 0.590f, kMoveCurveLeft,  kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 15.73f, { kEnemyZako, 0.280f, kMoveCurveRight, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 15.73f, { kEnemyZako, 0.720f, kMoveCurveLeft,  kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 15.91f, { kEnemyZako, 0.340f, kMoveCurveRight, kShotAimed, kStage1ArmedZakoHp, kItemPoint, 1 } },
	{ 15.91f, { kEnemyZako, 0.660f, kMoveCurveLeft,  kShotAimed, kStage1ArmedZakoHp, kItemPoint, 1 } },
	{ 16.09f, { kEnemyZako, 0.400f, kMoveCurveRight, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 16.09f, { kEnemyZako, 0.600f, kMoveCurveLeft,  kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 17.58f, { kEnemyZako, 0.240f, kMoveCurveRight, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 17.58f, { kEnemyZako, 0.760f, kMoveCurveLeft,  kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 17.76f, { kEnemyZako, 0.300f, kMoveCurveRight, kShotAimed, kStage1ArmedZakoHp, kItemPoint, 1 } },
	{ 17.76f, { kEnemyZako, 0.700f, kMoveCurveLeft,  kShotAimed, kStage1ArmedZakoHp, kItemPoint, 1 } },
	{ 17.94f, { kEnemyZako, 0.360f, kMoveCurveRight, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 17.94f, { kEnemyZako, 0.640f, kMoveCurveLeft,  kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 18.12f, { kEnemyZako, 0.420f, kMoveCurveRight, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 18.12f, { kEnemyZako, 0.580f, kMoveCurveLeft,  kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 19.44f, { kEnemyZako, 0.280f, kMoveCurveRight, kShotAimed, kStage1ArmedZakoHp, kItemPoint, 1 } },
	{ 19.44f, { kEnemyZako, 0.720f, kMoveCurveLeft,  kShotAimed, kStage1ArmedZakoHp, kItemPoint, 1 } },
	{ 19.62f, { kEnemyZako, 0.340f, kMoveCurveRight, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 19.62f, { kEnemyZako, 0.660f, kMoveCurveLeft,  kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 19.80f, { kEnemyZako, 0.400f, kMoveCurveRight, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 19.80f, { kEnemyZako, 0.600f, kMoveCurveLeft,  kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 21.29f, { kEnemyZako, 0.260f, kMoveCurveRight, kShotAimed, kStage1ArmedZakoHp, kItemPoint, 1 } },
	{ 21.29f, { kEnemyZako, 0.740f, kMoveCurveLeft,  kShotAimed, kStage1ArmedZakoHp, kItemPoint, 1 } },
	{ 21.47f, { kEnemyZako, 0.310f, kMoveCurveRight, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 21.47f, { kEnemyZako, 0.690f, kMoveCurveLeft,  kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 21.65f, { kEnemyZako, 0.360f, kMoveCurveRight, kShotAimed3Way, kStage1ArmedZakoHp, kItemPoint, 1 } },
	{ 21.65f, { kEnemyZako, 0.640f, kMoveCurveLeft,  kShotAimed3Way, kStage1ArmedZakoHp, kItemPoint, 1 } },
	{ 21.83f, { kEnemyZako, 0.410f, kMoveCurveRight, kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 21.83f, { kEnemyZako, 0.590f, kMoveCurveLeft,  kShotNone, kStage1ZakoHp, kItemPowerSmall, 1 } },
	{ 23.15f, { kEnemyZako, 0.280f, kMoveCurveRight, kShotNone, kStage1ZakoHp, kItemPoint, 1 } },
	{ 23.15f, { kEnemyZako, 0.720f, kMoveCurveLeft,  kShotNone, kStage1ZakoHp, kItemPoint, 1 } },
	{ 23.33f, { kEnemyZako, 0.340f, kMoveCurveRight, kShotAimed3Way, kStage1ArmedZakoHp, kItemPoint, 1 } },
	{ 23.33f, { kEnemyZako, 0.660f, kMoveCurveLeft,  kShotAimed3Way, kStage1ArmedZakoHp, kItemPoint, 1 } },
	{ 23.51f, { kEnemyZako, 0.400f, kMoveCurveRight, kShotNone, kStage1ZakoHp, kItemPoint, 1 } },
	{ 23.51f, { kEnemyZako, 0.600f, kMoveCurveLeft,  kShotNone, kStage1ZakoHp, kItemPoint, 1 } },

	// 段落句号：大怪独占画面约 5.5 秒，让玩家确实有时间击杀。
	{ 25.76f, { kEnemyMid, 0.72f, kMoveDownStopLeave, kShotPatternAimedFan, kStage1MidHp, kItemPowerBig, 1 } },
	{ 29.72f, { kEnemyZako, 0.340f, kMoveDown, kShotNone, kStage1ZakoHp, kItemPoint, 1 } },
	{ 29.72f, { kEnemyZako, 0.420f, kMoveDown, kShotNone, kStage1ZakoHp, kItemPoint, 1 } },
	{ 29.72f, { kEnemyZako, 0.500f, kMoveDown, kShotAimed, kStage1ArmedZakoHp, kItemPoint, 1 } },
	{ 29.72f, { kEnemyZako, 0.580f, kMoveDown, kShotNone, kStage1ZakoHp, kItemPoint, 1 } },
	{ 29.72f, { kEnemyZako, 0.660f, kMoveDown, kShotNone, kStage1ZakoHp, kItemPoint, 1 } },

	// 第三段：连续六排直落。排内靠近，每只都会发射弹幕。
	{ 31.34f, { kEnemyZako, 0.260f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 31.34f, { kEnemyZako, 0.340f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 31.34f, { kEnemyZako, 0.420f, kMoveDown, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 31.34f, { kEnemyZako, 0.500f, kMoveDown, kShotRing, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 31.34f, { kEnemyZako, 0.580f, kMoveDown, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 31.34f, { kEnemyZako, 0.660f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 31.34f, { kEnemyZako, 0.740f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 32.83f, { kEnemyZako, 0.300f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 32.83f, { kEnemyZako, 0.400f, kMoveDown, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 32.83f, { kEnemyZako, 0.500f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 32.83f, { kEnemyZako, 0.600f, kMoveDown, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 32.83f, { kEnemyZako, 0.700f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 34.31f, { kEnemyZako, 0.300f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 34.31f, { kEnemyZako, 0.380f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 34.31f, { kEnemyZako, 0.460f, kMoveDown, kShotAimed3Way, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 34.31f, { kEnemyZako, 0.540f, kMoveDown, kShotAimed3Way, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 34.31f, { kEnemyZako, 0.620f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 34.31f, { kEnemyZako, 0.700f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 35.80f, { kEnemyZako, 0.300f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 35.80f, { kEnemyZako, 0.400f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 35.80f, { kEnemyZako, 0.500f, kMoveDown, kShotRing, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 35.80f, { kEnemyZako, 0.600f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 35.80f, { kEnemyZako, 0.700f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 37.29f, { kEnemyZako, 0.260f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 37.29f, { kEnemyZako, 0.340f, kMoveDown, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 37.29f, { kEnemyZako, 0.420f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 37.29f, { kEnemyZako, 0.500f, kMoveDown, kShotAimed3Way, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 37.29f, { kEnemyZako, 0.580f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 37.29f, { kEnemyZako, 0.660f, kMoveDown, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 37.29f, { kEnemyZako, 0.740f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 38.78f, { kEnemyZako, 0.300f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 38.78f, { kEnemyZako, 0.400f, kMoveDown, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 38.78f, { kEnemyZako, 0.500f, kMoveDown, kShotAimed3Way, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 38.78f, { kEnemyZako, 0.600f, kMoveDown, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 38.78f, { kEnemyZako, 0.700f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 41.00f, { kEnemyMid, 0.50f, kMoveDownStopLeave, kShotPatternFlower, kStage1HardMidHp, kItemPoint, 3 } },
	{ 45.10f, { kEnemyZako, 0.300f, kMoveSineDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 45.10f, { kEnemyZako, 0.400f, kMoveSineDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 45.10f, { kEnemyZako, 0.500f, kMoveSineDown, kShotRing, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 45.10f, { kEnemyZako, 0.600f, kMoveSineDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 45.10f, { kEnemyZako, 0.700f, kMoveSineDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },

	// 第四段：蛇行小队连续推进；队形一致，只逐组提高火力。
	{ 47.69f, { kEnemyZako, 0.300f, kMoveSineDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 47.69f, { kEnemyZako, 0.400f, kMoveSineDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 47.69f, { kEnemyZako, 0.500f, kMoveSineDown, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 47.69f, { kEnemyZako, 0.600f, kMoveSineDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 47.69f, { kEnemyZako, 0.700f, kMoveSineDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 49.55f, { kEnemyZako, 0.300f, kMoveSineDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 49.55f, { kEnemyZako, 0.400f, kMoveSineDown, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 49.55f, { kEnemyZako, 0.500f, kMoveSineDown, kShotRing, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 49.55f, { kEnemyZako, 0.600f, kMoveSineDown, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 49.55f, { kEnemyZako, 0.700f, kMoveSineDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 51.40f, { kEnemyZako, 0.280f, kMoveSineDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 51.40f, { kEnemyZako, 0.390f, kMoveSineDown, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 51.40f, { kEnemyZako, 0.500f, kMoveSineDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 51.40f, { kEnemyZako, 0.610f, kMoveSineDown, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 51.40f, { kEnemyZako, 0.720f, kMoveSineDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 53.26f, { kEnemyZako, 0.300f, kMoveSineDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 53.26f, { kEnemyZako, 0.400f, kMoveSineDown, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 53.26f, { kEnemyZako, 0.500f, kMoveSineDown, kShotRing, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 53.26f, { kEnemyZako, 0.600f, kMoveSineDown, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 53.26f, { kEnemyZako, 0.700f, kMoveSineDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 55.12f, { kEnemyZako, 0.280f, kMoveSineDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 55.12f, { kEnemyZako, 0.390f, kMoveSineDown, kShotAimed3Way, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 55.12f, { kEnemyZako, 0.500f, kMoveSineDown, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 55.12f, { kEnemyZako, 0.610f, kMoveSineDown, kShotAimed3Way, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 55.12f, { kEnemyZako, 0.720f, kMoveSineDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 56.98f, { kEnemyZako, 0.300f, kMoveSineDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 56.98f, { kEnemyZako, 0.400f, kMoveSineDown, kShotAimed3Way, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 56.98f, { kEnemyZako, 0.500f, kMoveSineDown, kShotRing, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 56.98f, { kEnemyZako, 0.600f, kMoveSineDown, kShotAimed3Way, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 56.98f, { kEnemyZako, 0.700f, kMoveSineDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 59.58f, { kEnemyMid, 0.38f, kMoveDownStopLeave, kShotRing, kStage1HardMidHp, kItemPowerBig, 1 } },
	{ 63.70f, { kEnemyZako, 0.320f, kMoveCurveRight, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 63.70f, { kEnemyZako, 0.680f, kMoveCurveLeft,  kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 63.88f, { kEnemyZako, 0.400f, kMoveCurveRight, kShotRing, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 63.88f, { kEnemyZako, 0.600f, kMoveCurveLeft,  kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },

	// 第五段：回到交叉弧线作再现与高潮。最后 3 秒只清场、吸道具、准备 BOSS。
	{ 65.93f, { kEnemyZako, 0.260f, kMoveCurveRight, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 65.93f, { kEnemyZako, 0.740f, kMoveCurveLeft,  kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 66.11f, { kEnemyZako, 0.330f, kMoveCurveRight, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 66.11f, { kEnemyZako, 0.670f, kMoveCurveLeft,  kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 66.29f, { kEnemyZako, 0.400f, kMoveCurveRight, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 66.29f, { kEnemyZako, 0.600f, kMoveCurveLeft,  kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 67.79f, { kEnemyZako, 0.280f, kMoveCurveRight, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 67.79f, { kEnemyZako, 0.720f, kMoveCurveLeft,  kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 67.97f, { kEnemyZako, 0.360f, kMoveCurveRight, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 67.97f, { kEnemyZako, 0.640f, kMoveCurveLeft,  kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 69.65f, { kEnemyZako, 0.240f, kMoveCurveRight, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 69.65f, { kEnemyZako, 0.760f, kMoveCurveLeft,  kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 69.83f, { kEnemyZako, 0.320f, kMoveCurveRight, kShotAimed3Way, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 69.83f, { kEnemyZako, 0.680f, kMoveCurveLeft,  kShotAimed3Way, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 70.01f, { kEnemyZako, 0.400f, kMoveCurveRight, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 70.01f, { kEnemyZako, 0.600f, kMoveCurveLeft,  kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 71.50f, { kEnemyZako, 0.280f, kMoveCurveRight, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 71.50f, { kEnemyZako, 0.720f, kMoveCurveLeft,  kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 71.68f, { kEnemyZako, 0.360f, kMoveCurveRight, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 71.68f, { kEnemyZako, 0.640f, kMoveCurveLeft,  kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 73.35f, { kEnemyZako, 0.260f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 73.35f, { kEnemyZako, 0.340f, kMoveDown, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 73.35f, { kEnemyZako, 0.420f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 73.35f, { kEnemyZako, 0.500f, kMoveDown, kShotRing, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 73.35f, { kEnemyZako, 0.580f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 73.35f, { kEnemyZako, 0.660f, kMoveDown, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 73.35f, { kEnemyZako, 0.740f, kMoveDown, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 74.84f, { kEnemyZako, 0.300f, kMoveCurveRight, kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 74.84f, { kEnemyZako, 0.700f, kMoveCurveLeft,  kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
	{ 75.02f, { kEnemyZako, 0.380f, kMoveCurveRight, kShotAimed3Way, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 75.02f, { kEnemyZako, 0.620f, kMoveCurveLeft,  kShotAimed3Way, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 76.32f, { kEnemyZako, 0.300f, kMoveCurveRight, kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 76.32f, { kEnemyZako, 0.700f, kMoveCurveLeft,  kShotAimed, kStage1LateArmedZakoHp, kItemPoint, 1 } },
	{ 76.50f, { kEnemyZako, 0.380f, kMoveCurveRight, kShotAimed, kStage1LateZakoHp, kItemBomb, 1 } },
	{ 76.50f, { kEnemyZako, 0.620f, kMoveCurveLeft,  kShotAimed, kStage1LateZakoHp, kItemPoint, 1 } },
};

// 第二关
static constexpr int kStage2ZakoHp{ 24 };
static constexpr int kStage2ArmedZakoHp{ 38 };
static constexpr int kStage2MidHp{ 820 };
static constexpr int kStage2HardMidHp{ 1080 };
static constexpr int kStage2OpeningHp{ 1400 };
static constexpr int kStage2PowerBundle{ 5 }; // 5 个小 P = 25 Power

static const StageEvent kStage2[]{
	// 0.00～4.00 秒只显示标题。开场中怪单独表演三种组合弹幕，撤离后才接杂鱼。
	{  4.40f, { kEnemyMid, 0.50f, kMoveDownStopLeave, kShotStage2OpeningTriple, kStage2OpeningHp, kItemLife, 1 } },

	// 第一波 12～19 秒：快速纵队 → 交叉弧线 → 横穿收尾。
	// 三个带 P 的领队，共 75 Power。
	{ 12.10f, { kEnemyZako, 0.30f, kMoveFastDown, kShotAimed,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 12.10f, { kEnemyZako, 0.40f, kMoveFastDown, kShotAimed,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 12.10f, { kEnemyZako, 0.45f, kMoveFastDown, kShotAimed, kStage2ZakoHp, kItemPoint, 1 } },
	{ 12.10f, { kEnemyZako, 0.50f, kMoveFastDown, kShotAimed, kStage2ArmedZakoHp, kItemPowerSmall, kStage2PowerBundle } },
	{ 12.10f, { kEnemyZako, 0.60f, kMoveFastDown, kShotAimed,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 12.10f, { kEnemyZako, 0.55f, kMoveFastDown, kShotAimed, kStage2ZakoHp, kItemPoint, 1 } },
	{ 12.10f, { kEnemyZako, 0.70f, kMoveFastDown, kShotAimed,     kStage2ZakoHp,      kItemPoint, 1 } },

	{ 14.05f, { kEnemyZako, 0.24f, kMoveCurveRight, kShotAimed3Way,     kStage2ZakoHp,      kItemPowerSmall, kStage2PowerBundle } },
	{ 14.05f, { kEnemyZako, 0.76f, kMoveCurveLeft,  kShotAimed3Way,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 14.17f, { kEnemyZako, 0.34f, kMoveCurveRight, kShotAimed3Way, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 14.17f, { kEnemyZako, 0.66f, kMoveCurveLeft,  kShotAimed3Way, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 14.29f, { kEnemyZako, 0.44f, kMoveCurveRight, kShotAimed3Way,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 14.29f, { kEnemyZako, 0.56f, kMoveCurveLeft,  kShotAimed3Way,     kStage2ZakoHp,      kItemPoint, 1 } },

	{ 16.55f, { kEnemyZako, 0.27f, kMoveFromLeft,  kShotAimed,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 16.75f, { kEnemyZako, 0.37f, kMoveFromLeft,  kShotAimed, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 16.87f, { kEnemyZako, 0.42f, kMoveFromLeft, kShotAimed, kStage2ZakoHp, kItemPoint, 1 } },
	{ 16.95f, { kEnemyZako, 0.47f, kMoveFromLeft,  kShotAimed,      kStage2ArmedZakoHp, kItemPowerSmall, kStage2PowerBundle } },
	{ 17.15f, { kEnemyZako, 0.57f, kMoveFromLeft,  kShotAimed, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 17.27f, { kEnemyZako, 0.62f, kMoveFromLeft, kShotAimed, kStage2ZakoHp, kItemPoint, 1 } },
	{ 17.35f, { kEnemyZako, 0.67f, kMoveFromLeft,  kShotAimed,     kStage2ZakoHp,      kItemPoint, 1 } },

	// 第一只正式中怪：单独占场。20 发转向环与双层花形交替。
	{ 23.00f, { kEnemyMid, 0.36f, kMoveDownStopLeave, kShotStage2TurnFlower, kStage2MidHp, kItemPoint, 3 } },

	// 第二波 30～39 秒：左右横穿夹击，中间穿插快速落下的锚点。
	// 中怪开始撤离后才生成；三个带 P 的领队，共 75 Power。
	{ 30.80f, { kEnemyZako, 0.24f, kMoveFromLeft,  kShotAimed,     kStage2ZakoHp,      kItemPowerSmall, kStage2PowerBundle } },
	{ 31.05f, { kEnemyZako, 0.36f, kMoveFromRight, kShotAimed, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 31.17f, { kEnemyZako, 0.42f, kMoveFromLeft, kShotAimed, kStage2ZakoHp, kItemPoint, 1 } },
	{ 31.30f, { kEnemyZako, 0.48f, kMoveFromLeft,  kShotAimed,      kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 31.55f, { kEnemyZako, 0.60f, kMoveFromRight, kShotAimed, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 31.67f, { kEnemyZako, 0.66f, kMoveFromRight, kShotAimed, kStage2ZakoHp, kItemPoint, 1 } },
	{ 31.80f, { kEnemyZako, 0.72f, kMoveFromLeft,  kShotAimed,     kStage2ZakoHp,      kItemPoint, 1 } },

	{ 33.25f, { kEnemyZako, 0.28f, kMoveFastDown, kShotRing, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 33.25f, { kEnemyZako, 0.50f, kMoveFastDown, kShotRing,      kStage2ArmedZakoHp, kItemPowerSmall, kStage2PowerBundle } },
	{ 33.25f, { kEnemyZako, 0.72f, kMoveFastDown, kShotRing, kStage2ArmedZakoHp, kItemPoint, 1 } },

	{ 35.55f, { kEnemyZako, 0.30f, kMoveCurveRight, kShotAimed3Way,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 35.55f, { kEnemyZako, 0.70f, kMoveCurveLeft,  kShotAimed3Way,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 35.67f, { kEnemyZako, 0.34f, kMoveCurveRight, kShotAimed3Way, kStage2ZakoHp, kItemPoint, 1 } },
	{ 35.75f, { kEnemyZako, 0.40f, kMoveCurveRight, kShotAimed3Way, kStage2ArmedZakoHp, kItemPowerSmall, kStage2PowerBundle } },
	{ 35.75f, { kEnemyZako, 0.60f, kMoveCurveLeft,  kShotAimed3Way, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 35.87f, { kEnemyZako, 0.66f, kMoveCurveLeft, kShotAimed3Way, kStage2ZakoHp, kItemPoint, 1 } },

	// 第二只中怪：停走环与高速自机扇同时发射，密度比普通模式更高。
	{ 42.00f, { kEnemyMid, 0.66f, kMoveDownStopLeave, kShotStage2StopFan, kStage2HardMidHp, kItemPoint, 3 } },

	// 第三波 49～58 秒：慢速蛇行铺开，再用快速纵队和横穿队切开弹路。
	// 三个带 P 的领队，共 75 Power。
	{ 49.80f, { kEnemyZako, 0.26f, kMoveSineDown, kShotAimed,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 49.80f, { kEnemyZako, 0.38f, kMoveSineDown, kShotAimed, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 49.80f, { kEnemyZako, 0.44f, kMoveSineDown, kShotAimed, kStage2ZakoHp, kItemPoint, 1 } },
	{ 49.80f, { kEnemyZako, 0.50f, kMoveSineDown, kShotAimed,      kStage2ArmedZakoHp, kItemPowerSmall, kStage2PowerBundle } },
	{ 49.80f, { kEnemyZako, 0.62f, kMoveSineDown, kShotAimed, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 49.80f, { kEnemyZako, 0.56f, kMoveSineDown, kShotAimed, kStage2ZakoHp, kItemPoint, 1 } },
	{ 49.80f, { kEnemyZako, 0.74f, kMoveSineDown, kShotAimed,     kStage2ZakoHp,      kItemPoint, 1 } },

	{ 52.15f, { kEnemyZako, 0.24f, kMoveFastDown, kShotAimed3Way, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 52.35f, { kEnemyZako, 0.36f, kMoveFastDown, kShotAimed3Way,     kStage2ZakoHp,      kItemPowerSmall, kStage2PowerBundle } },
	{ 52.45f, { kEnemyZako, 0.43f, kMoveFastDown, kShotAimed3Way, kStage2ZakoHp, kItemPoint, 1 } },
	{ 52.55f, { kEnemyZako, 0.50f, kMoveFastDown, kShotAimed3Way,      kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 52.75f, { kEnemyZako, 0.64f, kMoveFastDown, kShotAimed3Way,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 52.85f, { kEnemyZako, 0.69f, kMoveFastDown, kShotAimed3Way, kStage2ZakoHp, kItemPoint, 1 } },
	{ 52.95f, { kEnemyZako, 0.76f, kMoveFastDown, kShotAimed3Way, kStage2ArmedZakoHp, kItemPoint, 1 } },

	{ 55.20f, { kEnemyZako, 0.30f, kMoveFromRight, kShotRing,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 55.40f, { kEnemyZako, 0.42f, kMoveFromRight, kShotRing, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 55.60f, { kEnemyZako, 0.54f, kMoveFromRight, kShotRing,      kStage2ArmedZakoHp, kItemPowerSmall, kStage2PowerBundle } },
	{ 55.80f, { kEnemyZako, 0.66f, kMoveFromRight, kShotRing,     kStage2ZakoHp,      kItemPoint, 1 } },

	// 第三只中怪：移动缺口弹墙与七向自机扇叠加，要求持续换位。
	{ 61.00f, { kEnemyMid, 0.50f, kMoveDownStopLeave, kShotStage2CurtainFan, kStage2HardMidHp, kItemPoint, 3 } },

	// 第四波 68～77 秒：快速箭头、双侧交叉、上下错层横穿。
	// 三个带 P 的领队，共 75 Power。
	{ 68.80f, { kEnemyZako, 0.22f, kMoveFastDown, kShotAimed,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 68.95f, { kEnemyZako, 0.34f, kMoveFastDown, kShotAimed, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 69.03f, { kEnemyZako, 0.42f, kMoveFastDown, kShotAimed, kStage2ZakoHp, kItemPoint, 1 } },
	{ 69.10f, { kEnemyZako, 0.50f, kMoveFastDown, kShotAimed,      kStage2ArmedZakoHp, kItemPowerSmall, kStage2PowerBundle } },
	{ 69.25f, { kEnemyZako, 0.66f, kMoveFastDown, kShotAimed, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 69.33f, { kEnemyZako, 0.72f, kMoveFastDown, kShotAimed, kStage2ZakoHp, kItemPoint, 1 } },
	{ 69.40f, { kEnemyZako, 0.78f, kMoveFastDown, kShotAimed,     kStage2ZakoHp,      kItemPoint, 1 } },

	{ 71.30f, { kEnemyZako, 0.24f, kMoveCurveRight, kShotAimed3Way, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 71.30f, { kEnemyZako, 0.76f, kMoveCurveLeft,  kShotAimed3Way, kStage2ArmedZakoHp, kItemPowerSmall, kStage2PowerBundle } },
	{ 71.40f, { kEnemyZako, 0.32f, kMoveCurveRight, kShotAimed3Way, kStage2ZakoHp, kItemPoint, 1 } },
	{ 71.50f, { kEnemyZako, 0.36f, kMoveCurveRight, kShotAimed3Way,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 71.50f, { kEnemyZako, 0.64f, kMoveCurveLeft,  kShotAimed3Way,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 71.60f, { kEnemyZako, 0.68f, kMoveCurveLeft, kShotAimed3Way, kStage2ZakoHp, kItemPoint, 1 } },

	{ 74.20f, { kEnemyZako, 0.28f, kMoveFromLeft,  kShotRing,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 74.40f, { kEnemyZako, 0.40f, kMoveFromRight, kShotRing, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 74.60f, { kEnemyZako, 0.52f, kMoveFromLeft,  kShotRing,      kStage2ArmedZakoHp, kItemPowerSmall, kStage2PowerBundle } },
	{ 74.80f, { kEnemyZako, 0.64f, kMoveFromRight, kShotRing, kStage2ArmedZakoHp, kItemPoint, 1 } },

	// 第四只中怪：三层花形铺场，五档速度列从缝隙追击。
	{ 80.00f, { kEnemyMid, 0.42f, kMoveDownStopLeave, kShotStage2SpeedFlower, kStage2HardMidHp, kItemPoint, 3 } },

	// 最终杂鱼波 87～98 秒：把前面的移动主题重新组合，但不复制整队。
	// 四个带 P 的领队，共 100 Power。全程累计正好 400 Power。
	{ 87.80f, { kEnemyZako, 0.25f, kMoveSineDown, kShotAimed,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 87.80f, { kEnemyZako, 0.37f, kMoveSineDown, kShotAimed, kStage2ArmedZakoHp, kItemPowerSmall, kStage2PowerBundle } },
	{ 87.80f, { kEnemyZako, 0.43f, kMoveSineDown, kShotAimed, kStage2ZakoHp, kItemPoint, 1 } },
	{ 87.80f, { kEnemyZako, 0.50f, kMoveSineDown, kShotAimed,      kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 87.80f, { kEnemyZako, 0.63f, kMoveSineDown, kShotAimed, kStage2ArmedZakoHp, kItemPowerSmall, kStage2PowerBundle } },
	{ 87.80f, { kEnemyZako, 0.57f, kMoveSineDown, kShotAimed, kStage2ZakoHp, kItemPoint, 1 } },
	{ 87.80f, { kEnemyZako, 0.75f, kMoveSineDown, kShotAimed,     kStage2ZakoHp,      kItemPoint, 1 } },

	{ 90.60f, { kEnemyZako, 0.26f, kMoveFastDown, kShotAimed3Way, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 90.60f, { kEnemyZako, 0.38f, kMoveFastDown, kShotAimed3Way,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 90.60f, { kEnemyZako, 0.44f, kMoveFastDown, kShotAimed3Way, kStage2ZakoHp, kItemPoint, 1 } },
	{ 90.60f, { kEnemyZako, 0.50f, kMoveFastDown, kShotAimed3Way,      kStage2ArmedZakoHp, kItemPowerSmall, kStage2PowerBundle } },
	{ 90.60f, { kEnemyZako, 0.62f, kMoveFastDown, kShotAimed3Way,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 90.60f, { kEnemyZako, 0.56f, kMoveFastDown, kShotAimed3Way, kStage2ZakoHp, kItemPoint, 1 } },
	{ 90.60f, { kEnemyZako, 0.74f, kMoveFastDown, kShotAimed3Way, kStage2ArmedZakoHp, kItemPoint, 1 } },

	{ 93.10f, { kEnemyZako, 0.28f, kMoveFromRight, kShotRing,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 93.30f, { kEnemyZako, 0.40f, kMoveFromLeft,  kShotRing, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 93.50f, { kEnemyZako, 0.52f, kMoveFromRight, kShotRing,      kStage2ArmedZakoHp, kItemPowerSmall, kStage2PowerBundle } },
	{ 93.70f, { kEnemyZako, 0.64f, kMoveFromLeft,  kShotRing, kStage2ArmedZakoHp, kItemPoint, 1 } },

	{ 95.40f, { kEnemyZako, 0.24f, kMoveCurveRight, kShotAimed3Way, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 95.40f, { kEnemyZako, 0.76f, kMoveCurveLeft,  kShotAimed3Way, kStage2ArmedZakoHp, kItemPoint, 1 } },
	{ 95.50f, { kEnemyZako, 0.32f, kMoveCurveRight, kShotAimed3Way, kStage2ZakoHp, kItemPoint, 1 } },
	{ 95.60f, { kEnemyZako, 0.36f, kMoveFastDown,   kShotAimed3Way,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 95.60f, { kEnemyZako, 0.64f, kMoveFastDown,   kShotAimed3Way,     kStage2ZakoHp,      kItemPoint, 1 } },
	{ 95.70f, { kEnemyZako, 0.68f, kMoveCurveLeft, kShotAimed3Way, kStage2ZakoHp, kItemPoint, 1 } },

	// 终段中怪：重新组合开场三段式。
	{ 98.80f, { kEnemyMid, 0.50f, kMoveDownStopLeave, kShotStage2OpeningTriple, kStage2HardMidHp, kItemBomb, 2 } },

	// 中怪撤退后，左右各飞来一只奖励小怪；每只掉 1 个大 P（50 Power）。
	{106.40f, { kEnemyZako, 0.36f, kMoveFromLeft,  kShotNone, kStage2ZakoHp, kItemPowerBig, 1 } },
	{106.40f, { kEnemyZako, 0.58f, kMoveFromRight, kShotNone, kStage2ZakoHp, kItemPowerBig, 1 } },

	// 紧接着再来一组奖励小怪：左侧掉 50 Power，右侧掉 1 HP。
	{108.80f, { kEnemyZako, 0.42f, kMoveFromLeft,  kShotNone, kStage2ZakoHp, kItemPowerBig, 1 } },
	{108.80f, { kEnemyZako, 0.54f, kMoveFromRight, kShotNone, kStage2ZakoHp, kItemLife,     1 } },
};
// 第三关
static constexpr int kStage3ZakoHp{ 45 };
static constexpr int kStage3ArmedZakoHp{ 60 };
static constexpr int kStage3HeavyZakoHp{ 80 };
static constexpr int kStage3MidHp{ 700 };
static constexpr int kStage3HardMidHp{ 850 };
static constexpr int kStage3FinalMidHp{ 750 };

static const StageEvent kStage3[]{
	// 不幸な人形劇：约 108 BPM。0~7 秒只播放标题和前奏，不生成敌人。
	// 每个约 2.22 秒的四拍乐句形成一波；同波杂鱼使用同一种弹幕组成。

	// 7.22~20.00：先送 200P，再由大怪送 1 Boom，两队杂鱼建立 Hard 节奏。
	{  7.22f, { kEnemyZako, 0.50f, kMoveFastDown, kShotNone, 20, kItemPowerBig, 4 } },
	{  8.33f, { kEnemyMid,  0.50f, kMoveDownStopLeave, kShotStage3TurnFan, kStage3MidHp, kItemBomb, 1 } },
	{  9.44f, { kEnemyZako, 0.18f, kMoveDown, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{  9.60f, { kEnemyZako, 0.34f, kMoveDown, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{  9.76f, { kEnemyZako, 0.50f, kMoveDown, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{  9.92f, { kEnemyZako, 0.66f, kMoveDown, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 10.08f, { kEnemyZako, 0.82f, kMoveDown, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 10.24f, { kEnemyZako, 0.10f, kMoveDown, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 10.40f, { kEnemyZako, 0.90f, kMoveDown, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 11.66f, { kEnemyZako, 0.22f, kMoveSineDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 11.82f, { kEnemyZako, 0.36f, kMoveSineDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 11.98f, { kEnemyZako, 0.50f, kMoveSineDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 12.14f, { kEnemyZako, 0.64f, kMoveSineDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 12.30f, { kEnemyZako, 0.78f, kMoveSineDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 12.46f, { kEnemyZako, 0.08f, kMoveSineDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 12.62f, { kEnemyZako, 0.92f, kMoveSineDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 13.88f, { kEnemyZako, 0.34f, kMoveFromLeft,  kShotStage3LightRing, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 13.88f, { kEnemyZako, 0.66f, kMoveFromRight, kShotStage3LightRing, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 15.08f, { kEnemyMid,  0.50f, kMoveDownStopLeave, kShotStage3StopBloom, kStage3MidHp, kItemPoint, 1 } },
	{ 17.30f, { kEnemyZako, 0.24f, kMoveCurveRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 17.46f, { kEnemyZako, 0.38f, kMoveCurveRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 17.62f, { kEnemyZako, 0.62f, kMoveCurveLeft,  kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 17.78f, { kEnemyZako, 0.76f, kMoveCurveLeft,  kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 19.52f, { kEnemyZako, 0.20f, kMoveFastDown, kShotAimed3Way, kStage3ZakoHp, kItemPoint, 1 } },
	{ 19.52f, { kEnemyZako, 0.40f, kMoveFastDown, kShotAimed3Way, kStage3ZakoHp, kItemPoint, 1 } },
	{ 19.52f, { kEnemyZako, 0.60f, kMoveFastDown, kShotAimed3Way, kStage3ZakoHp, kItemPoint, 1 } },
	{ 19.52f, { kEnemyZako, 0.80f, kMoveFastDown, kShotAimed3Way, kStage3ZakoHp, kItemPoint, 1 } },

	// 22.20~37.20：镜像弧线队列。短句反复后由缺口弹墙大怪收束。
	{ 22.20f, { kEnemyZako, 0.18f, kMoveCurveRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 22.36f, { kEnemyZako, 0.24f, kMoveCurveRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 22.52f, { kEnemyZako, 0.30f, kMoveCurveRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 22.68f, { kEnemyZako, 0.36f, kMoveCurveRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 22.84f, { kEnemyZako, 0.42f, kMoveCurveRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 23.00f, { kEnemyZako, 0.48f, kMoveCurveRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 23.16f, { kEnemyZako, 0.54f, kMoveCurveRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 24.42f, { kEnemyZako, 0.82f, kMoveCurveLeft, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 24.58f, { kEnemyZako, 0.76f, kMoveCurveLeft, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 24.74f, { kEnemyZako, 0.70f, kMoveCurveLeft, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 24.90f, { kEnemyZako, 0.64f, kMoveCurveLeft, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 25.06f, { kEnemyZako, 0.58f, kMoveCurveLeft, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 25.22f, { kEnemyZako, 0.52f, kMoveCurveLeft, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 25.38f, { kEnemyZako, 0.46f, kMoveCurveLeft, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 26.64f, { kEnemyZako, 0.24f, kMoveFromLeft,  kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 26.80f, { kEnemyZako, 0.34f, kMoveFromRight, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 26.96f, { kEnemyZako, 0.44f, kMoveFromLeft,  kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 27.12f, { kEnemyZako, 0.54f, kMoveFromRight, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 27.28f, { kEnemyZako, 0.64f, kMoveFromLeft,  kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 27.44f, { kEnemyZako, 0.74f, kMoveFromRight, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 29.67f, { kEnemyMid, 0.50f, kMoveDownStopLeave, kShotStage3CurtainCross, kStage3HardMidHp, kItemPowerBig, 1 } },
	{ 31.89f, { kEnemyZako, 0.20f, kMoveSineDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 31.89f, { kEnemyZako, 0.40f, kMoveSineDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 31.89f, { kEnemyZako, 0.60f, kMoveSineDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 31.89f, { kEnemyZako, 0.80f, kMoveSineDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 34.11f, { kEnemyZako, 0.28f, kMoveFromLeft, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 34.27f, { kEnemyZako, 0.38f, kMoveFromLeft, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 34.43f, { kEnemyZako, 0.48f, kMoveFromLeft, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 34.59f, { kEnemyZako, 0.58f, kMoveFromLeft, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 34.75f, { kEnemyZako, 0.68f, kMoveFromLeft, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 36.33f, { kEnemyZako, 0.20f, kMoveFastDown, kShotAimed3Way, kStage3ZakoHp, kItemPoint, 1 } },
	{ 36.33f, { kEnemyZako, 0.40f, kMoveFastDown, kShotAimed3Way, kStage3ZakoHp, kItemPoint, 1 } },
	{ 36.33f, { kEnemyZako, 0.60f, kMoveFastDown, kShotAimed3Way, kStage3ZakoHp, kItemPoint, 1 } },
	{ 36.33f, { kEnemyZako, 0.80f, kMoveFastDown, kShotAimed3Way, kStage3ZakoHp, kItemPoint, 1 } },

	// 37.44~52.00：主旋律第一轮高潮。大怪与侧向队列交替，不留整段空场。
	{ 37.44f, { kEnemyMid, 0.50f, kMoveDownStopLeave, kShotStage3StopBloom, kStage3MidHp, kItemPoint, 1 } },
	{ 39.66f, { kEnemyZako, 0.22f, kMoveFromLeft, kShotStage3Prism, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 39.82f, { kEnemyZako, 0.32f, kMoveFromLeft, kShotStage3Prism, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 39.98f, { kEnemyZako, 0.42f, kMoveFromLeft, kShotStage3Prism, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 40.14f, { kEnemyZako, 0.52f, kMoveFromLeft, kShotStage3Prism, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 40.30f, { kEnemyZako, 0.62f, kMoveFromLeft, kShotStage3Prism, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 40.46f, { kEnemyZako, 0.72f, kMoveFromLeft, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 40.62f, { kEnemyZako, 0.82f, kMoveFromLeft, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 41.88f, { kEnemyZako, 0.78f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 42.04f, { kEnemyZako, 0.68f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 42.20f, { kEnemyZako, 0.58f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 42.36f, { kEnemyZako, 0.48f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 42.52f, { kEnemyZako, 0.38f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 42.68f, { kEnemyZako, 0.28f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 42.84f, { kEnemyZako, 0.18f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 44.10f, { kEnemyZako, 0.20f, kMoveCurveRight, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 44.10f, { kEnemyZako, 0.35f, kMoveCurveRight, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 44.10f, { kEnemyZako, 0.50f, kMoveDown,       kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 44.10f, { kEnemyZako, 0.65f, kMoveCurveLeft,  kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 44.10f, { kEnemyZako, 0.80f, kMoveCurveLeft,  kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 46.32f, { kEnemyMid, 0.50f, kMoveDownStopLeave, kShotStage3TurnFan, kStage3MidHp, kItemPoint, 1 } },
	{ 48.54f, { kEnemyZako, 0.25f, kMoveFromLeft,  kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 48.70f, { kEnemyZako, 0.35f, kMoveFromRight, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 48.86f, { kEnemyZako, 0.45f, kMoveFromLeft,  kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 49.02f, { kEnemyZako, 0.55f, kMoveFromRight, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 49.18f, { kEnemyZako, 0.65f, kMoveFromLeft,  kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 49.34f, { kEnemyZako, 0.75f, kMoveFromRight, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 50.76f, { kEnemyZako, 0.35f, kMoveFastDown, kShotStage3LightRing, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 50.76f, { kEnemyZako, 0.65f, kMoveFastDown, kShotStage3LightRing, kStage3HeavyZakoHp, kItemPoint, 1 } },

	// 52.98~67.70：鼓点加密。先给资源队，再用弹墙大怪承接连续杂鱼波。
	{ 52.98f, { kEnemyZako, 0.18f, kMoveCurveRight, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 53.14f, { kEnemyZako, 0.24f, kMoveCurveRight, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 53.30f, { kEnemyZako, 0.30f, kMoveCurveRight, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 53.46f, { kEnemyZako, 0.36f, kMoveCurveRight, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 53.62f, { kEnemyZako, 0.42f, kMoveCurveRight, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 53.78f, { kEnemyZako, 0.48f, kMoveCurveRight, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 53.94f, { kEnemyZako, 0.54f, kMoveCurveRight, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 55.20f, { kEnemyZako, 0.82f, kMoveCurveLeft, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 55.36f, { kEnemyZako, 0.76f, kMoveCurveLeft, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 55.52f, { kEnemyZako, 0.70f, kMoveCurveLeft, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 55.68f, { kEnemyZako, 0.64f, kMoveCurveLeft, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 55.84f, { kEnemyZako, 0.58f, kMoveCurveLeft, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 56.00f, { kEnemyZako, 0.52f, kMoveCurveLeft, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 56.16f, { kEnemyZako, 0.46f, kMoveCurveLeft, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 57.42f, { kEnemyZako, 0.24f, kMoveFromLeft,  kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 57.58f, { kEnemyZako, 0.34f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 57.74f, { kEnemyZako, 0.44f, kMoveFromLeft,  kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 57.90f, { kEnemyZako, 0.54f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 58.06f, { kEnemyZako, 0.64f, kMoveFromLeft,  kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 58.22f, { kEnemyZako, 0.74f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 60.18f, { kEnemyMid, 0.50f, kMoveDownStopLeave, kShotStage3CurtainCross, kStage3HardMidHp, kItemPowerBig, 1 } },
	{ 62.40f, { kEnemyZako, 0.22f, kMoveFromLeft,  kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 62.56f, { kEnemyZako, 0.32f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 62.72f, { kEnemyZako, 0.42f, kMoveFromLeft,  kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 62.88f, { kEnemyZako, 0.52f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 63.04f, { kEnemyZako, 0.62f, kMoveFromLeft,  kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 63.20f, { kEnemyZako, 0.72f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 64.62f, { kEnemyZako, 0.20f, kMoveSineDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 64.62f, { kEnemyZako, 0.40f, kMoveSineDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 64.62f, { kEnemyZako, 0.60f, kMoveSineDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 64.62f, { kEnemyZako, 0.80f, kMoveSineDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 66.84f, { kEnemyZako, 0.20f, kMoveFastDown, kShotPatternSpeedColumn, kStage3ZakoHp, kItemPoint, 1 } },
	{ 66.84f, { kEnemyZako, 0.40f, kMoveFastDown, kShotPatternSpeedColumn, kStage3ZakoHp, kItemPoint, 1 } },
	{ 66.84f, { kEnemyZako, 0.60f, kMoveFastDown, kShotPatternSpeedColumn, kStage3ZakoHp, kItemPoint, 1 } },
	{ 66.84f, { kEnemyZako, 0.80f, kMoveFastDown, kShotPatternSpeedColumn, kStage3ZakoHp, kItemPoint, 1 } },

	// 67.95~84.00：全曲最密段。资源队与双大怪交错，形成持续但分波明确的压制。
	{ 67.95f, { kEnemyZako, 0.24f, kMoveFromLeft, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 68.11f, { kEnemyZako, 0.34f, kMoveFromLeft, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 68.27f, { kEnemyZako, 0.44f, kMoveFromLeft, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 68.43f, { kEnemyZako, 0.54f, kMoveFromLeft, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 68.59f, { kEnemyZako, 0.64f, kMoveFromLeft, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 68.75f, { kEnemyZako, 0.74f, kMoveFromLeft, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 68.91f, { kEnemyZako, 0.84f, kMoveFromLeft, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 70.17f, { kEnemyZako, 0.76f, kMoveFromRight, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 70.33f, { kEnemyZako, 0.66f, kMoveFromRight, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 70.49f, { kEnemyZako, 0.56f, kMoveFromRight, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 70.65f, { kEnemyZako, 0.46f, kMoveFromRight, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 70.81f, { kEnemyZako, 0.36f, kMoveFromRight, kShotStage3Petal, kStage3HeavyZakoHp, kItemPowerSmall, 1 } },
	{ 70.97f, { kEnemyZako, 0.26f, kMoveFromRight, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 71.13f, { kEnemyZako, 0.16f, kMoveFromRight, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 72.39f, { kEnemyMid, 0.50f, kMoveDownStopLeave, kShotStage3StopBloom, kStage3HardMidHp, kItemPowerBig, 1 } },
	{ 74.61f, { kEnemyZako, 0.20f, kMoveCurveRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 74.77f, { kEnemyZako, 0.32f, kMoveCurveRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 74.93f, { kEnemyZako, 0.44f, kMoveCurveRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 75.09f, { kEnemyZako, 0.56f, kMoveCurveLeft,  kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 75.25f, { kEnemyZako, 0.68f, kMoveCurveLeft,  kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 75.41f, { kEnemyZako, 0.80f, kMoveCurveLeft,  kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 76.83f, { kEnemyZako, 0.15f, kMoveFastDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 76.83f, { kEnemyZako, 0.29f, kMoveFastDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 76.83f, { kEnemyZako, 0.43f, kMoveFastDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 76.83f, { kEnemyZako, 0.57f, kMoveFastDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 76.83f, { kEnemyZako, 0.71f, kMoveFastDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 76.83f, { kEnemyZako, 0.85f, kMoveFastDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 78.20f, { kEnemyMid, 0.32f, kMoveDownStopLeave, kShotStage3TurnFan,   kStage3MidHp, kItemPoint, 1 } },
	{ 78.20f, { kEnemyMid, 0.68f, kMoveDownStopLeave, kShotStage3StopBloom, kStage3MidHp, kItemPoint, 1 } },
	{ 81.27f, { kEnemyZako, 0.22f, kMoveFromLeft,  kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 81.43f, { kEnemyZako, 0.32f, kMoveFromRight, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 81.59f, { kEnemyZako, 0.42f, kMoveFromLeft,  kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 81.75f, { kEnemyZako, 0.52f, kMoveFromRight, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 81.91f, { kEnemyZako, 0.62f, kMoveFromLeft,  kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 82.07f, { kEnemyZako, 0.72f, kMoveFromRight, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },

	// 85.10~100.00：短暂收束后进入最终冲刺。最后大怪掉 2 HP。
	{ 85.10f, { kEnemyMid, 0.50f, kMoveDownStopLeave, kShotStage3CurtainCross, kStage3HardMidHp, kItemPowerBig, 1 } },
	{ 86.62f, { kEnemyZako, 0.18f, kMoveDown, kShotAimed3Way, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 86.78f, { kEnemyZako, 0.34f, kMoveDown, kShotAimed3Way, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 86.94f, { kEnemyZako, 0.50f, kMoveDown, kShotAimed3Way, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 87.10f, { kEnemyZako, 0.66f, kMoveDown, kShotAimed3Way, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 87.26f, { kEnemyZako, 0.82f, kMoveDown, kShotAimed3Way, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 87.42f, { kEnemyZako, 0.10f, kMoveDown, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 87.58f, { kEnemyZako, 0.90f, kMoveDown, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 88.84f, { kEnemyZako, 0.22f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 89.00f, { kEnemyZako, 0.36f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 89.16f, { kEnemyZako, 0.50f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 89.32f, { kEnemyZako, 0.64f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 89.48f, { kEnemyZako, 0.78f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPowerSmall, 1 } },
	{ 89.64f, { kEnemyZako, 0.08f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 89.80f, { kEnemyZako, 0.92f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 92.17f, { kEnemyMid, 0.50f, kMoveDownStopLeave, kShotStage3Final, kStage3FinalMidHp, kItemLife, 2 } },
	{ 93.28f, { kEnemyZako, 0.24f, kMoveCurveRight, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 93.28f, { kEnemyZako, 0.76f, kMoveCurveLeft,  kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 94.39f, { kEnemyZako, 0.30f, kMoveCurveRight, kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 94.39f, { kEnemyZako, 0.70f, kMoveCurveLeft,  kShotAimed3Way, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 95.50f, { kEnemyZako, 0.26f, kMoveFromLeft,  kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 95.50f, { kEnemyZako, 0.74f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 96.61f, { kEnemyZako, 0.34f, kMoveFromLeft,  kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 96.61f, { kEnemyZako, 0.66f, kMoveFromRight, kShotStage3Prism, kStage3ArmedZakoHp, kItemPoint, 1 } },
	{ 97.72f, { kEnemyZako, 0.42f, kMoveFastDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
	{ 97.72f, { kEnemyZako, 0.58f, kMoveFastDown, kShotStage3Petal, kStage3HeavyZakoHp, kItemPoint, 1 } },
};

// 第四关：デルフィニウムの雫
// 实测 96 BPM：一拍 0.625 秒、四拍一小节 2.5 秒。
// 表内时间全部写成“第几拍”，让编队与乐句的关系可直接阅读和调整。
static constexpr float kStage4BeatSeconds{ 0.625f };
static constexpr float kStage4TitleSeconds{ 4.0f };
static constexpr float Stage4At(float beat) { return beat * kStage4BeatSeconds; }

static constexpr int kStage4ZakoHp{ 52 };
static constexpr int kStage4ArmedZakoHp{ 120 }; // 成群击破；漏掉的个体会补齐编队扇面
static constexpr int kStage4HeavyZakoHp{ 190 };
static constexpr int kStage4MidHp{ 720 };
static constexpr int kStage4HardMidHp{ 780 };
static constexpr int kStage4FinalMidHp{ 1280 };

// 道中资源预算：Power 1000（前段 400 / 中段 200 / 后段 400）、Bomb 3、Life 2。
static constexpr StageEvent kStage4[]{
	// 0.0~5.0：标题和前奏独占画面。首怪固定在第 8 拍（5.0 秒）。

	// b8~27 / 5.0~17.5「雫」：
	// 两个领队各画两幅完整雨门；其余妖精只负责队形，不再各自撒七颗散弹。
	{ Stage4At(  8.00f), { kEnemyMid,  0.50f, kMoveStage4Anchor, kShotStage4RainGate, kStage4MidHp, kItemPowerBig, 2, 0 } },
	{ Stage4At(  8.50f), { kEnemyZako, 0.18f, kMoveFastDown,     kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(  8.75f), { kEnemyZako, 0.34f, kMoveFastDown,     kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(  9.00f), { kEnemyZako, 0.66f, kMoveFastDown,     kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(  9.25f), { kEnemyZako, 0.82f, kMoveFastDown,     kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 10.00f), { kEnemyZako, 0.14f, kMoveStage4HookRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 10.25f), { kEnemyZako, 0.30f, kMoveStage4HookRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At( 10.50f), { kEnemyZako, 0.70f, kMoveStage4HookLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At( 10.75f), { kEnemyZako, 0.86f, kMoveStage4HookLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 12.00f), { kEnemyZako, 0.18f, kMoveStage4WaveFromLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 12.25f), { kEnemyZako, 0.30f, kMoveStage4WaveFromLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 12.50f), { kEnemyZako, 0.42f, kMoveStage4WaveFromLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 14.00f), { kEnemyZako, 0.18f, kMoveStage4WaveFromRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 14.25f), { kEnemyZako, 0.30f, kMoveStage4WaveFromRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 14.50f), { kEnemyZako, 0.42f, kMoveStage4WaveFromRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 15.00f), { kEnemyZako, 0.18f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At( 15.25f), { kEnemyZako, 0.38f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At( 15.50f), { kEnemyZako, 0.62f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 15.75f), { kEnemyZako, 0.82f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At( 18.00f), { kEnemyMid,  0.50f, kMoveStage4Anchor, kShotStage4RainGate, kStage4MidHp, kItemPowerBig, 2, 1 } },
	{ Stage4At( 20.00f), { kEnemyZako, 0.18f, kMoveStage4HookRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 20.25f), { kEnemyZako, 0.34f, kMoveStage4HookRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 20.50f), { kEnemyZako, 0.50f, kMoveFastDown,        kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 20.75f), { kEnemyZako, 0.66f, kMoveStage4HookLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 21.00f), { kEnemyZako, 0.82f, kMoveStage4HookLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 22.00f), { kEnemyZako, 0.16f, kMoveStage4WaveFromLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At( 22.25f), { kEnemyZako, 0.30f, kMoveStage4WaveFromLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 22.50f), { kEnemyZako, 0.16f, kMoveStage4WaveFromRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At( 22.75f), { kEnemyZako, 0.30f, kMoveStage4WaveFromRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At( 24.00f), { kEnemyZako, 0.26f, kMoveCurveRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 24.25f), { kEnemyZako, 0.38f, kMoveCurveRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 24.50f), { kEnemyZako, 0.62f, kMoveCurveLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 24.75f), { kEnemyZako, 0.74f, kMoveCurveLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },

	// b28~67 / 17.5~42.5「水脈」：
	// 每八拍只出现一对镜像领队；两面斜墙共同组成一个菱形走廊。
	{ Stage4At( 28.00f), { kEnemyZako, 0.18f, kMoveStage4WaveFromLeft,  kShotStage4MirrorWall, kStage4HeavyZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 28.00f), { kEnemyZako, 0.18f, kMoveStage4WaveFromRight, kShotStage4MirrorWall, kStage4HeavyZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 29.00f), { kEnemyZako, 0.34f, kMoveStage4HookRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 29.25f), { kEnemyZako, 0.50f, kMoveFastDown,        kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 29.50f), { kEnemyZako, 0.66f, kMoveStage4HookLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 32.00f), { kEnemyZako, 0.16f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 32.25f), { kEnemyZako, 0.36f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At( 32.50f), { kEnemyZako, 0.64f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At( 32.75f), { kEnemyZako, 0.84f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 36.00f), { kEnemyZako, 0.26f, kMoveStage4WaveFromLeft,  kShotStage4MirrorWall, kStage4HeavyZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At( 36.00f), { kEnemyZako, 0.26f, kMoveStage4WaveFromRight, kShotStage4MirrorWall, kStage4HeavyZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At( 37.00f), { kEnemyZako, 0.22f, kMoveCurveRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 37.25f), { kEnemyZako, 0.42f, kMoveCurveRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 37.50f), { kEnemyZako, 0.58f, kMoveCurveLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 37.75f), { kEnemyZako, 0.78f, kMoveCurveLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 40.00f), { kEnemyZako, 0.18f, kMoveStage4HookRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At( 40.25f), { kEnemyZako, 0.34f, kMoveStage4HookRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At( 40.50f), { kEnemyZako, 0.66f, kMoveStage4HookLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 40.75f), { kEnemyZako, 0.82f, kMoveStage4HookLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At( 44.00f), { kEnemyZako, 0.20f, kMoveStage4WaveFromLeft,  kShotStage4MirrorWall, kStage4HeavyZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At( 44.00f), { kEnemyZako, 0.20f, kMoveStage4WaveFromRight, kShotStage4MirrorWall, kStage4HeavyZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At( 45.00f), { kEnemyZako, 0.30f, kMoveSineDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 45.25f), { kEnemyZako, 0.50f, kMoveSineDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 45.50f), { kEnemyZako, 0.70f, kMoveSineDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 48.00f), { kEnemyZako, 0.14f, kMoveStage4WaveFromLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At( 48.25f), { kEnemyZako, 0.28f, kMoveStage4WaveFromLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 48.50f), { kEnemyZako, 0.14f, kMoveStage4WaveFromRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At( 48.75f), { kEnemyZako, 0.28f, kMoveStage4WaveFromRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At( 52.00f), { kEnemyZako, 0.30f, kMoveStage4WaveFromLeft,  kShotStage4MirrorWall, kStage4HeavyZakoHp, kItemPoint, 1, 3 } },
	{ Stage4At( 52.00f), { kEnemyZako, 0.30f, kMoveStage4WaveFromRight, kShotStage4MirrorWall, kStage4HeavyZakoHp, kItemPoint, 1, 3 } },
	{ Stage4At( 53.00f), { kEnemyZako, 0.24f, kMoveStage4HookRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 53.25f), { kEnemyZako, 0.40f, kMoveStage4HookRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 53.50f), { kEnemyZako, 0.60f, kMoveStage4HookLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 53.75f), { kEnemyZako, 0.76f, kMoveStage4HookLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 56.00f), { kEnemyZako, 0.18f, kMoveCurveRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 56.25f), { kEnemyZako, 0.36f, kMoveCurveRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At( 56.50f), { kEnemyZako, 0.64f, kMoveCurveLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At( 56.75f), { kEnemyZako, 0.82f, kMoveCurveLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 60.00f), { kEnemyZako, 0.18f, kMoveStage4WaveFromLeft,  kShotStage4MirrorWall, kStage4HeavyZakoHp, kItemPowerBig, 2, 4 } },
	{ Stage4At( 60.00f), { kEnemyZako, 0.18f, kMoveStage4WaveFromRight, kShotStage4MirrorWall, kStage4HeavyZakoHp, kItemPowerBig, 2, 4 } },
	{ Stage4At( 61.00f), { kEnemyZako, 0.18f, kMoveFastDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 61.25f), { kEnemyZako, 0.34f, kMoveFastDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 61.50f), { kEnemyZako, 0.66f, kMoveFastDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 61.75f), { kEnemyZako, 0.82f, kMoveFastDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 64.00f), { kEnemyZako, 0.16f, kMoveStage4HookRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At( 64.25f), { kEnemyZako, 0.34f, kMoveStage4HookRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At( 64.50f), { kEnemyZako, 0.66f, kMoveStage4HookLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 64.75f), { kEnemyZako, 0.84f, kMoveStage4HookLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },

	// b68~91 / 42.5~57.5「茎」：
	// 两次大水滴演出，各自留下两条延迟花茎；中间的妖精只提示曲线方向。
	{ Stage4At( 68.00f), { kEnemyMid, 0.34f, kMoveStage4Anchor, kShotStage4StemSweep, kStage4HardMidHp, kItemBomb, 1, 0 } },
	{ Stage4At( 70.00f), { kEnemyZako, 0.14f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 70.25f), { kEnemyZako, 0.34f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At( 70.50f), { kEnemyZako, 0.66f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At( 70.75f), { kEnemyZako, 0.86f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 72.00f), { kEnemyZako, 0.22f, kMoveCurveRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 72.50f), { kEnemyZako, 0.38f, kMoveCurveRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 73.00f), { kEnemyZako, 0.62f, kMoveCurveLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 73.50f), { kEnemyZako, 0.78f, kMoveCurveLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 76.00f), { kEnemyZako, 0.16f, kMoveStage4WaveFromLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At( 76.25f), { kEnemyZako, 0.30f, kMoveStage4WaveFromLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At( 76.50f), { kEnemyZako, 0.16f, kMoveStage4WaveFromRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 76.75f), { kEnemyZako, 0.30f, kMoveStage4WaveFromRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At( 80.00f), { kEnemyMid, 0.66f, kMoveStage4Anchor, kShotStage4StemSweep, kStage4HardMidHp, kItemPowerBig, 4, 1 } },
	{ Stage4At( 82.00f), { kEnemyZako, 0.18f, kMoveStage4HookRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At( 82.25f), { kEnemyZako, 0.36f, kMoveStage4HookRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 82.50f), { kEnemyZako, 0.64f, kMoveStage4HookLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At( 82.75f), { kEnemyZako, 0.82f, kMoveStage4HookLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At( 84.00f), { kEnemyZako, 0.20f, kMoveStage4WaveFromLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 84.50f), { kEnemyZako, 0.34f, kMoveStage4WaveFromLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 86.00f), { kEnemyZako, 0.20f, kMoveStage4WaveFromRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 86.50f), { kEnemyZako, 0.34f, kMoveStage4WaveFromRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 88.00f), { kEnemyZako, 0.14f, kMoveCurveRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 88.25f), { kEnemyZako, 0.32f, kMoveCurveRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At( 88.50f), { kEnemyZako, 0.68f, kMoveCurveLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At( 88.75f), { kEnemyZako, 0.86f, kMoveCurveLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },

	// b92~131 / 57.5~82.5「花雨」：
	// 悬滴和双速雨门交替；无自机狙，玩家只读一扇连续移动的门。
	{ Stage4At( 92.00f), { kEnemyMid, 0.50f, kMoveStage4Anchor, kShotStage4DropHold, kStage4MidHp, kItemBomb, 1, 0 } },
	{ Stage4At( 94.00f), { kEnemyZako, 0.16f, kMoveStage4WaveFromLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 94.25f), { kEnemyZako, 0.30f, kMoveStage4WaveFromLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At( 94.50f), { kEnemyZako, 0.16f, kMoveStage4WaveFromRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At( 94.75f), { kEnemyZako, 0.30f, kMoveStage4WaveFromRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At( 96.00f), { kEnemyZako, 0.18f, kMoveFastDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 96.25f), { kEnemyZako, 0.34f, kMoveFastDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 96.50f), { kEnemyZako, 0.50f, kMoveFastDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 96.75f), { kEnemyZako, 0.66f, kMoveFastDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At( 97.00f), { kEnemyZako, 0.82f, kMoveFastDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(100.00f), { kEnemyMid, 0.38f, kMoveStage4Anchor, kShotStage4RainGate, kStage4MidHp, kItemPoint, 2, 2 } },
	{ Stage4At(102.00f), { kEnemyZako, 0.14f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(102.25f), { kEnemyZako, 0.34f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(102.50f), { kEnemyZako, 0.66f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(102.75f), { kEnemyZako, 0.86f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(104.00f), { kEnemyZako, 0.18f, kMoveStage4WaveFromLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(104.25f), { kEnemyZako, 0.28f, kMoveStage4WaveFromLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(106.00f), { kEnemyZako, 0.18f, kMoveStage4WaveFromRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(106.25f), { kEnemyZako, 0.28f, kMoveStage4WaveFromRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(108.00f), { kEnemyMid, 0.62f, kMoveStage4Anchor, kShotStage4DropHold, kStage4MidHp, kItemPoint, 2, 1 } },
	{ Stage4At(110.00f), { kEnemyZako, 0.18f, kMoveStage4HookRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(110.25f), { kEnemyZako, 0.36f, kMoveStage4HookRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(110.50f), { kEnemyZako, 0.64f, kMoveStage4HookLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(110.75f), { kEnemyZako, 0.82f, kMoveStage4HookLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(112.00f), { kEnemyZako, 0.22f, kMoveCurveRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(112.25f), { kEnemyZako, 0.38f, kMoveCurveRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(112.50f), { kEnemyZako, 0.62f, kMoveCurveLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(112.75f), { kEnemyZako, 0.78f, kMoveCurveLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(116.00f), { kEnemyMid, 0.50f, kMoveStage4Anchor, kShotStage4RainGate, kStage4MidHp, kItemPowerBig, 2, 3 } },
	{ Stage4At(118.00f), { kEnemyZako, 0.16f, kMoveCurveRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(118.25f), { kEnemyZako, 0.34f, kMoveCurveRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(118.50f), { kEnemyZako, 0.66f, kMoveCurveLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(118.75f), { kEnemyZako, 0.84f, kMoveCurveLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(120.00f), { kEnemyZako, 0.16f, kMoveStage4WaveFromLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(120.25f), { kEnemyZako, 0.26f, kMoveStage4WaveFromLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(120.50f), { kEnemyZako, 0.36f, kMoveStage4WaveFromLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(122.00f), { kEnemyZako, 0.16f, kMoveStage4WaveFromRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(122.25f), { kEnemyZako, 0.26f, kMoveStage4WaveFromRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(122.50f), { kEnemyZako, 0.36f, kMoveStage4WaveFromRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(124.00f), { kEnemyMid, 0.50f, kMoveStage4Anchor, kShotStage4DropHold, kStage4MidHp, kItemPoint, 2, 2 } },
	{ Stage4At(126.00f), { kEnemyZako, 0.14f, kMoveStage4WaveFromLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(126.25f), { kEnemyZako, 0.28f, kMoveStage4WaveFromLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(126.50f), { kEnemyZako, 0.14f, kMoveStage4WaveFromRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(126.75f), { kEnemyZako, 0.28f, kMoveStage4WaveFromRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(128.00f), { kEnemyZako, 0.18f, kMoveStage4HookRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(128.25f), { kEnemyZako, 0.34f, kMoveStage4HookRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(128.50f), { kEnemyZako, 0.66f, kMoveStage4HookLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(128.75f), { kEnemyZako, 0.82f, kMoveStage4HookLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },

	// b132~163 / 82.5~102.5「骤雨」：
	// 水平对流与镜像斜墙在不同小节交替，绝不由多个散射源同时乱叠。
	{ Stage4At(132.00f), { kEnemyMid, 0.50f, kMoveStage4Anchor, kShotStage4Counterflow, kStage4HardMidHp, kItemPoint, 2, 0 } },
	{ Stage4At(133.00f), { kEnemyZako, 0.22f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(133.25f), { kEnemyZako, 0.50f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(133.50f), { kEnemyZako, 0.78f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(136.00f), { kEnemyZako, 0.20f, kMoveStage4WaveFromLeft,  kShotStage4MirrorWall, kStage4HeavyZakoHp, kItemPoint, 1, 5 } },
	{ Stage4At(136.00f), { kEnemyZako, 0.20f, kMoveStage4WaveFromRight, kShotStage4MirrorWall, kStage4HeavyZakoHp, kItemPoint, 1, 5 } },
	{ Stage4At(137.00f), { kEnemyZako, 0.18f, kMoveStage4HookRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(137.25f), { kEnemyZako, 0.50f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(137.50f), { kEnemyZako, 0.82f, kMoveStage4HookLeft, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(140.00f), { kEnemyMid, 0.36f, kMoveStage4Anchor, kShotStage4Counterflow, kStage4HardMidHp, kItemPoint, 2, 1 } },
	{ Stage4At(141.00f), { kEnemyZako, 0.16f, kMoveCurveRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(141.25f), { kEnemyZako, 0.50f, kMoveSineDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(141.50f), { kEnemyZako, 0.84f, kMoveCurveLeft, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(144.00f), { kEnemyZako, 0.28f, kMoveStage4WaveFromLeft,  kShotStage4MirrorWall, kStage4HeavyZakoHp, kItemPoint, 1, 6 } },
	{ Stage4At(144.00f), { kEnemyZako, 0.28f, kMoveStage4WaveFromRight, kShotStage4MirrorWall, kStage4HeavyZakoHp, kItemPoint, 1, 6 } },
	{ Stage4At(145.00f), { kEnemyZako, 0.20f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(145.25f), { kEnemyZako, 0.50f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(145.50f), { kEnemyZako, 0.80f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(148.00f), { kEnemyMid, 0.64f, kMoveStage4Anchor, kShotStage4Counterflow, kStage4HardMidHp, kItemPoint, 2, 2 } },
	{ Stage4At(149.00f), { kEnemyZako, 0.18f, kMoveStage4HookRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(149.25f), { kEnemyZako, 0.50f, kMoveSineDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(149.50f), { kEnemyZako, 0.82f, kMoveStage4HookLeft, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(152.00f), { kEnemyZako, 0.18f, kMoveStage4WaveFromLeft,  kShotStage4MirrorWall, kStage4HeavyZakoHp, kItemPoint, 1, 7 } },
	{ Stage4At(152.00f), { kEnemyZako, 0.18f, kMoveStage4WaveFromRight, kShotStage4MirrorWall, kStage4HeavyZakoHp, kItemPoint, 1, 7 } },
	{ Stage4At(153.00f), { kEnemyZako, 0.22f, kMoveCurveRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(153.25f), { kEnemyZako, 0.50f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(153.50f), { kEnemyZako, 0.78f, kMoveCurveLeft, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(156.00f), { kEnemyMid, 0.50f, kMoveStage4Anchor, kShotStage4Counterflow, kStage4HardMidHp, kItemBomb, 1, 3 } },
	{ Stage4At(157.00f), { kEnemyZako, 0.18f, kMoveStage4HookRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(157.25f), { kEnemyZako, 0.50f, kMoveSineDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(157.50f), { kEnemyZako, 0.82f, kMoveStage4HookLeft, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(160.00f), { kEnemyZako, 0.24f, kMoveStage4WaveFromLeft,  kShotStage4MirrorWall, kStage4HeavyZakoHp, kItemPoint, 1, 8 } },
	{ Stage4At(160.00f), { kEnemyZako, 0.24f, kMoveStage4WaveFromRight, kShotStage4MirrorWall, kStage4HeavyZakoHp, kItemPoint, 1, 8 } },
	{ Stage4At(161.00f), { kEnemyZako, 0.16f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(161.25f), { kEnemyZako, 0.50f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(161.50f), { kEnemyZako, 0.84f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },

	// b164~183 / 102.5~115「静脉」：
	// 低血量编队在间奏连续穿场，随后双领队同拍画出四束 S 形花茎。
	{ Stage4At(164.00f), { kEnemyZako, 0.12f, kMoveStage4WaveFromLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(164.25f), { kEnemyZako, 0.24f, kMoveStage4WaveFromLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(164.50f), { kEnemyZako, 0.36f, kMoveStage4WaveFromLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(166.00f), { kEnemyZako, 0.12f, kMoveStage4WaveFromRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(166.25f), { kEnemyZako, 0.24f, kMoveStage4WaveFromRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(166.50f), { kEnemyZako, 0.36f, kMoveStage4WaveFromRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(168.00f), { kEnemyZako, 0.18f, kMoveStage4HookRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(168.25f), { kEnemyZako, 0.38f, kMoveStage4HookRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(168.50f), { kEnemyZako, 0.62f, kMoveStage4HookLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(168.75f), { kEnemyZako, 0.82f, kMoveStage4HookLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(170.00f), { kEnemyZako, 0.20f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(170.25f), { kEnemyZako, 0.40f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(170.50f), { kEnemyZako, 0.60f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(170.75f), { kEnemyZako, 0.80f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(172.00f), { kEnemyMid, 0.35f, kMoveStage4Anchor, kShotStage4StemSweep, kStage4HardMidHp, kItemLife, 1, 2 } },
	{ Stage4At(172.00f), { kEnemyMid, 0.65f, kMoveStage4Anchor, kShotStage4StemSweep, kStage4HardMidHp, kItemPowerBig, 4, 3 } },
	{ Stage4At(174.00f), { kEnemyZako, 0.18f, kMoveCurveRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(174.25f), { kEnemyZako, 0.36f, kMoveCurveRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(174.50f), { kEnemyZako, 0.64f, kMoveCurveLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(174.75f), { kEnemyZako, 0.82f, kMoveCurveLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(178.00f), { kEnemyZako, 0.24f, kMoveCurveRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(178.25f), { kEnemyZako, 0.40f, kMoveCurveRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(178.50f), { kEnemyZako, 0.60f, kMoveCurveLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(178.75f), { kEnemyZako, 0.76f, kMoveCurveLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },

	// b184~231 / 115~145「花河」：
	// 每小节一个可速杀领队；V/倒V双速墙把同一安全门连续推到左右两侧。
	{ Stage4At(184.00f), { kEnemyZako, 0.24f, kMoveStage4HookRight, kShotStage4River, kStage4HeavyZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(185.00f), { kEnemyZako, 0.42f, kMoveFastDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(185.25f), { kEnemyZako, 0.58f, kMoveFastDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(186.00f), { kEnemyZako, 0.24f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(186.25f), { kEnemyZako, 0.76f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(188.00f), { kEnemyZako, 0.76f, kMoveStage4HookLeft,  kShotStage4River, kStage4HeavyZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(189.00f), { kEnemyZako, 0.34f, kMoveCurveRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(189.25f), { kEnemyZako, 0.66f, kMoveCurveLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(190.00f), { kEnemyZako, 0.20f, kMoveStage4HookRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(190.25f), { kEnemyZako, 0.80f, kMoveStage4HookLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(192.00f), { kEnemyZako, 0.24f, kMoveStage4HookRight, kShotStage4River, kStage4HeavyZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(193.00f), { kEnemyZako, 0.42f, kMoveFastDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(193.25f), { kEnemyZako, 0.58f, kMoveFastDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(194.00f), { kEnemyZako, 0.24f, kMoveCurveRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(194.25f), { kEnemyZako, 0.76f, kMoveCurveLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(196.00f), { kEnemyZako, 0.76f, kMoveStage4HookLeft,  kShotStage4River, kStage4HeavyZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(197.00f), { kEnemyZako, 0.34f, kMoveCurveRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(197.25f), { kEnemyZako, 0.66f, kMoveCurveLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(198.00f), { kEnemyZako, 0.18f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(198.25f), { kEnemyZako, 0.82f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(200.00f), { kEnemyZako, 0.24f, kMoveStage4HookRight, kShotStage4River, kStage4HeavyZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(201.00f), { kEnemyZako, 0.42f, kMoveFastDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(201.25f), { kEnemyZako, 0.58f, kMoveFastDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(202.00f), { kEnemyZako, 0.22f, kMoveStage4HookRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(202.25f), { kEnemyZako, 0.78f, kMoveStage4HookLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(204.00f), { kEnemyZako, 0.76f, kMoveStage4HookLeft,  kShotStage4River, kStage4HeavyZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(205.00f), { kEnemyZako, 0.34f, kMoveCurveRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(205.25f), { kEnemyZako, 0.66f, kMoveCurveLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(206.00f), { kEnemyZako, 0.20f, kMoveCurveRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(206.25f), { kEnemyZako, 0.80f, kMoveCurveLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(208.00f), { kEnemyZako, 0.24f, kMoveStage4HookRight, kShotStage4River, kStage4HeavyZakoHp, kItemPoint, 1, 3 } },
	{ Stage4At(209.00f), { kEnemyZako, 0.42f, kMoveFastDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(209.25f), { kEnemyZako, 0.58f, kMoveFastDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(210.00f), { kEnemyZako, 0.24f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(210.25f), { kEnemyZako, 0.76f, kMoveFastDown, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(212.00f), { kEnemyZako, 0.76f, kMoveStage4HookLeft,  kShotStage4River, kStage4HeavyZakoHp, kItemPoint, 1, 3 } },
	{ Stage4At(213.00f), { kEnemyZako, 0.34f, kMoveCurveRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(213.25f), { kEnemyZako, 0.66f, kMoveCurveLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(214.00f), { kEnemyZako, 0.20f, kMoveStage4HookRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(214.25f), { kEnemyZako, 0.80f, kMoveStage4HookLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 0 } },
	{ Stage4At(216.00f), { kEnemyZako, 0.24f, kMoveStage4HookRight, kShotStage4River, kStage4HeavyZakoHp, kItemPowerBig, 2, 4 } },
	{ Stage4At(217.00f), { kEnemyZako, 0.42f, kMoveFastDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(217.25f), { kEnemyZako, 0.58f, kMoveFastDown, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(218.00f), { kEnemyZako, 0.24f, kMoveCurveRight, kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 1 } },
	{ Stage4At(218.25f), { kEnemyZako, 0.76f, kMoveCurveLeft,  kShotStage4FormationFan, kStage4ArmedZakoHp, kItemPoint, 1, 2 } },
	{ Stage4At(220.00f), { kEnemyMid, 0.50f, kMoveStage4Anchor, kShotStage4River, kStage4FinalMidHp, kItemLife, 1, 5 } },
	{ Stage4At(224.00f), { kEnemyZako, 0.18f, kMoveStage4HookRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(224.00f), { kEnemyZako, 0.82f, kMoveStage4HookLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(224.50f), { kEnemyZako, 0.34f, kMoveStage4HookRight, kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
	{ Stage4At(224.50f), { kEnemyZako, 0.66f, kMoveStage4HookLeft,  kShotNone, kStage4ZakoHp, kItemPoint, 1 } },
};

static_assert(kStage4[0].time > kStage4TitleSeconds,
	"Stage 4 must not spawn enemies while the stage title is visible");

//=========================关卡脚本结束=========================

//每一关的脚本登记处
struct StageScript {
	const StageEvent* events;
	int count;
	float duration; // 0 = 沿用“事件出完且敌人清空”；大于 0 = 到点立刻进 BOSS
	float title_duration; // 标题可见期间 Stage_Update 仍走时钟，但绝不执行刷怪事件
};

static const StageScript kScripts[]{
	/*{kPatternTest, static_cast<int>(sizeof(kPatternTest) / sizeof(kPatternTest[0]))},*/
	{ kStage1, static_cast<int>(sizeof(kStage1) / sizeof(kStage1[0])), 80.0f, 7.0f },
	{ kStage2, static_cast<int>(sizeof(kStage2) / sizeof(kStage2[0])), 114.0f, 4.0f },
	{ kStage3, static_cast<int>(sizeof(kStage3) / sizeof(kStage3[0])), 100.0f, 4.0f },
	{ kStage4, static_cast<int>(sizeof(kStage4) / sizeof(kStage4[0])), 145.0f, kStage4TitleSeconds },
	//数组总字节数 / 一个元素的字节数 = 元素个数
};

static int g_StageNumber{ 1 };
static float g_Time{ 0.0f };
static int g_NextEvent{ 0 };//时刻表游标，下一行执行第几条

void Stage_Start(int stage_number) {
	g_StageNumber = stage_number;
	g_Time = 0.0f;
	g_NextEvent = 0;
}

void Stage_Update(float delta_time)
{
	g_Time += delta_time;
	const StageScript& script = kScripts[g_StageNumber - 1];;
	//拿到stage1 这个script是有关卡事件和事件数
	if (g_Time < script.title_duration) return; // 标题仍在：推进音乐时间，但不准出怪

	//用while 因为到点的行全部执行
	while (g_NextEvent < script.count &&
		script.events[g_NextEvent].time <= g_Time) {
		//还有没执行的行，没执行完 且 时间到了
		EnemySpawnDesc desc = script.events[g_NextEvent].desc;
		if (g_StageNumber == 3 && desc.kind == kEnemyZako) {
			// 第三面的同波杂鱼向队形中心收拢一点。
			desc.x_ratio = 0.5f + (desc.x_ratio - 0.5f) * 0.82f;
			if (desc.shot == kShotAimed3Way) desc.shot = kShotStage3AimedFan;
			if (desc.shot == kShotPatternSpeedColumn) desc.shot = kShotStage3SpeedColumn;
		}
		GameEnemy_Create(desc);
		//这里desc装的就是create里的各参数
		++g_NextEvent;
	}
}

bool Stage_AllSpawned() {
	const StageScript& script = kScripts[g_StageNumber - 1];;
	return g_NextEvent >= script.count;
}

bool Stage_TimeUp()
{
	const StageScript& script = kScripts[g_StageNumber - 1];
	return script.duration > 0.0f && g_Time >= script.duration;
}

bool Stage_UsesFixedDuration()
{
	return kScripts[g_StageNumber - 1].duration > 0.0f;
}

float Stage_GetTitleDuration()
{
	return kScripts[g_StageNumber - 1].title_duration;
}

int   Stage_GetNumber() { return g_StageNumber; }
float Stage_GetTime() { return g_Time; }
