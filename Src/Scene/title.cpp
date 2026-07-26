//=============================================================================
// title.cpp —— 标题画面
// 谁调用：Scene_Initialize / Update / Draw / Finalize（当前场景是 kTitle 时）
//=============================================================================
#include "title.h"
#include "textureManager.h"
#include "sprite.h"
#include "direct3d.h"
#include "input_keyboard.h"
#include "scene.h"

// 标题背景图在纹理管理器里的编号（-1 表示无效）
static int g_TextureTitleBgId{ TEXTURE_INVALID_ID };

void Title_Initialize()
{
	// 从磁盘加载标题图，得到一个 texture_id，后面画图用这个 id
	g_TextureTitleBgId = Texture_Load(L"Assets/Images/Title.png");
}

void Title_Finalize()
{
	// 离开标题场景时把图释放掉，避免占显存
	Texture_Release(g_TextureTitleBgId);
	g_TextureTitleBgId = TEXTURE_INVALID_ID;
}

void Title_Update(float)
{
	// IsTrigger：只在“刚按下”的那一帧为 true（按住不算）
	if (InputKeyboard_IsTrigger(KK_SPACE)) {
		Scene_SetNextScene(kGame); // 下一帧 Application_Update 开头会切到游戏
	}
}

void Title_Draw()
{
	// 把背景图拉伸到整个屏幕（SCREEN_WIDTH × SCREEN_HEIGHT）
	Sprite_Draw(g_TextureTitleBgId, 0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT);
}
