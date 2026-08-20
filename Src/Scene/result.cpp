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
		Scene_SetNextScene(kTitle);
	}
}

void Result_Draw()
{
	using DirectX::XMFLOAT4;
	Sprite_Draw(g_TexWhite, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT,
		XMFLOAT4{ 0.05f, 0.04f, 0.10f, 1.0f });   // 深色全屏底

	const float cx = SCREEN_WIDTH * 0.5f;
	Font_Draw(L"ALL CLEAR!", cx - 160.0f, 300.0f, 64.0f,
		XMFLOAT4{ 1.0f, 0.9f, 0.3f, 1.0f });
	Font_Draw(L"スコア", cx - 220.0f, 450.0f, 36.0f,
		XMFLOAT4{ 0.8f, 0.8f, 1.0f, 1.0f });
	Font_DrawNumber(Score_Get(), 9, cx + 10.0f, 452.0f, 38.0f,
		XMFLOAT4{ 1, 1, 1, 1 });
	Font_Draw(L"グレイズ", cx - 220.0f, 510.0f, 36.0f,
		XMFLOAT4{ 0.8f, 0.8f, 1.0f, 1.0f });
	Font_DrawNumber(Score_GetGraze(), 1, cx + 10.0f, 512.0f, 38.0f,
		XMFLOAT4{ 1, 1, 1, 1 });

	if (g_Timer > 1.0f) {
		Font_Draw(L"Press Z", cx - 60.0f, 650.0f, 28.0f,
			XMFLOAT4{ 1.0f, 1.0f, 1.0f, 0.7f });
	}
}