//==============
//动画播放器
//==============
#pragma once

#include <algorithm> 

struct SpriteAnimation
{
	int frame_count{ 1 };                         // 这一段一共有多少帧
	float fps{ 8.0f };                            // 每秒播放多少帧
	float time{ 0.0f };                           // 已经播放了多少秒
	bool loop{ true };                            // true=循环，false=停在最后一帧

	void Reset()                                  // 切换动作时从第一帧重新开始
	{
		time = 0.0f;                               // 清掉上一段动作留下的播放时间
	}

	void Update(float delta_time)                 // 每帧推进动画
	{
		time += delta_time;                        // 动画也必须乘真实时间，不能按帧数走
	}

	int Frame() const                             // 把播放时间换成帧编号
	{
		const int raw = static_cast<int>(time * fps); // 0.24 秒×8fps=1.92，取第 1 帧
		if (loop) return raw % frame_count;         // 循环动画回到第 0 帧
		return std::clamp(raw, 0, frame_count - 1); // 非循环动画停在最后一帧
	}
};