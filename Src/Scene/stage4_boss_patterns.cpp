//=============================================================================
// 最终 Boss「混沌の温床」
// 六张符卡只共享“孕育”世界观，不共享玩家动作：
// 双心搏／孵化／回廊／∞轨迹／五角牢笼／曲线产道。
// Boss 曲约 180 BPM，一拍 1/3 秒；所有结构变化只落在拍点上。
//=============================================================================
#include "stage4_boss_patterns.h"
#include "danmaku.h"
#include "playfield.h"
#include <DirectXMath.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace
{
using DirectX::XMFLOAT4;

constexpr float kPi{ 3.14159265f };
constexpr float kTwoPi{ 6.28318530f };
constexpr float kBeat{ 1.0f / 3.0f };
constexpr float kStrongBeat{ kBeat * 2.0f };
constexpr float kBar{ kBeat * 4.0f };
constexpr float kPhrase{ kBeat * 16.0f };

const XMFLOAT4 kCyan{ 0.16f, 0.90f, 1.00f, 1.0f };
const XMFLOAT4 kBlue{ 0.20f, 0.40f, 1.00f, 1.0f };
const XMFLOAT4 kViolet{ 0.68f, 0.22f, 1.00f, 1.0f };
const XMFLOAT4 kMagenta{ 1.00f, 0.18f, 0.68f, 1.0f };
const XMFLOAT4 kRose{ 1.00f, 0.20f, 0.38f, 1.0f };
const XMFLOAT4 kGold{ 1.00f, 0.82f, 0.18f, 1.0f };
const XMFLOAT4 kIvory{ 1.00f, 0.96f, 0.82f, 1.0f };

const XMFLOAT4 kPalette[]{
	kCyan, kBlue, kViolet, kMagenta, kRose, kGold,
};

bool Crossed(float t, float dt, float threshold)
{
	return t >= threshold && t - dt < threshold;
}

// 低帧率时一帧可能跨过两个细分拍；逐个补发，图形不会因此缺齿。
template<typename Fire>
void ForEachGridCrossing(float t, float dt, float period, float offset, Fire&& fire)
{
	if (period <= 0.0f || t < offset) return;
	const float previous = t - dt;
	int first = 0;
	if (previous >= offset) {
		first = static_cast<int>(floorf(
			(previous - offset) / period + 0.0001f)) + 1;
	}
	const int last = static_cast<int>(floorf((t - offset) / period + 0.0001f));
	for (int index = first; index <= last; ++index) {
		fire(index, offset + index * period);
	}
}

float AngleDistance(float a, float b)
{
	return fabsf(remainderf(a - b, kTwoPi));
}

const XMFLOAT4& Palette(int index)
{
	constexpr int count = static_cast<int>(sizeof(kPalette) / sizeof(kPalette[0]));
	index %= count;
	if (index < 0) index += count;
	return kPalette[index];
}

void FlashPhaseStart(float t, float dt, const XMFLOAT4& color)
{
	if (Crossed(t, dt, 0.08f)) {
		Danmaku_Flash({ color.x, color.y, color.z, 0.20f }, 0.38f);
	}
}

//------------------------------------------------------------------------------
// 1. 灼热鼓动：双心室弧墙是主体，停搏回声制造二次节奏；
// 四周喷流与场外回流只负责扩展覆盖方向，不取代主玩法。
//------------------------------------------------------------------------------
void FireHeartbeatPulse(float x, float y, int pulse, float event_time)
{
	const int stage = event_time < 16.0f ? 0 : (event_time < 32.0f ? 1 : 2);
	const bool strong = (pulse & 1) == 0;
	const int count = strong ? 14 + stage : 10 + stage;
	const float gap_targets[]{ -220.0f, 90.0f, 220.0f, -90.0f };
	const float gap_target_x = PLAYFIELD_CENTER_X + gap_targets[(pulse / 6) & 3];
	const float gap_reference_y = PLAYFIELD_BOTTOM - 96.0f;

	// 恢复左右心室弧墙，但频率、速度和单轮弹数都低于原版，缺口也更宽。
	for (int side = -1; side <= 1; side += 2) {
		const float origin_x = x + side * 102.0f;
		const float origin_y = y + 26.0f;
		const float gap_angle = atan2f(
			gap_reference_y - origin_y, gap_target_x - origin_x);
		const XMFLOAT4& color = strong
			? (side < 0 ? kRose : kMagenta)
			: (side < 0 ? kGold : kIvory);

		for (int i = 0; i < count; ++i) {
			const float u = -1.0f
				+ 2.0f * static_cast<float>(i) / (count - 1);
			const float angle = kPi * 0.5f
				+ u * (strong ? 0.86f : 0.72f);
			if (AngleDistance(angle, gap_angle)
				< (strong ? 0.150f : 0.175f)) {
				continue;
			}
			const float speed = (strong ? 96.0f : 110.0f)
				+ (1.0f - fabsf(u)) * (strong ? 26.0f : 16.0f)
				+ static_cast<float>(i % 3) * 5.0f
				+ stage * 4.0f;
			Danmaku_FireQuiet(
				i == count / 2 ? KBulletMid : KBulletSmall,
				color, origin_x, origin_y, angle, speed,
				0.0f, 0.0f, 0.24f);
		}
	}

	// 四周散热按右、下、左、上轮换，一拍只出现一股弯曲喷流。
	const float vent_angle = (pulse & 3) * kPi * 0.5f;
	const int vent_count = 5 + stage;
	const float vent_x = x + cosf(vent_angle) * 142.0f;
	const float vent_y = y + 24.0f + sinf(vent_angle) * 120.0f;
	for (int i = 0; i < vent_count; ++i) {
		const float u = -1.0f
			+ 2.0f * static_cast<float>(i) / (vent_count - 1);
		Danmaku_FireQuiet(
			i == vent_count / 2 ? KBulletMid : KBulletSmall,
			Palette(pulse + i / 2 + stage),
			vent_x, vent_y,
			vent_angle + u * (0.30f + stage * 0.025f),
			82.0f + stage * 5.0f + static_cast<float>(i & 1) * 7.0f,
			0.0f,
			((pulse & 1) == 0 ? 1.0f : -1.0f) * u * 0.045f,
			0.28f);
	}

	// 第二幕起恢复停搏回声，但数量和重启速度约为旧版的一半。
	if (stage > 0 && strong) {
		const int echo_count = stage == 1 ? 4 : 6;
		for (int side = -1; side <= 1; side += 2) {
			const float origin_x = x + side * 102.0f;
			const float origin_y = y + 26.0f;
			const float gap_angle = atan2f(
				gap_reference_y - origin_y, gap_target_x - origin_x);
			for (int i = 0; i < echo_count; ++i) {
				const float u = -1.0f
					+ 2.0f * static_cast<float>(i) / (echo_count - 1);
				const float angle = kPi * 0.5f + u * 0.94f;
				if (AngleDistance(angle, gap_angle) < 0.19f) continue;
				Danmaku_FireStopGo(
					i == echo_count / 2 ? KBulletMid : KBulletSmall,
					stage == 1 ? kCyan : kIvory,
					origin_x, origin_y, angle,
					stage == 1 ? 148.0f : 162.0f,
					stage == 1 ? 198.0f : 216.0f,
					stage == 1 ? 1.20f : 1.06f,
					stage == 1 ? 90.0f : 104.0f,
					0.36f);
			}
		}
	}

	if (strong && pulse % 8 == 0) {
		Danmaku_Flash({ kRose.x, kRose.y, kRose.z, 0.075f }, 0.17f);
	}
}

// 主热流到达场外后形成一股低速回流；左、上、右、下四条边按固定顺序轮换，
// 每次仅六发，形成可见的一股热流，但不会重新堆成封闭弹墙。
void FireHeartbeatSidePulse(int pulse)
{
	const int edge = pulse & 3;
	const int lane = (pulse / 4) % 3;
	const float lane_u = 0.25f + lane * 0.25f;
	float origin_x{}, origin_y{}, base{};
	if (edge == 0 || edge == 2) {
		origin_x = edge == 0 ? PLAYFIELD_LEFT + 6.0f : PLAYFIELD_RIGHT - 6.0f;
		origin_y = PLAYFIELD_TOP + lane_u * PLAYFIELD_HEIGHT;
		base = edge == 0 ? 0.0f : kPi;
	}
	else {
		origin_x = PLAYFIELD_LEFT + lane_u * PLAYFIELD_WIDTH;
		origin_y = edge == 1 ? PLAYFIELD_TOP + 6.0f : PLAYFIELD_BOTTOM - 6.0f;
		base = edge == 1 ? kPi * 0.5f : -kPi * 0.5f;
	}

	for (int i = 0; i < 6; ++i) {
		const float u = -1.0f + 2.0f * i / 5.0f;
		Danmaku_FireQuiet(
			i == 2 ? KBulletMid : KBulletSmall,
			((pulse + i) & 1) ? kRose : kGold,
			origin_x, origin_y,
			base + u * 0.30f,
			64.0f + static_cast<float>(i % 3) * 8.0f,
			0.0f, 0.0f, 0.38f);
	}
}

//------------------------------------------------------------------------------
// 2. 孵化：壳先从 Boss 聚成两枚卵，颜色预告后同拍裂开成定向花瓣。
//------------------------------------------------------------------------------
int EggStageAt(float assembly_time)
{
	return assembly_time < 16.0f ? 0 : (assembly_time < 32.0f ? 1 : 2);
}

int EggCountAt(float assembly_time)
{
	const int stage = EggStageAt(assembly_time);
	return stage == 0 ? 5 : (stage == 1 ? 7 : 9);
}

void EggCenter(int wave, int egg, int egg_count, float& out_x, float& out_y)
{
	const int columns = egg_count <= 5 ? 3 : (egg_count <= 7 ? 4 : 5);
	const int row = egg / columns;
	const int row_begin = row * columns;
	const int row_count = std::min(columns, egg_count - row_begin);
	const int column = egg - row_begin;
	const float spacing = columns > 1 ? 680.0f / static_cast<float>(columns - 1) : 0.0f;
	const float centered_column = column - (row_count - 1) * 0.5f;
	const float wave_sway = sinf(wave * 1.17f + egg * 0.91f) * 18.0f;
	out_x = PLAYFIELD_CENTER_X + centered_column * spacing + wave_sway;
	out_y = PLAYFIELD_TOP + 270.0f + row * 252.0f
		+ (((egg + wave) & 1) ? 18.0f : -18.0f);
}

void FireEggAssembly(float x, float y, int wave, float event_time)
{
	const int stage = EggStageAt(event_time);
	const int egg_count = EggCountAt(event_time);
	for (int egg = 0; egg < egg_count; ++egg) {
		float center_x{}, center_y{};
		EggCenter(wave, egg, egg_count, center_x, center_y);
		const int shell_count = stage == 0 ? 28 : (stage == 1 ? 24 : 20);
		const float radius_x = 58.0f + stage * 4.0f;
		const float radius_y = 82.0f + stage * 5.0f;
		const float phase = (wave & 3) * kPi * 0.125f;
		const XMFLOAT4& color = Palette(wave * 2 + egg * 2);
		const float hatch_stagger = egg * 0.045f;

		for (int i = 0; i < shell_count; ++i) {
			const float a = phase + kTwoPi * static_cast<float>(i) / shell_count;
			const float target_x = center_x + cosf(a) * radius_x;
			const float target_y = center_y + sinf(a) * radius_y;
			// 上排向上、侧排向左右、下排向下解放，整个卵阵从场地中心径向开花。
			const float radial_angle = atan2f(
				target_y - PLAYFIELD_CENTER_Y,
				target_x - PLAYFIELD_CENTER_X);
			// 相邻壳弹交替向外和向内穿过场地，补上原先中央的固定空洞。
			const float release_angle = radial_angle
				+ ((i & 1) == 0 ? 0.0f : kPi)
				+ cosf(a) * 0.26f;
			Danmaku_FireAssembleRelease(
				(i % 7 == 0) ? KBulletMid : KBulletSmall,
				color,
				x + cosf(a) * 46.0f, y + sinf(a) * 30.0f,
				target_x, target_y,
				0.50f, 0.50f + hatch_stagger,
				release_angle, 132.0f + stage * 8.0f
					+ static_cast<float>(i % 4) * 8.0f,
				0.34f);
		}

		Danmaku_FireHoldThenMove(
			KBulletLarge, kIvory, center_x, center_y,
			1.00f + hatch_stagger,
			atan2f(center_y - PLAYFIELD_CENTER_Y,
				center_x - PLAYFIELD_CENTER_X)
				+ sinf(wave * 0.83f + egg * 1.31f) * 0.10f,
			104.0f + static_cast<float>(egg % 3) * 7.0f,
			false, 0.36f);
	}
	Danmaku_Flash({ 1.0f, 0.90f, 0.64f, 0.075f }, 0.18f);
}

void FireEggHatch(int wave, float assembly_time)
{
	const int stage = EggStageAt(assembly_time);
	const int egg_count = EggCountAt(assembly_time);
	for (int egg = 0; egg < egg_count; ++egg) {
		float center_x{}, center_y{};
		EggCenter(wave, egg, egg_count, center_x, center_y);
		const XMFLOAT4& color = Palette(wave * 2 + egg * 2 + 1);

		const int half = stage == 0 ? 3 : 4;
		const float radial_angle = atan2f(
			center_y - PLAYFIELD_CENTER_Y,
			center_x - PLAYFIELD_CENTER_X);
		const float base_angle = radial_angle
			+ sinf(wave * 0.79f + egg * 1.43f) * 0.12f;
		for (int i = -half; i <= half; ++i) {
			const float u = static_cast<float>(i) / half;
			const float speed = 138.0f + stage * 7.0f + fabsf(u) * 30.0f
				+ static_cast<float>((i + half) & 1) * 10.0f;
			// 每个卵同时向径向外侧与反方向各开一扇，弹量正好翻倍并覆盖中央。
			for (int direction = 0; direction < 2; ++direction) {
				Danmaku_FireHoldThenMove(
					i == 0 ? KBulletMid : KBulletSmall,
					direction == 0 ? color : Palette(wave + egg + 3),
					center_x, center_y, egg * 0.045f,
					base_angle + direction * kPi + u * 0.42f,
					speed, false, 0.30f);
			}
		}
	}
	Danmaku_Flash({ kIvory.x, kIvory.y, kIvory.z, 0.105f }, 0.20f);
}

//------------------------------------------------------------------------------
// 3. 六道脐带：连续珠链从上下左右四边长入全屏，形成一条一条的长脐带。
//------------------------------------------------------------------------------
void FireCordSection(float x, float y, int tick, float event_time)
{
	(void)x;
	(void)y;
	const int stage = event_time < 16.0f ? 0 : (event_time < 32.0f ? 1 : 2);
	// 始终保持八条来自四边的主脐带；不再在后两幕继续加到十、十二条，
	// 同时收窄摆幅，让相邻条带之间留出刚好能穿过的通道。
	constexpr int strand_count{ 8 };
	for (int strand = 0; strand < strand_count; ++strand) {
		float origin_x{}, origin_y{}, base{};
		const float slow_drift = sinf(tick * 0.037f + strand * 1.61f);
		if (strand < 2) {
			origin_x = PLAYFIELD_LEFT + PLAYFIELD_WIDTH
				* (strand == 0 ? 0.27f : 0.73f) + slow_drift * 92.0f;
			origin_y = PLAYFIELD_TOP - 10.0f;
			base = kPi * 0.5f + sinf(tick * 0.021f + strand) * 0.12f;
		}
		else if (strand < 4) {
			origin_x = PLAYFIELD_LEFT + PLAYFIELD_WIDTH
				* (strand == 2 ? 0.34f : 0.66f) + slow_drift * 108.0f;
			origin_y = PLAYFIELD_BOTTOM + 10.0f;
			base = -kPi * 0.5f + sinf(tick * 0.025f + strand) * 0.13f;
		}
		else if (strand < 6) {
			origin_x = PLAYFIELD_LEFT - 10.0f;
			origin_y = PLAYFIELD_TOP + PLAYFIELD_HEIGHT
				* (strand == 4 ? 0.24f : 0.68f) + slow_drift * 86.0f;
			base = sinf(tick * 0.023f + strand) * 0.13f;
		}
		else if (strand < 8) {
			origin_x = PLAYFIELD_RIGHT + 10.0f;
			origin_y = PLAYFIELD_TOP + PLAYFIELD_HEIGHT
				* (strand == 6 ? 0.36f : 0.80f) + slow_drift * 86.0f;
			base = kPi + sinf(tick * 0.027f + strand) * 0.13f;
		}
		else {
			const int diagonal = strand - 8;
			const bool from_left = (diagonal & 1) == 0;
			const bool from_top = diagonal < 2;
			origin_x = from_left ? PLAYFIELD_LEFT - 10.0f : PLAYFIELD_RIGHT + 10.0f;
			origin_y = from_top ? PLAYFIELD_TOP - 10.0f : PLAYFIELD_BOTTOM + 10.0f;
			const float target_x = from_left ? PLAYFIELD_RIGHT + 60.0f : PLAYFIELD_LEFT - 60.0f;
			const float target_y = from_top ? PLAYFIELD_BOTTOM + 60.0f : PLAYFIELD_TOP - 60.0f;
			base = atan2f(target_y - origin_y, target_x - origin_x)
				+ slow_drift * 0.075f;
		}

		const bool knot = ((tick + strand * 3) % 11) == 0;
		Danmaku_FireSineWaveQuiet(
			knot ? KBulletMid : KBulletSmall,
			knot ? kIvory : Palette(strand + stage * 2),
			origin_x, origin_y, base,
			154.0f + stage * 8.0f + (strand % 3) * 11.0f,
			0.078f + (strand % 3) * 0.014f,
			1.12f + (strand % 4) * 0.13f,
			tick * 0.12f + strand * 1.27f);
	}
}

// 五条红色副脐带从 Boss 周围不同根部持续生长。根部绕 Boss 缓慢转动，
// 落点由多组不同周期叠加并带轻微随机偏角，不会留下固定走廊。
void FireRedCordVeil(float x, float y, int tick)
{
	constexpr int kRedCordCount{ 3 };
	for (int strand = 0; strand < kRedCordCount; ++strand) {
		const float direction = (strand & 1) == 0 ? 1.0f : -1.0f;
		const float root_angle = strand * kTwoPi / kRedCordCount
			+ tick * 0.031f * direction;
		const float root_radius = 128.0f + 20.0f * sinf(tick * 0.13f + strand * 1.9f);
		const float origin_x = x + cosf(root_angle) * root_radius;
		const float origin_y = y + 24.0f + sinf(root_angle) * root_radius * 0.58f;
		const float wander = sinf(tick * 0.19f + strand * 1.73f) * 0.72f
			+ sinf(tick * 0.071f + strand * 2.41f) * 0.28f;
		const float lane_center = PLAYFIELD_LEFT
			+ PLAYFIELD_WIDTH * (strand + 0.5f) / kRedCordCount;
		const float target_x = lane_center + wander * 72.0f;
		const float random_jitter =
			(static_cast<float>(std::rand() % 1001) / 1000.0f - 0.5f) * 0.12f;
		const float base = atan2f(
			PLAYFIELD_BOTTOM + 64.0f - origin_y, target_x - origin_x)
			+ random_jitter;
		Danmaku_FireSineWaveQuiet(
			(strand == 2 && (tick & 3) == 0) ? KBulletMid : KBulletSmall,
			(strand & 1) ? kRose : kMagenta,
			origin_x, origin_y, base,
			142.0f + strand * 8.0f,
			0.105f + (strand % 3) * 0.018f,
			1.18f + (strand % 2) * 0.31f,
			tick * 0.17f + strand * 1.37f);
	}
}

// 从随机位置生成低速稀疏环，只负责迫使玩家缓慢换位，不封死脐带间的通道。
void FireCordRandomRing(int wave)
{
	const float random_x = static_cast<float>(std::rand() % 1001) / 1000.0f;
	const float random_y = static_cast<float>(std::rand() % 1001) / 1000.0f;
	const float random_angle = static_cast<float>(std::rand() % 1001) / 1000.0f;
	const float random_speed = static_cast<float>(std::rand() % 1001) / 1000.0f;
	const float origin_x = PLAYFIELD_LEFT + 110.0f
		+ random_x * (PLAYFIELD_WIDTH - 220.0f);
	const float origin_y = PLAYFIELD_TOP + 170.0f + random_y * 470.0f;
	Danmaku_FireRing(
		KBulletSmall, (wave & 1) ? kRose : kCyan,
		origin_x, origin_y, random_angle * kTwoPi,
		10 + std::rand() % 5,
		66.0f + random_speed * 22.0f);
}

//------------------------------------------------------------------------------
// 4. infinite;0：直接采样参数曲线，两条反向流动的 ∞ 在交点切线解放。
//------------------------------------------------------------------------------
void FireLemniscateSamples(int tick, float event_time)
{
	const int stage = event_time < 18.0f ? 0 : (event_time < 36.0f ? 1 : 2);
	const int track_count = stage == 0 ? 2 : (stage == 1 ? 3 : 4);
	const int sample_count = stage < 2 ? 4 : 3;
	const float base_theta = tick * kTwoPi / 24.0f; // 两小节完整巡游一次。

	for (int sample = 0; sample < sample_count; ++sample) {
		const float theta = base_theta
			+ sample * kTwoPi / static_cast<float>(sample_count);
		for (int track = 0; track < track_count; ++track) {
			float center_x = PLAYFIELD_CENTER_X
				+ sinf(event_time * 0.43f) * 58.0f
				+ sinf(event_time * 0.17f + stage) * 22.0f;
			float center_y = PLAYFIELD_TOP + 420.0f
				+ cosf(event_time * 0.31f) * 34.0f;
			float radius_x{}, radius_y{}, phase{};
			bool vertical = false;

			if (stage == 0) {
				radius_x = track == 0 ? 320.0f : 266.0f;
				radius_y = track == 0 ? 164.0f : 128.0f;
				phase = track == 0 ? theta : -theta + kPi * 0.25f;
			}
			else if (stage == 1) {
				vertical = track == 2;
				radius_x = vertical ? 142.0f : (track == 0 ? 326.0f : 268.0f);
				radius_y = vertical ? 292.0f : (track == 0 ? 166.0f : 126.0f);
				phase = track == 1 ? -theta + kPi * 0.25f
					: theta + track * kPi / 6.0f;
			}
			else {
				const int lobe = track / 2;
				const int inner = track & 1;
				center_x += lobe == 0 ? -158.0f : 158.0f;
				radius_x = inner ? 138.0f : 178.0f;
				radius_y = inner ? 116.0f : 154.0f;
				phase = lobe == 0 ? theta + inner * kPi * 0.20f
					: -theta + inner * kPi * 0.20f;
			}

			const float point_x = center_x + (vertical
				? sinf(phase * 2.0f) * radius_x
				: sinf(phase) * radius_x);
			const float point_y = center_y + (vertical
				? sinf(phase) * radius_y
				: sinf(phase * 2.0f) * radius_y);
			float tangent_x = vertical
				? cosf(phase * 2.0f) * radius_x * 2.0f
				: cosf(phase) * radius_x;
			float tangent_y = vertical
				? cosf(phase) * radius_y
				: cosf(phase * 2.0f) * radius_y * 2.0f;
			// 旧版把所有切线强制翻成向下，导致整张符卡堆在下半屏，
			// 上方成为永久安定点。现在同一条 ∞ 轨道使用双向流，弹流会同时
			// 离开上下两侧，但通道仍由参数曲线的间隔保留。
			const float flow_direction =
				((tick / 6 + sample + track) & 1) == 0 ? 1.0f : -1.0f;
			tangent_x *= flow_direction;
			tangent_y *= flow_direction;
			tangent_y += flow_direction * 34.0f;

			const float angle_jitter =
				sinf(tick * 0.73f + sample * 1.91f + track * 2.37f) * 0.075f;
			Danmaku_FireQuiet(
				(track & 1) ? KBulletMid : KBulletSmall,
				Palette(track + stage * 2), point_x, point_y,
				atan2f(tangent_y, tangent_x) + angle_jitter,
				68.0f + stage * 5.0f + track * 4.0f,
				0.0f, 0.0f, 0.34f);
		}
	}
}

// 从随机边缘向零界图形内部送入少量慢弹；只负责打破长期安定点，
// 不与主参数曲线争夺画面主体。
void FireZeroBoundaryIntrusion(int pulse)
{
	const int side = std::rand() % 4;
	const float random_a = static_cast<float>(std::rand() % 1001) / 1000.0f;
	const float random_b = static_cast<float>(std::rand() % 1001) / 1000.0f;
	float origin_x{}, origin_y{};
	if (side == 0) {
		origin_x = PLAYFIELD_LEFT + 70.0f + random_a * (PLAYFIELD_WIDTH - 140.0f);
		origin_y = PLAYFIELD_TOP + 5.0f;
	}
	else if (side == 3) {
		origin_x = PLAYFIELD_LEFT + 70.0f + random_a * (PLAYFIELD_WIDTH - 140.0f);
		origin_y = PLAYFIELD_BOTTOM - 5.0f;
	}
	else {
		origin_x = side == 1 ? PLAYFIELD_LEFT + 5.0f : PLAYFIELD_RIGHT - 5.0f;
		origin_y = PLAYFIELD_TOP + 150.0f + random_a * (PLAYFIELD_HEIGHT - 320.0f);
	}
	const float target_x = PLAYFIELD_LEFT + 90.0f
		+ random_b * (PLAYFIELD_WIDTH - 180.0f);
	const float target_y = PLAYFIELD_TOP + 350.0f
		+ static_cast<float>(std::rand() % 1001) / 1000.0f * 500.0f;
	const float base = atan2f(target_y - origin_y, target_x - origin_x);
	for (int i = -2; i <= 2; ++i) {
		Danmaku_FireQuiet(
			i == 0 ? KBulletMid : KBulletSmall,
			(pulse + i) & 1 ? kViolet : kCyan,
			origin_x, origin_y, base + i * 0.075f,
			60.0f + static_cast<float>((i + 2) % 3) * 6.0f,
			0.0f, 0.0f, 0.20f);
	}
}

// 四边同时送入极慢的随机漂流弹，把零界从下半屏的弹团重新分布到
// 整个画面。所有目标点都是随机区域，不取自机坐标，因此不会变成四向自机狙。
void FireZeroAmbientField(int pulse)
{
	for (int side = 0; side < 4; ++side) {
		for (int lane = 0; lane < 2; ++lane) {
			const float edge_position =
				(static_cast<float>(std::rand() % 1001) + lane * 173.0f) / 1174.0f;
			const float target_random =
				static_cast<float>(std::rand() % 1001) / 1000.0f;
			float origin_x{}, origin_y{}, target_x{}, target_y{};
			if (side == 0 || side == 2) {
				origin_x = PLAYFIELD_LEFT + 24.0f
					+ edge_position * (PLAYFIELD_WIDTH - 48.0f);
				origin_y = side == 0 ? PLAYFIELD_TOP + 7.0f : PLAYFIELD_BOTTOM - 7.0f;
				target_x = PLAYFIELD_LEFT + 60.0f
					+ target_random * (PLAYFIELD_WIDTH - 120.0f);
				target_y = side == 0
					? PLAYFIELD_TOP + 390.0f + lane * 170.0f
					: PLAYFIELD_TOP + 250.0f - lane * 115.0f;
			}
			else {
				origin_x = side == 1 ? PLAYFIELD_LEFT + 7.0f : PLAYFIELD_RIGHT - 7.0f;
				origin_y = PLAYFIELD_TOP + 32.0f
					+ edge_position * (PLAYFIELD_HEIGHT - 64.0f);
				target_x = side == 1
					? PLAYFIELD_LEFT + 500.0f + lane * 150.0f
					: PLAYFIELD_RIGHT - 500.0f - lane * 150.0f;
				target_y = PLAYFIELD_TOP + 55.0f
					+ target_random * (PLAYFIELD_HEIGHT - 110.0f);
			}

			const float base = atan2f(target_y - origin_y, target_x - origin_x);
			const float jitter =
				(static_cast<float>(std::rand() % 1001) / 1000.0f - 0.5f) * 0.16f;
			Danmaku_FireQuiet(
				((pulse + side + lane) % 7 == 0) ? KBulletMid : KBulletSmall,
				Palette(pulse + side * 2 + lane),
				origin_x, origin_y, base + jitter,
				48.0f + static_cast<float>((pulse + side * 3 + lane) % 5) * 4.0f,
				0.0f, 0.0f, 0.30f);
		}
	}
}

//------------------------------------------------------------------------------
// 5. 五个未生之星：五个固定弹源依序点亮，弹列只沿五角星边推进。
//------------------------------------------------------------------------------
void PentagramVertex(int vertex, float& out_x, float& out_y)
{
	const float a = -kPi * 0.5f + kTwoPi * vertex / 5.0f;
	out_x = PLAYFIELD_CENTER_X + cosf(a) * 270.0f;
	out_y = PLAYFIELD_TOP + 380.0f + sinf(a) * 210.0f;
}

void FirePentagramVertex(int vertex, bool reverse, int density_mode)
{
	float origin_x{}, origin_y{};
	PentagramVertex(vertex, origin_x, origin_y);
	const XMFLOAT4& color = Palette(vertex);

	const int edge_count = density_mode == 0 ? 18 : (density_mode == 1 ? 8 : 5);
	const float edge_step = density_mode == 0 ? 0.010f
		: (density_mode == 1 ? 0.016f : 0.024f);
	const float speed_step = density_mode == 0 ? 7.0f
		: (density_mode == 1 ? 11.0f : 16.0f);
	for (int branch = 0; branch < 2; ++branch) {
		const int target_vertex = (vertex + (branch == 0 ? 2 : 3)) % 5;
		float target_x{}, target_y{};
		PentagramVertex(target_vertex, target_x, target_y);
		const float edge_angle = atan2f(target_y - origin_y, target_x - origin_x);
		for (int i = 0; i < edge_count; ++i) {
			const float centered = i - (edge_count - 1) * 0.5f;
			Danmaku_FireTurnOnceQuiet(
				i == edge_count / 2 ? KBulletMid : KBulletSmall,
				color, origin_x, origin_y,
				edge_angle + centered * edge_step,
				168.0f + i * speed_step,
				1.06f,
				(branch == 0 ? 0.22f : -0.22f) * (reverse ? -1.0f : 1.0f),
				0.34f, 0.34f);
		}
	}

	const int wedge_count = density_mode == 0 ? 19 : (density_mode == 1 ? 11 : 7);
	const float wedge_step = density_mode == 0 ? 0.043f
		: (density_mode == 1 ? 0.052f : 0.066f);
	const float inward = atan2f(
		PLAYFIELD_TOP + 420.0f - origin_y,
		PLAYFIELD_CENTER_X - origin_x);
	for (int i = 0; i < wedge_count; ++i) {
		const float u = i - (wedge_count - 1) * 0.5f;
		Danmaku_FireHoldThenMove(
			i == wedge_count / 2 ? KBulletMid : KBulletSmall,
			reverse ? kIvory : kGold,
			origin_x, origin_y, 0.34f,
			inward + u * wedge_step,
			258.0f + static_cast<float>(i & 1) * 28.0f,
			false, 0.30f);
	}
}

void FirePentagramStep(int step, bool reverse, bool reduced)
{
	int vertex = step % 5;
	if (reverse) vertex = (5 - vertex) % 5;
	FirePentagramVertex(vertex, reverse, reduced ? 1 : 0);
}

void FirePentagramMissingStep(int step)
{
	const int missing_vertex = step % 5;
	for (int vertex = 0; vertex < 5; ++vertex) {
		if (vertex == missing_vertex) continue;
		FirePentagramVertex(vertex, false, 2);
	}
}

// 五角星之外的随机慢速环。随机出生点、弹数、起始角与速度都不读取玩家，
// 让玩家必须持续微移，而不是停在五角牢笼的固定孔隙。
void FirePentagramRandomRing(int wave)
{
	const float random_x = static_cast<float>(std::rand() % 1001) / 1000.0f;
	const float random_y = static_cast<float>(std::rand() % 1001) / 1000.0f;
	const float random_angle = static_cast<float>(std::rand() % 1001) / 1000.0f;
	const float random_speed = static_cast<float>(std::rand() % 1001) / 1000.0f;
	const float origin_x = PLAYFIELD_LEFT + 100.0f
		+ random_x * (PLAYFIELD_WIDTH - 200.0f);
	const float origin_y = PLAYFIELD_TOP + 170.0f + random_y * 410.0f;
	const int count = 11 + std::rand() % 6;
	Danmaku_FireRing(
		KBulletSmall, (wave & 1) ? kRose : kViolet,
		origin_x, origin_y, random_angle * kTwoPi,
		count, 78.0f + random_speed * 34.0f);
}

//------------------------------------------------------------------------------
// 6. 万魔诞生：完整一百秒的五幕耐久终符。
// 胎膜聚合、胚芽开花、侧向产道、逆产、终产各自发展同一组视觉语汇。
//------------------------------------------------------------------------------
int BirthActAt(float event_time)
{
	return event_time < 20.0f ? 0
		: (event_time < 45.0f ? 1
			: (event_time < 70.0f ? 2
				: (event_time < 92.0f ? 3 : 4)));
}

void FireBirthCanalWave(float x, float y, int wave, float event_time, bool finale)
{
	const int act = finale ? 4 : BirthActAt(event_time);
	const int leader_count = act == 4 ? 9 : 4 + act;
	const float trail_interval[]{ 0.158f, 0.145f, 0.132f, 0.118f, 0.105f };
	const float trail_delay[]{ 1.02f, 0.91f, 0.80f, 0.68f, 0.54f };
	const float wave_bias = (wave & 1) == 0 ? -0.080f : 0.080f;

	for (int lane = 0; lane < leader_count; ++lane) {
		const float u = leader_count == 1 ? 0.0f
			: -1.0f + 2.0f * lane / (leader_count - 1);
		float origin_x{}, origin_y{}, angle{}, turn{};
		if (act == 0) {
			origin_x = x + u * 166.0f;
			origin_y = y + 38.0f;
			angle = kPi * 0.5f + u * 0.62f + wave_bias;
			turn = ((wave & 1) == 0 ? 1.0f : -1.0f) * u * 0.14f;
		}
		else if (act == 1) {
			const float side = (wave & 1) == 0 ? -1.0f : 1.0f;
			origin_x = x + side * 164.0f + u * 72.0f;
			origin_y = y + 34.0f + fabsf(u) * 20.0f;
			angle = kPi * 0.5f - side * 0.34f + u * 0.42f;
			turn = side * (0.16f + fabsf(u) * 0.05f);
		}
		else if (act == 2) {
			origin_x = x + u * 94.0f;
			origin_y = y + 50.0f + fabsf(u) * 16.0f;
			angle = kPi * 0.5f + u * 0.50f + wave_bias * 0.5f;
			turn = ((wave & 1) == 0 ? 1.0f : -1.0f) * u * 0.23f;
		}
		else {
			const float root_angle = -kPi * 0.5f
				+ (lane + 0.5f) * kPi / leader_count;
			origin_x = x + cosf(root_angle) * (116.0f + act * 12.0f);
			origin_y = y + 54.0f + sinf(root_angle) * 82.0f;
			angle = kPi * 0.5f + u * (act == 4 ? 1.05f : 0.78f) - wave_bias;
			turn = u * (act == 4 ? 0.32f : 0.26f)
				* ((wave & 1) == 0 ? 1.0f : -1.0f);
		}

		const XMFLOAT4& trail_color = Palette(wave + lane + act * 2);
		const XMFLOAT4& leader_color = lane == leader_count / 2 ? kIvory : kGold;
		const BulletKind trail_kind = act >= 2 && ((lane + wave) % 4 == 0)
			? KBulletDoll : KBulletSmall;
		Danmaku_FireDirectedTrailLeader(
			KBulletLarge, leader_color,
			trail_kind, trail_color,
			origin_x, origin_y, angle,
			150.0f + act * 12.0f,
			trail_interval[act], trail_delay[act],
			190.0f + act * 19.0f,
			turn, 0.30f);
	}

	if ((wave & 3) == 0) {
		const XMFLOAT4& flash = Palette(wave / 2 + act);
		Danmaku_Flash(
			{ flash.x, flash.y, flash.z, act == 4 ? 0.15f : 0.09f },
			act == 4 ? 0.25f : 0.18f);
	}
}

// Boss 周围的多层胎环先高速旋转，再按不同速度依次向外解放。
void FireBirthHalo(float x, float y, int act)
{
	const int ring_count = 3 + std::min(act, 2);
	for (int ring = 0; ring < ring_count; ++ring) {
		const int count = 18 + ring * 6 + act * 2;
		const float direction = (ring & 1) == 0 ? 1.0f : -1.0f;
		for (int i = 0; i < count; ++i) {
			Danmaku_FireOrbitRelease(
				(ring == ring_count - 1 && i % 6 == 0) ? KBulletMid : KBulletSmall,
				Palette(ring + act * 2),
				x, y + 28.0f,
				i * kTwoPi / count,
				154.0f + ring * 43.0f,
				direction * (1.72f + ring * 0.28f + act * 0.10f),
				3.25f + ring * 0.17f,
				92.0f + act * 9.0f + ring * 7.0f,
				0.0f, 0.42f, false);
		}
	}
}

// 全屏胎膜从四周向中央椭圆聚合，停顿后再径向张开；聚合阶段无判定。
void FireBirthMembrane(int act)
{
	const int count = 32 + act * 4;
	const float center_y = PLAYFIELD_TOP + 445.0f;
	for (int i = 0; i < count; ++i) {
		const float a = -kPi * 0.5f + i * kTwoPi / count;
		const float start_x = PLAYFIELD_CENTER_X + cosf(a) * (PLAYFIELD_WIDTH * 0.62f);
		const float start_y = PLAYFIELD_CENTER_Y + sinf(a) * (PLAYFIELD_HEIGHT * 0.62f);
		const float target_x = PLAYFIELD_CENTER_X + cosf(a) * (292.0f + act * 8.0f);
		const float target_y = center_y + sinf(a) * (242.0f + act * 7.0f);
		Danmaku_FireAssembleRelease(
			(i % 8 == 0) ? KBulletLarge : ((i & 1) ? KBulletMid : KBulletSmall),
			Palette(i / 4 + act),
			start_x, start_y, target_x, target_y,
			1.08f, 0.68f,
			a + sinf(a * 3.0f + act) * 0.16f,
			100.0f + act * 8.0f + static_cast<float>(i % 3) * 6.0f,
			0.42f);
	}
}

// 多枚胚芽从 Boss 处分裂到椭圆花冠，每枚由大玉核心与五至七枚花瓣组成。
void FireEmbryoBloom(float x, float y, int wave, float event_time)
{
	const int act = BirthActAt(event_time);
	const int pod_count = 5 + std::min(act, 3);
	const int petal_count = act >= 3 ? 7 : 5;
	for (int pod = 0; pod < pod_count; ++pod) {
		const float a = -kPi * 0.5f + (pod + 0.5f * (wave & 1)) * kTwoPi / pod_count;
		const float center_x = x + cosf(a) * (232.0f + act * 12.0f);
		const float center_y = y + 138.0f + sinf(a) * (108.0f + act * 7.0f);
		const float release_angle = kPi * 0.5f + cosf(a) * 0.62f
			+ sinf(wave * 0.73f + pod) * 0.08f;
		Danmaku_FireAssembleRelease(
			KBulletLarge, pod & 1 ? kGold : kIvory,
			x, y + 24.0f, center_x, center_y,
			0.64f, 0.62f,
			release_angle, 94.0f + act * 7.0f, 0.38f);
		for (int petal = 0; petal < petal_count; ++petal) {
			const float p = a + petal * kTwoPi / petal_count;
			Danmaku_FireAssembleRelease(
				(petal == 0) ? KBulletMid : KBulletSmall,
				Palette(pod + petal + act),
				x + cosf(p) * 38.0f, y + 24.0f + sinf(p) * 26.0f,
				center_x + cosf(p) * 38.0f,
				center_y + sinf(p) * 38.0f,
				0.64f, 0.62f,
				release_angle + (petal - (petal_count - 1) * 0.5f) * 0.045f,
				112.0f + act * 8.0f + (petal & 1) * 10.0f,
				0.38f);
		}
	}
}

// 左右产门向内交叉；第三幕后，下边界再出现两条逆向产道。
void FireBirthGateWave(int wave, float event_time)
{
	const int act = BirthActAt(event_time);
	const int lanes = act >= 3 ? 3 : 2;
	for (int side_index = 0; side_index < 2; ++side_index) {
		const float side = side_index == 0 ? -1.0f : 1.0f;
		for (int lane = 0; lane < lanes; ++lane) {
			const float origin_x = side < 0.0f ? PLAYFIELD_LEFT - 34.0f : PLAYFIELD_RIGHT + 34.0f;
			const float origin_y = PLAYFIELD_TOP + 230.0f + lane * 215.0f
				+ ((wave + lane) & 1 ? 28.0f : -28.0f);
			const float target_x = PLAYFIELD_CENTER_X - side * (128.0f + lane * 52.0f);
			const float target_y = PLAYFIELD_BOTTOM + 72.0f;
			const float angle = atan2f(target_y - origin_y, target_x - origin_x);
			Danmaku_FireDirectedTrailLeader(
				KBulletLarge, lane == 0 ? kIvory : kGold,
				(lane == lanes - 1 && act >= 3) ? KBulletDoll : KBulletSmall,
				Palette(wave + lane + side_index * 2 + act),
				origin_x, origin_y, angle,
				132.0f + act * 8.0f,
				0.132f - std::min(act, 3) * 0.006f,
				0.82f - std::min(act, 3) * 0.05f,
				178.0f + act * 15.0f,
				side * (0.13f + lane * 0.025f), 0.34f);
		}
	}

	if (act >= 2) {
		for (int lane = -1; lane <= 1; lane += 2) {
			const float origin_x = PLAYFIELD_CENTER_X + lane * 214.0f;
			const float origin_y = PLAYFIELD_BOTTOM + 42.0f;
			Danmaku_FireDirectedTrailLeader(
				KBulletLarge, kIvory,
				KBulletSmall, lane < 0 ? kCyan : kMagenta,
				origin_x, origin_y,
				-kPi * 0.5f - lane * (0.13f + (wave & 1) * 0.05f),
				128.0f + act * 7.0f,
				0.136f - (act - 2) * 0.009f,
				0.76f, 170.0f + act * 13.0f,
				-lane * 0.12f, 0.38f);
		}
	}
}

// 两枚胎核在场内缓慢脉动，交错圆环填补产道之间的长期空白。
void FireBirthTwinPulse(int wave, float event_time)
{
	const int act = BirthActAt(event_time);
	for (int side = -1; side <= 1; side += 2) {
		const float center_x = PLAYFIELD_CENTER_X
			+ side * (142.0f + sinf(event_time * 0.37f) * 46.0f);
		const float center_y = PLAYFIELD_TOP + 350.0f
			+ cosf(event_time * 0.29f + side) * 86.0f;
		Danmaku_FireRing(
			KBulletSmall, side < 0 ? kRose : kViolet,
			center_x, center_y,
			wave * 0.37f + side * 0.21f,
			11 + act * 2,
			70.0f + act * 7.0f + (wave & 1) * 7.0f);
	}
}

//------------------------------------------------------------------------------
// 6. 万魔诞生（规律版）
// 玩家被圈在下半屏的环形结界中；中心胎核阻止站中央逃课，
// 带唯一宽缺口的圆环从内向外扩散。每轮缺口只按固定角度移动，
// 玩家沿结界顺／逆时针跟随缺口，就能用同一套规则躲完整张符卡。
//------------------------------------------------------------------------------
constexpr float kBirthLawCycle{ 16.0f };
constexpr int kBirthLawCycleCount{ 6 };
constexpr int kBirthLawWaveCount{ 12 };
constexpr float kBirthLawWaveStart{ 1.20f };
constexpr float kBirthLawWaveStep{ 0.86f };
constexpr float kBirthLawCageRadii[]{ 90.0f, 304.0f, 326.0f };
constexpr int kBirthLawCageCounts[]{ 30, 80, 88 };
constexpr float kBirthLawCageAngularSpeeds[]{ -1.36f, 0.78f, -0.64f };
constexpr float kBirthLawExteriorStartRadius{ 284.0f };
constexpr float kBirthLawExteriorRingStep{ 22.0f };
constexpr float kBirthLawExteriorArcSpacing{ 20.0f };

void BirthLawCenter(float& out_x, float& out_y)
{
	out_x = PLAYFIELD_CENTER_X;
	out_y = PLAYFIELD_BOTTOM - 350.0f;
}

// 两圈大结界把玩家留在环内，小胎核则封住正中央的永久安定点。
// 三圈弹幕全部绕同一中心高速转动，颜色分段使旋转方向可见。
void FireBirthLawCageRing(int ring)
{
	if (ring < 0 || ring >= 3) return;
	float center_x{}, center_y{};
	BirthLawCenter(center_x, center_y);
	for (int i = 0; i < kBirthLawCageCounts[ring]; ++i) {
		const bool marker = i % (ring == 0 ? 5 : 8) == 0;
		Danmaku_FireOrbitRelease(
			marker ? KBulletMid : KBulletSmall,
			marker ? kIvory : Palette(i / (ring == 0 ? 5 : 8) + ring * 2),
			center_x, center_y,
			i * kTwoPi / static_cast<float>(kBirthLawCageCounts[ring]),
			kBirthLawCageRadii[ring], kBirthLawCageAngularSpeeds[ring],
			120.0f, 0.0f,
			0.0f, 0.38f, true, 1.20f, false);
	}
}

// 玩家活动圈以外一直铺到屏幕四角。相邻同心环错开半格，径向与切向间距
// 都小于玩家可穿越宽度；外域本身保持静止，最内侧两圈继续高速旋转强调结界。
void FireBirthLawExteriorVeil()
{
	float center_x{}, center_y{};
	BirthLawCenter(center_x, center_y);
	const float max_dx = std::max(
		fabsf(PLAYFIELD_LEFT - center_x),
		fabsf(PLAYFIELD_RIGHT - center_x));
	const float max_dy = std::max(
		fabsf(PLAYFIELD_TOP - center_y),
		fabsf(PLAYFIELD_BOTTOM - center_y));
	const float max_radius = sqrtf(max_dx * max_dx + max_dy * max_dy) + 16.0f;

	int ring_index = 0;
	for (float radius = kBirthLawExteriorStartRadius;
		radius <= max_radius;
		radius += kBirthLawExteriorRingStep, ++ring_index) {
		const int count = std::max(24, static_cast<int>(
			ceilf(kTwoPi * radius / kBirthLawExteriorArcSpacing)));
		const float spacing = kTwoPi / static_cast<float>(count);
		const float offset = (ring_index & 1) != 0 ? spacing * 0.5f : 0.0f;
		for (int i = 0; i < count; ++i) {
			const float angle = offset + i * spacing;
			const float bullet_x = center_x + cosf(angle) * radius;
			const float bullet_y = center_y + sinf(angle) * radius;
			if (bullet_x < PLAYFIELD_LEFT + 8.0f
				|| bullet_x > PLAYFIELD_RIGHT - 8.0f
				|| bullet_y < PLAYFIELD_TOP + 8.0f
				|| bullet_y > PLAYFIELD_BOTTOM - 8.0f) {
				continue;
			}
			const bool marker = (i + ring_index * 3) % 13 == 0;
			Danmaku_FireOrbitRelease(
				marker ? KBulletMid : KBulletSmall,
				marker ? kIvory : Palette(ring_index / 2 + i / 13),
				center_x, center_y,
				angle, radius, 0.0f,
				120.0f, 0.0f,
				0.0f, 0.38f, true, 1.20f, false);
		}
	}
}

void FireBirthLawCage()
{
	FireBirthLawExteriorVeil();
	for (int ring = 0; ring < 3; ++ring) {
		FireBirthLawCageRing(ring);
	}
}

// B或能力清掉结界后只补缺失部分；外域用最内圈作为存活哨兵，
// 不按固定时间盲目重复叠加上千发静态结界弹。
void RefillBirthLawCage()
{
	float center_x{}, center_y{};
	BirthLawCenter(center_x, center_y);
	const int exterior_sentinel_count = std::max(24, static_cast<int>(
		ceilf(kTwoPi * kBirthLawExteriorStartRadius
			/ kBirthLawExteriorArcSpacing)));
	const int exterior_remaining = Danmaku_CountOrbitingBullets(
		center_x, center_y, kBirthLawExteriorStartRadius);
	if (exterior_remaining < exterior_sentinel_count / 4) {
		FireBirthLawExteriorVeil();
	}
	for (int ring = 0; ring < 3; ++ring) {
		const int remaining = Danmaku_CountOrbitingBullets(
			center_x, center_y, kBirthLawCageRadii[ring], 2.0f, 0.5f);
		if (remaining < kBirthLawCageCounts[ring] / 4) {
			FireBirthLawCageRing(ring);
		}
	}
}

// 从胎核内部发出一圈放射弹，避免胎核与出生圈之间留下夹层安定点。
// 每圈只缺一个宽口，缺口每拍固定
// 移动；奇数轮逆时针、偶数轮顺时针，每16秒回到玩家初始的下方位置。
void FireBirthLawWave(int cycle, int wave)
{
	float center_x{}, center_y{};
	BirthLawCenter(center_x, center_y);
	const int rank = std::min(cycle / 2, 2);
	const int count = 44 + rank * 6;
	const float direction = (cycle & 1) == 0 ? 1.0f : -1.0f;
	const float gap_step = 0.205f + rank * 0.010f;
	const float gap_center = kPi * 0.5f + direction * wave * gap_step;
	const float gap_half_width = 0.385f - rank * 0.012f;
	const float offset = (wave & 1) != 0 ? kPi / count : 0.0f;
	const float speed = 94.0f + rank * 7.0f;
	const float spacing = kTwoPi / count;

	for (int i = 0; i < count; ++i) {
		const float angle = offset + i * spacing;
		const float gap_distance = AngleDistance(angle, gap_center);
		if (gap_distance < gap_half_width) continue;
		const bool gap_marker = gap_distance < gap_half_width + spacing * 0.82f;
		const int marker_interval = 9 - rank * 2;
		const bool beat_marker = !gap_marker
			&& (i + wave) % marker_interval == 0;
		Danmaku_FireQuiet(
			gap_marker || beat_marker ? KBulletMid : KBulletSmall,
			gap_marker ? kIvory : Palette(cycle + wave / 2 + i / 9),
			center_x + cosf(angle) * 28.0f,
			center_y + sinf(angle) * 28.0f,
			angle, speed,
			0.0f, 0.0f, 0.44f);
	}

	// 每两圈有一股细窄热流横穿胎核中心。即使玩家借B穿进内圈，
	// 正中央也必须按同一旋转节拍移动，不能成为第二个安定点。
	if ((wave & 1) == 0) {
		const float sweep_angle = gap_center + direction * kPi * 0.5f;
		for (int lane = -1; lane <= 1; ++lane) {
			const float side_x = -sinf(sweep_angle) * lane * 20.0f;
			const float side_y = cosf(sweep_angle) * lane * 20.0f;
			Danmaku_FireQuiet(
				lane == 0 ? KBulletMid : KBulletSmall,
				lane == 0 ? kIvory : Palette(cycle + wave + lane),
				center_x - cosf(sweep_angle) * 72.0f + side_x,
				center_y - sinf(sweep_angle) * 72.0f + side_y,
				sweep_angle, 62.0f + rank * 5.0f,
				0.0f, 0.0f, 0.42f);
		}
	}

	if (wave == 0) {
		const XMFLOAT4& color = Palette(cycle + 2);
		Danmaku_Flash({ color.x, color.y, color.z, 0.11f }, 0.22f);
	}
}

// 慢速随机Ring只作为规律主环上的“绽放层”：不读取玩家位置，出生后先有
// 无判定距离；32秒与64秒后分别增加一层花瓣并缩短间隔，逐步变得华丽。
void FireBirthLawRandomBloom(int bloom, float event_time)
{
	float center_x{}, center_y{};
	BirthLawCenter(center_x, center_y);
	const int rank = event_time < 32.0f ? 0 : (event_time < 64.0f ? 1 : 2);
	const float random_angle =
		static_cast<float>(std::rand() % 1001) / 1000.0f * kTwoPi;
	const float random_radius = 42.0f
		+ static_cast<float>(std::rand() % 1001) / 1000.0f * 198.0f;
	const float origin_x = center_x + cosf(random_angle) * random_radius;
	const float origin_y = center_y + sinf(random_angle) * random_radius;
	const int count = 8 + rank * 3;
	const int layer_count = 1 + rank;
	const float offset =
		static_cast<float>(std::rand() % 1001) / 1000.0f * kTwoPi;

	for (int layer = 0; layer < layer_count; ++layer) {
		const float layer_offset = offset + layer * kPi / count;
		for (int i = 0; i < count; ++i) {
			const float angle = layer_offset + i * kTwoPi / count;
			Danmaku_FireQuiet(
				(i + layer) % 7 == 0 ? KBulletMid : KBulletSmall,
				Palette(bloom + layer * 2 + i / 3 + rank),
				origin_x, origin_y, angle,
				44.0f + rank * 4.0f + layer * 13.0f,
				0.0f, 0.0f, 0.68f);
		}
	}
}

// 最后四秒不再叠新规则，只让 Boss 周围的四层胎冠高速旋转收束演出。
// 此时第六轮的缺口圆环仍在通过玩家区，不会出现四秒空窗。
void FireBirthLawFinalCrown(float x, float y)
{
	for (int ring = 0; ring < 4; ++ring) {
		const int count = 30 + ring * 10;
		const float direction = (ring & 1) == 0 ? 1.0f : -1.0f;
		for (int i = 0; i < count; ++i) {
			Danmaku_FireOrbitRelease(
				i % 10 == 0 ? KBulletMid : KBulletSmall,
				Palette(ring + i / 10 + 2),
				x, y + 28.0f,
				i * kTwoPi / static_cast<float>(count),
				142.0f + ring * 36.0f,
				direction * (2.25f + ring * 0.31f),
				120.0f, 0.0f,
				0.0f, 0.15f, false);
		}
	}
}
}

