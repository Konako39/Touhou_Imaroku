
//======================
//每关的数据包打包
//======================

#pragma once
#include "dialogue.h"
#include "boss.h"

struct MusicInfo {
	const wchar_t* file;
	const wchar_t* title;
	const wchar_t* author; //作者
};

struct StageInfo
{
	const wchar_t* title_no;      // "第一面"之类的主标题
	const wchar_t* title_name;    // 副标题
	const wchar_t* bg_far;
	const wchar_t* bg_near;		  //背景的两层
	float scroll_far;
	float scroll_near;
	MusicInfo road_music;
	MusicInfo boss_music;
	const DialogueScript* opening;  // 开场对话（可 nullptr）
	const BossDef* boss;
};

static constexpr int kStageCount = 4;//有多少关

const StageInfo* StageData_Get(int stage_number);   // 1 ~ kStageCount
