//=============================================================================
// scene.cpp —— 根据当前场景，把 Initialize/Update/Draw/Finalize 分发给各场景
//=============================================================================
#include "scene.h"
#include "title.h"
#include "game.h"
#include "pause.h"
#include "result.h"
#include "transition.h"
#include "cg_scene.h"

// 当前正在跑的场景 / 登记好的下一个场景（一开始都是标题）
static Scene g_CurrentScene{ kTitle };
static Scene g_NextScene{ kTitle };

static void ApplySceneChange();

void Scene_Initialize()
{
	// 只初始化“当前”场景对应的模块
	switch (g_CurrentScene) {
	case kTitle: Title_Initialize(); break;
	case kGame:  Game_Initialize();  break;
	case kPause: Pause_Initialize(); break;
	case kResult: Result_Initialize(); break;
	case kCg: Cg_Initialize(); break;
	default: break;
	}
}

void Scene_Finalize()
{
	switch (g_CurrentScene) {
	case kTitle: Title_Finalize(); break;
	case kGame:  Game_Finalize();  break;
	case kPause: Pause_Finalize(); break;
	case kResult: Result_Finalize(); break;
	case kCg: Cg_Finalize(); break;
	default: break;
	}
}

void Scene_Update(float delta_time)
{
	switch (g_CurrentScene) {
	case kTitle: Title_Update(delta_time); break;
	case kGame:  Game_Update(delta_time);  break;
	case kPause: Pause_Update(delta_time); break;
	case kResult: Result_Update(delta_time); break;
	case kCg: Cg_Update(delta_time); break;
	default: break;
	}
}

void Scene_Draw()
{
	switch (g_CurrentScene) {
	case kTitle: Title_Draw(); break;
	case kGame:  Game_Draw();  break;
	case kPause: Pause_Draw(); break;
	case kResult: Result_Draw(); break;
	case kCg: Cg_Draw(); break;
	default: break;
	}
}

void Scene_SetNextScene(Scene scene)
{
	if (scene == g_CurrentScene) return;
	if (Transition_IsBusy()) return;

	g_NextScene = scene;
	Transition_Start(ApplySceneChange);
	//这里调用下面那个函数，等action结束后，transition里转场
}

static void ApplySceneChange()
{
	// 此函数只会被 Transition 在全黑时调用一次。
	Scene_Finalize();			   // 先释放旧场景资源
	g_CurrentScene = g_NextScene;  // 再提交待切换场景
	Scene_Initialize();            // 最后初始化新场景资源
}
