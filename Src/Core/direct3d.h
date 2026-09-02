#pragma once
#ifndef DIRECT3D_H
#define DIRECT3D_H

#include <Windows.h>
#include <d3d11.h>

//=============================================================================
// Direct3D11 封装：初始化设备、清屏、Present、对外拿 Device/Context
//=============================================================================

// COM 对象安全 Release 宏（空指针就跳过）
#define SAFE_RELEASE(o) do { if (o) { (o)->Release(); (o) = NULL; } } while(0)

bool Direct3D_Initialize(HWND hWnd); // Application_Initialize 调用
void Direct3D_Finalize();
void Direct3D_DrawBegin();           // 每帧清屏并绑定渲染目标
void Direct3D_Present();             // 翻页显示到窗口

// 游戏画面分辨率（创建窗口、正交投影都用这两个）
// 逻辑分辨率，窗口可以缩放，但游戏内坐标不变
static const int SCREEN_WIDTH = 1920;
static const int SCREEN_HEIGHT = 1080;

ID3D11Device* Direct3D_GetDevice();
ID3D11DeviceContext* Direct3D_GetDeviceContext();
void releaseBackBuffer();
bool createBackBuffer();

void Direct3D_Resize( unsigned int width, unsigned int height);
// 用于重置当前的分辨率 适应窗口缩放

#endif