// 胎符「灼熱の鼓動」：双心室弧墙、停搏回声、四方喷流与场外余热。
void Stage4BossSpell1(float x, float y, float t, float dt)
{
	FlashPhaseStart(t, dt, kRose);
	if (Crossed(t, dt, 16.0f) || Crossed(t, dt, 32.0f)) {
		Danmaku_Flash({ kIvory.x, kIvory.y, kIvory.z, 0.18f }, 0.34f);
	}
	ForEachGridCrossing(t, dt, kStrongBeat, kStrongBeat,
		[&](int pulse, float event_time) {
			FireHeartbeatPulse(x, y, pulse, event_time);
		});
	ForEachGridCrossing(t, dt, kBar, kBar,
		[&](int pulse, float) {
			FireHeartbeatSidePulse(pulse);
		});
}

// 卵符「万象を孕む器」：五、七、九枚卵分布全场，低密度慢速孵化。
void Stage4BossSpell2(float x, float y, float t, float dt)
{
	FlashPhaseStart(t, dt, kIvory);
	if (Crossed(t, dt, 16.0f) || Crossed(t, dt, 32.0f)) {
		Danmaku_Flash({ kGold.x, kGold.y, kGold.z, 0.20f }, 0.38f);
	}
	constexpr float kEggWavePeriod{ kBar * 3.0f };
	ForEachGridCrossing(t, dt, kEggWavePeriod, kStrongBeat,
		[&](int wave, float event_time) {
			FireEggAssembly(x, y, wave, event_time);
		});
	ForEachGridCrossing(t, dt, kEggWavePeriod, kStrongBeat + 1.00f,
		[&](int wave, float event_time) {
			FireEggHatch(wave, event_time - 1.00f);
		});
}

