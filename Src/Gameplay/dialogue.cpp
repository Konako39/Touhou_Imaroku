//===================
//对话状态机
//===================

#include "dialogue.h"
#include "playfield.h"
#include "font.h"
#include "sprite.h"
#include "textureManager.h"
#include "input_keyboard.h"
#include <DirectXMath.h>
#include <cmath>     // fmodf
#include "sfx.h"

using namespace DirectX;

enum TalkState {
	kTalkIdle,
	kTalkFadeIn,
	kTalkLine,
	kTalkFadeOut
};

static constexpr int kPortraitMax = 8; //每一侧最多8张差分
static constexpr float kFadeTime = 0.4f;     // 立绘淡入/淡出秒数
static constexpr float kPortraitW = 682.0f;   // 立绘显示宽
static constexpr float kPortraitH = 967.0f;   // 立绘显示高
static constexpr float kBoxH = 150.0f;   // 对话框高度

static TalkState g_State{ kTalkIdle };
static float g_Timer{ 0.0f };
static const DialogueScript* g_Script{ nullptr };
static int g_LineIndex{ 0 };

static int g_LeftTex[kPortraitMax];
static int g_RightTex[kPortraitMax];
static int g_LeftCount{ 0 }, g_RightCount{ 0 };
static int g_LeftFace{ 0 }, g_RightFace{ 0 };   // 当前表情下标
static int g_TexWhite{ TEXTURE_INVALID_ID };

static void UnloadPortraits()
{
	for (int i = 0;i < g_LeftCount;++i) Texture_Release(g_LeftTex[i]);
	for (int i = 0;i < g_RightCount;++i) Texture_Release(g_RightTex[i]);
	g_LeftCount = g_RightCount = 0;

	if (g_TexWhite != TEXTURE_INVALID_ID) {
		Texture_Release(g_TexWhite);// 对话模块归还自己的白图引用
		g_TexWhite = TEXTURE_INVALID_ID;// 清掉失效编号
	}
	//清理两侧立绘和对话框
}

void Dialogue_Start(const DialogueScript* script)
{
	g_Script = script;
	g_LineIndex = 0;
	g_LeftFace = g_RightFace = 0;    // 都从 0 号表情开始
	g_State = kTalkFadeIn;
	g_Timer = 0.0f;

	// 加载立绘。防止数组越界
	g_LeftCount = script->left_count < kPortraitMax ? script->left_count : kPortraitMax;
	for (int i = 0; i < g_LeftCount; ++i) g_LeftTex[i] = Texture_Load(script->left_files[i]);

	g_RightCount = script->right_count < kPortraitMax ? script->right_count : kPortraitMax;
	for (int i = 0; i < g_RightCount; ++i) g_RightTex[i] = Texture_Load(script->right_files[i]);

	g_TexWhite = Texture_Load(L"Assets/Images/white.png");
}

bool Dialogue_IsActive() { return g_State != kTalkIdle; }

//结束释放
void Dialogue_ForceEnd()
{
	if (g_State == kTalkIdle) return;    // 已经结束了，别重复释放
	UnloadPortraits();
	g_State = kTalkIdle;
	g_Script = nullptr;
}

//对话更新
void Dialogue_Update(float delta_time)
{
	if (g_State == kTalkIdle) return;
	g_Timer += delta_time;

	switch (g_State) {

	case kTalkFadeIn:
		if (g_Timer >= kFadeTime) {
			g_State = kTalkLine;
			g_Timer = 0.0f;
			// 应用第一句的表情
			const DialogueLine& l = g_Script->lines[0];
			(l.side == kSideLeft ? g_LeftFace : g_RightFace) = l.portrait;
			//  三目运算返回引用，所以可以直接给它赋值
		}
		break;

	case kTalkLine:
		if (InputKeyboard_IsTrigger(KK_Z)) {
			Sfx_Play(kSfxOk, 0.6f);
			++g_LineIndex;
			if (g_LineIndex >= g_Script->line_count) {
				g_State = kTalkFadeOut;          // 说完了
				g_Timer = 0.0f;
			}
			else {//进入这里 每次增加说话的line
				const DialogueLine& l = g_Script->lines[g_LineIndex];
				(l.side == kSideLeft ? g_LeftFace : g_RightFace) = l.portrait;
			}
		}
		break;

	case kTalkFadeOut:
		if (g_Timer >= kFadeTime) {
			Dialogue_ForceEnd();     // 释放立绘、回到 Idle
		}
		break;

	default: break;
	}

}


