//============================================
// 仪表盘 HUD
//============================================
#include "hud.h"
#include "playfield.h"
#include "player.h"
#include "score.h"
#include "font.h"
#include "sprite.h"
#include "direct3d.h"
#include "textureManager.h"
#include <DirectXMath.h>
#include <algorithm>
#include <cstdio>
#include "card_system.h"

using namespace DirectX;

static int g_TexWhite{ TEXTURE_INVALID_ID };
static int g_TexPlayerStar{ TEXTURE_INVALID_ID };
static int g_TexBombStar{ TEXTURE_INVALID_ID };
static int g_TexLogo{ TEXTURE_INVALID_ID };

static const char* kSaveFile = "save.dat";
//存档

// ---- 面板布局常量：改数字 = 改排版 ----
static constexpr float kPanelX = 980.0f;    // 所有行统一左边距
static constexpr float kLineH = 44.0f;     // 行高
static constexpr float kPanelY = 120.0f;    // 首行 Y
static constexpr float kLabelH = 26.0f;     // 标签字高
static constexpr float kNumH = 30.0f;     // 数字字高

// 本局最高分
static long long g_HiScore{ 000000 };

// 关卡标题演出
static const wchar_t* g_TitleNo{ nullptr };
static const wchar_t* g_TitleName{ nullptr };
static float g_TitleTimer{ 0.0f };
static float g_TitleTotal{ 4.0f };

static void LoadHiScore();
static void SaveHiScore();

void Hud_Initialize()
{
	LoadHiScore();
	g_TexWhite = Texture_Load(L"Assets/Images/white.png");
	g_TexPlayerStar = Texture_Load(L"Assets/Images/Hud/player_star.png");
	g_TexBombStar = Texture_Load(L"Assets/Images/Hud/bomb_star.png");
	g_TexLogo = Texture_Load(L"Assets/Images/logo.png");
	g_TitleTimer = 0.0f;
	g_TitleNo = g_TitleName = nullptr;
}

void Hud_Finalize()
{
	SaveHiScore();
	Texture_Release(g_TexWhite);
	Texture_Release(g_TexPlayerStar);
	Texture_Release(g_TexBombStar);
	Texture_Release(g_TexLogo);
	g_TexWhite = TEXTURE_INVALID_ID;
	g_TexPlayerStar = TEXTURE_INVALID_ID;
	g_TexBombStar = TEXTURE_INVALID_ID;
	g_TexLogo = TEXTURE_INVALID_ID;
}

void Hud_ShowStageTitle(const wchar_t* stage_no, const wchar_t* stage_name,
	float duration)
{
	g_TitleNo = stage_no;
	g_TitleName = stage_name;
	g_TitleTotal = duration > 2.0f ? duration : 2.0f;
	g_TitleTimer = g_TitleTotal;      // 一按下，倒计时开始
}

void Hud_Update(float delta_time)
{
	if (g_TitleTimer > 0.0f) g_TitleTimer -= delta_time;

	// 最高分实时刷新
	if (Score_Get() > g_HiScore) g_HiScore = Score_Get();
}

//-----------------------------------------------------------------------------
// 残机/Bomb 计数 各种辅助函数
//-----------------------------------------------------------------------------
static void DrawStars(int texture_id, float x, float y, int count)
{
	for (int i = 0; i < count && i < 8; ++i) {   // i < 8封顶，防止残机爆多时画出屏幕
		Sprite_Draw(texture_id, x + i * 38.0f, y, 32.0f, 32.0f);
	}
}

static void DrawAbilityBar(float x, float y, float width, float progress)
// 能力条外观
{
	const float p = std::clamp(progress, 0.0f, 1.0f);
	// 坏数值不能画出面板

	Sprite_Draw(g_TexWhite, x, y, width, 7.0f,
		XMFLOAT4{ 0.18f, 0.025f, 0.035f, 1.0f }); // 暗红底槽
	Sprite_Draw(g_TexWhite, x, y, width * p, 7.0f,
		XMFLOAT4{ 0.62f, 0.08f, 0.12f, 1.0f }); // 暗红当前进度
}


