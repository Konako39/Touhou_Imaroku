#pragma once

//=============================================================================
// animationFlip —— 序列帧（Sprite Sheet）动画池
// 谁调用：
//   Application_Initialize → FlipAnimation_Initialize
//   GameExplosion_Create   → FlipBookAnimation_Create
//   GameExplosion_Update   → FlipBookAnimation_Update / IsFinished
//   GameExplosion_Draw     → FlipBookAnimation_Draw
//=============================================================================

void FlipAnimation_Initialize();
void FlipAnimation_Finalize();

// 创建一条动画，返回 animation_id（失败返回 -1）
// pattern_*：切图格子信息；pattern_update_time：每帧停留秒数
int FlipBookAnimation_Create(
	int texture_id,
	int pattern_width,
	int pattern_height,
	int pattern_count,
	int pattern_column_count_max,
	float pattern_update_time,
	int pattern_row_offset = 0);

void FlipBookAnimation_Destroy(int animation_id);
void FlipBookAnimation_Update(float delta_time);
bool FlipBookAnimation_IsFinished(int animation_id);

void FlipBookAnimation_Draw(
	int animation_id,
	float x, float y,
	float sizeX, float sizeY);
