#pragma once
#ifndef SPRITE_H
#define SPRITE_H
#include <DirectXmath.h>

//=============================================================================
// Sprite：画 2D 矩形贴图。重载很多，本质都是指定位置/大小/切图 UV/颜色
//=============================================================================

bool Sprite_Initialize(); // Application_Initialize
void Sprite_Finalize();

// 原图大小画在 (x,y)
void Sprite_Draw(int texture_id, float position_x, float position_y);
void Sprite_Draw(int texture_id, float position_x, float position_y, const DirectX::XMFLOAT4& color);

// 指定显示宽高
void Sprite_Draw(
	int texture_id,
	float position_x, float position_y,
	float width, float height
);
void Sprite_Draw(
	int texture_id,
	float position_x, float position_y,
	float width, float height,
	const DirectX::XMFLOAT4& color
);

// 从大图裁一块（序列帧常用）：texture_x/y/width/height 是原图像素矩形
void Sprite_Draw(
	int texture_id,
	float position_x, float position_y,
	int texture_x, int texture_y,
	int texture_width, int texture_height
);
void Sprite_Draw(
	int texture_id,
	float position_x, float position_y,
	int texture_x, int texture_y,
	int texture_width, int texture_height,
	const DirectX::XMFLOAT4& color
);

void Sprite_Draw(
	int texture_id,
	float position_x, float position_y,
	float width, float height,
	int texture_x, int texture_y,
	int texture_width, int texture_height
);
void Sprite_Draw(
	int texture_id,
	float position_x, float position_y,
	float width, float height,
	int texture_x, int texture_y,
	int texture_width, int texture_height,
	const DirectX::XMFLOAT4& color
);

inline void Sprite_DrawCentered(int id, float cx, float cy, float w, float h);

// 以(center_x, center_y)为中心、旋转 angle_rad(顺时针)画整张图
void Sprite_DrawRotated(
	int texture_id,
	float center_x, float center_y,
	float width, float height,
	float angle_rad,
	const DirectX::XMFLOAT4& color
);

void Sprite_SetDrawOffset(float x, float y); 
// 后续 Sprite 与 Font 统一叠加屏幕偏移
void Sprite_ResetDrawOffset();
// 每帧绘制结束归零

#endif //SPRITE_H
