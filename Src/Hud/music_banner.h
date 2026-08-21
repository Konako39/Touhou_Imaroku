#pragma once

void MusicBanner_Initialize(); 
void MusicBanner_Finalize();
void MusicBanner_Update(float delta_time);
// 推进入场和退场计时
void MusicBanner_Draw();


// 新信息从左侧飞入；已有信息会同时向右飞出。
void MusicBanner_Show(const wchar_t* title,const wchar_t* author); 
void MusicBanner_Clear();