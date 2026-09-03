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
#include "settings.h" 
#include <DirectXMath.h>
#include <algorithm> 
#include <cmath> 
#include <cstdio>
#include <cwchar> 
#include "cg_scene.h"

using namespace DirectX; 

// 标题内部数据
namespace {
	enum TitlePage {
		kTitleMain,
		kTitleOptions,
	};
	int g_TitleTexture{ TEXTURE_INVALID_ID };
	int g_WhiteTexture{ TEXTURE_INVALID_ID }; 
	int g_TitleLogoTexture{ TEXTURE_INVALID_ID };
	TitlePage g_Page{ kTitleMain }; // 进入标题默认显示主菜单
	int g_MainCursor{ 0 };          // 主菜单当前行
	int g_OptionsCursor{ 0 };       // Options 当前行
	float g_TitleTime{ 0.0f };      // 动画累计时间
	long long g_TitleHiScore{ 100000 };

	constexpr int kMainItemCount{ 3 };    // 主菜单共有三项
	constexpr int kOptionsItemCount{ 6 };  // 设置页面五项设置加一项 BACK
	constexpr float kMenuX{ 220.0f };      // 菜单文字起始 X
	constexpr float kMenuY{ 650.0f };      // 主菜单第一行 Y
	constexpr float kMenuW{ 500.0f };      // 选中底板基准宽度
	constexpr float kRowH{ 58.0f };        // 相邻菜单行的垂直间距

	void LoadTitleHiScore()
	{
		g_TitleHiScore = 000000;
		FILE* fp = nullptr;
		if (fopen_s(&fp, "save.dat", "r") != 0 || !fp) return;
		long long value = 0;
		if (fscanf_s(fp, "%lld", &value) == 1 && value > 0) {
			g_TitleHiScore = value;
		}
		fclose(fp);
	}

	int WrapCursor(int value, int count) // 把光标限制为首尾循环
	{
		if (value < 0) return count - 1; 
		if (value >= count) return 0;
		return value;
	}

	void PlayCursorSound() // 集中管理菜单移动音效
	{
		Sfx_Play(kSfxOk, 0.35f); 
	}

	void DrawSelectedRow(float y)
		// 绘制某一行的选中背景
	{
		const float bob = sinf(g_TitleTime * 5.0f) * 4.0f;
		//时间驱动往返

		Sprite_Draw(
			g_WhiteTexture,
			kMenuX - 18.0f + bob,
			y - 7.0f,
			kMenuW - 24.0f,
			50.0f,// 覆盖一行文字高度
			XMFLOAT4{ 0.46f, 0.035f, 0.060f, 0.82f });
		// 暗红色半透明选中底板

		Font_Draw(
			L"▶",
			kMenuX - 54.0f + bob,
			y,
			30.0f,
			XMFLOAT4{ 1.0f, 0.9f, 0.45f, 1.0f });
		// 明亮金色
	}

	void DrawMainRow(const wchar_t* text, int index)
	{
		const bool selected = g_MainCursor == index; // 这一行是否被选中
		const float y = kMenuY + index * kRowH;      // 用行号计算垂直位置
		if (selected) DrawSelectedRow(y);            // 选中时先画底板与箭头

		const float bob = selected                   // 未选中项不移动
			? sinf(g_TitleTime * 5.0f) * 4.0f         // 选中项左右浮动
			: 0.0f;                                   // 普通项保持稳定
		const float pulse = selected                 // 只有选中项做字号呼吸 接下来的同理
			? 1.5f + 1.5f * sinf(g_TitleTime * 4.0f)
			: 0.0f;
		const XMFLOAT4 color = selected 
			? XMFLOAT4{ 1.0f, 0.95f, 0.62f, 1.0f }
		: XMFLOAT4{ 0.72f, 0.74f, 0.86f, 0.92f }; 

		Font_Draw(  
			text, kMenuX + bob,  y,  
			36.0f + pulse,
			color); 
	}

