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

/*
#ifdef _DEBUG
static const StageEvent kPatternTest[]{
	// 时间 0：自机狙扇形
	{ 0.0f, { kEnemyMid, 0.20f, kMoveDownStopLeave,
		kShotPatternAimedFan, 5000, kItemPoint, 0 } },

		// 时间 6：多层花形
		{ 6.0f, { kEnemyMid, 0.40f, kMoveDownStopLeave,
			kShotPatternFlower, 5000, kItemPoint, 0 } },

			// 时间 12：带缺口的横向弹墙
			{ 12.0f, { kEnemyMid, 0.60f, kMoveDownStopLeave,
				kShotPatternGapCurtain, 5000, kItemPoint, 0 } },

				// 时间 18：同方向速度列
				{ 18.0f, { kEnemyMid, 0.80f, kMoveDownStopLeave,
					kShotPatternSpeedColumn, 5000, kItemPoint, 0 } },
};
#endif
*/

// 第一关
static const StageEvent kStage1[]{


	/*
	====================================================
	0~20秒
	开场：樱花妖精群
	大量无弹杂鱼，让玩家进入状态
	====================================================
	*/


	{2.0f,{kEnemyZako,0.10f,kMoveCurveRight,kShotNone,10,kItemPowerSmall,0}},
	{2.0f,{kEnemyZako,0.20f,kMoveCurveRight,kShotNone,10,kItemPowerSmall,0}},
	{2.0f,{kEnemyZako,0.30f,kMoveCurveRight,kShotNone,10,kItemPowerSmall,0}},

	{2.5f,{kEnemyZako,0.70f,kMoveCurveLeft,kShotNone,10,kItemPowerSmall,0}},
	{2.5f,{kEnemyZako,0.80f,kMoveCurveLeft,kShotNone,10,kItemPowerSmall,0}},
	{2.5f,{kEnemyZako,0.90f,kMoveCurveLeft,kShotNone,10,kItemPowerSmall,0}},


	{6.0f,{kEnemyZako,0.15f,kMoveDown,kShotAimed,20,kItemPowerSmall,4}},
	{6.2f,{kEnemyZako,0.30f,kMoveDown,kShotAimed,20,kItemPowerSmall,4}},
	{6.4f,{kEnemyZako,0.45f,kMoveDown,kShotAimed,20,kItemPowerSmall,4}},
	{6.6f,{kEnemyZako,0.60f,kMoveDown,kShotAimed,20,kItemPowerSmall,4}},
	{6.8f,{kEnemyZako,0.75f,kMoveDown,kShotAimed,10,kItemPowerSmall,10}},


	/*
	====================================================
	20~40秒
	左右交叉
	====================================================
	*/


	{20.0f,{kEnemyZako,0.05f,kMoveCurveRight,kShotAimed,60,kItemPowerSmall,1}},
	{20.0f,{kEnemyZako,0.95f,kMoveCurveLeft,kShotAimed,60,kItemPowerSmall,1}},

	{21.0f,{kEnemyZako,0.15f,kMoveCurveRight,kShotAimed,60,kItemPowerSmall,1}},
	{21.0f,{kEnemyZako,0.85f,kMoveCurveLeft,kShotAimed,60,kItemPowerSmall,1}},

	{22.0f,{kEnemyZako,0.25f,kMoveCurveRight,kShotAimed,60,kItemPowerSmall,1}},
	{22.0f,{kEnemyZako,0.75f,kMoveCurveLeft,kShotAimed,60,kItemPowerSmall,1}},


	{26.0f,{kEnemyZako,0.20f,kMoveSineDown,kShotAimed3Way,80,kItemPoint,1}},
	{26.5f,{kEnemyZako,0.40f,kMoveSineDown,kShotAimed3Way,80,kItemPoint,1}},
	{27.0f,{kEnemyZako,0.60f,kMoveSineDown,kShotAimed3Way,80,kItemPoint,1}},
	{27.5f,{kEnemyZako,0.80f,kMoveSineDown,kShotAimed3Way,80,kItemPoint,1}},


	/*
	====================================================
	40~60秒
	第一只中型怪
	====================================================
	*/


	{40.0f,
	{kEnemyMid,
	0.50f,
	kMoveDownStopLeave,
	kShotRing,
	1200,
	kItemPowerBig,
	3}},


	{45.0f,{kEnemyZako,0.15f,kMoveDown,kShotAimed,70,kItemPoint,1}},
	{45.0f,{kEnemyZako,0.85f,kMoveDown,kShotAimed,70,kItemPoint,1}},

	{47.0f,{kEnemyZako,0.25f,kMoveSineDown,kShotAimed3Way,90,kItemPoint,1}},
	{47.0f,{kEnemyZako,0.75f,kMoveSineDown,kShotAimed3Way,90,kItemPoint,1}},


	/*
	====================================================
	60~90秒
	大量杂鱼潮
	====================================================
	*/


	{60.0f,{kEnemyZako,0.10f,kMoveDown,kShotAimed,60,kItemPowerSmall,1}},
	{60.0f,{kEnemyZako,0.20f,kMoveDown,kShotAimed,60,kItemPowerSmall,1}},
	{60.0f,{kEnemyZako,0.30f,kMoveDown,kShotAimed,60,kItemPowerSmall,1}},

	{61.0f,{kEnemyZako,0.70f,kMoveDown,kShotAimed,60,kItemPowerSmall,1}},
	{61.0f,{kEnemyZako,0.80f,kMoveDown,kShotAimed,60,kItemPowerSmall,1}},
	{61.0f,{kEnemyZako,0.90f,kMoveDown,kShotAimed,60,kItemPowerSmall,1}},


	{68.0f,{kEnemyZako,0.15f,kMoveSineDown,kShotAimed3Way,100,kItemPoint,1}},
	{68.0f,{kEnemyZako,0.35f,kMoveSineDown,kShotAimed3Way,100,kItemPoint,1}},
	{68.0f,{kEnemyZako,0.65f,kMoveSineDown,kShotAimed3Way,100,kItemPoint,1}},
	{68.0f,{kEnemyZako,0.85f,kMoveSineDown,kShotAimed3Way,100,kItemPoint,1}},


	/*
	====================================================
	90~120秒
	双线压力
	====================================================
	*/


	{90.0f,
	{kEnemyMid,
	0.30f,
	kMoveDownStopLeave,
	kShotSpiral,
	1800,
	kItemPowerBig,
	3}},


	{92.0f,
	{kEnemyMid,
	0.70f,
	kMoveDownStopLeave,
	kShotRing,
	1600,
	kItemPowerBig,
	3}},


	{95.0f,{kEnemyZako,0.10f,kMoveCurveRight,kShotAimed,100,kItemPoint,1}},
	{95.0f,{kEnemyZako,0.90f,kMoveCurveLeft,kShotAimed,100,kItemPoint,1}},

	{98.0f,{kEnemyZako,0.20f,kMoveSineDown,kShotAimed3Way,120,kItemPoint,1}},
	{98.0f,{kEnemyZako,0.40f,kMoveSineDown,kShotAimed3Way,120,kItemPoint,1}},
	{98.0f,{kEnemyZako,0.60f,kMoveSineDown,kShotAimed3Way,120,kItemPoint,1}},
	{98.0f,{kEnemyZako,0.80f,kMoveSineDown,kShotAimed3Way,120,kItemPoint,1}},


	/*
	====================================================
	120~150秒
	Boss前最终测试
	====================================================
	*/


	{120.0f,{kEnemyZako,0.10f,kMoveCurveRight,kShotRing,150,kItemPoint,1}},
	{120.0f,{kEnemyZako,0.30f,kMoveCurveRight,kShotRing,150,kItemPoint,1}},
	{120.0f,{kEnemyZako,0.70f,kMoveCurveLeft,kShotRing,150,kItemPoint,1}},
	{120.0f,{kEnemyZako,0.90f,kMoveCurveLeft,kShotRing,150,kItemPoint,1}},


	{130.0f,
	{kEnemyMid,
	0.50f,
	kMoveDownStopLeave,
	kShotSpiral,
	2500,
	kItemPowerBig,
	5}},


	{140.0f,{kEnemyZako,0.20f,kMoveSineDown,kShotAimed3Way,180,kItemPoint,1}},
	{140.0f,{kEnemyZako,0.40f,kMoveSineDown,kShotAimed3Way,180,kItemPoint,1}},
	{140.0f,{kEnemyZako,0.60f,kMoveSineDown,kShotAimed3Way,180,kItemPoint,1}},
	{140.0f,{kEnemyZako,0.80f,kMoveSineDown,kShotAimed3Way,180,kItemPoint,1}},


};

