//=============================================================================
// scene.cpp —— 根据当前场景，把 Initialize/Update/Draw/Finalize 分发给各场景
//=============================================================================
#include "scene.h"
#include "title.h"
#include "game.h"
#include "pause.h"
#include "result.h"

// 当前正在跑的场景 / 登记好的下一个场景（一开始都是标题）
static Scene g_CurrentScene{ kTitle };
static Scene g_NextScene{ kTitle };

void Scene_Initialize()
{
	// 只初始化“当前”场景对应的模块
	switch (g_CurrentScene) {
	case kTitle: Title_Initialize(); break;
	case kGame:  Game_Initialize();  break;
	case kPause: Pause_Initialize(); break;
	case kResult: Result_Initialize(); break;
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
	default: break;
	}
}

void Scene_SetNextScene(Scene scene)
{
	// 只记下来，真正切换在 Scene_Change（Application_Update 开头会调）
	g_NextScene = scene;
}

void Scene_Change()
{
	// 没变化就什么都不做
	if (g_NextScene == g_CurrentScene) {
		return;
	}
	// 先拆旧场景资源，再装新场景
	Scene_Finalize();
	g_CurrentScene = g_NextScene;
	Scene_Initialize();
}
