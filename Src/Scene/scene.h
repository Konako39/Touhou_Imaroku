#pragma once

//=============================================================================
// scene.h —— 场景管理（标题 / 游戏 / 暂停 之间切换）
//
// 谁调用：
//   Application_Initialize → Scene_Initialize
//   Application_Update     → Scene_Change + Scene_Update
//   Application_Draw       → Scene_Draw
//   Application_Finalize   → Scene_Finalize
//
// 游戏内怎么切场景：
//   任意地方调用 Scene_SetNextScene(kGame)
//   下一帧开头 Scene_Change() 会 Finalize 旧场景再 Initialize 新场景
//=============================================================================

void Scene_Initialize();
void Scene_Finalize();
void Scene_Update(float delta_time);
void Scene_Draw();

// 场景编号（用枚举比魔法数字清晰）
enum Scene
{
	kTitle,   // 标题画面
	kGame,    // 正式玩的场景
	kResult,  // 结果画面（枚举留着，本工程还没做）
	kPause    // 暂停画面
};

// 登记“下一帧要切到哪个场景”（不会立刻切，等 Scene_Change）
void Scene_SetNextScene(Scene scene);

// 真正执行切换：旧场景 Finalize → 新场景 Initialize
void Scene_Change();
