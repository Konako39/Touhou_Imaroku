#pragma once
#include "collision.h"
#include "dialogue.h"


//============================
//boss战 入场演出和战斗血条等
//============================

//弹幕函数 每帧调用 xy代表boss中心 t本阶段已经过秒数 dt帧时长
typedef void (*BossPatternFunc)(float x, float y, float t, float dt);

//一个阶段
struct BossPhase
{
	const wchar_t* spell_name; //阶段名字
	int hp;
	float time_limit;	//此阶段的剩余秒数
	long long capture_bonus; //收卡得分
	BossPatternFunc pattern;	//行为当前数据
};

//BOSS的定义
struct BossDef {
	const wchar_t* name;	//显示名字 显示在血条旁边

	const wchar_t* texture_neutral_file; // 战斗小图：中立
	const wchar_t* texture_left_file;    // 战斗小图：左飞
	const wchar_t* texture_right_file;   // 战斗小图：右飞

	const wchar_t* cutin_file;           // 符卡大立绘
	float size;
	const BossPhase* phases;
	int phase_count;

	const DialogueScript* pre_talk;	//战前对话
	const DialogueScript* post_talk;//战后对话

	int card_drop_count;//掉卡数量
};

void Boss_Start(const BossDef* def);//boss出场 从屏幕外入场
bool Boss_IsActive();
bool Boss_IsFinished();				//BOSS战结束
bool Boss_InBattle();				//正在战斗阶段
void Boss_Update(float delta_time);
void Boss_Draw();
void Boss_DrawOverlay();
//符卡立绘覆盖

CollisionCircle Boss_GetCollision();
void Boss_ApplyDamage(int damage);
void Boss_NotifyPlayerFail();		//玩家是否死亡或者放b，通知，收卡判定用
void Boss_ForceEnd();				//场景退出
bool Boss_TakeBattleStarted();

bool Boss_TakeSpellCaptured();
// 成功收取时领取一次

