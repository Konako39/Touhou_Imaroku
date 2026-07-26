//=============================================================================
// pause.cpp —— 暂停画面
// 谁调用：Scene_*（当前场景是 kPause 时）
//=============================================================================
#include "pause.h"
#include "textureManager.h"
#include "sprite.h"
#include "direct3d.h"
#include "input_keyboard.h"
#include "scene.h"

static int g_TexturePauseBgId{ TEXTURE_INVALID_ID };

void Pause_Initialize()
{
	g_TexturePauseBgId = Texture_Load(L"Assets/Images/Pause.png");
}

void Pause_Finalize()
{
	Texture_Release(g_TexturePauseBgId);
	g_TexturePauseBgId = TEXTURE_INVALID_ID;
}

void Pause_Update(float)
{
	// Enter：从暂停回到游戏场景
	if (InputKeyboard_IsTrigger(KK_ENTER)) {
		Scene_SetNextScene(kGame);
	}
}

void Pause_Draw()
{
	Sprite_Draw(g_TexturePauseBgId, 0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT);
}
