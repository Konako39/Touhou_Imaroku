#pragma once
#include <DirectXMath.h>
#include "collision.h"

//=============================================================================
// 自机：方向键移动 / Shift 低速+集中 / Z 射击 / 火力分级
//=============================================================================

void GamePlayer_Initialize(float startX, float startY);
void GamePlayer_Finalize();
void GamePlayer_Update(float delta_time);
void GamePlayer_UpdateMovementOnly(float delta_time); // 时停中仅响应移动/低速
void GamePlayer_Draw();

DirectX::XMFLOAT2 GamePlayer_GetCenter(); // 机体中心
CollisionCircle   GamePlayer_GetHitbox(); // 判定点圆（被弹判定用，比贴图小许多）
bool GamePlayer_IsFocus();                // 是否处于低速模式

int  GamePlayer_GetPower();               // 火力
void GamePlayer_AddPower(int amount);     // 加/减火力

bool GamePlayer_IsAlive();
bool GamePlayer_IsInvincible();
bool GamePlayer_IsBombing();
bool GamePlayer_IsGameOver();
int  GamePlayer_GetLives();
int  GamePlayer_GetBombs();
void GamePlayer_AddLife(int n);
void GamePlayer_AddBomb(int n);
void GamePlayer_Kill();

void GamePlayer_SetFireEnabled(bool enabled);

void GamePlayer_ResetRun();      // 新开一局：状态全回默认
void GamePlayer_ContinueRun();   // Continue：残机/B回满 P保留

bool GamePlayer_CurrentBombKeepsCapture(); // 免费 Bomb 持续期间返回 true

int GamePlayer_GetPowerMax();	// 返回火力上限