// 禁忌「六道の臍帯」：原有回廊外再叠五条围绕 Boss 生长的红色副脐带。
void Stage4BossSpell3(float x, float y, float t, float dt)
{
	FlashPhaseStart(t, dt, kViolet);
	ForEachGridCrossing(t, dt, kBeat / 3.0f, 0.45f,
		[&](int tick, float event_time) {
			FireCordSection(x, y, tick, event_time);
		});
	ForEachGridCrossing(t, dt, kBeat * 0.625f, 0.62f,
		[&](int tick, float) {
			FireRedCordVeil(x, y, tick);
		});
	ForEachGridCrossing(t, dt, kBar * 1.5f, kBar * 1.5f,
		[&](int wave, float) {
			FireCordRandomRing(wave);
		});
	ForEachGridCrossing(t, dt, kBar * 4.0f, kBar * 4.0f,
		[&](int, float) {
			Danmaku_Flash({ kCyan.x, kCyan.y, kCyan.z, 0.12f }, 0.25f);
		});
	if (Crossed(t, dt, 16.0f) || Crossed(t, dt, 32.0f)) {
		Danmaku_Flash({ kCyan.x, kCyan.y, kCyan.z, 0.19f }, 0.36f);
	}
}

// 零界「infinite;0」：参数曲线本身就是弹源，双轨在零点交错解放。
void Stage4BossSpell4(float x, float y, float t, float dt)
{
	FlashPhaseStart(t, dt, kCyan);

	// 心脏外的高速转环保留到符卡结束，只作为零界核心的演出层；
	// 轨道期间无碰撞，不把靠近 Boss 的玩家直接锁死。
	if (Crossed(t, dt, 0.12f)) {
		constexpr int kHaloCount{ 48 };
		for (int i = 0; i < kHaloCount; ++i) {
			Danmaku_FireOrbitRelease(
				i % 8 == 0 ? KBulletMid : KBulletSmall,
				Palette(i / 8),
				x, y + 24.0f,
				i * kTwoPi / kHaloCount,
				232.0f, 5.8f,
				120.0f, 0.0f,
				0.0f, 0.10f, false);
		}
	}

	ForEachGridCrossing(t, dt, kBeat / 2.0f, kStrongBeat,
		[&](int tick, float event_time) {
			FireLemniscateSamples(tick, event_time);
		});
	ForEachGridCrossing(t, dt, kBeat, kStrongBeat,
		[&](int pulse, float) {
			FireZeroAmbientField(pulse);
		});
	ForEachGridCrossing(t, dt, kBar * 2.0f, kBar * 2.0f,
		[&](int pulse, float) {
			FireZeroBoundaryIntrusion(pulse);
		});
	ForEachGridCrossing(t, dt, kBar, kBar,
		[&](int, float) {
			Danmaku_Flash({ 0.46f, 0.30f, 1.0f, 0.075f }, 0.16f);
		});
	if (Crossed(t, dt, 18.0f) || Crossed(t, dt, 36.0f)) {
		Danmaku_Flash({ kMagenta.x, kMagenta.y, kMagenta.z, 0.19f }, 0.36f);
	}
}

