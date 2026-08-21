#include "music_banner.h" 
#include "font.h" 
#include "sprite.h"
#include "textureManager.h"
#include "direct3d.h"
#include <DirectXMath.h>
#include <algorithm> 

using namespace DirectX;


namespace {
	struct Banner 
	{
		const wchar_t* title{ nullptr }; 
		const wchar_t* author{ nullptr }; 
		float timer{ 0.0f };
		bool active{ false };
		// false 时不更新也不绘制
	};

	Banner g_Current{};// 正在进入或停留的新信息
	Banner g_Outgoing{}; // 切曲时向右飞出的旧信息
	int g_WhiteTexture{ TEXTURE_INVALID_ID }; 

	constexpr float kEnterSeconds{ 0.52f }; // 新条飞入用时
	constexpr float kExitSeconds{ 0.42f };  // 旧条飞出用时
	constexpr float kStartX{ -760.0f };     // 新条起点在屏幕左侧外
	constexpr float kHoldX{ 990.0f };       // 进入后停在右侧 HUD 上方
	constexpr float kY{ 30.0f };            // 信息条顶部 Y
	constexpr float kWidth{ 760.0f };       // 信息条宽度
	constexpr float kHeight{ 82.0f };       // 信息条高度

	float EaseOutCubic(float t)
	{
		t = std::clamp(t, 0.0f, 1.0f);  // 进度只能在 0~1
		const float inv = 1.0f - t;     // 计算剩余进度
		return 1.0f - inv * inv * inv;  // 开始快、接近终点时减速
	}

	float EaseInCubic(float t)
	{
		t = std::clamp(t, 0.0f, 1.0f);
		return t * t * t;
	}

	void DrawBanner(const Banner& banner, float x, float alpha)
	{
		if (!banner.active) return;

		Sprite_Draw(
			g_WhiteTexture,x, kY,kWidth, kHeight,
			XMFLOAT4{ 0.035f, 0.035f, 0.09f, 0.90f * alpha });
		// 第一层：深色总底板

		Sprite_Draw(g_WhiteTexture,x, kY,7.0f, kHeight,
			XMFLOAT4{ 0.85f, 0.45f, 1.0f, alpha });

		Font_Draw(
			L"MUSIC",x + 28.0f, kY + 10.0f,18.0f,
			XMFLOAT4{ 0.65f, 0.68f, 0.86f, alpha });

		Font_Draw(banner.title ? banner.title : L"",x + 120.0f, kY + 7.0f,28.0f,
			XMFLOAT4{ 1.0f, 0.96f, 1.0f, alpha });
		//当前曲名，留空则空

		Font_Draw( banner.author ? banner.author : L"", x + 122.0f, kY + 45.0f,20.0f,
			XMFLOAT4{ 0.72f, 0.75f, 0.9f, alpha });
	}
}

	void MusicBanner_Initialize()
	{
		g_WhiteTexture = Texture_Load(L"Assets/Images/white.png");
		g_Current = Banner{}; 
		g_Outgoing = Banner{}; 
	}

	void MusicBanner_Finalize()
	{
		Texture_Release(g_WhiteTexture);
		g_WhiteTexture = TEXTURE_INVALID_ID;
		g_Current = Banner{};
		g_Outgoing = Banner{};
	}

	void MusicBanner_Show(const wchar_t* title, const wchar_t* author)
	{
		if (g_Current.active) {        // 已有曲目信息正在显示
			g_Outgoing = g_Current;    // 复制为独立的退场状态
			g_Outgoing.timer = 0.0f;   // 退场动画从 0 秒开始
		}

		g_Current.title = title;
		g_Current.author = author;
		g_Current.timer = 0.0f; 
		g_Current.active = true; 
	}

	void MusicBanner_Clear()
	{
		g_Current = Banner{};
		g_Outgoing = Banner{}; 
	}

	void MusicBanner_Update(float delta_time)
	{
		if (g_Current.active && g_Current.timer < kEnterSeconds) { 
			//有未完成入场就推进
			g_Current.timer = std::min( g_Current.timer + delta_time,kEnterSeconds);
		}

		if (g_Outgoing.active) {
			g_Outgoing.timer += delta_time;  
			if (g_Outgoing.timer >= kExitSeconds) { 
				g_Outgoing = Banner{};
				//飞出完成就清空
			}
		}
	}

	void MusicBanner_Draw()
	{
		//旧条
		if (g_Outgoing.active) { 
			const float t = g_Outgoing.timer / kExitSeconds; // 退场 0~1 进度
			const float eased = EaseInCubic(t);          // 越离开越快
			const float x = kHoldX + (SCREEN_WIDTH + 40.0f - kHoldX) * eased;  // 移到屏幕右侧外
			DrawBanner(g_Outgoing, x, 1.0f - t);         // 同时逐渐透明
		}

		//入场新条
		if (g_Current.active) { 
			const float t = g_Current.timer / kEnterSeconds; // 入场 0~1 进度
			const float eased = EaseOutCubic(t);         // 接近终点时减速
			const float x = kStartX + (kHoldX - kStartX) * eased;
			DrawBanner(g_Current, x, t);                 // 入场时逐渐显现
		}
	}
