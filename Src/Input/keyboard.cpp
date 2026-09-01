//--------------------------------------------------------------------------------------
// File: Keyboard.cpp
//
// キーボードモジュール
//
//--------------------------------------------------------------------------------------
// 2020/06/07
//     DirectXTKより、なんちゃってC言語用にシェイプアップ改変
//
// Licensed under the MIT License.
//
// http://go.microsoft.com/fwlink/?LinkId=248929
// http://go.microsoft.com/fwlink/?LinkID=615561
//--------------------------------------------------------------------------------------
#include "keyboard.h"

#include <assert.h>


static_assert(sizeof(Keyboard_State) == 256 / 8, "キーボード状態構造体のサイズ不一致");


static Keyboard_State gState = {};
static Keyboard_State gPressedState = {};


static void setCurrentKeyDown(int key)
{
    if (key < 0 || key > 0xfe) { return; }

    unsigned int* p = (unsigned int*)&gState;
    const unsigned int bf = 1u << (key & 0x1f);
    p[(key >> 5)] |= bf;
}


static void keyDown(int key)
{
    if (key < 0 || key > 0xfe) { return;  }

    unsigned int* p = (unsigned int*)&gState;
    unsigned int* pressed = (unsigned int*)&gPressedState;
    unsigned int bf = 1u << (key & 0x1f);
    if ((p[(key >> 5)] & bf) == 0) {
        pressed[(key >> 5)] |= bf;
    }
    setCurrentKeyDown(key);
}


static void keyUp(int key)
{
    if (key < 0 || key > 0xfe) { return; }

    unsigned int* p = (unsigned int*)&gState;
    unsigned int bf = 1u << (key & 0x1f);
    p[(key >> 5)] &= ~bf;
}


void Keyboard_Initialize(void)
{
    Keyboard_Reset();
}


bool Keyboard_IsKeyDown(Keyboard_Keys key, const Keyboard_State* pState)
{
    if (key <= 0xfe)
    {
        unsigned int* p = (unsigned int*)pState;
        unsigned int bf = 1u << (key & 0x1f);
        return (p[(key >> 5)] & bf) != 0;
    }
    return false;
}


bool Keyboard_IsKeyUp(Keyboard_Keys key, const Keyboard_State* pState)
{
    if (key <= 0xfe)
    {
        unsigned int* p = (unsigned int*)pState;
        unsigned int bf = 1u << (key & 0x1f);
        return (p[(key >> 5)] & bf) == 0;
    }
    return false;
}


bool Keyboard_IsKeyDown(Keyboard_Keys key)
{
    return Keyboard_IsKeyDown(key, &gState);
}


bool Keyboard_IsKeyUp(Keyboard_Keys key)
{
    return Keyboard_IsKeyUp(key, &gState);
}


// キーボードの現在の状態を取得する
const Keyboard_State* Keyboard_GetState(void)
{
    return &gState;
}

void Keyboard_ConsumePressed(Keyboard_State* pState)
{
    if (!pState) return;
    *pState = gPressedState;
    ZeroMemory(&gPressedState, sizeof(gPressedState));
}


void Keyboard_Reset(void)
{
    ZeroMemory(&gState, sizeof(Keyboard_State));
    ZeroMemory(&gPressedState, sizeof(Keyboard_State));
}


static void synchronizePhysicalState()
{
    // 失焦期间本窗口收不到 KeyUp/KeyDown。回焦时直接读取物理按住态，
    // 但不写 gPressedState：持续移动/射击可以立刻恢复，而仍按住的
    // X/Enter 不会被伪造成一次新按下，导致误放 Bomb 或误暂停。
    ZeroMemory(&gState, sizeof(gState));
    for (int key = 0; key <= 0xfe; ++key) {
        if ((GetAsyncKeyState(key) & 0x8000) != 0) {
            setCurrentKeyDown(key);
        }
    }
}


// キーボード制御のためのウォンどうメッセージプロシージャフック関数
void Keyboard_ProcessMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
    bool down = false;

    switch (message)
    {
    case WM_ACTIVATEAPP:
        if (wParam) synchronizePhysicalState();
        else Keyboard_Reset();
        return;

    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        down = true;
        break;

    case WM_KEYUP:
    case WM_SYSKEYUP:
        break;

    default:
        return;
    }

    int vk = (int)wParam;
    switch (vk)
    {
    case VK_SHIFT:
        vk = (int)MapVirtualKey(((unsigned int)lParam & 0x00ff0000) >> 16u, MAPVK_VSC_TO_VK_EX);
        if (!down)
        {
            // Windows 的通用 Shift 消息要同时清理两侧；随后把物理上仍按住
            // 的一侧恢复回来，避免松开右 Shift 时把左 Shift 低速也切断。
            keyUp(VK_LSHIFT);
            keyUp(VK_RSHIFT);
            if ((GetAsyncKeyState(VK_LSHIFT) & 0x8000) != 0) {
                setCurrentKeyDown(VK_LSHIFT);
            }
            if ((GetAsyncKeyState(VK_RSHIFT) & 0x8000) != 0) {
                setCurrentKeyDown(VK_RSHIFT);
            }
        }
        break;

    case VK_CONTROL:
        vk = ((UINT)lParam & 0x01000000) ? VK_RCONTROL : VK_LCONTROL;
        break;

    case VK_MENU:
        vk = ((UINT)lParam & 0x01000000) ? VK_RMENU : VK_LMENU;
        break;
    }

    if (down)
    {
        keyDown(vk);
    }
    else
    {
        keyUp(vk);
    }
}