// 第二关
static const StageEvent kStage2[]{
	{  2.0f, { kEnemyZako, 0.20f, kMoveSineDown,     kShotAimed,     10, kItemPowerSmall, 1 } },
	{  2.3f, { kEnemyZako, 0.80f, kMoveSineDown,     kShotAimed,     10, kItemPowerSmall, 1 } },
	{  2.6f, { kEnemyZako, 0.35f, kMoveSineDown,     kShotAimed,     10, kItemPowerSmall, 1 } },
	{  2.9f, { kEnemyZako, 0.65f, kMoveSineDown,     kShotAimed,     10, kItemPowerSmall, 1 } },
	{  8.0f, { kEnemyMid,  0.50f, kMoveDownStopLeave, kShotSpiral,  350, kItemPowerBig, 1 } },
	{ 14.0f, { kEnemyZako, 0.10f, kMoveCurveRight,   kShotAimed3Way, 12, kItemPoint, 1 } },
	{ 14.0f, { kEnemyZako, 0.90f, kMoveCurveLeft,    kShotAimed3Way, 12, kItemPoint, 1 } },
	{ 15.0f, { kEnemyZako, 0.10f, kMoveCurveRight,   kShotAimed3Way, 12, kItemPoint, 1 } },
	{ 15.0f, { kEnemyZako, 0.90f, kMoveCurveLeft,    kShotAimed3Way, 12, kItemPoint, 1 } },
	{ 22.0f, { kEnemyMid,  0.30f, kMoveDownStopLeave, kShotRing,    380, kItemPowerBig, 1 } },
	{ 24.0f, { kEnemyMid,  0.70f, kMoveDownStopLeave, kShotRing,    380, kItemPoint, 3 } },
};

