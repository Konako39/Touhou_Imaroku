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

//--------------------
//第一关！ 道中脚本
//--------------------
static const StageEvent kStage1[]{
	//第几秒 {敌人类型，出生x，移动类型，射击类型，hp，掉落道具，掉落数量}
	
	// ---- 第 1 波(2s~)：开胡。5 只【和平】杂鱼从左侧鱼贯直落，教玩家"打敌人=掉P" ----
	{  2.0f, { kEnemyZako, 0.15f, kMoveDown, kShotNone, 8, kItemPowerSmall, 1 } },
	{  2.4f, { kEnemyZako, 0.25f, kMoveDown, kShotNone, 8, kItemPowerSmall, 1 } },
	{  2.8f, { kEnemyZako, 0.35f, kMoveDown, kShotNone, 8, kItemPowerSmall, 1 } },
	{  3.2f, { kEnemyZako, 0.45f, kMoveDown, kShotNone, 8, kItemPowerSmall, 1 } },
	{  3.6f, { kEnemyZako, 0.55f, kMoveDown, kShotNone, 8, kItemPowerSmall, 1 } },

	// ---- 第 2 波(7s~)：镜像。右侧同样 5 只，开始放单发自机狙 ----
	{  7.0f, { kEnemyZako, 0.85f, kMoveDown, kShotAimed, 8, kItemPowerSmall, 1 } },
	{  7.4f, { kEnemyZako, 0.75f, kMoveDown, kShotAimed, 8, kItemPowerSmall, 1 } },
	{  7.8f, { kEnemyZako, 0.65f, kMoveDown, kShotAimed, 8, kItemPowerSmall, 1 } },
	{  8.2f, { kEnemyZako, 0.55f, kMoveDown, kShotAimed, 8, kItemPowerSmall, 1 } },
	{  8.6f, { kEnemyZako, 0.45f, kMoveDown, kShotAimed, 8, kItemPowerSmall, 1 } },

	// ---- 第 3 波(13s~)：两侧弧线交叉，逼玩家在中路穿行 ----
	{ 13.0f, { kEnemyZako, 0.10f, kMoveCurveRight, kShotAimed, 10, kItemPowerSmall, 1 } },
	{ 13.0f, { kEnemyZako, 0.90f, kMoveCurveLeft,  kShotAimed, 10, kItemPowerSmall, 1 } },
	{ 13.6f, { kEnemyZako, 0.10f, kMoveCurveRight, kShotAimed, 10, kItemPowerSmall, 1 } },
	{ 13.6f, { kEnemyZako, 0.90f, kMoveCurveLeft,  kShotAimed, 10, kItemPowerSmall, 1 } },
	{ 14.2f, { kEnemyZako, 0.10f, kMoveCurveRight, kShotAimed, 10, kItemPowerSmall, 1 } },
	{ 14.2f, { kEnemyZako, 0.90f, kMoveCurveLeft,  kShotAimed, 10, kItemPowerSmall, 1 } },

	// ---- 第 4 波(20s)：第一只中型怪压场，悬停放弹环。血厚，教玩家用 Shift 集中火力 ----
	{ 20.0f, { kEnemyMid, 0.50f, kMoveDownStopLeave, kShotRing, 300, kItemPowerBig, 1 } },

	// ---- 第 5 波(24s~)：中型怪【还在场时】两侧骚扰，制造多线压力 ----
	{ 24.0f, { kEnemyZako, 0.20f, kMoveSineDown, kShotAimed, 10, kItemPoint, 1 } },
	{ 25.0f, { kEnemyZako, 0.80f, kMoveSineDown, kShotAimed, 10, kItemPoint, 1 } },
	{ 26.0f, { kEnemyZako, 0.30f, kMoveSineDown, kShotAimed, 10, kItemPoint, 1 } },
	{ 27.0f, { kEnemyZako, 0.70f, kMoveSineDown, kShotAimed, 10, kItemPoint, 1 } },

	// ---- 第 6 波(34s~)：蛇行编队 + 3way，正式考验走位 ----
	{ 34.0f, { kEnemyZako, 0.30f, kMoveSineDown, kShotAimed3Way, 12, kItemPowerSmall, 1 } },
	{ 34.5f, { kEnemyZako, 0.50f, kMoveSineDown, kShotAimed3Way, 12, kItemPowerSmall, 1 } },
	{ 35.0f, { kEnemyZako, 0.70f, kMoveSineDown, kShotAimed3Way, 12, kItemPowerSmall, 1 } },
	{ 36.0f, { kEnemyZako, 0.40f, kMoveSineDown, kShotAimed3Way, 12, kItemPoint, 1 } },
	{ 36.5f, { kEnemyZako, 0.60f, kMoveSineDown, kShotAimed3Way, 12, kItemPoint, 1 } },

	// ---- 最终波(44s)：双中型怪，一只螺旋一只弹环 —— BOSS 前的最后考试 ----
	{ 44.0f, { kEnemyMid, 0.30f, kMoveDownStopLeave, kShotSpiral, 350, kItemPowerBig, 2 } },
	
};

//每一关的脚本登记处
struct StageScript {
	const StageEvent* events;
	int count;
};

static const StageScript kScripts[]{
	{kStage1,static_cast<int>(sizeof(kStage1) / sizeof(kStage1[0]))},
	//                   数组总字节数 ÷ 一个元素的字节数 = 元素个数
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
	const StageScript& script = kScripts[0];

	//用while 因为到点的行全部执行
	while (g_NextEvent < script.count &&
		script.events[g_NextEvent].time <= g_Time) {
		//还有没执行的行，没执行完 且 时间到了
		GameEnemy_Create(script.events[g_NextEvent].desc);
		++g_NextEvent;
	}
}

bool Stage_AllSpawned() {
	const StageScript& script = kScripts[0];
	return g_NextEvent >= script.count;
}

int   Stage_GetNumber() { return g_StageNumber; }
float Stage_GetTime() { return g_Time; }
