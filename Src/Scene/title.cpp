//===========================
// title.cpp —— 标题画面
//===========================
#include "title.h"
#include "textureManager.h"
#include "sprite.h"
#include "direct3d.h"
#include "input_keyboard.h"
#include "scene.h"
#include "game.h"
#include "sound.h"
#include "sfx.h"
#include "font.h"

// 标题背景图在纹理管理器里的编号（-1 表示无效）
static int g_TextureTitleBgId{ TEXTURE_INVALID_ID };
static int g_Cursor{ 0 };

void Title_Initialize()
{
	// 从磁盘加载标题图，得到一个 texture_id，后面画图用这个 id
	g_TextureTitleBgId = Texture_Load(L"Assets/Images/Title.png");

	//放标题曲
	Sound_PlayBGM(L"Assets/Sounds/bgm_title.wav");
}

void Title_Finalize()
{
	// 离开标题场景时把图释放掉，避免占显存
	Texture_Release(g_TextureTitleBgId);
	g_TextureTitleBgId = TEXTURE_INVALID_ID;
}

void Title_Update(float)
{
	if (InputKeyboard_IsTrigger(KK_UP) || InputKeyboard_IsTrigger(KK_DOWN)) {
		g_Cursor = 1 - g_Cursor;
		Sfx_Play(kSfxOk, 0.4f);
	}
	if (InputKeyboard_IsTrigger(KK_Z)) {
		if (g_Cursor == 0) {
			Sfx_Play(kSfxOk);
			Game_RequestNewRun();// 宣告新的一局
			Scene_SetNextScene(kGame);
		}
		else {
			PostQuitMessage(0);// 退出
		}
	}
}

void Title_Draw()
{
	// 把背景图拉伸到整个屏幕（SCREEN_WIDTH × SCREEN_HEIGHT）
	Sprite_Draw(g_TextureTitleBgId, 0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT);
	

	const DirectX::XMFLOAT4 on{ 1.0f, 0.9f, 0.4f, 1.0f };
	const DirectX::XMFLOAT4 off{ 0.75f, 0.75f, 0.85f, 1.0f };
	Font_Draw(L"Game Start", SCREEN_WIDTH * 0.5f - 90.0f, 760.0f, 36.0f,
		g_Cursor == 0 ? on : off);
	Font_Draw(L"Quit", SCREEN_WIDTH * 0.5f - 40.0f, 820.0f, 36.0f,
		g_Cursor == 1 ? on : off);
}
