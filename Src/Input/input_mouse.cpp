//=============================================================================
// input_mouse.cpp —— 在底层 Mouse_State 上做按下瞬间判断
//=============================================================================
#include "input_mouse.h"
#include <cstring>

static bool gPrevMouseButton[MOUSE_BUTTON_MAX] = {};
static Mouse_State gMouseState = {};

void InputMouse_Initialize(HWND hWnd)
{
	Mouse_Initialize(hWnd);
	std::memset(&gMouseState, 0, sizeof(gMouseState));
	std::memset(gPrevMouseButton, 0, sizeof(gPrevMouseButton));
}

void InputMouse_Update(void)
{
	// 先记下上一帧按钮，再读最新状态
	gPrevMouseButton[MOUSE_BUTTON_LEFT] = gMouseState.leftButton;
	gPrevMouseButton[MOUSE_BUTTON_RIGHT] = gMouseState.rightButton;
	gPrevMouseButton[MOUSE_BUTTON_MIDDLE] = gMouseState.middleButton;
	gPrevMouseButton[MOUSE_BUTTON_X1] = gMouseState.xButton1;
	gPrevMouseButton[MOUSE_BUTTON_X2] = gMouseState.xButton2;

	Mouse_GetState(&gMouseState);
	Mouse_ResetScrollWheelValue(); // 滚轮是累加的，读完清零免得下一帧还算同一下
}

void InputMouse_Finalize(void)
{
	Mouse_Finalize();
}

bool InputMouse_IsPress(MouseButton button)
{
	switch (button) {
	case MOUSE_BUTTON_LEFT:   return gMouseState.leftButton;
	case MOUSE_BUTTON_RIGHT:  return gMouseState.rightButton;
	case MOUSE_BUTTON_MIDDLE: return gMouseState.middleButton;
	case MOUSE_BUTTON_X1:     return gMouseState.xButton1;
	case MOUSE_BUTTON_X2:     return gMouseState.xButton2;
	default:                  return false;
	}
}

bool InputMouse_IsTrigger(MouseButton button)
{
	if (button < 0 || button >= MOUSE_BUTTON_MAX) return false;
	const bool prev = gPrevMouseButton[button];
	const bool curr = InputMouse_IsPress(button);
	return (!prev && curr);
}

bool InputMouse_IsRelease(MouseButton button)
{
	if (button < 0 || button >= MOUSE_BUTTON_MAX) return false;
	const bool prev = gPrevMouseButton[button];
	const bool curr = InputMouse_IsPress(button);
	return (prev && !curr);
}

int InputMouse_GetX(void)
{
	return gMouseState.x;
}

int InputMouse_GetY(void)
{
	return gMouseState.y;
}

int InputMouse_GetScrollWheel(void)
{
	return gMouseState.scrollWheelValue;
}

void InputMouse_SetMode(Mouse_PositionMode mode)
{
	Mouse_SetMode(mode);
}

void InputMouse_SetVisible(bool visible)
{
	Mouse_SetVisible(visible);
}