// 混沌「五つの未生」：顺行、逆行副星、轮换缺一顶的五角牢笼。
void Stage4BossSpell5(float x, float y, float t, float dt)
{
	(void)x;
	(void)y;
	FlashPhaseStart(t, dt, kViolet);
	ForEachGridCrossing(t, dt, kStrongBeat, kStrongBeat,
		[&](int step, float event_time) {
			if (event_time < 38.0f) {
				FirePentagramStep(step, false, false);
			}
			else {
				FirePentagramMissingStep(step);
			}
		});
	ForEachGridCrossing(t, dt, kStrongBeat, kStrongBeat + kBeat,
		[&](int step, float event_time) {
			if (event_time >= 22.0f && event_time < 38.0f) {
				FirePentagramStep(step, true, true);
			}
		});
	if (Crossed(t, dt, 22.0f) || Crossed(t, dt, 38.0f)) {
		Danmaku_Flash({ kIvory.x, kIvory.y, kIvory.z, 0.21f }, 0.40f);
	}
	ForEachGridCrossing(t, dt, kStrongBeat * 5.0f, kStrongBeat * 5.0f,
		[&](int, float) {
			Danmaku_Flash({ kGold.x, kGold.y, kGold.z, 0.095f }, 0.18f);
		});
	ForEachGridCrossing(t, dt, kStrongBeat, kStrongBeat,
		[&](int wave, float) {
			FirePentagramRandomRing(wave);
		});
}