// 第三关
static const StageEvent kStage3[]{
	{  2.0f, { kEnemyZako, 0.50f, kMoveDown,          kShotRing,      14, kItemPowerSmall, 1 } },
	{  4.0f, { kEnemyZako, 0.25f, kMoveSineDown,      kShotAimed3Way, 14, kItemPowerSmall, 1 } },
	{  4.0f, { kEnemyZako, 0.75f, kMoveSineDown,      kShotAimed3Way, 14, kItemPowerSmall, 1 } },
	{ 10.0f, { kEnemyMid,  0.35f, kMoveDownStopLeave, kShotSpiral,   420, kItemPowerBig, 1 } },
	{ 10.0f, { kEnemyMid,  0.65f, kMoveDownStopLeave, kShotSpiral,   420, kItemPowerBig, 1 } },
	{ 20.0f, { kEnemyZako, 0.15f, kMoveCurveRight,    kShotAimed,     14, kItemPoint, 1 } },
	{ 20.5f, { kEnemyZako, 0.85f, kMoveCurveLeft,     kShotAimed,     14, kItemPoint, 1 } },
	{ 21.0f, { kEnemyZako, 0.15f, kMoveCurveRight,    kShotAimed,     14, kItemPoint, 1 } },
	{ 21.5f, { kEnemyZako, 0.85f, kMoveCurveLeft,     kShotAimed,     14, kItemPoint, 1 } },
	{ 28.0f, { kEnemyMid,  0.50f, kMoveDownStopLeave, kShotRing,     500, kItemLife, 1 } },  // 决战前送 1up
};

//=========================关卡脚本结束=========================

//每一关的脚本登记处
struct StageScript {
	const StageEvent* events;
	int count;
};

static const StageScript kScripts[]{
	/*{kPatternTest, static_cast<int>(sizeof(kPatternTest) / sizeof(kPatternTest[0]))},*/
	{ kStage1, static_cast<int>(sizeof(kStage1) / sizeof(kStage1[0])) },
	{ kStage2, static_cast<int>(sizeof(kStage2) / sizeof(kStage2[0])) },
	{ kStage3, static_cast<int>(sizeof(kStage3) / sizeof(kStage3[0])) },
	//数组总字节数 ÷ 一个元素的字节数 = 元素个数
};

static int g_StageNumber{ 1 };
static float g_Time{ 0.0f };
static int g_NextEvent{ 0 };//时刻表游标，下一行执行第几条

void Stage_Start(int stage_number) {
	g_StageNumber = stage_number;
	g_Time = 0.0f;
	g_NextEvent = 0;

#ifdef _DEBUG
	g_Time = 150.0f;    // 调试时间
#endif
}

void Stage_Update(float delta_time)
{
	g_Time += delta_time;
	const StageScript& script = kScripts[g_StageNumber - 1];;
	//拿到stage1 这个script是有关卡事件和事件数

	//用while 因为到点的行全部执行
	while (g_NextEvent < script.count &&
		script.events[g_NextEvent].time <= g_Time) {
		//还有没执行的行，没执行完 且 时间到了
		GameEnemy_Create(script.events[g_NextEvent].desc);
		//这里desc装的就是create里的各参数
		++g_NextEvent;
	}
}

bool Stage_AllSpawned() {
	const StageScript& script = kScripts[g_StageNumber - 1];;
	return g_NextEvent >= script.count;
}

int   Stage_GetNumber() { return g_StageNumber; }
float Stage_GetTime() { return g_Time; }
