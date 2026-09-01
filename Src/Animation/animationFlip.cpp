//=============================================================================
// animationFlip.cpp —— 把一张“雪碧图”按格子一张张切换播放
//=============================================================================
#include "animationFlip.h"
#include "sprite.h"

struct FlipAnimation
{
	int texture_id{};
	int pattern_width{};           // 单帧像素宽
	int pattern_height{};          // 单帧像素高
	int pattern_count{};           // 总共几帧
	int pattern_column_count_max{}; // 一行最多几列（用来算 row/col）
	int pattern_row_offset{};      // 图集从第几行开始播放
	float pattern_update_time{};   // 每帧多久换下一张
	int current_pattern{};         // 当前第几帧（从 0）
	float timer{};
	bool is_finished{};
};

// 与弹幕出生特效池一致，避免序列帧池先于特效池耗尽。
static constexpr int kAnimationMax{ 8192 };
static FlipAnimation g_Animations[kAnimationMax]{};
static int g_AnimationCount{};

void FlipAnimation_Initialize()
{
	g_AnimationCount = 0;
}

void FlipAnimation_Finalize()
{
	g_AnimationCount = 0;
}

int FlipBookAnimation_Create(
	int texture_id,
	int pattern_width,
	int pattern_height,
	int pattern_count,
	int pattern_column_count_max,
	float pattern_update_time,
	int pattern_row_offset)
{
	// 优先复用已经播完的槽位；没有再用新槽
	int id = -1;
	for (int i = 0; i < g_AnimationCount; ++i) {
		if (g_Animations[i].is_finished) {
			id = i;
			break;
		}
	}
	if (id < 0) {
		if (g_AnimationCount >= kAnimationMax) {
			return -1;
		}
		id = g_AnimationCount++;
	}

	FlipAnimation& anim = g_Animations[id];
	anim.texture_id = texture_id;
	anim.pattern_width = pattern_width;
	anim.pattern_height = pattern_height;
	anim.pattern_count = pattern_count;
	anim.pattern_column_count_max = pattern_column_count_max;
	anim.pattern_row_offset = pattern_row_offset;
	anim.pattern_update_time = pattern_update_time;
	anim.current_pattern = 0;
	anim.timer = 0.0f;
	anim.is_finished = false;
	return id;
}

void FlipBookAnimation_Destroy(int animation_id)
{
	if (animation_id < 0 || animation_id >= g_AnimationCount) {
		return;
	}
	g_Animations[animation_id] = g_Animations[--g_AnimationCount];
}

void FlipBookAnimation_Update(float delta_time)
{
	for (int i = 0; i < g_AnimationCount; ++i) {
		FlipAnimation& anim = g_Animations[i];
		if (anim.is_finished) {
			continue;
		}

		anim.timer += delta_time;
		if (anim.timer < anim.pattern_update_time) {
			continue; // 还没到换帧时间
		}

		anim.timer = 0.0f;
		++anim.current_pattern;
		if (anim.current_pattern >= anim.pattern_count) {
			// 停在最后一帧并标记结束
			anim.current_pattern = anim.pattern_count - 1;
			anim.is_finished = true;
		}
	}
}

bool FlipBookAnimation_IsFinished(int animation_id)
{
	if (animation_id < 0 || animation_id >= g_AnimationCount) {
		return true;
	}
	return g_Animations[animation_id].is_finished;
}

void FlipBookAnimation_Draw(
	int animation_id,
	float x, float y,
	float sizeX, float sizeY)
{
	if (animation_id < 0 || animation_id >= g_AnimationCount) {
		return;
	}

	FlipAnimation& anim = g_Animations[animation_id];
	// 当前帧在雪碧图里的行列 → 算出裁剪矩形左上角
	const int col = anim.current_pattern % anim.pattern_column_count_max;
	const int row = anim.current_pattern / anim.pattern_column_count_max;

	// 带切图参数的 Sprite_Draw：只画大图里的一小块
	Sprite_Draw(
		anim.texture_id,
		x, y, sizeX, sizeY,
		col * anim.pattern_width,
		(row + anim.pattern_row_offset) * anim.pattern_height,
		anim.pattern_width,
		anim.pattern_height,
		DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f));
}