//-----------------------------------------------------------------------------
// 画一侧立绘：alpha=渐变，slide=入场滑动量，lit=是否正在说话
//-----------------------------------------------------------------------------
static void DrawPortrait(bool left, int texId, float alpha, float slide, bool lit)
{
	if (texId == TEXTURE_INVALID_ID) return;    // 这一侧没人

	const float bottomY = PLAYFIELD_BOTTOM;   // 立绘脚踩对话框顶

	// 左侧从左滑入，右侧从右滑入（slide: 1 = 还在门外 → 0 = 就位）
	const float x = left
		? PLAYFIELD_LEFT - 160.0f - slide * 200.0f              // 左：往左退 200px
		: PLAYFIELD_RIGHT - kPortraitW + 200.0f + slide * 200.0f; // 右：往右退 200px

	// 说话方全亮；沉默方暗成灰
	const float c = lit ? 1.0f : 0.45f;

	Sprite_Draw(texId, x, bottomY - kPortraitH/1.3, kPortraitW, kPortraitH,
		XMFLOAT4{ c, c, c, alpha });
	//           整体变暗
}

void Dialogue_Draw()
{
	if (g_State == kTalkIdle) return;

	// ---- 入场/退场进度 alpha 与滑动量 ----
	float alpha = 1.0f, slide = 0.0f;
	if (g_State == kTalkFadeIn) { alpha = g_Timer / kFadeTime;        slide = 1.0f - alpha; }//alpha=0~1 side=1~0
	if (g_State == kTalkFadeOut) { alpha = 1.0f - g_Timer / kFadeTime; slide = 1.0f - alpha; }//反之
	//   两种情况的 slide 都是 1-alpha：淡入时从远到近，淡出时从近到远

	const DialogueLine* line = (g_State == kTalkLine && g_LineIndex < g_Script->line_count)
		? &g_Script->lines[g_LineIndex] : nullptr;
	//如果在说话且对话句数合法 才返回对应句

	const bool leftTalking = line ? (line->side == kSideLeft) : true;

	// ---- 立绘（沉默方先画，说话方后画 = 盖在上面）----
	const int lt = g_LeftCount > 0 ? g_LeftTex[g_LeftFace] : TEXTURE_INVALID_ID;
	const int rt = g_RightCount > 0 ? g_RightTex[g_RightFace] : TEXTURE_INVALID_ID;
	if (leftTalking) {
		DrawPortrait(false, rt, alpha, slide, false);   // 右边沉默，先画
		DrawPortrait(true, lt, alpha, slide, true);    // 左边说话，后画（压在上层）
	}
	else {
		DrawPortrait(true, lt, alpha, slide, false);
		DrawPortrait(false, rt, alpha, slide, true);
	}

	// ---- 对话框：弹幕区底部半透明黑条 + 顶部一条亮线 ----
	const float boxY = PLAYFIELD_BOTTOM - kBoxH;
	Sprite_Draw(g_TexWhite, PLAYFIELD_LEFT, boxY, PLAYFIELD_WIDTH, kBoxH,
		XMFLOAT4{ 0.0f, 0.0f, 0.0f, 0.75f * alpha });      // 半透明黑底
	Sprite_Draw(g_TexWhite, PLAYFIELD_LEFT, boxY, PLAYFIELD_WIDTH, 2.0f,
		XMFLOAT4{ 0.9f, 0.85f, 1.0f, 0.9f * alpha });      // 顶边 2px 亮线（提升质感）

	// ---- 名字与台词 ----
	if (line) {
		const float textX = PLAYFIELD_LEFT + 30.0f;

		if (line->name) {
			// 名牌颜色：左红右蓝（灵梦红 和 其他的蓝色）
			const XMFLOAT4 nameColor = leftTalking
				? XMFLOAT4{ 1.0f,  0.5f, 0.5f, alpha }
			: XMFLOAT4{ 0.55f, 0.7f, 1.0f, alpha };
			Font_Draw(line->name, textX, boxY + 14.0f, 30.0f, nameColor);
		}

		Font_Draw(line->text, textX, boxY + 62.0f, 34.0f,
			XMFLOAT4{ 1.0f, 1.0f, 1.0f, alpha });

		// 右下角闪烁的推进提示
		if (fmodf(g_Timer, 0.8f) < 0.5f) {
			Font_Draw(L"▼", PLAYFIELD_RIGHT - 50.0f, boxY + kBoxH - 42.0f, 26.0f,
				XMFLOAT4{ 1.0f, 1.0f, 1.0f, 0.8f * alpha });
		}
	}
}