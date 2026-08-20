#pragma once

// 黑场中点需要执行的工作，例如真正切换 Scene 或 SetupStage。
using TransitionAction = void(*)();
// 保存一个无参数无返回值的函数地址
// 保存的是 以后要调用哪个函数

void Transition_Initialize();
void Transition_Finalize();
void Transition_Update(float delta_time);
void Transition_Draw();

// 淡出→执行 action→淡入。忙时返回 false。
bool Transition_Start(TransitionAction action);   // 登记全黑时要执行的函数
bool Transition_IsBusy();  // true 时场景应停止更新