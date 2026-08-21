//====================
// sound的实现
//====================

#include "sound.h"
#include <Windows.h>
#include <xaudio2.h> //
#include <vector>
#include <cstdio>
#include <algorithm> 

#pragma comment(lib,"xaudio2.lib")
//链 xaudio2 库

//一个wav：
//"fmt " 块 ： 波形的【说明书】：采样率、位深、声道数
//"data" 块 ： 波形【本体】：真正的声音数据（交给 XAudio2 的就是这坨）

static IXAudio2* g_pXAudio2{ nullptr };
static IXAudio2MasteringVoice* g_pMaster{ nullptr };

struct WavData
{
	WAVEFORMATEX format{};              // 说明书（fmt 块）
	std::vector<unsigned char> pcm;     // 波形本体（data 块）
	bool valid{ false };
};

static constexpr int kSeMax = 32;
static WavData g_Se[kSeMax];     // 所有音效常驻内存
static int g_SeCount{ 0 };

// ---- 同时发声的 SE 通道池 对象池 ----
struct SeChannel
{
	IXAudio2SourceVoice* voice{ nullptr };
};
static constexpr int kChannelMax = 24;   // 最多 24 个声音同时响
static SeChannel g_Channels[kChannelMax];

// ---- BGM全局变量 ----
static IXAudio2SourceVoice* g_pBgmVoice{ nullptr };
static WavData g_Bgm;
static bool g_BgmPaused{ false };
//当前暂停还是播放

//=====WAV解析=====
static bool LoadWavFile(const wchar_t* path, WavData& out)
{
	out.valid = false; // 验证前先false
	FILE* fp = nullptr;
	if (_wfopen_s(&fp, path, L"rb") != 0 || !fp) return false;
	// "rb" = 二进制读

	// ---- 读 RIFF 头：12 字节 ----
	char riff[4]{}; unsigned int riffSize{}; char wave[4]{};
	fread(riff, 1, 4, fp);          // "RIFF"
	fread(&riffSize, 4, 1, fp);     // 整个文件大小 - 8
	fread(wave, 1, 4, fp);          // "WAVE"
	if (memcmp(riff, "RIFF", 4) != 0 || memcmp(wave, "WAVE", 4) != 0) {
		fclose(fp); return false;   // 不是 WAV 文件
	}

	// ---- 逐块扫描，找 fmt 和 data ----
	bool gotFmt = false, gotData = false;
	while (!gotFmt || !gotData) {
		char id[4]{}; unsigned int size{};
		if (fread(id, 1, 4, fp) != 4) break;      // 读块名，读不到 4 字节 = 文件到头了
		if (fread(&size, 4, 1, fp) != 1) break;   // 读块长度

		if (memcmp(id, "fmt ", 4) == 0) {
			// fmt 块可能比 WAVEFORMATEX 大或小，取两者的小值，多的跳过
			const unsigned int copy = size < sizeof(WAVEFORMATEX) ? size : sizeof(WAVEFORMATEX);
			fread(&out.format, 1, copy, fp);
			if (size > copy) fseek(fp, size - copy, SEEK_CUR);   // 跳过多余部分
			gotFmt = true;
		}
		else if (memcmp(id, "data", 4) == 0) {
			out.pcm.resize(size);                 // 一次性分配整块波形的内存
			fread(out.pcm.data(), 1, size, fp);   // 读进来
			gotData = true;
		}
		else {
			// 不认识的块（LIST、fact 等）：跳过。size 是奇数要补 1 字节对齐
			fseek(fp, size + (size & 1), SEEK_CUR);
		}
	}

	fclose(fp);
	// 三个条件都满足才算有效：有说明书 + 有波形 + 是 PCM 格式
	out.valid = gotFmt && gotData && out.format.wFormatTag == WAVE_FORMAT_PCM;
	return out.valid;
}

//52 49 46 46 .... .... .... .... 57 41 56 45
//R  I  F  F                       W  A  V  E
//WAV文件格式

bool Sound_Initialize()
{
	if (FAILED(XAudio2Create(&g_pXAudio2, 0))) return false; // 建引擎
	if (FAILED(g_pXAudio2->CreateMasteringVoice(&g_pMaster))) return false; // 建总输出
	g_SeCount = 0;
	return true;
}

