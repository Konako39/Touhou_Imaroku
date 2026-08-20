#pragma once

//================
// XAudio2 封装
//================

bool Sound_Initialize();
void Sound_Finalize();

// 预加载一个 WAV 音效（失败返回 -1）
int Sound_LoadSE(const wchar_t* wav_file);

// 播放音效（可与自己重叠；volume 0~1）
void Sound_PlaySE(int se_id, float volume = 1.0f);

// 循环播放 BGM 自动停掉上一首
void Sound_PlayBGM(const wchar_t* wav_file, float volume = 0.6f);
void Sound_StopBGM();

void Sound_SetMasterVolume(float volume);