	void DrawOptionRow(const wchar_t* label, const wchar_t* value, int index) 
	{
		const bool selected = g_OptionsCursor == index;
		const float y =  kMenuY - 85.0f + index * kRowH;
		if (selected) DrawSelectedRow(y); 
		//复用上方底板

		const float bob = selected ? sinf(g_TitleTime * 5.0f) * 4.0f : 0.0f;
		const XMFLOAT4 label_color = selected ? XMFLOAT4{ 1.0f, 0.95f, 0.62f, 1.0f }: XMFLOAT4{ 0.72f, 0.74f, 0.86f, 0.92f };

		Font_Draw(
			label, kMenuX + bob, y, 30.0f, label_color);
		if (value) {
			Font_Draw(
				value, kMenuX + 360.0f + bob, y, 28.0f,
				XMFLOAT4{ 0.96f, 0.82f, 0.84f, 1.0f });
		}
	}



}



void Title_Initialize()
{
	g_TitleTexture = Texture_Load(L"Assets/Images/Title.png");
	g_WhiteTexture = Texture_Load(L"Assets/Images/White.png");
	g_TitleLogoTexture = Texture_Load(L"Assets/Images/logo.png");

	g_Page = kTitleMain; // 进入的时候默认title
	g_MainCursor = 0;	 // 默认选中第一个
	g_OptionsCursor = 0; 
	g_TitleTime = 0.0f;
	LoadTitleHiScore();

	//放标题曲
	Sound_PlayBGM(L"Assets/Sounds/bgm_title.wav");
}

void Title_Finalize()
{
	// 离开标题场景时把图释放掉，避免占显存
	Texture_Release(g_TitleTexture);
	Texture_Release(g_WhiteTexture);
	Texture_Release(g_TitleLogoTexture);
	g_TitleTexture = TEXTURE_INVALID_ID;
	g_WhiteTexture = TEXTURE_INVALID_ID;
	g_TitleLogoTexture = TEXTURE_INVALID_ID;
}

void Title_Update(float delta_time)
{
	g_TitleTime += delta_time;

	const bool up = InputKeyboard_IsTrigger(KK_UP);
	const bool down = InputKeyboard_IsTrigger(KK_DOWN);
	const bool ok = InputKeyboard_IsTrigger(KK_Z) || InputKeyboard_IsTrigger(KK_ENTER);
	const bool left = InputKeyboard_IsTrigger(KK_LEFT);
	const bool right = InputKeyboard_IsTrigger(KK_RIGHT);
	const bool cancel = InputKeyboard_IsTrigger(KK_X);

	if (g_Page == kTitleMain) {
		if (up || down) { 
			g_MainCursor += down ? 1 : -1;               // 下加一，上减一
			g_MainCursor = WrapCursor(g_MainCursor, kMainItemCount);
			//限制光标首尾
			PlayCursorSound();
		}
	
		if (!ok) return; // 没确认就结束本帧输入

		if (g_MainCursor == 0) { // GAME START
			Sfx_Play(kSfxOk); 
			Cg_Request(kCgOpening);
			Scene_SetNextScene(kCg);
		}
		else if (g_MainCursor == 1) {  // OPTIONS
			g_Page = kTitleOptions; 
			g_OptionsCursor = 0; // 从第一项设置开始
			PlayCursorSound();
		}
		else { // QUIT
			PostQuitMessage(0); 
			// windows结束窗口
		}
		return;
		// 上面是主菜单逻辑
	}

	// 这里开始是设置页逻辑，就两页就直接写在这里了

	if (up || down) {
		g_OptionsCursor += down ? 1 : -1;
		g_OptionsCursor = WrapCursor(g_OptionsCursor, kOptionsItemCount);
		PlayCursorSound();
	}

	Settings& settings = Settings_Edit(); 
	// 获得设置的引用 直接修改全局设置实例

	const int direction = right ? 1 : (left ? -1 : 0);

	//音量
	if (g_OptionsCursor == 0 && (direction != 0 || ok)) {
		const float step = direction < 0 ? -0.1f: 0.1f; // 10%的幅度来改 
		settings.master_volume = std::clamp( settings.master_volume + step, 0.0f, 1.0f);
		Sound_SetMasterVolume(settings.master_volume);
		//立刻应用到音量里，并且下方播放cursor音效
		PlayCursorSound();
	}
	//闪光强度
	else if (g_OptionsCursor == 1 && (direction != 0 || ok)) {
		const float step = direction < 0 ? -0.1f : 0.1f;
		settings.flash_strenght = std::clamp(settings.flash_strenght + step, 0.0f, 1.0f);
		PlayCursorSound();
	}
	//弹幕对比度
	else if (g_OptionsCursor == 2 && (direction != 0 || ok)) {
		settings.high_contrast_bullets = !settings.high_contrast_bullets;
		PlayCursorSound();
	}
	//自动射击模式
	else if (g_OptionsCursor == 3  && (direction != 0 || ok)) {
		settings.auto_fire = !settings.auto_fire;
		PlayCursorSound();
	}
	//低速按键模式
	else if (g_OptionsCursor == 4 && (direction != 0 || ok)) {
		settings.focus_toggle = !settings.focus_toggle;
		PlayCursorSound(); 
	}
	else if (g_OptionsCursor == 5 && ok) {
		Settings_Save();	 // 立即把修改写入文件
		g_Page = kTitleMain; // 回到主菜单
		PlayCursorSound();
	}
	if (cancel) { 
		Settings_Save();    // 返回前保存当前修改
		g_Page = kTitleMain; // 恢复主菜单页
		PlayCursorSound(); 
	}

}

