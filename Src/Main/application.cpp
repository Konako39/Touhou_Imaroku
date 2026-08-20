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
#include "transition.h"
#include "settings.h"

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

	// 声音和场景读取设置前先装入数据
	Settings_Load();
	// 启动时立刻应用保存值
	Sound_SetMasterVolume(Settings_Get().master_volume); 

	//某个音效加载失败的话也启动
	//毕竟到这里了的话XAudio2 也成功了
	Sfx_LoadAll();
	
	//场景转场渐变
	Transition_Initialize();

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
	// 销毁其他模块前先保存当前设置
	Settings_Save();

	Scene_Finalize();
	Transition_Finalize(); //早于 Sprite_Finalize()/Texture_Finalize();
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
	// 输入模块仍要更新 一直更新
	InputKeyboard_Update(delta_time);
	InputMouse_Update(); 

	// 转场始终计时；到全黑时会执行登记的回调。
	Transition_Update(delta_time); 
	// 先推进黑幕，可能在本帧换场

	// 淡出和淡入期间都冻结当前场景。
	if (!Transition_IsBusy()) {    // 只有完全空闲才推进世界
		Scene_Update(delta_time);
		// 防止黑幕下中弹或时间继续走 忙就不更新场景
	}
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
	//黑屏转场
	Transition_Draw();
	// 把后台画布翻到屏幕上显示
	Direct3D_Present();
}
