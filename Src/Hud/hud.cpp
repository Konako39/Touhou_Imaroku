//============================================
// 仪表盘 HUD
//============================================
#include "hud.h"
#include "playfield.h"
#include "player.h"
#include "score.h"
#include "font.h"
#include "sprite.h"
#include "textureManager.h"
#include <DirectXMath.h>
#include <algorithm>
#include <cstdio>
#include "card_system.h"

using namespace DirectX;

static int g_TexWhite{ TEXTURE_INVALID_ID };

static const char* kSaveFile = "save.dat";
//存档

// ---- 面板布局常量：改数字 = 改排版 ----
static constexpr float kPanelX = 980.0f;    // 所有行统一左边距
static constexpr float kLineH = 44.0f;     // 行高
static constexpr float kPanelY = 120.0f;    // 首行 Y
static constexpr float kLabelH = 26.0f;     // 标签字高
static constexpr float kNumH = 30.0f;     // 数字字高

// 本局最高分
static long long g_HiScore{ 100000 };

// 关卡标题演出
static const wchar_t* g_TitleNo{ nullptr };
static const wchar_t* g_TitleName{ nullptr };
static float g_TitleTimer{ 0.0f };

static constexpr float kTitleTotal = 4.0f; 
// 总时长：1 秒入 + 2 秒停 + 1 秒出

static void LoadHiScore();
static void SaveHiScore();

void Hud_Initialize()
{
	LoadHiScore();
	g_TexWhite = Texture_Load(L"Assets/Images/white.png");
	g_TitleTimer = 0.0f;
	g_TitleNo = g_TitleName = nullptr;
}

void Hud_Finalize()
{
	SaveHiScore();
	Texture_Release(g_TexWhite);
	g_TexWhite = TEXTURE_INVALID_ID;
}

void Hud_ShowStageTitle(const wchar_t* stage_no, const wchar_t* stage_name)
{
	g_TitleNo = stage_no;
	g_TitleName = stage_name;
	g_TitleTimer = kTitleTotal;      // 一按下，倒计时开始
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
static void DrawStars(float x, float y, int count, const XMFLOAT4& color)
{
	for (int i = 0; i < count && i < 8; ++i) {   // i < 8封顶，防止残机爆多时画出屏幕
		Sprite_Draw(g_TexWhite, x + i * 26.0f, y, 18.0f, 18.0f, color);
	}
}

static void DrawAbilityBar(float x, float y, float width, float progress)
// 能力条外观
{
	const float p = std::clamp(progress, 0.0f, 1.0f);
	// 坏数值不能画出面板

	Sprite_Draw(g_TexWhite, x, y, width, 7.0f,
		XMFLOAT4{ 0.20f, 0.18f, 0.28f, 1.0f }); // 深色底槽
	Sprite_Draw(g_TexWhite, x, y, width * p, 7.0f,
		XMFLOAT4{ 0.72f, 0.42f, 1.0f, 1.0f }); // 紫色当前进度
}


void Hud_Draw()
{
	const XMFLOAT4 label{ 0.7f, 0.7f, 0.85f, 1.0f };   // 标签：偏灰偏蓝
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
	DrawStars(kPanelX + 180.0f, y + 4.0f, GamePlayer_GetLives(),
		XMFLOAT4{ 1.0f, 0.45f, 0.55f, 1.0f });// 粉红星
	y += kLineH;
	Font_Draw(L"Bomb", kPanelX, y, kLabelH, label);
	DrawStars(kPanelX + 180.0f, y + 4.0f, GamePlayer_GetBombs(),
		XMFLOAT4{ 0.45f, 0.9f, 0.5f, 1.0f });// 绿星
	y += kLineH * 1.5f;

	// p 数字和条
	Font_Draw(L"Power", kPanelX, y, kLabelH, label);
	Font_DrawNumber(GamePlayer_GetPower(), 3, kPanelX + 180.0f, y, kNumH, value);
	Font_Draw(L"/400", kPanelX + 240.0f, y, kLabelH, label);
	y += kLineH * 0.8f;
	const float pw = std::min(GamePlayer_GetPower() / 400.0f, 1.0f);
	// 比例封顶 1.0
	Sprite_Draw(g_TexWhite, kPanelX, y, 300.0f, 8.0f,
		XMFLOAT4{ 0.25f, 0.2f, 0.3f, 1.0f });  // 底槽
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
	Font_Draw(L"ACTIVE CARD", kPanelX, y, 22.0f, XMFLOAT4{ 0.85f, 0.65f, 1.0f, 1.0f }); // 分组标题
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

	// 关卡标题演出（画在弹幕区中央，浮于一切之上
	if (g_TitleTimer > 0.0f && g_TitleNo && g_TitleName) {
		const float t = kTitleTotal - g_TitleTimer;   // 已播秒数（0 → 4）

		float a = 1.0f;
		if (t < 1.0f)      a = t;                     // 前 1 秒：0 → 1 淡入
		else if (t > 3.0f) a = (kTitleTotal - t);     // 后 1 秒：1 → 0 淡出
		// 中间a保持2秒的1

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