void Sound_Finalize()
{
	Sound_StopBGM();
	for (int i = 0; i < kChannelMax; ++i) {          // 销毁所有 SE 通道
		if (g_Channels[i].voice) {
			g_Channels[i].voice->DestroyVoice();
			g_Channels[i].voice = nullptr;
		}
	}
	if (g_pMaster) { g_pMaster->DestroyVoice(); g_pMaster = nullptr; }
	if (g_pXAudio2) { g_pXAudio2->Release();     g_pXAudio2 = nullptr; }
	// 销毁顺序：SourceVoice → MasteringVoice → 引擎
}

int Sound_LoadSE(const wchar_t* wav_file)
{
	if (g_SeCount >= kSeMax) return -1;                       // 池满
	if (!LoadWavFile(wav_file, g_Se[g_SeCount])) return -1;   // 文件缺失 返回 -1
	return g_SeCount++;
}

void Sound_PlaySE(int se_id, float volume)
{
	if (!g_pXAudio2 || se_id < 0 || se_id >= g_SeCount || !g_Se[se_id].valid) return;
	//                    ↑se_id = -1 加载失败的音效就return

	// 找一条空闲通道：没 voice 的，或已播完的
	for (int i = 0; i < kChannelMax; ++i) {
		SeChannel& ch = g_Channels[i];
		if (ch.voice) {
			XAUDIO2_VOICE_STATE st{};
			ch.voice->GetState(&st, XAUDIO2_VOICE_NOSAMPLESPLAYED);
			if (st.BuffersQueued > 0) continue;   // 这条还在响，看下一条
			ch.voice->DestroyVoice();             // 播完了 销毁旧的（不同音效格式不同，不能复用）
			ch.voice = nullptr;
		}
		// 用这条 SE 的格式新建 voice 并提交波形
		if (FAILED(g_pXAudio2->CreateSourceVoice(&ch.voice, &g_Se[se_id].format))) return;
		XAUDIO2_BUFFER buf{};
		buf.AudioBytes = static_cast<UINT32>(g_Se[se_id].pcm.size());
		buf.pAudioData = g_Se[se_id].pcm.data();
		buf.Flags = XAUDIO2_END_OF_STREAM;// 这是完整的一段，播完就停

		ch.voice->SetVolume(volume);
		ch.voice->SubmitSourceBuffer(&buf);
		ch.voice->Start(0);
		return;
	}
	// 24 条全在响的话这声就不播了
}

void Sound_PlayBGM(const wchar_t* wav_file, float volume)
{
	if (!g_pXAudio2) return;
	Sound_StopBGM(); // 先停上一首
	g_BgmPaused = false;
	if (!LoadWavFile(wav_file, g_Bgm)) return; 
	if (FAILED(g_pXAudio2->CreateSourceVoice(&g_pBgmVoice, &g_Bgm.format))) return;

	XAUDIO2_BUFFER buf{};
	buf.AudioBytes = static_cast<UINT32>(g_Bgm.pcm.size());
	buf.pAudioData = g_Bgm.pcm.data();
	buf.LoopCount = XAUDIO2_LOOP_INFINITE;        // 循环

	g_pBgmVoice->SetVolume(volume);
	g_pBgmVoice->SubmitSourceBuffer(&buf);
	g_pBgmVoice->Start(0);
}

void Sound_StopBGM()
{
	if (g_pBgmVoice) {
		g_pBgmVoice->Stop(0);
		g_pBgmVoice->DestroyVoice();
		g_pBgmVoice = nullptr;
	}
	g_Bgm.pcm.clear();       // 释放波形内存
	g_Bgm.valid = false;
	g_BgmPaused = false;
}

void Sound_PauseBGM()
{
	if (!g_pBgmVoice || g_BgmPaused) return;
	// 没曲或已经暂停就不重复操作
	g_pBgmVoice->Stop(0);
	g_BgmPaused = true;// 记下现在允许恢复
}

void Sound_ResumeBGM()
{
	if (!g_pBgmVoice || !g_BgmPaused) return;
	// 只有暂停中的才恢复
	g_pBgmVoice->Start(0);
	g_BgmPaused = false;
}


void Sound_SetMasterVolume(float volume)
{
	if (!g_pMaster) return;

	g_pMaster->SetVolume(std::clamp(volume, 0.0f, 1.0f)); 
	// 一次影响所有子声音
}