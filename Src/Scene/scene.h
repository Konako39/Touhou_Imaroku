#pragma once

//=========================================================
// scene.h —— 场景管理（标题 / 游戏 / 暂停 之间切换）
//=========================================================
void Scene_Initialize();
void Scene_Finalize();
void Scene_Update(float delta_time);
void Scene_Draw();

// 场景编号（用枚举比魔法数字清晰）
enum Scene
{
	kTitle,   // 标题画面
	kGame,    // 正式玩的场景
	kResult,  // 结果画面
	kPause,    // 暂停画面
	kCg,
};

// 登记“下一帧要切到哪个场景”（不会立刻切，等 Scene_Change）
void Scene_SetNextScene(Scene scene);

