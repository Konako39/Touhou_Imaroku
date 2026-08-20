#include "transition.h"
#include "sprite.h"
#include "textureManager.h"
#include "direct3d.h"
#include <DirectXMath.h>

namespace
{
	enum TransitionPhase// 转场当前处于哪一段
	{
		kTransitionIdle,    // 没在转场，场景正常更新
		kTransitionFadeOut, // 淡出
		kTransitionFadeIn,  // 淡入
	};

	TransitionPhase g_Phase{ kTransitionIdle };     // 启动时处于空闲阶段
	TransitionAction g_Action{ nullptr };           // 全黑时要执行的回调

	float g_Alpha{ 0.0f }; // 0=透明，1=全黑
	int g_WhiteTexture{ TEXTURE_INVALID_ID };


	constexpr float kFadeOutSeconds{ 0.30f };// 从透明到全黑所需秒数
	constexpr float kFadeInSeconds{ 0.42f }; // 从全黑到透明所需秒数
}

void Transition_Initialize()
{
	g_WhiteTexture = Texture_Load(L"Assets/Images/white.png");
	g_Phase = kTransitionIdle;// 从空闲状态开始
	g_Action = nullptr;  // 当前没有待执行工作
	g_Alpha = 0.0f;
}

void Transition_Finalize()
{
	Texture_Release(g_WhiteTexture); 
	g_WhiteTexture = TEXTURE_INVALID_ID;
	g_Phase = kTransitionIdle;// 清空转场阶段
	g_Action = nullptr;       // 丢弃未执行回调
	g_Alpha = 0.0f;
}

bool Transition_Start(TransitionAction action)
{
	if (g_Phase != kTransitionIdle) return false;   // 忙时拒绝叠加第二次转场
	if (!action) return false;

	g_Action = action;  // 保存全黑时要调用的函数
	g_Alpha = 0.0f;      // 从完全透明开始
	g_Phase = kTransitionFadeOut; // 下一帧开始淡出
	return true;
}

bool Transition_IsBusy()
{
	return g_Phase != kTransitionIdle;
}

void Transition_Update(float delta_time) 
{
	if (g_Phase == kTransitionFadeOut) {
		g_Alpha += delta_time / kFadeOutSeconds;
		if (g_Alpha >= 1.0f) {
			g_Alpha = 1.0f; // 避免超过合法范围

			// 资源和场景只在完全黑的这一刻切一次。
			TransitionAction action = g_Action;
			// 先把回调复制到局部变量
			g_Action = nullptr;
			// 调用前清空，保证最多执行一次

			if (action) action(); // 真正换场或重装关卡
			g_Phase = kTransitionFadeIn; 
			// 开始露出新场景
		}
	}
	else if (g_Phase == kTransitionFadeIn) {
		// 正在露出新场景
		g_Alpha -= delta_time / kFadeInSeconds;
		if (g_Alpha <= 0.0f) {
			g_Alpha = 0.0f;
			g_Phase = kTransitionIdle;
			// 恢复场景正常更新
		}
	}
}

void Transition_Draw()
{
	if (g_Alpha <= 0.0f) return;
	Sprite_Draw(
		g_WhiteTexture,
		0.0f, 0.0f,
		static_cast<float>(SCREEN_WIDTH),
		static_cast<float>(SCREEN_HEIGHT),
		DirectX::XMFLOAT4{ 0.0f, 0.0f, 0.0f, g_Alpha });
}