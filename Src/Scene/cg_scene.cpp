// ==========================
// CG演出 开头和结尾的
// ==========================

#include "cg_scene.h"
#include "scene.h"
#include "game.h"
#include "dialogue.h"
#include "textureManager.h"
#include "sprite.h"
#include "direct3d.h"
#include "sound.h"

static CgKind g_RequestedKind{ kCgOpening };
static int g_CgTexture{ TEXTURE_INVALID_ID };
static const DialogueLine* g_AppliedCgLine{};
// 记录已经处理过切图开关的台词，防止每帧重复加载同一张图片

// CG 不使用人物立绘；nullptr 名字表示旁白，不显示姓名。
static const DialogueLine kOpeningLines[]{
	// opening_01：神社外、大太阳
	{ kSideLeft, 0, nullptr, L"夏。" },
	{ kSideLeft, 0, nullptr,
		L"盛夏のさなか、暑さは年を追うごとに厳しくなっていた。" },
	{ kSideLeft, 0, nullptr,
		L"博麗神社では、紅白の巫女が暑さに負けて床に倒れ、庭を掃除する気配すらない。" },

		// opening_02：神社内，灵梦躺在地板上
		{ kSideLeft, 0, L"博麗霊夢", L"あつ……",
			L"Assets/Images/CG/opening_02.png" },
		{ kSideLeft, 0, L"博麗霊夢", L"暑いわ！" },
		{ kSideLeft, 0, nullptr, L"夏が暑いのは、いつものこと。けれど――" },
		{ kSideLeft, 0, nullptr,
			L"九月に入っても気温は下がらず、それどころか日に日に上がり続けていた。" },
		{ kSideLeft, 0, L"博麗霊夢", L"今日は何度なの？　四十度？　それとも五十度？" },
		{ kSideLeft, 0, L"博麗霊夢", L"いくらなんでも、この暑さは明らかにおかしいわ。" },
		{ kSideLeft, 0, nullptr,
			L"原因はまだ分からない。だが、この気温そのものが異常の証だった。" },
		{ kSideLeft, 0, nullptr, L"そして――" },

		// opening_03：卡片掉落在地上
		{ kSideLeft, 0, nullptr,
			L"幻想郷では、奇妙なカードまで姿を現し始めていた。",
			L"Assets/Images/CG/opening_03.png" },
		{ kSideLeft, 0, nullptr,
			L"集めれば集めるほど、持ち主は強くなるという。" },
		{ kSideLeft, 0, nullptr,
			L"氷の妖精もカードを集め、この暑さの中を平然と動き回っているらしい。" },
		{ kSideLeft, 0, nullptr, L"それも、カードの力なのだろうか。" },
		{ kSideLeft, 0, L"博麗霊夢", L"こんな暑さの中、出歩きたくはないけど……。" },
		{ kSideLeft, 0, L"博麗霊夢", L"やっぱり異変よね。放っておくわけにはいかないわ。" },
};

static const DialogueLine kEndingLines[]{
	{ kSideLeft, 0, L"博麗霊夢", L"長い夜も、これでおしまい。" },
	{ kSideLeft, 0, L"博麗霊夢", L"朝になったら、お茶でも淹れましょう。",
		L"Assets/Images/CG/ending_02.png" },
	{ kSideLeft, 0, L"博麗霊夢", L"……次の異変までは、少し休ませてほしいわね。" },
};

static const DialogueScript kOpeningScript{
	nullptr, 0,
	nullptr, 0, // CG 不使用立绘
	kOpeningLines, // 台词
	static_cast<int>(sizeof(kOpeningLines) / sizeof(kOpeningLines[0])),
	// 自动计算台词数量
};

static const DialogueScript kEndingScript{
	nullptr, 0,
	nullptr, 0,
	kEndingLines,
	static_cast<int>(sizeof(kEndingLines) / sizeof(kEndingLines[0])),
	// 自动计算台词数量
};

// 获取类型
void Cg_Request(CgKind kind)
{
	g_RequestedKind = kind;
}

// 处理当前台词的切图开关 是否切换cg
static void ApplyCurrentLineCgSwitch()
{
	const DialogueLine* line = Dialogue_GetCurrentLine();
	if (!line || line == g_AppliedCgLine) return;

	g_AppliedCgLine = line;
	if (!line->cg_file) return; 
	// 本句没有开启切图，继续使用上一张

	const int next_texture = Texture_Load(line->cg_file);
	if (next_texture == TEXTURE_INVALID_ID) return;

	if (g_CgTexture != TEXTURE_INVALID_ID) {
		Texture_Release(g_CgTexture);
	}
	g_CgTexture = next_texture;
	// 释放上一张 CG 图，把新图替换上去
}

void Cg_Initialize()
{
	Sound_StopBGM();
	g_AppliedCgLine = nullptr;

	if (g_RequestedKind == kCgOpening) {
		g_CgTexture = Texture_Load(L"Assets/Images/CG/opening_01.png");
		Dialogue_StartCg(&kOpeningScript);
	}
	else {
		g_CgTexture = Texture_Load(L"Assets/Images/CG/ending_01.png");
		Dialogue_StartCg(&kEndingScript);
	}

	ApplyCurrentLineCgSwitch();
}

void Cg_Finalize()
{
	Dialogue_ForceEnd();
	Texture_Release(g_CgTexture);
	g_CgTexture = TEXTURE_INVALID_ID;
	g_AppliedCgLine = nullptr;
}

// 这里会进入新游戏 if（g_RequestedKind == kCgOpening）
void Cg_Update(float delta_time)
{
	Dialogue_Update(delta_time);
	ApplyCurrentLineCgSwitch();
	// 按 Z 推进后，本帧立刻检查新台词是否要求切换 CG
	if (Dialogue_IsActive()) return;

	if (g_RequestedKind == kCgOpening) {
		Game_RequestNewRun();
		Scene_SetNextScene(kGame);
	}
	else {
		Scene_SetNextScene(kTitle);
	}
}

void Cg_Draw()
{
	if (g_CgTexture != TEXTURE_INVALID_ID) {
		Sprite_Draw(g_CgTexture,0.0f, 0.0f,
			static_cast<float>(SCREEN_WIDTH),
			static_cast<float>(SCREEN_HEIGHT));
	}
	Dialogue_Draw();
	// 这里就两句绘制
}