#pragma once
#include <Windows.h>

// application：游戏总调度层
// 由 main.cpp 的 WinMain 调用：Initialize →（每帧）Update / Draw → Finalize

// 初始化所有子系统。成功返回 true，失败返回 false（WinMain 就不会进主循环）
bool Application_Initialize(HWND hWnd);

// 退出时按“后初始化先释放”的顺序清理
void Application_Finalize();

// 每帧逻辑更新（delta_time：距离上一帧大概过了多少秒）
void Application_Update(float delta_time);

// 每帧画面绘制
void Application_Draw();
