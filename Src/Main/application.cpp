//=============================================================================
// application.cpp 把各个模块按顺序接起来
//=============================================================================
#include "application.h"
#include "direct3d.h"
#include "shader.h"
#include "sprite.h"
#include "textureManager.h"
#include "animationFlip.h"
#include "input_keyboard.h"
#include "input_mouse.h"
#include "scene.h"
#include "font.h"
#include "sound.h"
#include "sfx.h"

//-----------------------------------------------------------------------------
// 启动时只做一次：按依赖顺序初始化
//-----------------------------------------------------------------------------
bool Application_Initialize(HWND hWnd)
{
	// GPU / 交换链（后面所有绘制都靠它）
	if (!Direct3D_Initialize(hWnd)) {
		return false;
	}

	// 输入（包装过的键盘、鼠标）
	InputKeyboard_Initialize();
	InputMouse_Initialize(hWnd);

	// 爆炸用的序列帧动画池
	FlipAnimation_Initialize();

	// 顶点/像素着色器（Sprite 绘制时会用）
	if (!Shader_Initialize(Direct3D_GetDevice(), Direct3D_GetDeviceContext())) {
		return false;
	}

	// 纹理管理器（加载 png 等）
	Texture_Initialize(Direct3D_GetDevice(), Direct3D_GetDeviceContext());

	// 精灵（四边形贴图）绘制系统
	if (!Sprite_Initialize()) {
		return false;
	}
	// 文字渲染
	if (!Font_Initialize()){
		return false;
	}

	if (!Sound_Initialize()) {
		return false;
	}

	//某个音效加载失败的话也启动
	//毕竟到这里了的话XAudio2 也成功了
	Sfx_LoadAll();
	

	// 场景管理：默认进标题画面 Title_Initialize
	Scene_Initialize();

	// 显示系统鼠标光标
	InputMouse_SetVisible(true);
	return true;
}

//-----------------------------------------------------------------------------
// 退出时释放：顺序大致与初始化相反，避免“还在用却先释放”
//-----------------------------------------------------------------------------
void Application_Finalize()
{
	Scene_Finalize();
	Font_Finalize();
	FlipAnimation_Finalize();
	Sprite_Finalize();
	Texture_Finalize();
	Shader_Finalize();
	Direct3D_Finalize();
	Sound_Finalize();
}

//-----------------------------------------------------------------------------
// 每帧逻辑（WinMain 主循环在没空消息时调用）
//-----------------------------------------------------------------------------
void Application_Update(float delta_time)
{
	// 若有人 Scene_SetNextScene，在这里真正切换场景
	Scene_Change();

	// 刷新本帧键盘/鼠标状态（游戏里用 InputKeyboard_IsPress 等查询）
	InputKeyboard_Update(delta_time);
	InputMouse_Update();

	// 交给当前场景（标题 / 游戏 / 暂停）
	Scene_Update(delta_time);
}

//-----------------------------------------------------------------------------
// 每帧绘制
//-----------------------------------------------------------------------------
void Application_Draw()
{
	// 清屏 + 绑定渲染目标
	Direct3D_DrawBegin();
	// 当前场景自己决定画什么（标题图 / 玩家敌人…）
	Scene_Draw();
	// 把后台画布翻到屏幕上显示
	Direct3D_Present();
}
