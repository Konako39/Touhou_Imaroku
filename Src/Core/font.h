#pragma once
#include<DirectXmath.h>

//----------------------------------------------
//font GDI动态文字渲染，纹理缓存后通过Sprite绘制
//----------------------------------------------

bool Font_Initialize();
void Font_Finalize();

void Font_Draw(const wchar_t* text, float x, float y,
	float height_px, const DirectX::XMFLOAT4& color);

//文字显示宽度 居中或者右对齐
float Font_MeasureWidth(const wchar_t* text, float height_px);

//画整数 HUD分数用
void Font_DrawNumber(long long value, int min_digits, float x, float y,
	float digit_height, const DirectX::XMFLOAT4& color);