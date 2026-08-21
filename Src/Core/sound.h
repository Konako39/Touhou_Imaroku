#pragma once

//================
// XAudio2 封装
//================

bool Sound_Initialize();
void Sound_Finalize();

// 预加载一个 WAV 音效（失败返回 -1）
int Sound_LoadSE(const wchar_t* wav_file);

void Sound_PlayBGM(const wchar_t* wav_file, float volume = 0.6f);
// 从曲首播放
void Sound_PlaySE(int se_id, float volume = 1.0f);

void Sound_StopBGM();
// 销毁

void Sound_PauseBGM();
// 停止推进，但保留播放游标
void Sound_ResumeBGM();
// 从暂停游标继续

void Sound_SetMasterVolume(float volume);
// 立即修改总输出音量