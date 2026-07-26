#pragma once
//==========================
//弹幕区
//
//==========================


constexpr float PLAYFIELD_SCALE = 2.25f;
//比原作像素大2.25倍

constexpr float PLAYFIELD_LEFT = 48.0f;//弹幕区左边界
constexpr float PLAYFIELD_TOP = 36.0f;//上边界
constexpr float PLAYFIELD_WIDTH = 864.0f;
constexpr float PLAYFIELD_HEIGHT = 1008.0f;

constexpr float PLAYFIELD_RIGHT = PLAYFIELD_LEFT + PLAYFIELD_WIDTH;   
constexpr float PLAYFIELD_BOTTOM = PLAYFIELD_TOP + PLAYFIELD_HEIGHT; 

//弹幕区中心 用于演出和boss定位
constexpr float PLAYFIELD_CENTER_X = PLAYFIELD_LEFT + PLAYFIELD_WIDTH * 0.5f;
constexpr float PLAYFIELD_CENTER_Y = PLAYFIELD_TOP + PLAYFIELD_HEIGHT * 0.5f;

//出界64f销毁
constexpr float PLAYFIELD_MARGIN = 64.0f;

//constexpr 是编译期计算的 —— 写成加法完全没有运行时开销