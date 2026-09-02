//=============================================================================
// input_keyboard.cpp —— 在原始键盘状态之上做“按下瞬间 / 连发”判断
//=============================================================================
#include "input_keyboard.h"
#include <cstring>

static const int KEY_MAX = 0xFF;

static Keyboard_State gCurrKeyState = {}; // 本帧
static Keyboard_State gPrevKeyState = {}; // 上一帧
static Keyboard_State gTriggerKeyState = {}; // 两次 Update 之间发生过的按下沿

static float gKeyRepeatTimer[KEY_MAX] = {};          // 这颗键按了多久（秒）
static int gKeyRepeatTriggerCount[KEY_MAX] = {};     // 连发已经触发了几次

// 为原有操作键补充一套等价按键。映射只在查询原操作键时生效，
// 因此现有游戏逻辑不需要逐个修改。
static Keyboard_Keys GetAlternateKey(Keyboard_Keys key)
{
    switch (key)
    {
    case KK_UP:    return KK_W;
    case KK_DOWN:  return KK_S;
    case KK_LEFT:  return KK_A;
    case KK_RIGHT: return KK_D;
    case KK_Z:     return KK_J;
    case KK_X:     return KK_K;
    case KK_C:     return KK_L;
    default:       return KK_NONE;
    }
}

static bool IsKeyDownWithAlternate(
    Keyboard_Keys key,
    const Keyboard_State* state)
{
    if (Keyboard_IsKeyDown(key, state)) return true;

    const Keyboard_Keys alternate = GetAlternateKey(key);
    return alternate != KK_NONE && Keyboard_IsKeyDown(alternate, state);
}

void InputKeyboard_Initialize(void)
{
    Keyboard_Reset();
    std::memset(&gCurrKeyState, 0, sizeof(gCurrKeyState));
    std::memset(&gPrevKeyState, 0, sizeof(gPrevKeyState));
    std::memset(&gTriggerKeyState, 0, sizeof(gTriggerKeyState));
    std::memset(gKeyRepeatTimer, 0, sizeof(gKeyRepeatTimer));
    std::memset(gKeyRepeatTriggerCount, 0, sizeof(gKeyRepeatTriggerCount));
}

void InputKeyboard_Update(float delta_time)
{
    // 把“当前”挪到“上一帧”，再刷新“当前”
    gPrevKeyState = gCurrKeyState;
    gCurrKeyState = *Keyboard_GetState();
    Keyboard_ConsumePressed(&gTriggerKeyState);

    // 按住的键累加计时；松开则清零
    for (int i = 0; i < KEY_MAX; ++i)
    {
        Keyboard_Keys k = static_cast<Keyboard_Keys>(i);
        if (Keyboard_IsKeyDown(k, &gCurrKeyState))
        {
            gKeyRepeatTimer[i] += delta_time;
        }
        else
        {
            gKeyRepeatTimer[i] = 0.0f;
            gKeyRepeatTriggerCount[i] = 0;
        }
    }
}

bool InputKeyboard_IsPress(Keyboard_Keys key)
{
    return IsKeyDownWithAlternate(key, &gCurrKeyState);
}

bool InputKeyboard_IsTrigger(Keyboard_Keys key)
{
    // Trigger 只相信真实 WM_KEYDOWN 锁存。回焦同步可以恢复 held state，
    // 但不会因此制造 X/Enter 等一次性操作。
    return IsKeyDownWithAlternate(key, &gTriggerKeyState);
}

bool InputKeyboard_IsRelease(Keyboard_Keys key)
{
    bool prev = IsKeyDownWithAlternate(key, &gPrevKeyState);
    bool curr = IsKeyDownWithAlternate(key, &gCurrKeyState);
    return (prev && !curr);
}

static bool IsRepeatForSingleKey(
    Keyboard_Keys key,
    float delaySeconds,
    float intervalSeconds)
{
    int idx = static_cast<int>(key);
    if (idx < 0 || idx >= KEY_MAX) { return false; }

    float elapsed = gKeyRepeatTimer[idx];
    if (elapsed <= 0.0f) { return false; }

    // 第一次：刚按下去就立刻算一次触发（方便开火）
    if (gKeyRepeatTriggerCount[idx] == 0)
    {
        gKeyRepeatTriggerCount[idx] = 1;
        return true;
    }

    // 之后：过了 delay，再按 interval 节奏触发
    if (elapsed >= delaySeconds)
    {
        float repeatTime = elapsed - delaySeconds;
        int targetTriggers = 1 + static_cast<int>(repeatTime / intervalSeconds);

        if (targetTriggers > gKeyRepeatTriggerCount[idx])
        {
            gKeyRepeatTriggerCount[idx] = targetTriggers;
            return true;
        }
    }

    return false;
}

bool InputKeyboard_IsRepeat(Keyboard_Keys key, float delaySeconds, float intervalSeconds)
{
    const bool primaryRepeated =
        IsRepeatForSingleKey(key, delaySeconds, intervalSeconds);

    const Keyboard_Keys alternate = GetAlternateKey(key);
    const bool alternateRepeated = alternate != KK_NONE
        && IsRepeatForSingleKey(alternate, delaySeconds, intervalSeconds);

    return primaryRepeated || alternateRepeated;
}