// 「混沌の温床 -万魔誕生-」：六轮固定规律的旋转结界耐久终符。
void Stage4BossSpell6(float x, float y, float t, float dt)
{
	FlashPhaseStart(t, dt, kRose);

	// 一次成形、全程旋转的环形结界。1.2秒成形预告后才开启判定。
	if (Crossed(t, dt, 0.18f)) {
		FireBirthLawCage();
		Danmaku_Flash({ kIvory.x, kIvory.y, kIvory.z, 0.22f }, 0.46f);
	}
	ForEachGridCrossing(t, dt, 0.50f, 1.50f,
		[&](int, float) {
			RefillBirthLawCage();
		});

	// 六轮完全相同的16秒乐句：12道缺口圆环、约10秒攻击、约6秒收束与回位。
	// 结构不再随机；旋转方向每轮交替，96秒内恰好完整演出六轮。
	for (int cycle = 0; cycle < kBirthLawCycleCount; ++cycle) {
		const float cycle_start = cycle * kBirthLawCycle;
		for (int wave = 0; wave < kBirthLawWaveCount; ++wave) {
			const float mark = cycle_start + kBirthLawWaveStart
				+ wave * kBirthLawWaveStep;
			if (Crossed(t, dt, mark)) {
				FireBirthLawWave(cycle, wave);
			}
		}
		if (Crossed(t, dt, cycle_start + 12.10f)) {
			Danmaku_Flash({ kGold.x, kGold.y, kGold.z, 0.08f }, 0.18f);
		}
	}

	ForEachGridCrossing(t, dt, 4.80f, 4.00f,
		[&](int bloom, float event_time) {
			if (event_time < 32.0f) FireBirthLawRandomBloom(bloom, event_time);
		});
	ForEachGridCrossing(t, dt, 3.40f, 32.60f,
		[&](int bloom, float event_time) {
			if (event_time < 64.0f) FireBirthLawRandomBloom(bloom + 16, event_time);
		});
	ForEachGridCrossing(t, dt, 2.60f, 64.60f,
		[&](int bloom, float event_time) {
			if (event_time < 96.0f) FireBirthLawRandomBloom(bloom + 32, event_time);
		});
	if (Crossed(t, dt, 32.0f) || Crossed(t, dt, 64.0f)) {
		Danmaku_Flash({ kMagenta.x, kMagenta.y, kMagenta.z, 0.16f }, 0.32f);
	}

	// 六轮全部打完后才进入四秒收束；只加演出胎冠，不再插入新的不相干攻击。
	if (Crossed(t, dt, 96.08f)) {
		FireBirthLawFinalCrown(x, y);
		Danmaku_Flash({ kRose.x, kRose.y, kRose.z, 0.26f }, 0.52f);
	}
	if (Crossed(t, dt, 99.20f)) {
		Danmaku_Flash({ 1.0f, 0.72f, 0.34f, 0.34f }, 0.68f);
	}
}
