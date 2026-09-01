#pragma once

//--------------------
//滚动背景 两层视差
//--------------------

bool Background_Initialize(const wchar_t* far_file, const wchar_t* near_file);
void Background_Finalize();
void Background_Update(float delta_time);
void Background_Draw();

//滚动速度
void Background_SetScrollSpeed(float far_speed, float near_speed);
void Background_SetFarTint(float red, float green, float blue, float alpha);
void Background_SetNearTint(float red, float green, float blue, float alpha);
