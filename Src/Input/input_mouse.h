#pragma once
#include <Windows.h>
#include "mouse.h"

//=============================================================================
// input_mouse —— 鼠标查询封装
// Application_Update → InputMouse_Update
// WndProc → Mouse_ProcessMessage（底层记录）
//=============================================================================

enum MouseButton
{
	MOUSE_BUTTON_LEFT = 0,
	MOUSE_BUTTON_RIGHT = 1,
	MOUSE_BUTTON_MIDDLE = 2,
	MOUSE_BUTTON_X1 = 3,
	MOUSE_BUTTON_X2 = 4,
	MOUSE_BUTTON_MAX = 5,
};

void InputMouse_Initialize(HWND hWnd);
void InputMouse_Update(void);
void InputMouse_Finalize(void);

bool InputMouse_IsPress(MouseButton button);
bool InputMouse_IsTrigger(MouseButton button);
bool InputMouse_IsRelease(MouseButton button);

int InputMouse_GetX(void);
int InputMouse_GetY(void);
int InputMouse_GetScrollWheel(void);

void InputMouse_SetMode(Mouse_PositionMode mode);
void InputMouse_SetVisible(bool visible);
