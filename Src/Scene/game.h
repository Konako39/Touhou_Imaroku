#pragma once
// 游戏正式游玩场景
void Game_Initialize();
void Game_Finalize();
void Game_Update(float delta_time);
void Game_Draw();

// 当前这局游戏已经跑了多少秒（敌人运动会用到）
float Game_GetAccumulatedTime();

void Game_RequestNewRun();