void Hud_Draw()
{
	// 只覆盖右侧 HUD 区域，不改变弹幕区与关卡背景。
	Sprite_Draw(g_TexWhite, PLAYFIELD_RIGHT, 0.0f,
		SCREEN_WIDTH - PLAYFIELD_RIGHT, SCREEN_HEIGHT,
		XMFLOAT4{ 0.0f, 0.0f, 0.0f, 1.0f });

	const XMFLOAT4 label{ 0.68f, 0.24f, 0.28f, 1.0f };  // 标签：暗红
	const XMFLOAT4 value{ 1.0f, 1.0f, 1.0f, 1.0f };    // 数值：纯白
	float y = kPanelY;     // 用一个游标 y，逐行往下推

	// 最高分数和分数
	Font_Draw(L"HiScore", kPanelX, y, kLabelH, label);
	Font_DrawNumber(g_HiScore, 9, kPanelX + 180.0f, y, kNumH, value);
	// 补零到 9 位
	y += kLineH;
	Font_Draw(L"Score", kPanelX, y, kLabelH, label);
	Font_DrawNumber(Score_Get(), 9, kPanelX + 180.0f, y, kNumH, value);
	y += kLineH * 1.5f; // 空半行，分组，下面画残机和B

	// 残机和b
	Font_Draw(L"Player", kPanelX, y, kLabelH, label);
	DrawStars(g_TexPlayerStar, kPanelX + 180.0f, y + 4.0f,
		GamePlayer_GetLives());// 红色五角星
	y += kLineH;
	Font_Draw(L"Bomb", kPanelX, y, kLabelH, label);
	DrawStars(g_TexBombStar, kPanelX + 180.0f, y + 4.0f,
		GamePlayer_GetBombs());// 绿色五角星
	y += kLineH * 1.5f;

	// p 数字和条
	const int power_max = GamePlayer_GetPowerMax();
	Font_Draw(L"Power", kPanelX, y, kLabelH, label);

	Font_DrawNumber(GamePlayer_GetPower(), 3, kPanelX + 180.0f, y, kNumH, value);
	// 获取当前火力上限

	Font_Draw(L"/", kPanelX + 240.0f, y, kLabelH, label);
	Font_DrawNumber(power_max, 3, kPanelX + 260.0f, y, kNumH, value);
	// 画火力数值
	const float pw = std::clamp(GamePlayer_GetPower() / static_cast<float>(power_max), 0.0f, 1.0f);
	// 防止这个火力条比例超了

	y += kLineH * 0.8f;
	Sprite_Draw(g_TexWhite, kPanelX, y, 300.0f, 8.0f,
		XMFLOAT4{ 0.20f, 0.025f, 0.035f, 1.0f }); // 暗红底槽
	Sprite_Draw(g_TexWhite, kPanelX, y, 300.0f * pw, 8.0f,
		XMFLOAT4{ 1.0f, 0.55f, 0.25f, 1.0f }); // 当前火力
	y += kLineH;

	// 擦弹
	Font_Draw(L"Graze", kPanelX, y, kLabelH, label);
	Font_DrawNumber(Score_GetGraze(), 1, kPanelX + 180.0f, y, kNumH, value);

	// 卡片区域
	y += kLineH * 1.35f; 
	Font_Draw(L"Cards", kPanelX, y, kLabelH, label);
	// 未抽卡片数量
	Font_DrawNumber(Card_GetPendingCount(), 1, kPanelX + 180.0f, y, kNumH, value);
	// 给已激活卡片列表留出起点
	y += kLineH * 1.15f;
	Font_Draw(L"ACTIVE CARD", kPanelX, y, 22.0f,
		XMFLOAT4{ 0.72f, 0.16f, 0.22f, 1.0f }); // 暗红分组标题
	y += 34.0f; // 标题与第一行名称分开

	if (Card_Has(kCardMiniHakkero) && Card_GetProgress(kCardMiniHakkero) >= 1.0f) {
		Font_Draw(L"C : 八卦炉", kPanelX + 520.0f, kPanelY + 410.0f, 24.0f,
			XMFLOAT4{ 1.0f, 0.85f, 0.35f, 1.0f });
		// 八卦炉提示
	}

	for (int i = 0; i < kCardCount; ++i) { 
		const CardId id = static_cast<CardId>(i);
		// 没获得的卡不占 HUD 高度
		if (!Card_Has(id)) continue; 
		Font_Draw(Card_GetDefinition(id).name, kPanelX + 12.0f, y, 22.0f, value);
		
			// 是否需要状态条
		if (Card_GetDefinition(id).has_progress) {
			DrawAbilityBar(kPanelX + 300.0f, y + 10.0f, 180.0f, Card_GetProgress(id));
		}
		y += 30.0f;
	}

	// 透明 Logo 固定在整个窗口右下角，保持原图 3:1 比例。
	constexpr float kLogoWidth{ 600.0f };
	constexpr float kLogoHeight{ 200.0f };
	constexpr float kLogoMargin{ 24.0f };
	if (g_TexLogo != TEXTURE_INVALID_ID) {
		Sprite_Draw(g_TexLogo,
			SCREEN_WIDTH - kLogoWidth - kLogoMargin,
			SCREEN_HEIGHT - kLogoHeight - kLogoMargin,
			kLogoWidth, kLogoHeight);
	}

	// 关卡标题演出（画在弹幕区中央，浮于一切之上
	if (g_TitleTimer > 0.0f && g_TitleNo && g_TitleName) {
		const float t = g_TitleTotal - g_TitleTimer;

		float a = 1.0f;
		if (t < 1.0f)      a = t;                     // 前 1 秒：0 → 1 淡入
		else if (t > g_TitleTotal - 1.0f) a = g_TitleTotal - t;
		// 中间保持完全显示，最后 1 秒淡出

		const float cx = PLAYFIELD_CENTER_X;
		const float noW = Font_MeasureWidth(g_TitleNo, 30.0f);
		const float nameW = Font_MeasureWidth(g_TitleName, 46.0f);

		Font_Draw(g_TitleNo, cx - noW * 0.5f, PLAYFIELD_CENTER_Y - 70.0f, 30.0f,
			// 中心 - 半个宽 居中
			XMFLOAT4{ 0.8f, 0.8f, 1.0f, a });
		Font_Draw(g_TitleName, cx - nameW * 0.5f, PLAYFIELD_CENTER_Y - 26.0f, 46.0f,
			XMFLOAT4{ 1.0f, 1.0f, 1.0f, a });
	}
}


static void LoadHiScore()
{
	FILE* fp = nullptr;
	if (fopen_s(&fp, kSaveFile, "r") == 0 && fp) {   // "r" = 文本读
		long long v = 0;
		if (fscanf_s(fp, "%lld", &v) == 1 && v > 0) g_HiScore = v;
		// 读到 1 个数   且是正数，才采用 属于很不可靠的存档机制 但够用了
		fclose(fp);
	}
	// 文件不存在，就当作第一次玩 → fopen 失败
}

static void SaveHiScore()
{
	FILE* fp = nullptr;
	if (fopen_s(&fp, kSaveFile, "w") == 0 && fp) {   // "w" = 文本写 覆盖
		fprintf(fp, "%lld\n", g_HiScore);
		fclose(fp);
	}
}
