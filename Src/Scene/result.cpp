//======================================
// result.cpp 全破画面 
//======================================
#include "result.h"
#include "scene.h"
#include "score.h"
#include "font.h"
#include "sprite.h"
#include "textureManager.h"
#include "direct3d.h"
#include "input_keyboard.h"
#include <DirectXMath.h>
#include "sound.h"
#include <cmath>  
#include "cg_scene.h"

static int g_TexWhite{ TEXTURE_INVALID_ID };
static float g_Timer{ 0.0f };

void Result_Initialize()
{
	g_TexWhite = Texture_Load(L"Assets/Images/white.png");
	g_Timer = 0.0f;
	Sound_StopBGM();   // 结束不放bgm
}

void Result_Finalize()
{
	Texture_Release(g_TexWhite);
	g_TexWhite = TEXTURE_INVALID_ID;
}

void Result_Update(float delta_time)
{
	g_Timer += delta_time;
	// 2秒内不接受输入，防止结算时的 Z 连打误触
	if (g_Timer > 2.0f && InputKeyboard_IsTrigger(KK_Z)) {
		Cg_Request(kCgEnding);
		// 进入结局CG
		Scene_SetNextScene(kCg);
	}
}

void Result_Draw()
{
	using DirectX::XMFLOAT4;
	Sprite_Draw(
		// 第一层：深色全屏背景
		g_TexWhite, 0.0f, 0.0f,SCREEN_WIDTH, SCREEN_HEIGHT,
		XMFLOAT4{ 0.035f, 0.025f, 0.09f, 1.0f });

	const float glow =0.08f + 0.04f * sinf(g_Timer * 1.6f);
	Sprite_Draw(
		// 第二层：低透明度紫色辉光
		g_TexWhite, 0.0f, 0.0f,SCREEN_WIDTH, SCREEN_HEIGHT,
		XMFLOAT4{ 0.20f, 0.12f, 0.35f, glow });

	const float cx = SCREEN_WIDTH * 0.5f;// 窗口水平中心
	const float panel_x = cx - 350.0f;
	const float panel_y = 250.0f;
	Sprite_Draw(
		g_TexWhite, panel_x, panel_y,700.0f, 470.0f,
		XMFLOAT4{ 0.07f, 0.055f, 0.14f, 0.94f });
	//画出Panel

	const float title_y =310.0f + sinf(g_Timer * 1.8f) * 5.0f;
	Font_Draw(
		L"ALL CLEAR!", cx - 165.0f, title_y, 64.0f,
		XMFLOAT4{ 1.0f, 0.9f, 0.35f, 1.0f });

	Font_Draw(
		L"スコア", panel_x + 95.0f, 460.0f, 34.0f,
		XMFLOAT4{ 0.72f, 0.76f, 0.94f, 1.0f });
	Font_DrawNumber(
		Score_Get(), 9, panel_x + 365.0f, 462.0f, 38.0f,
		XMFLOAT4{ 1.0f, 1.0f, 1.0f, 1.0f });

	Font_Draw(
		L"グレイズ", panel_x + 95.0f, 525.0f, 34.0f,
		XMFLOAT4{ 0.72f, 0.76f, 0.94f, 1.0f });
	Font_DrawNumber(
		Score_GetGraze(), 1, panel_x + 365.0f, 527.0f, 38.0f,
		XMFLOAT4{ 1.0f, 1.0f, 1.0f, 1.0f });

	if (g_Timer > 2.0f) {// 两秒后才显示返回提示
		const float alpha =0.65f + 0.25f * sinf(g_Timer * 4.0f);
		Font_Draw(L"Z  タイトルへ", cx - 105.0f, 650.0f, 28.0f,XMFLOAT4{ 1.0f, 1.0f, 1.0f, alpha });
	
	}
}