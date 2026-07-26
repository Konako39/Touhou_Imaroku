
#ifndef INPUT_KEYBOARD_H
#define INPUT_KEYBOARD_H

#include "keyboard.h"

//=============================================================================
// input_keyboard —— 键盘查询封装（游戏逻辑请调这里，别直接摸 Keyboard_*）
// 谁调用：
//   Application_Initialize → InputKeyboard_Initialize
//   Application_Update     → InputKeyboard_Update
//   Title/Game/Player…     → IsPress / IsTrigger / IsRepeat
// 底层：keyboard.cpp 由 WndProc 的 Keyboard_ProcessMessage 喂消息
//=============================================================================

void InputKeyboard_Initialize(void);

// 每帧更新：记下“上一帧”和“这一帧”，才能判断刚按下/刚松开
void InputKeyboard_Update(float delta_time);

// 按住期间一直 true
bool InputKeyboard_IsPress(Keyboard_Keys key);

// 从松开→按下的那一瞬间 true（只一帧）
bool InputKeyboard_IsTrigger(Keyboard_Keys key);

// 从按下→松开的那一瞬间 true（只一帧）
bool InputKeyboard_IsRelease(Keyboard_Keys key);

// 连发：刚按下立刻 true；按住 delaySeconds 后，每 intervalSeconds 再 true 一次
bool InputKeyboard_IsRepeat(Keyboard_Keys key, float delaySeconds = 0.3f, float intervalSeconds = 0.08f);

#endif // INPUT_KEYBOARD_H