void Title_Draw()
{
	const XMUINT2 source = Texture_GetSize(g_TitleTexture);
	const float screen_aspect = static_cast<float>(SCREEN_WIDTH) / static_cast<float>(SCREEN_HEIGHT);
	//计算出当前窗口宽高比

	float crop_w = static_cast<float>(source.x) * 0.92f;
	float crop_h = crop_w / screen_aspect;  // 按屏幕比例反求裁剪高度
	if (crop_h > static_cast<float>(source.y) * 0.92f) { // 高度超过可用范围
		crop_h = static_cast<float>(source.y) * 0.92f;	// 改由源图高度限制
		crop_w = crop_h * screen_aspect;				// 再按屏幕比例反求宽度

	}

	const float free_x = static_cast<float>(source.x) - crop_w;
	const float free_y = static_cast<float>(source.y) - crop_h;
	//横向纵向还有多少可移动像素

	const int crop_x = static_cast<int>(free_x * 0.5f
		+ sinf(g_TitleTime * 0.18f) * free_x * 0.32f);
	const int crop_y = static_cast<int>( free_y * 0.5f 
		+ cosf(g_TitleTime * 0.14f) * free_y * 0.28f);
	//缓慢上下左右漂移

	Sprite_Draw( // 把取景框内容画满窗口
		g_TitleTexture,
		0.0f, 0.0f,
		SCREEN_WIDTH, SCREEN_HEIGHT, 
		crop_x, crop_y,           // 源图裁剪起点
		static_cast<int>(crop_w), // 源图裁剪宽度
		static_cast<int>(crop_h));

	Sprite_Draw( g_WhiteTexture,0.0f, 0.0f,
		SCREEN_WIDTH, SCREEN_HEIGHT, 
		XMFLOAT4{ 0.14f, 0.018f, 0.028f, 0.18f });
	// 暗红色背景遮罩

	const float title_float =sinf(g_TitleTime * 1.3f) * 6.0f;
	//标题文字上下浮动
	//Font_Draw( 
	//	L"GAME TITLE",170.0f, 170.0f + title_float,72.0f,
	//	XMFLOAT4{ 1.0f, 0.96f, 1.0f, 0.96f });

	Sprite_Draw(
		g_TitleLogoTexture,
		150.0f, 170.0f,
		920, 300, 
		XMFLOAT4{ 1.0f, 1.0f, 1.0f, 1.0f }
	);

	//标题文字

	//Panel
	const float panel_y = g_Page == kTitleMain? kMenuY - 30.0f: kMenuY - 125.0f; 
	const float panel_h = g_Page == kTitleMain 
		? 220.0f	//主菜单三行
		: 390.0f;	//设置页面六行
	Sprite_Draw(// 绘制菜单总底板
		g_WhiteTexture,   
		kMenuX - 78.0f, panel_y,
		kMenuW + 80.0f, panel_h,
		XMFLOAT4{ 0.10f, 0.012f, 0.022f, 0.72f });

	//==============
	//菜单行
	//===============

	if (g_Page == kTitleMain) { 
		DrawMainRow(L"GAME START", 0);
		DrawMainRow(L"OPTIONS", 1); 
		DrawMainRow(L"QUIT", 2);

		constexpr float kHiScorePanelY{ kMenuY + 208.0f };
		Sprite_Draw(
			g_WhiteTexture,
			kMenuX - 78.0f, kHiScorePanelY,
			kMenuW + 80.0f, 68.0f,
			XMFLOAT4{ 0.10f, 0.012f, 0.022f, 0.72f });
		Font_Draw(L"HiScore :", kMenuX - 30.0f, kHiScorePanelY + 18.0f,
			30.0f, XMFLOAT4{ 0.96f, 0.82f, 0.84f, 1.0f });
		Font_DrawNumber(g_TitleHiScore, 9,
			kMenuX + 210.0f, kHiScorePanelY + 17.0f,
			32.0f, XMFLOAT4{ 1.0f, 0.95f, 0.62f, 1.0f });

		constexpr float kTutorialPanelY{ kHiScorePanelY + 68.0f };
		constexpr float kTutorialPanelW{ kMenuW + 380.0f };
		constexpr float kTutorialPanelH{ 104.0f };
		constexpr float kTutorialFontH{ 25.0f };
		constexpr float kTutorialTextY{ kTutorialPanelY + 14.0f };
		constexpr float kTutorialLineH{ 40.0f };
		Sprite_Draw(
			g_WhiteTexture,
			kMenuX - 78.0f, kTutorialPanelY,
			kTutorialPanelW, kTutorialPanelH,
			XMFLOAT4{ 0.10f, 0.012f, 0.022f, 0.72f });
		Font_Draw(L"操作説明：移動:WASD 低速移動:Shift 攻撃:J Bomb:K 特殊スキル:L  ",
			kMenuX - 30.0f, kTutorialTextY,
			kTutorialFontH, XMFLOAT4{ 0.96f, 0.82f, 0.84f, 1.0f });
		Font_Draw(L"操作説明：移動:↑↓←→ 低速移動:Shift 攻撃:Z Bomb:X 特殊スキル:C ",
			kMenuX - 30.0f, kTutorialTextY + kTutorialLineH,
			kTutorialFontH, XMFLOAT4{ 0.96f, 0.82f, 0.84f, 1.0f });

		return;
	}

	const Settings& settings = Settings_Get();
	wchar_t master_text[16]{}; 
	wchar_t flash_text[16]{}; 

	swprintf_s( master_text, L"%d%%",
		static_cast<int>(settings.master_volume * 100.0f + 0.5f));
	swprintf_s(flash_text, L"%d%%",
		static_cast<int>(settings.flash_strenght * 100.0f + 0.5f));
	//转换为百分比

	DrawOptionRow(L"MASTER VOLUME", master_text, 0); 
	DrawOptionRow(L"FLASH", flash_text, 1); 
	DrawOptionRow( L"BULLET CONTRAST",
		settings.high_contrast_bullets ? L"ON" : L"OFF", 2);
	DrawOptionRow(L"AUTO FIRE",
		settings.auto_fire ? L"ON" : L"OFF", 3);
	DrawOptionRow(L"FOCUS TOGGLE",
		settings.focus_toggle ? L"ON" : L"OFF", 4);
	DrawOptionRow(L"BACK", nullptr, 5);
}
