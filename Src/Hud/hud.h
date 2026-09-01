#pragma once

//===============================================
// HUD 右侧仪表盘 + 关卡标题演出
//===============================================

void Hud_Initialize();
void Hud_Finalize();
void Hud_Update(float delta_time);
void Hud_Draw();   // 要在画框之后调用（画在 HUD 区）

// 关卡标题浮现演出
void Hud_ShowStageTitle(const wchar_t* stage_no, const wchar_t* stage_name,
	float duration = 4.0f);
