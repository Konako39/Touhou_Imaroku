//-------------------------
//背景滚动 wrap采样器+UV偏移
//-------------------------

#include "background.h"
#include "playfield.h"
#include "sprite.h"
#include "textureManager.h"
#include <DirectXMath.h>

using namespace DirectX;

static int g_TexFar{ TEXTURE_INVALID_ID };
static int g_TexNear{ TEXTURE_INVALID_ID };
static float g_ScrollFar { 0.0f };	//累计滚动量
static float g_ScrollNear{ 0.0f };
static float g_SpeedFar{ 180.0f };	//远景快
static float g_SpeedNear{ 400.0f };	//近景快
static XMFLOAT4 g_FarTint{ 0.9f, 0.9f, 0.9f, 1.0f };
static XMFLOAT4 g_NearTint{ 1.0f, 1.0f, 1.0f, 0.5f };


bool Background_Initialize(const wchar_t* far_file, const wchar_t* near_file) {
	g_TexFar = Texture_Load(far_file);
	g_TexNear = Texture_Load(near_file);

	g_ScrollFar = g_ScrollNear = 0.0f; //重置一下 防止换关卡背景滚到中途
	g_FarTint = { 0.9f, 0.9f, 0.9f, 1.0f };
	g_NearTint = { 1.0f, 1.0f, 1.0f, 0.5f };
	return (g_TexNear != TEXTURE_INVALID_ID)&&(g_TexFar !=TEXTURE_INVALID_ID);
}

void Background_Finalize()
{
	Texture_Release(g_TexFar);
	Texture_Release(g_TexNear);   // 传的是 INVALID_ID 也没关系，内部会忽略
	g_TexFar = g_TexNear = TEXTURE_INVALID_ID;
}

void Background_SetScrollSpeed(float far_speed, float near_speed)
{
	g_SpeedFar = far_speed;
	g_SpeedNear = near_speed;
}

void Background_SetFarTint(float red, float green, float blue, float alpha)
{
	g_FarTint = { red, green, blue, alpha };
}

void Background_SetNearTint(float red, float green, float blue, float alpha)
{
	g_NearTint = { red, green, blue, alpha };
}

void Background_Update(float delta_time) {
	g_ScrollFar += g_SpeedFar * delta_time;
	g_ScrollNear += g_SpeedNear * delta_time;

	// 防止跑几小时后 float 精度下降：按大周期取模（1<<20 = 1048576 像素）
	if (g_ScrollFar > 1048576.0f) g_ScrollFar -= 1048576.0f;
	if (g_ScrollNear > 1048576.0f) g_ScrollNear -= 1048576.0f;
	//这坨写的真是

}

static void DrawLayer(int tex, float scroll, const XMFLOAT4 color)
{
	if (tex == TEXTURE_INVALID_ID) return;

	Sprite_Draw(tex,PLAYFIELD_LEFT,PLAYFIELD_TOP, //画到左上角
		PLAYFIELD_WIDTH,PLAYFIELD_HEIGHT,		  //大小就是弹幕区
		0,-static_cast<int>(scroll),			  //x是0，y是向下
		static_cast<int>(PLAYFIELD_WIDTH),		  //取图1：1
		static_cast<int>(PLAYFIELD_HEIGHT),
		color);
}
static void DrawLayerUX(int tex, float scroll,float ux, const XMFLOAT4 color)
{
	if (tex == TEXTURE_INVALID_ID) return;

	Sprite_Draw(tex, PLAYFIELD_LEFT, PLAYFIELD_TOP, 
		PLAYFIELD_WIDTH, PLAYFIELD_HEIGHT,		  
		ux, -static_cast<int>(scroll),			  //x偏移
		static_cast<int>(PLAYFIELD_WIDTH),		  
		static_cast<int>(PLAYFIELD_HEIGHT),
		color);
}
static void DrawLayerSize(int tex, float scroll, float sizex,float sizey,const XMFLOAT4 color)
{
	if (tex == TEXTURE_INVALID_ID) return;

	Sprite_Draw(tex, PLAYFIELD_LEFT, PLAYFIELD_TOP, 
		PLAYFIELD_WIDTH, PLAYFIELD_HEIGHT,		  
		0, -static_cast<int>(scroll),			  
		sizex,		  //大小偏移
		sizey,
		color);
}

void Background_Draw(){
	// 远景：压暗一点，弹幕才醒目
	DrawLayerUX(g_TexFar, g_ScrollFar,120, g_FarTint);

	// 近景云：半透明叠加
	DrawLayerSize(g_TexNear, g_ScrollNear,500,1008, g_NearTint);
}
