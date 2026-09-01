//=============================================================================
// 关卡的全部内容数据（剧本/BOSS/弹幕设计都在这里）
//=============================================================================
#include "stagedata.h"
#include "danmaku.h"
#include "playfield.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "pattern.h"
#include "player.h"
#include "card_system.h"
#include "stage4_boss_patterns.h"

// boss的节拍器 每一个弹幕的单独计算

static constexpr float kBPi = 3.14159265f;

//============================ 通用立绘 ============================
static const wchar_t* kReimuFiles[]{
	L"Assets/Images/Character/Reimu/Reimu_Normal.png",    // 0 号表情：普通
	L"Assets/Images/Character/Reimu/Reimu_AngrySmall.png",     // 1 号表情：不爽
};

//============================ 第一面 ============================

static const DialogueLine kStage1Opening[]{
	{ kSideLeft, 0, L"博麗霊夢", L"あ～つ～い～……。" },
	{ kSideLeft, 1, L"博麗霊夢", L"これは普通じゃないわね。やっぱり何かある。" },
	{ kSideLeft, 0, L"博麗霊夢", L"どこへ向かえばいいか分からないけど……。" },
	{ kSideLeft, 0, L"博麗霊夢", L"まずは手掛かりとカードを集めましょう。" }, };

static const DialogueScript kStage1OpeningScript{
	kReimuFiles, 2,      // 左侧：灵梦 2 张差分
	kReimuFiles, 0,          // 右侧：没人（独白）
	kStage1Opening,
	static_cast<int>(sizeof(kStage1Opening) / sizeof(kStage1Opening[0])),
	// 自动计算
};

//BOSS

static void Stage1BossNonspell1(float x, float y, float t, float dt)
{
	if (BossFireEvery(0, 0.9f, dt)) {
		Danmaku_FireNWay(
			KBulletSmall,
			{ 1.0f, 0.4f, 0.4f, 1.0f },
			x,
			y,
			Danmaku_AngleToPlayer(x, y),
			10.0f * kBPi / 180.0f,
			5,
			320.0f
		);
	}

	if (BossFireEvery(1, 2.2f, dt)) {
		Danmaku_FireRing(
			KBulletMid,
			{ 0.4f, 0.7f, 1.0f, 1.0f },
			x,
			y,
			t,
			22,
			170.0f
		);
	}
}

//-----------------------------------------------------------------------------
// 符卡 1：双向螺旋 + 大玉自机狙
//-----------------------------------------------------------------------------
static void Stage1BossSpell1(float x, float y, float t, float dt)
{
	if (BossFireEvery(0, 0.05f, dt)) {

		// 顺时针
		Danmaku_FireRing(
			KBulletSmall,
			{ 0.9f, 0.5f, 1.0f, 1.0f },
			x,
			y,
			t * 2.4f,
			3,
			240.0f,
			0.0f,
			0.25f
		);

		// 逆时针
		Danmaku_FireRing(
			KBulletSmall,
			{ 0.5f, 0.9f, 1.0f, 1.0f },
			x,
			y,
			-t * 2.4f,
			3,
			240.0f,
			0.0f,
			-0.25f
		);
	}

	if (BossFireEvery(1, 1.6f, dt)) {
		Danmaku_Fire(
			KBulletLarge,
			{ 1.0f, 0.3f, 0.3f, 1.0f },
			x,
			y,
			Danmaku_AngleToPlayer(x, y),
			300.0f
		);
	}
}

//-----------------------------------------------------------------------------
// 符卡 2：减速失误开花弹（往后飞） + 2-way 自机狙
//-----------------------------------------------------------------------------
static void Stage1BossSpell2(float x, float y, float t, float dt)
{
	if (BossFireEvery(0, 0.8f, dt)) {
		Danmaku_FireRing(
			KBulletMid,
			{ 1.0f, 0.8f, 0.3f, 1.0f },
			x,
			y,
			t * 1.7f,
			26,
			380.0f,
			-180.0f,
			0.0f
		);
	}

	if (BossFireEvery(1, 0.2f, dt)) {
		Danmaku_FireNWay(
			KBulletSmall,
			{ 1.0f, 0.4f, 0.4f, 1.0f },
			x,
			y,
			Danmaku_AngleToPlayer(x, y),
			24.0f * kBPi / 180.0f,
			2,
			340.0f
		);
	}
}

// ---- BOSS的阶段表 ----
static const BossPhase kStage1BossPhases[]{
	{ nullptr,                 3200, 30.0f,      0, Stage1BossNonspell1 },
	{ L"魔符「星屑の散華」",   3800, 45.0f, 100000, Stage1BossSpell1    },
	{ L"「スペルカードって……こうやるんだよね？」開花の呪い",
	  4200, 50.0f, 1000, Stage1BossSpell2 },
};

// ---- 战前/战后对话（复用第 8 章的立绘差分表 kReimuFiles）----
static const wchar_t* kBoss1Files[]{
	L"Assets/Images/Character/1DBOSS_EMO/emo_Normal.png",
	L"Assets/Images/Character/1DBOSS_EMO/emo_Agury.png",
};

static const DialogueLine kStage1PreTalk[]{
	{ kSideRight, 0, L"？？？",      L"止まれ～～！" },
	{ kSideLeft,  0, L"博麗霊夢", L"？" },
	{ kSideRight, 0, L"？？？",      L"これ以上、先へ飛んじゃ駄目だよ？" },
	{ kSideLeft,  0, L"博麗霊夢", L"あんた、誰よ。" },
	{ kSideRight, 0, L"EMO",      L"私はEMO。" },
	{ kSideRight, 0, L"EMO",      L"中国語だと、ちょうど――" },
	{ kSideRight, 0, L"EMO",      L"『悪魔』みたいな発音なんだよ。" },
	{ kSideLeft,  0, L"博麗霊夢", L"どうでもいいわ。" },
	{ kSideLeft,  0, L"博麗霊夢", L"今まで見たことがないわね。" },
	{ kSideLeft,  0, L"博麗霊夢", L"外から来た妖怪？" },
	{ kSideLeft,  1, L"博麗霊夢", L"それにしても、ずいぶん大げさな格好ね。" },
	{ kSideRight, 0, L"EMO",      L"可愛くない？" },
	{ kSideRight, 1, L"EMO",      L"とにかく、この先は通行禁止～！" },
	{ kSideRight, 1, L"EMO",      L"早く帰りなよ～、空を飛ぶ人間～。" },
	{ kSideLeft,  1, L"博麗霊夢", L"やっぱり、一度ぶん殴るしかないみたいね。" },
	{ kSideRight, 0, L"EMO",      L"？" }, };

static const DialogueLine kStage1PostTalk[]{
	{ kSideRight, 1, L"EMO",      L"何なのよ！　本当に面倒なルール！" },
	{ kSideRight, 1, L"EMO",      L"どうして弾幕がこっちへ戻ってくるのよ！" },
	{ kSideLeft,  0, L"博麗霊夢", L"勘は正しかったみたいね。" },
	{ kSideLeft,  0, L"博麗霊夢", L"この道を、そのまま進んでみましょう。" }, };

static const DialogueScript kStage1PreScript{
	kReimuFiles, 2, kBoss1Files, 2, kStage1PreTalk, 
	static_cast<int>(sizeof(kStage1PreTalk) / sizeof(kStage1PreTalk[0])),
};
static const DialogueScript kStage1PostScript{
	kReimuFiles, 2, kBoss1Files, 2, kStage1PostTalk, 	
	static_cast<int>(sizeof(kStage1PostTalk) / sizeof(kStage1PostTalk[0])),
};

static const BossDef kStage1Boss{
	L"EMO",                                      // 名字
	L"Assets/Images/Character/Boss1/boss_neutral.png", // 中立战斗小图
	L"Assets/Images/Character/Boss1/boss_left.png",    // 左飞战斗小图
	L"Assets/Images/Character/Boss1/boss_right.png",   // 右飞战斗小图
	L"Assets/Images/Character/1DBOSS_EMO/emo_Normal.png", // 符卡大立绘
	128.0f,                                        // 战斗小图显示高度
	kStage1BossPhases, 3,                          // 阶段表与数量
	& kStage1PreScript,& kStage1PostScript,         // 对话脚本
	1,
};


//============================ 第二面 ============================
static void Stage2BossNonspell1(float x, float y, float t, float dt)
{
	if (BossFireEvery(0, 0.14f, dt)) {
		// 绿色自机狙扇形，频率、弹数和速度全部提高。
		Danmaku_FireNWay(KBulletSmall, { 0.4f, 1.0f, 0.6f, 1.0f },
			x, y, Danmaku_AngleToPlayer(x, y),
			4.2f * kBPi / 180.0f, 9, 230.0f);
	}
}

static void Stage2BossSpell1(float x, float y, float t, float dt)
{
	// 冥符「混沌世界」：六列蓝弹高速下落，在下方停顿、预警，再次高速启动。
	if (BossFireEvery(0, 0.25f, dt)) {
		const float side = (fmodf(t, 2.0f) < 1.0f) ? 1.0f : -1.0f;
		const float center_angle = kBPi * 0.5f;
		const float step = 3.5f * kBPi / 180.0f;
		for (int i = 0; i < 6; ++i) {
			const float angle = center_angle + (i - 2.5f) * step;
			Danmaku_FireStopGo(
				KBulletMid, { 0.3f, 0.8f, 1.0f, 1.0f },
				x + side * 180.0f, y, angle,
				950.0f, 900.0f,   // 高速进入，约一秒后减速到零
				1.55f, 850.0f,    // 短暂停顿后重新高速启动
				0.35f);           // 重启前闪烁警告
		}
	}
	if (BossFireEvery(1, 2.0f, dt)) {
		Danmaku_Fire(KBulletLarge, { 1.0f, 0.4f, 0.4f, 1.0f },
			x, y, Danmaku_AngleToPlayer(x, y), 380.0f);
	}
	if (BossFireEvery(2, 0.20f, dt)) {
		Danmaku_FireRing(KBulletSmall, { 0.55f, 0.45f, 1.0f, 1.0f },
			x, y, t * 1.4f, 14, 210.0f);
	}
}

static void Stage2BossNonspell2(float x, float y, float t, float dt)
{
	// 第二次非符：旋转圆环负责铺场，三向自机狙负责切断站桩。
	if (BossFireEvery(0, 0.72f, dt)) {
		Danmaku_FireRing(KBulletMid, { 0.45f, 0.75f, 1.0f, 1.0f },
			x, y, -t * 0.85f, 24, 205.0f);
	}
	if (BossFireEvery(1, 1.05f, dt)) {
		Danmaku_FireNWay(KBulletSmall, { 1.0f, 0.45f, 0.30f, 1.0f },
			x, y, Danmaku_AngleToPlayer(x, y),
			13.0f * kBPi / 180.0f, 3, 310.0f);
	}
}

static void Stage2BossSpell2(float x, float y, float t, float dt)
{
	// 剣符「蒼月一閃」：四条正反高速螺旋限制活动范围。
	if (BossFireEvery(0, 0.045f, dt)) {
		Danmaku_Fire(KBulletSmall, { 0.35f, 0.75f, 1.0f, 1.0f },
			x, y, t * 7.2f, 195.0f);
		Danmaku_Fire(KBulletSmall, { 0.35f, 0.75f, 1.0f, 1.0f },
			x, y, kBPi - t * 7.2f, 195.0f);
		Danmaku_Fire(KBulletSmall, { 0.35f, 0.75f, 1.0f, 1.0f },
			x, y, kBPi * 0.5f + t * 7.2f, 195.0f);
		Danmaku_Fire(KBulletSmall, { 0.35f, 0.75f, 1.0f, 1.0f },
			x, y, kBPi * 1.5f - t * 7.2f, 195.0f);
	}

	// 每三秒发射一次与瞄准方向垂直排列的五弹高速斩线。
	if (BossFireEvery(1, 3.0f, dt)) {
		const float aimed = Danmaku_AngleToPlayer(x, y);
		const float normal_x = -sinf(aimed);
		const float normal_y = cosf(aimed);
		for (int i = -2; i <= 2; ++i) {
			Danmaku_Fire(KBulletMid, { 0.75f, 0.90f, 1.0f, 1.0f },
				x + normal_x * i * 22.0f,
				y + normal_y * i * 22.0f,
				aimed, 1120.0f);
		}
	}
}

static void Stage2BossSpell3(float x, float y, float t, float dt)
{
	// 魔操「蒼翼人形」：连续人形弹墙的缺口缓慢摆动，连成蜿蜒蛇道。
	if (BossFireEvery(0, 0.20f, dt)) {
		const float gap_x = PLAYFIELD_CENTER_X + sinf(t * 1.10f) * 225.0f;
		constexpr float kSpacing{ 27.0f };
		constexpr float kGapWidth{ 140.0f };
		for (float bullet_x = PLAYFIELD_LEFT + 10.0f;
			bullet_x <= PLAYFIELD_RIGHT - 10.0f;
			bullet_x += kSpacing) {
			if (fabsf(bullet_x - gap_x) < kGapWidth * 0.5f) continue;
			Danmaku_Fire(KBulletDoll, { 1.0f, 1.0f, 1.0f, 1.0f },
				bullet_x, PLAYFIELD_TOP + 8.0f,
				kBPi * 0.5f, 265.0f);
		}
	}

	if (BossFireEvery(1, 0.60f, dt)) {
		Danmaku_FireRing(KBulletSmall, { 1.0f, 0.25f, 0.30f, 1.0f },
			x, y, -t * 1.25f, 22, 185.0f);
	}
}

static void Stage2BossSpell4(float x, float y, float t, float dt)
{
	// 禁忌「地獄投影」：七臂螺旋缓慢向外展开。
	if (BossFireEvery(0, 0.055f, dt)) {
		Danmaku_FireRing(KBulletSmall, { 0.85f, 0.25f, 0.35f, 1.0f },
			x, y, t * 5.8f, 7, 230.0f, 0.0f, 0.22f);
	}

	// 每轮左右各出现一只人形弹；数量增加，但以慢速横穿。
	if (BossFireEvery(1, 0.14f, dt)) {
		const float range = PLAYFIELD_HEIGHT - 160.0f;
		for (int side = 0; side < 2; ++side) {
			const bool from_left = side == 0;
			const float random_y = PLAYFIELD_TOP + 80.0f
				+ range * (static_cast<float>(std::rand() % 1000) / 999.0f);
			const float jitter =
				(static_cast<float>(std::rand() % 121) - 60.0f) * 0.0010f;
			const float angle = (from_left ? 0.0f : kBPi) + jitter;
			const float bullet_x =
				from_left ? PLAYFIELD_LEFT + 4.0f : PLAYFIELD_RIGHT - 4.0f;
			const float speed =
				(145.0f + static_cast<float>(std::rand() % 76)) * 0.5f;
			Danmaku_Fire(KBulletDoll, { 1.0f, 0.72f, 0.82f, 1.0f },
				bullet_x, random_y, angle, speed);
		}
	}
}
static const BossPhase kStage2BossPhases[]{
	{ nullptr,                 2600, 30.0f,      0, Stage2BossNonspell1 },
	{ L"冥符「混沌世界」",     3800, 45.0f, 200000, Stage2BossSpell1 },
	{ nullptr,                 3800, 35.0f,      0, Stage2BossNonspell2 },
	{ L"剣符「蒼月一閃」",     4000, 45.0f, 220000, Stage2BossSpell2 },
	{ L"魔操「蒼翼人形」",     2000, 19.0f, 240000, Stage2BossSpell3 },
	{ L"禁忌「地獄投影」",     4800, 50.0f, 260000, Stage2BossSpell4 },
};
static const wchar_t* kBoss2Files[]{
	L"Assets/Images/Character/2DBOSS_AotsukiRin/Aotsuki_Normal.png",
	L"Assets/Images/Character/2DBOSS_AotsukiRin/Aotsuki_Attack.png",
};
static const DialogueLine kStage2Pre[]{
	{ kSideRight, 0, L"？？？",      L"ここまでよ、人間。" },
	{ kSideRight, 0, L"？？？",      L"これ以上、先へ進ませる" },
	{ kSideRight, 0, L"？？？",      L"わけにはいかない。" },
	{ kSideLeft,  1, L"博麗霊夢", L"つまり、暑さの元凶は" },
	{ kSideLeft,  1, L"博麗霊夢", L"この先にいるってことね？" },
	{ kSideRight, 0, L"？？？",      L"……。" },
	{ kSideRight, 1, L"？？？",      L"EMOほど甘く見ないことね。" },
	{ kSideLeft,  0, L"博麗霊夢", L"まず名乗るべきじゃないの？" },
	{ kSideRight, 0, L"蒼月 凛",  L"……蒼月 凛。" },
	{ kSideLeft,  0, L"博麗霊夢", L"それで、どういうことなの？" },
	{ kSideRight, 0, L"蒼月 凛",  L"暑いのは悪いこと？" },
	{ kSideRight, 0, L"蒼月 凛",  L"肉食動物はいつも冬に死んでいく。" },
	{ kSideLeft,  1, L"博麗霊夢", L"質問に質問で返さないでよ。" },
	{ kSideLeft,  0, L"博麗霊夢", L"夏に渇き死ぬ動物だって" },
	{ kSideLeft,  0, L"博麗霊夢", L"少なくないでしょ。" },
	{ kSideRight, 1, L"蒼月 凛",  L"馬鹿馬鹿しい。" },
	{ kSideRight, 1, L"蒼月 凛",  L"ここのもてなしは、こういうものなの？" },
	{ kSideLeft,  1, L"博麗霊夢", L"あんたたちのせいでしょう？" },
	{ kSideLeft,  0, L"博麗霊夢", L"あちこちに変なカードが現れてる。" },
	{ kSideLeft,  0, L"博麗霊夢", L"そのうえ暑い。" },
	{ kSideRight, 1, L"蒼月 凛",  L"見舞いの品は、あなたの命でいいわ！" },
	{ kSideLeft,  1, L"博麗霊夢", L"全然話を聞いてないじゃない。" },
};
static const DialogueLine kStage2Post[]{
	{ kSideRight, 1, L"蒼月 凛",  L"うぅ……。" },
	{ kSideLeft,  0, L"博麗霊夢", L"怪しい洞窟、発見～。" },
};
static const DialogueScript kStage2PreScript{
	kReimuFiles, 2, kBoss2Files, 2, kStage2Pre,
	static_cast<int>(sizeof(kStage2Pre) / sizeof(kStage2Pre[0])),
};
static const DialogueScript kStage2PostScript{
	kReimuFiles, 2, kBoss2Files, 2, kStage2Post,
	static_cast<int>(sizeof(kStage2Post) / sizeof(kStage2Post[0])),
};

static const BossDef kStage2Boss{
	L"蒼月 凛",                                      // 名字
	L"Assets/Images/Character/Boss2/boss_neutral.png", // 中立战斗小图
	L"Assets/Images/Character/Boss2/boss_left.png",    // 左飞战斗小图
	L"Assets/Images/Character/Boss2/boss_right.png",   // 右飞战斗小图
	L"Assets/Images/Character/2DBOSS_AotsukiRin/Aotsuki_Attack.png", // 符卡大立绘
	128.0f,                                        // 战斗小图显示高度
	kStage2BossPhases, 6,                          // 非符→符卡→非符→符卡→符卡→符卡
	&kStage2PreScript, &kStage2PostScript,          // 对话脚本
	2,												// 掉2张卡
};

//============================ 第三面（最终面）============================
static void Stage3BossNonspell1(float x, float y, float t, float dt)
{
	constexpr DirectX::XMFLOAT4 kStarColor{ 0.42f, 0.72f, 1.00f, 1.0f };

	// 每两秒补一发中玉自机狙，独立于六芒星的循环节拍。
	if (BossFireEvery(1, 2.0f, dt)) {
		Danmaku_Fire(
			KBulletMid, kStarColor, x, y,
			Danmaku_AngleToPlayer(x, y), 420.0f);
	}

	// 固定朝向的三层六芒星区域。每轮沿同一轨道扩张，不互相乱穿。
	const bool first_shot = t <= dt * 1.5f;
	const bool next_cycle = BossFireEvery(0, 1.05f, dt);
	if (!first_shot && !next_cycle) return;

	constexpr float kHoldSeconds{ 0.55f };
	constexpr float kWarningSeconds{ 0.20f };
	constexpr float kExpandRate{ 1.55f }; // 离中心越远，移动越快，保持等比例放大
	constexpr float kTwistAngle{ 0.72f }; // 在向外方向上统一偏转，形成整体旋转
	constexpr float kRotation{ -kBPi * 0.5f };

	const auto fire_transform_bullet = [&](BulletKind kind, float bullet_x, float bullet_y) {
		const float dx = bullet_x - x;
		const float dy = bullet_y - y;
		const float distance = sqrtf(dx * dx + dy * dy);
		const float move_angle = atan2f(dy, dx) + kTwistAngle;
		const float move_speed = distance * kExpandRate;

		Danmaku_FireStopGo(
			kind, kStarColor, bullet_x, bullet_y, move_angle,
			0.0f, 0.0f, kHoldSeconds, move_speed, kWarningSeconds);
	};

	const auto fire_star = [&](float radius, int bullets_per_edge) {
		for (int triangle = 0; triangle < 2; ++triangle) {
			const float triangle_rotation = kRotation + triangle * kBPi / 3.0f;

			for (int edge = 0; edge < 3; ++edge) {
				const float a0 = triangle_rotation + edge * 2.0f * kBPi / 3.0f;
				const float a1 = triangle_rotation + (edge + 1) * 2.0f * kBPi / 3.0f;
				const float x0 = x + cosf(a0) * radius;
				const float y0 = y + sinf(a0) * radius;
				const float x1 = x + cosf(a1) * radius;
				const float y1 = y + sinf(a1) * radius;

				for (int i = 0; i < bullets_per_edge; ++i) {
					const float u = i / static_cast<float>(bullets_per_edge);
					const float bullet_x = x0 + (x1 - x0) * u;
					const float bullet_y = y0 + (y1 - y0) * u;
					fire_transform_bullet(KBulletSmall, bullet_x, bullet_y);
				}
			}
		}
	};

	// 三条平行星线共同组成一个有厚度的六芒星区域。
	fire_star(174.0f, 18);
	fire_star(140.0f, 15);
	fire_star(106.0f, 12);

	// 六个尖角用同色中玉收边，让星形轮廓一眼可辨。
	for (int point = 0; point < 6; ++point) {
		const float angle = kRotation + point * kBPi / 3.0f;
		const float bullet_x = x + cosf(angle) * 174.0f;
		const float bullet_y = y + sinf(angle) * 174.0f;
		fire_transform_bullet(KBulletMid, bullet_x, bullet_y);
	}

	// 六条固定骨架把区域分成六块，后续每轮都沿相同方向补充。
	for (int arm = 0; arm < 6; ++arm) {
		const float angle = kRotation + arm * kBPi / 3.0f;
		for (int i = 1; i <= 8; ++i) {
			const float radius = 20.0f + i * 18.0f;
			const float bullet_x = x + cosf(angle) * radius;
			const float bullet_y = y + sinf(angle) * radius;
			fire_transform_bullet(KBulletSmall, bullet_x, bullet_y);
		}
	}
}

// 取得当前大循环内的时间，弹幕的每一轮演出都用它分幕。
static float Stage3CycleTime(float t, float period)
{
	return fmodf(std::max(t, 0.0f), period);
}

// 只在“本帧跨过节拍点”时返回 true，用来做一次性展开、闪光和阶段切换。
static bool Stage3CrossedCycleMark(float t, float dt, float period, float mark)
{
	if (mark <= 0.0f && t <= dt * 1.5f) return true;
	if (t < mark) return false;
	const int cycle_index = static_cast<int>(floorf((t - mark) / period));
	const float occurrence = mark + cycle_index * period;
	return occurrence > t - dt && occurrence <= t;
}

static bool Stage3FormationPointVisible(float x, float y)
{
	return x >= PLAYFIELD_LEFT - 12.0f
		&& x <= PLAYFIELD_RIGHT + 12.0f
		&& y >= PLAYFIELD_TOP - 12.0f
		&& y <= PLAYFIELD_BOTTOM + 12.0f;
}

// 在当前位置摆出一圈完整六芒星，所有弹会在同一节拍随机散开。
static void Stage3FireHexagramScatterLayer(
	float center_x, float center_y,
	float radius, float spacing,
	float release_delay,
	const DirectX::XMFLOAT4& color,
	float safe_x, float safe_y, float safe_radius)
{
	const float side_length = radius * 1.7320508f;
	const int bullets_per_edge = std::max(3,
		static_cast<int>(ceilf(side_length / spacing)));
	const float rotation = -kBPi * 0.5f;

	for (int triangle = 0; triangle < 2; ++triangle) {
		const float triangle_rotation = rotation + triangle * kBPi / 3.0f;
		for (int edge = 0; edge < 3; ++edge) {
			const float a0 = triangle_rotation + edge * 2.0f * kBPi / 3.0f;
			const float a1 = triangle_rotation + (edge + 1) * 2.0f * kBPi / 3.0f;
			const float x0 = center_x + cosf(a0) * radius;
			const float y0 = center_y + sinf(a0) * radius;
			const float x1 = center_x + cosf(a1) * radius;
			const float y1 = center_y + sinf(a1) * radius;

			for (int i = 0; i < bullets_per_edge; ++i) {
				const float u = i / static_cast<float>(bullets_per_edge);
				const float bullet_x = x0 + (x1 - x0) * u;
				const float bullet_y = y0 + (y1 - y0) * u;
				if (!Stage3FormationPointVisible(bullet_x, bullet_y)) continue;
				const float safe_dx = bullet_x - safe_x;
				const float safe_dy = bullet_y - safe_y;
				if (safe_dx * safe_dx + safe_dy * safe_dy
					< safe_radius * safe_radius) continue;
				Danmaku_FireDelayedScatter(
					KBulletSmall, color, bullet_x, bullet_y,
					release_delay, 112.0f, 176.0f, 0.48f);
			}
		}
	}
}

// 可移动的六芒星波：保留形状一起向外扩张，用于终符收尾。
static void Stage3FireMovingHexagram(
	float center_x, float center_y,
	float radius, float spacing, float speed,
	const DirectX::XMFLOAT4& color)
{
	const float side_length = radius * 1.7320508f;
	const int bullets_per_edge = std::max(3,
		static_cast<int>(ceilf(side_length / spacing)));
	const float rotation = -kBPi * 0.5f;

	for (int triangle = 0; triangle < 2; ++triangle) {
		const float triangle_rotation = rotation + triangle * kBPi / 3.0f;
		for (int edge = 0; edge < 3; ++edge) {
			const float a0 = triangle_rotation + edge * 2.0f * kBPi / 3.0f;
			const float a1 = triangle_rotation + (edge + 1) * 2.0f * kBPi / 3.0f;
			const float x0 = center_x + cosf(a0) * radius;
			const float y0 = center_y + sinf(a0) * radius;
			const float x1 = center_x + cosf(a1) * radius;
			const float y1 = center_y + sinf(a1) * radius;
			for (int i = 0; i < bullets_per_edge; ++i) {
				const float u = i / static_cast<float>(bullets_per_edge);
				const float bullet_x = x0 + (x1 - x0) * u;
				const float bullet_y = y0 + (y1 - y0) * u;
				const float move_angle = atan2f(bullet_y - center_y, bullet_x - center_x);
				Danmaku_FireQuiet(KBulletSmall, color,
					bullet_x, bullet_y, move_angle, speed);
			}
		}
	}
}

// 散符「六芒星の散華」
static void Stage3BossSpell1(float x, float y, float t, float dt)
{
	constexpr float kCycle{ 10.40f };
	constexpr float kStarStart{ 0.88f };
	constexpr float kLayerInterval{ 0.23f };
	constexpr int kLayerCount{ 10 };
	constexpr float kReleaseMark{ 3.50f };
	const float cycle_time = Stage3CycleTime(t, kCycle);

	// 每轮先生成一圈高速旋转的小玉。它只负责开场演出，环绕一秒后高速向外退场，
	// 不会在 BOSS 移动后滞留成一圈脱离本体的静态装饰。
	if (Stage3CrossedCycleMark(t, dt, kCycle, 0.0f)) {
		constexpr int kOrbitCount{ 30 };
		for (int i = 0; i < kOrbitCount; ++i) {
			Danmaku_FireOrbitRelease(
				KBulletSmall,
				(i & 1)
					? DirectX::XMFLOAT4{ 1.00f, 0.14f, 0.24f, 1.0f }
					: DirectX::XMFLOAT4{ 1.00f, 0.66f, 0.20f, 1.0f },
				x, y + 22.0f, i * 2.0f * kBPi / kOrbitCount,
				76.0f, 5.80f, 1.05f, 760.0f,
				0.0f, 0.18f, false);
		}
	}

	// 第一幕：六个方位各射出一条高速弹线，保留封锁演出但不再用五重平行线压死走位。
	if (cycle_time < 0.92f && BossFireEvery(0, 0.052f, dt)) {
		const int pulse = static_cast<int>(cycle_time / 0.052f);
		for (int arm = 0; arm < 6; ++arm) {
			const float angle = -kBPi * 0.5f + arm * kBPi / 3.0f;
			const bool gold = (pulse % 4) == 0;
			Danmaku_Fire(
				gold ? KBulletMid : KBulletSmall,
				gold
					? DirectX::XMFLOAT4{ 1.00f, 0.72f, 0.24f, 1.0f }
					: DirectX::XMFLOAT4{ 1.00f, 0.10f, 0.20f, 1.0f },
				x + cosf(angle) * 38.0f,
				y + sinf(angle) * 38.0f,
				angle, 820.0f);
		}
	}

	// 第二幕：十层六芒星用更宽的边线采样由内到外点亮。
	// 边线采样从 34 拉宽到 48，既保留完整星形，又不再形成无法穿过的实墙。
	for (int layer = 0; layer < kLayerCount; ++layer) {
		const float birth_mark = kStarStart + layer * kLayerInterval;
		if (!Stage3CrossedCycleMark(t, dt, kCycle, birth_mark)) continue;
		const float radius = 62.0f + layer * 75.0f;
		const float mix = layer / static_cast<float>(kLayerCount - 1);
		const DirectX::XMFLOAT4 color{
			1.0f,
			0.30f - mix * 0.22f,
			0.34f - mix * 0.20f,
			1.0f };
		const DirectX::XMFLOAT2 player = GamePlayer_GetCenter();
		constexpr float kSafePocketRadius{ 154.0f };
		Stage3FireHexagramScatterLayer(
			x, y, radius, 48.0f,
			kReleaseMark - birth_mark, color,
			player.x, player.y, kSafePocketRadius);

		// 每层六个顶点用中玉钉住，大星不再只是一根细线。
		for (int point = 0; point < 6; ++point) {
			const float angle = -kBPi * 0.5f + point * kBPi / 3.0f;
			const float point_x = x + cosf(angle) * radius;
			const float point_y = y + sinf(angle) * radius;
			if (!Stage3FormationPointVisible(point_x, point_y)) continue;
			const float safe_dx = point_x - player.x;
			const float safe_dy = point_y - player.y;
			if (safe_dx * safe_dx + safe_dy * safe_dy
				< kSafePocketRadius * kSafePocketRadius) continue;
			Danmaku_FireDelayedScatter(
				KBulletMid, { 1.0f, 0.62f, 0.22f, 1.0f },
				point_x, point_y, kReleaseMark - birth_mark,
				74.0f, 126.0f, 0.48f);
		}
	}

	// 第三幕：全场闪白，整张星图同一拍从静态几何变成随机散落场。
	if (Stage3CrossedCycleMark(t, dt, kCycle, kReleaseMark)) {
		Danmaku_Flash({ 1.0f, 0.72f, 0.76f, 0.62f }, 0.26f);
	}
}

// 呪符「地獄投影・特異型」
static void Stage3BossSpell2(float x, float y, float t, float dt)
{
	constexpr float kCycle{ 8.20f };
	const float cycle_time = Stage3CycleTime(t, kCycle);

	// 七个投影核每轮重新展开，但不再清除上一轮弹幕，让连续螺旋自然衔接。
	if (Stage3CrossedCycleMark(t, dt, kCycle, 0.0f)) {
		for (int node = 0; node < 7; ++node) {
			const float angle = -kBPi * 0.5f + node * 2.0f * kBPi / 7.0f;
			Danmaku_FireOrbitRelease(
				KBulletLarge, { 0.94f, 0.34f, 0.76f, 1.0f },
				x, y + 26.0f, angle, 142.0f, 1.55f,
				2.72f, 108.0f, kBPi * 0.5f, 0.42f, false);
		}
	}

	// 开场后七臂螺旋持续到符卡结束。移除原先“跳过玩家方向”的特殊判断，
	// 因此所有方向都会发射；同时改为单层并拉宽节拍，避免开场重新变成必杀实墙。
	if (t >= 0.46f && BossFireEvery(0, 0.085f, dt)) {
		const int pulse = static_cast<int>(t / 0.085f);
		const float rotation = t * 3.15f;
		for (int arm = 0; arm < 7; ++arm) {
			const float angle = rotation + arm * 2.0f * kBPi / 7.0f;
			Danmaku_Fire(KBulletSmall,
				(pulse + arm) & 1
					? DirectX::XMFLOAT4{ 1.0f, 0.22f, 0.40f, 1.0f }
					: DirectX::XMFLOAT4{ 0.46f, 0.48f, 1.0f, 1.0f },
				x, y + 22.0f, angle,
				176.0f + (arm % 3) * 9.0f,
				0.0f, ((pulse & 1) == 0 ? 0.085f : -0.085f));
		}
	}

	// 七个假身节点只做一次延迟锁定，不再与开场螺旋叠成粗实线。
	if (Stage3CrossedCycleMark(t, dt, kCycle, 2.92f)) {
		for (int node = 0; node < 7; ++node) {
			const float angle = -kBPi * 0.5f + node * 2.0f * kBPi / 7.0f;
			const float node_x = x + cosf(angle) * 226.0f;
			const float node_y = y + 48.0f + sinf(angle) * 118.0f;
			Danmaku_FireDelayedAim(
				KBulletMid, { 0.96f, 0.48f, 0.76f, 1.0f },
				node_x, node_y, 0.74f, 236.0f, 0.52f);
		}
	}

	// 人形波带在持续螺旋上方分幕入场，三层等距交错，保持投影的层次感。
	if (cycle_time >= 3.72f && cycle_time < 6.58f
		&& BossFireEvery(1, 0.100f, dt)) {
		const int pulse = static_cast<int>(cycle_time / 0.100f);
		for (int band = 0; band < 3; ++band) {
			const float band_y = PLAYFIELD_TOP + 285.0f + band * 305.0f
				+ sinf(t * 0.72f + band * 2.2f) * 38.0f;
			const float phase = pulse * 0.085f + band * 2.45f;
			Danmaku_FireSineWave(
				KBulletDoll, { 1.0f, 0.50f, 0.66f, 1.0f },
				PLAYFIELD_LEFT + 4.0f, band_y, 0.0f, 148.0f,
				0.23f, 3.9f, phase);
			Danmaku_FireSineWave(
				KBulletDoll, { 0.50f, 0.66f, 1.0f, 1.0f },
				PLAYFIELD_RIGHT - 4.0f, band_y + 34.0f, kBPi, 148.0f,
				0.23f, 3.9f, kBPi - phase);
		}
	}
}

// 未命名符卡 1：四层双色编织机。波形经线形成菱形孔隙，大型“梭子”则在孔隙间穿梭留下延迟弹尾。
static void Stage3BossSpell3(float x, float y, float t, float dt)
{
	constexpr float kCycle{ 7.20f };
	const float cycle_time = Stage3CycleTime(t, kCycle);

	// 四对经线持续相交，同一层的左右相位相反，交点会有规律地上下流动。
	if (BossFireEvery(0, 0.048f, dt)) {
		const int pulse = static_cast<int>(t / 0.048f);
		for (int band = 0; band < 4; ++band) {
			const float source_y = PLAYFIELD_TOP + 250.0f + band * 205.0f;
			const float phase = pulse * 0.085f + band * kBPi * 0.5f;
			Danmaku_FireSineWave(
				KBulletSmall, { 0.20f, 0.88f, 1.0f, 1.0f },
				PLAYFIELD_LEFT + 4.0f, source_y, 0.0f, 248.0f,
				0.34f, 5.0f, phase);
			Danmaku_FireSineWave(
				KBulletSmall, { 1.0f, 0.30f, 0.76f, 1.0f },
				PLAYFIELD_RIGHT - 4.0f, source_y + 28.0f, kBPi, 248.0f,
				0.34f, 5.0f, kBPi - phase);
		}
	}

	// 每轮四枚金色梭子从对侧孔隙交叉穿过，弹尾不立刻生效，先给玩家看清轨迹。
	for (int wave = 0; wave < 3; ++wave) {
		const float mark = 0.70f + wave * 2.05f;
		if (!Stage3CrossedCycleMark(t, dt, kCycle, mark)) continue;
		for (int lane = 0; lane < 4; ++lane) {
			const bool from_left = ((lane + wave) & 1) == 0;
			const float source_x = from_left ? PLAYFIELD_LEFT + 10.0f : PLAYFIELD_RIGHT - 10.0f;
			const float source_y = PLAYFIELD_TOP + 230.0f + lane * 215.0f;
			const float angle = from_left ? 0.17f : kBPi - 0.17f;
			Danmaku_FireDirectedTrailLeader(
				KBulletLarge, { 1.0f, 0.78f, 0.24f, 1.0f },
				KBulletSmall,
				from_left
					? DirectX::XMFLOAT4{ 0.32f, 0.78f, 1.0f, 1.0f }
					: DirectX::XMFLOAT4{ 1.0f, 0.34f, 0.68f, 1.0f },
				source_x, source_y, angle, 286.0f,
				0.034f, 1.06f, 158.0f,
				from_left ? 0.10f : -0.10f);
		}
	}

	// 黄金针从 BOSS 处锁定孔隙，迫使玩家每次穿过编织线后再小幅移位。
	if (cycle_time > 1.25f && BossFireEvery(1, 0.92f, dt)) {
		Danmaku_FireNWay(KBulletMid, { 1.0f, 0.82f, 0.22f, 1.0f },
			x, y, Danmaku_AngleToPlayer(x, y),
			7.0f * kBPi / 180.0f, 5, 346.0f);
	}
}

// 散符「虹彩の驟雨」：六枚大玉先环绕 BOSS，随后化为六个慢速彩色雨源。
static void Stage3BossSpell4(float x, float y, float t, float dt)
{
	constexpr float kCycle{ 6.20f };
	const float cycle_time = Stage3CycleTime(t, kCycle);
	static constexpr DirectX::XMFLOAT4 kRainColors[6]{
		{ 1.00f, 0.24f, 0.34f, 1.0f },
		{ 1.00f, 0.58f, 0.18f, 1.0f },
		{ 0.94f, 0.88f, 0.24f, 1.0f },
		{ 0.30f, 0.90f, 0.62f, 1.0f },
		{ 0.28f, 0.66f, 1.00f, 1.0f },
		{ 0.76f, 0.36f, 1.00f, 1.0f },
	};

	// 取消闪屏：每轮直接用六枚彩色大玉完成开场。
	if (Stage3CrossedCycleMark(t, dt, kCycle, 0.0f)) {
		// 不清除上一轮弹幕，让已经落下的彩雨自然离场。
		for (int node = 0; node < 6; ++node) {
			const float angle = -kBPi * 0.5f + node * kBPi / 3.0f;
			Danmaku_FireOrbitRelease(
				KBulletLarge, kRainColors[node], x, y + 24.0f,
				angle, 132.0f, 1.32f,
				5.35f, 104.0f, kBPi * 0.5f, 0.42f, false);
		}
	}

	// 大玉旋转半秒后，六个计算位置向随机的下方角度发射三向散射彩雨。
	// 六个雨源保留散射演出，但扩大每次发射间隔，避免与顶部雨幕叠成实墙。
	if (cycle_time >= 0.62f && cycle_time < 5.28f
		&& BossFireEvery(0, 1.200f, dt)) {
		for (int node = 0; node < 6; ++node) {
			const float orbit_angle = -kBPi * 0.5f
				+ node * kBPi / 3.0f + cycle_time * 1.32f;
			const float source_x = x + cosf(orbit_angle) * 132.0f;
			const float source_y = y + 24.0f + sinf(orbit_angle) * 132.0f;
			const float random_direction =
				static_cast<float>(std::rand() % 1001) / 1000.0f;
			const float rain_angle = kBPi * 0.5f
				+ (random_direction * 2.0f - 1.0f) * 0.26f;
			Danmaku_FireNWay(
				KBulletSmall, kRainColors[node], source_x, source_y,
				rain_angle, 11.0f * kBPi / 180.0f, 3,
				122.0f + node * 4.0f);
		}
	}

	// 顶部下降雨幕在第一次展开后持续到符卡结束；每一排的缺口随机生成，
	// 不再读取玩家坐标形成跟随式安全通道。行距、列距和缺口宽度留出可穿行空间。
	if (t >= 0.88f
		&& BossFireEvery(1, 0.360f, dt)) {
		const int wave = static_cast<int>(t / 0.360f);
		const float gap_random = static_cast<float>(std::rand() % 1001) / 1000.0f;
		const float gap_x = PLAYFIELD_LEFT + 108.0f
			+ gap_random * (PLAYFIELD_WIDTH - 216.0f);
		for (float bullet_x = PLAYFIELD_LEFT + 12.0f;
			bullet_x <= PLAYFIELD_RIGHT - 12.0f; bullet_x += 40.0f) {
			if (fabsf(bullet_x - gap_x) < 96.0f) continue;
			const int color_index = (static_cast<int>(bullet_x / 40.0f) + wave) % 6;
			const float drift = sinf(bullet_x * 0.018f + wave * 0.36f) * 0.07f;
			Danmaku_Fire(KBulletSmall, kRainColors[color_index],
				bullet_x, PLAYFIELD_TOP + 8.0f,
				kBPi * 0.5f + drift, 118.0f + (color_index % 3) * 5.0f);
		}
	}
}

// 结界本体：矩形大玉墙、旋转封条，以及铺满结界外区域的常驻人形弹。
static void Stage3BuildKillingCage(
	float cage_x, float cage_y, float half_width, float half_height,
	float wall_travel)
{
	const int formation_begin = Danmaku_ActiveCount();
	const DirectX::XMFLOAT4 red{ 0.96f, 0.14f, 0.24f, 1.0f };
	const DirectX::XMFLOAT4 dark_red{ 0.66f, 0.08f, 0.16f, 1.0f };
	const DirectX::XMFLOAT4 violet{ 0.66f, 0.24f, 0.94f, 1.0f };

	// 整个结界外部用几乎无缝的人形弹网填满；静态生成不叠加数百个出生爆光。
	constexpr float kGridSpacing{ 16.0f };
	for (float bullet_y = PLAYFIELD_TOP + 14.0f;
		bullet_y <= PLAYFIELD_BOTTOM - 14.0f; bullet_y += kGridSpacing) {
		const int row = static_cast<int>((bullet_y - PLAYFIELD_TOP) / kGridSpacing);
		const float row_offset = (row & 1) ? kGridSpacing * 0.5f : 0.0f;
		for (float bullet_x = PLAYFIELD_LEFT + 14.0f + row_offset;
			bullet_x <= PLAYFIELD_RIGHT - 14.0f; bullet_x += kGridSpacing) {
			const bool inside_safe_rectangle =
				fabsf(bullet_x - cage_x) < half_width + 26.0f
				&& fabsf(bullet_y - cage_y) < half_height + 26.0f;
			if (inside_safe_rectangle) continue;
			Danmaku_FireQuiet(
				KBulletDoll, ((row + static_cast<int>(bullet_x / kGridSpacing)) & 1)
					? dark_red : violet,
				bullet_x, bullet_y, 0.0f, 0.0f);
		}
	}

	// 四方大玉精确飞到矩形边缘，重新画出玩家所在的狭小安全区。
	constexpr int kHorizontalCount{ 12 };
	constexpr int kVerticalCount{ 9 };
	for (int i = 0; i < kHorizontalCount; ++i) {
		const float u = i / static_cast<float>(kHorizontalCount - 1);
		const float target_x = cage_x - half_width + u * half_width * 2.0f;
		Danmaku_FireMoveToHold(KBulletLarge, red,
			target_x, PLAYFIELD_TOP - 38.0f,
			target_x, cage_y - half_height, wall_travel, true, 0.30f);
		Danmaku_FireMoveToHold(KBulletLarge, red,
			target_x, PLAYFIELD_BOTTOM + 38.0f,
			target_x, cage_y + half_height, wall_travel, true, 0.30f);
	}
	for (int i = 0; i < kVerticalCount; ++i) {
		const float u = i / static_cast<float>(kVerticalCount - 1);
		const float target_y = cage_y - half_height + u * half_height * 2.0f;
		Danmaku_FireMoveToHold(KBulletLarge, violet,
			PLAYFIELD_LEFT - 38.0f, target_y,
			cage_x - half_width, target_y, wall_travel, true, 0.30f);
		Danmaku_FireMoveToHold(KBulletLarge, violet,
			PLAYFIELD_RIGHT + 38.0f, target_y,
			cage_x + half_width, target_y, wall_travel, true, 0.30f);
	}

	// 外缘的人形封条在整张符卡期间持续旋转，不再在数秒后自行解放消失。
	constexpr int kOrbitCount{ 64 };
	for (int i = 0; i < kOrbitCount; ++i) {
		Danmaku_FireOrbitRelease(
			KBulletDoll, (i & 1) ? red : violet,
			cage_x, cage_y, i * 2.0f * kBPi / kOrbitCount,
			208.0f, 0.68f, 120.0f, 0.0f,
			0.0f, 0.30f, true);
	}

	// 这些弹会在被清掉后自动补回，只作为结界本体，不参与清弹转分。
	Danmaku_SetClearScoreEligibleFrom(formation_begin, false);
}

// 結界「凶鬼絞殺陣」：结界外被人形弹填满，结界内持续遭到八方慢速绞杀。
static void Stage3BossSpell5(float, float, float t, float dt)
{
	static float cage_x{ PLAYFIELD_CENTER_X };
	static float cage_y{ PLAYFIELD_BOTTOM - 190.0f };
	constexpr float kHalfWidth{ 176.0f };
	constexpr float kHalfHeight{ 126.0f };
	constexpr int kCageMinimumBullets{ 420 };
	const bool phase_start = t <= dt * 1.5f;
	const bool clearing = GamePlayer_IsBombing() || Card_IsHakkeroFiring();

	if (phase_start) {
		const DirectX::XMFLOAT2 player = GamePlayer_GetCenter();
		cage_x = std::max(PLAYFIELD_LEFT + 226.0f,
			std::min(player.x, PLAYFIELD_RIGHT - 226.0f));
		cage_y = std::max(PLAYFIELD_TOP + 410.0f,
			std::min(player.y, PLAYFIELD_BOTTOM - 175.0f));
	}

	// 本符不主动清弹。结界被 Bomb 或其他清弹效果破坏后，在效果结束的第一帧补满。
	// Bomb 持续期间不反复生成，避免同一批弹每帧被清成数百个点道具。
	const bool cage_missing = Danmaku_ActiveCount() < kCageMinimumBullets;
	if (phase_start || (cage_missing && !clearing)) {
		Stage3BuildKillingCage(
			cage_x, cage_y, kHalfWidth, kHalfHeight,
			phase_start ? 0.78f : 0.38f);
	}

	// 从随机边界向结界内的随机落点送入单发慢速人形弹；不再锁定自机。
	if (!clearing && BossFireEvery(1, 0.240f, dt)) {
		const int side = std::rand() % 8;
		const float side_angle = -kBPi * 0.5f + side * kBPi * 0.25f;
		const float direction_x = cosf(side_angle);
		const float direction_y = sinf(side_angle);
		const float hit_vertical = fabsf(direction_x) > 0.001f
			? kHalfWidth / fabsf(direction_x) : 10000.0f;
		const float hit_horizontal = fabsf(direction_y) > 0.001f
			? kHalfHeight / fabsf(direction_y) : 10000.0f;
		const float edge_distance = std::min(hit_vertical, hit_horizontal) + 18.0f;
		const float source_x = cage_x + direction_x * edge_distance;
		const float source_y = cage_y + direction_y * edge_distance;
		const float random_x = static_cast<float>(std::rand() % 1001) / 1000.0f;
		const float random_y = static_cast<float>(std::rand() % 1001) / 1000.0f;
		const float target_x = cage_x + (random_x * 2.0f - 1.0f) * (kHalfWidth - 46.0f);
		const float target_y = cage_y + (random_y * 2.0f - 1.0f) * (kHalfHeight - 42.0f);
		Danmaku_Fire(
			KBulletDoll,
			(side & 1)
				? DirectX::XMFLOAT4{ 0.98f, 0.34f, 0.46f, 1.0f }
				: DirectX::XMFLOAT4{ 0.72f, 0.32f, 1.0f, 1.0f },
			source_x, source_y,
			atan2f(target_y - source_y, target_x - source_x),
			46.0f + static_cast<float>(std::rand() % 13));
	}
}

static constexpr DirectX::XMFLOAT4 kStage3FurnaceColors[5]{
	{ 1.00f, 0.88f, 0.24f, 1.0f },
	{ 1.00f, 0.58f, 0.16f, 1.0f },
	{ 1.00f, 0.24f, 0.28f, 1.0f },
	{ 0.88f, 0.28f, 0.64f, 1.0f },
	{ 0.58f, 0.30f, 1.00f, 1.0f },
};

// 五圈炉心是纯演出层：持续环绕整张符卡，不再定时脱离轨道。
static void Stage3BuildFurnaceCore(float x, float y)
{
	const int formation_begin = Danmaku_ActiveCount();
	for (int ring = 0; ring < 5; ++ring) {
		const int count = 28 + ring * 6;
		const float direction = (ring & 1) == 0 ? 1.0f : -1.0f;
		for (int i = 0; i < count; ++i) {
			Danmaku_FireOrbitRelease(
				ring < 2 ? KBulletMid : KBulletSmall,
				kStage3FurnaceColors[ring], x, y + 24.0f,
				i * 2.0f * kBPi / count,
				70.0f + ring * 36.0f,
				direction * (2.62f + ring * 0.34f),
				120.0f, 0.0f, 0.0f, 0.40f, false);
		}
	}
	Danmaku_SetClearScoreEligibleFrom(formation_begin, false);
}

// 四边人形墙向中央正方形合拢，保留原先的入场压缩演出。
static void Stage3BuildFurnaceWalls(float square_half, float travel_seconds)
{
	const int formation_begin = Danmaku_ActiveCount();
	constexpr int kHorizontalCount{ 26 };
	constexpr int kVerticalCount{ 30 };
	const float telegraph = travel_seconds > 1.0f ? 1.30f : 0.24f;
	for (int i = 0; i < kHorizontalCount; ++i) {
		const float u = i / static_cast<float>(kHorizontalCount - 1);
		const float start_x = PLAYFIELD_LEFT + u * PLAYFIELD_WIDTH;
		const float target_x = PLAYFIELD_CENTER_X - square_half + u * square_half * 2.0f;
		Danmaku_FireMoveToHold(
			KBulletDoll, { 1.0f, 0.18f, 0.24f, 1.0f },
			start_x, PLAYFIELD_TOP + 6.0f,
			target_x, PLAYFIELD_CENTER_Y - square_half,
			travel_seconds, true, telegraph);
		Danmaku_FireMoveToHold(
			KBulletDoll, { 1.0f, 0.18f, 0.24f, 1.0f },
			start_x, PLAYFIELD_BOTTOM - 6.0f,
			target_x, PLAYFIELD_CENTER_Y + square_half,
			travel_seconds, true, telegraph);
	}
	for (int i = 0; i < kVerticalCount; ++i) {
		const float u = i / static_cast<float>(kVerticalCount - 1);
		const float start_y = PLAYFIELD_TOP + u * PLAYFIELD_HEIGHT;
		const float target_y = PLAYFIELD_CENTER_Y - square_half + u * square_half * 2.0f;
		Danmaku_FireMoveToHold(
			KBulletDoll, { 1.0f, 0.18f, 0.24f, 1.0f },
			PLAYFIELD_LEFT + 6.0f, start_y,
			PLAYFIELD_CENTER_X - square_half, target_y,
			travel_seconds, true, telegraph);
		Danmaku_FireMoveToHold(
			KBulletDoll, { 1.0f, 0.18f, 0.24f, 1.0f },
			PLAYFIELD_RIGHT - 6.0f, start_y,
			PLAYFIELD_CENTER_X + square_half, target_y,
			travel_seconds, true, telegraph);
	}
	Danmaku_SetClearScoreEligibleFrom(formation_begin, false);
}

// 压缩完成后，用常驻人形弹把中央炉腔以外的整个弹幕区铺满。
static void Stage3FillFurnaceOutside(float square_half)
{
	const int formation_begin = Danmaku_ActiveCount();
	constexpr float kGridSpacing{ 16.0f };
	for (float bullet_y = PLAYFIELD_TOP + 12.0f;
		bullet_y <= PLAYFIELD_BOTTOM - 12.0f; bullet_y += kGridSpacing) {
		const int row = static_cast<int>((bullet_y - PLAYFIELD_TOP) / kGridSpacing);
		const float row_offset = (row & 1) ? kGridSpacing * 0.5f : 0.0f;
		for (float bullet_x = PLAYFIELD_LEFT + 12.0f + row_offset;
			bullet_x <= PLAYFIELD_RIGHT - 12.0f; bullet_x += kGridSpacing) {
			const bool inside_furnace =
				fabsf(bullet_x - PLAYFIELD_CENTER_X) < square_half + 10.0f
				&& fabsf(bullet_y - PLAYFIELD_CENTER_Y) < square_half + 10.0f;
			if (inside_furnace) continue;
			const int color_index = (row + static_cast<int>(bullet_x / kGridSpacing)) % 3;
			Danmaku_FireQuiet(
				KBulletDoll, kStage3FurnaceColors[color_index + 1],
				bullet_x, bullet_y, 0.0f, 0.0f);
		}
	}
	Danmaku_SetClearScoreEligibleFrom(formation_begin, false);
}

// 禁忌「命を熔かす炉心」：常驻炉心与人形结界中，触手成形后缓慢散开并循环再生。
static void Stage3BossSpell6(float x, float y, float t, float dt)
{
	static float tentacle_target_x{ PLAYFIELD_CENTER_X };
	static float tentacle_target_y{ PLAYFIELD_CENTER_Y };
	static bool furnace_closed{};
	constexpr float kSquareHalf{ 190.0f };
	constexpr float kCageCloseSeconds{ 3.75f };
	constexpr int kFurnaceMinimumBullets{ 600 };
	const bool phase_start = t <= dt * 1.5f;
	const bool clearing = GamePlayer_IsBombing() || Card_IsHakkeroFiring();

	// 本符不再调用清弹。入场时只创建一次五圈炉心和四方压缩墙。
	if (phase_start) {
		furnace_closed = false;
		Stage3BuildFurnaceCore(x, y);
		Stage3BuildFurnaceWalls(kSquareHalf, kCageCloseSeconds);
	}

	// 初次压缩完成后把炉腔外全部铺满；Bomb 横跨该时刻时，结束后再补。
	if (!furnace_closed && t >= kCageCloseSeconds && !clearing) {
		Stage3FillFurnaceOutside(kSquareHalf);
		furnace_closed = true;
	}

	// 结界和炉心都可自愈。Bomb 持续期间不重复生成，结束后的第一帧完整补回。
	const int active_bullets = Danmaku_ActiveCount();
	if (!clearing && !phase_start) {
		if (furnace_closed && active_bullets < kFurnaceMinimumBullets) {
			Stage3BuildFurnaceCore(x, y);
			Stage3BuildFurnaceWalls(kSquareHalf, 0.38f);
			Stage3FillFurnaceOutside(kSquareHalf);
		}
		else if (!furnace_closed && active_bullets < 120) {
			Stage3BuildFurnaceCore(x, y);
			Stage3BuildFurnaceWalls(kSquareHalf, 0.38f);
		}
	}

	// 每轮：约 1 秒生成触手，停留 0.75 秒，缓慢散开 3 秒，
	// 再额外留出 2.4 秒空档，避免上一批慢速散弹仍堵在炉腔内时下一批已经成形。
	constexpr float kTentacleStart{ 4.05f };
	constexpr float kTentacleBuild{ 1.02f };
	constexpr float kTentacleHold{ 0.75f };
	constexpr float kTentacleScatter{ 3.00f };
	constexpr float kTentacleRest{ 2.40f };
	constexpr float kTentacleCycle{
		kTentacleBuild + kTentacleHold + kTentacleScatter + kTentacleRest };
	if (t < kTentacleStart || clearing) return;

	const float tentacle_elapsed = t - kTentacleStart;
	const float tentacle_time = Stage3CycleTime(tentacle_elapsed, kTentacleCycle);
	if (Stage3CrossedCycleMark(tentacle_elapsed, dt, kTentacleCycle, 0.0f)) {
		const DirectX::XMFLOAT2 player = GamePlayer_GetCenter();
		const float target_range = kSquareHalf - 118.0f;
		tentacle_target_x = std::clamp(
			player.x,
			PLAYFIELD_CENTER_X - target_range,
			PLAYFIELD_CENTER_X + target_range);
		tentacle_target_y = std::clamp(
			player.y,
			PLAYFIELD_CENTER_Y - target_range,
			PLAYFIELD_CENTER_Y + target_range);
	}

	if (tentacle_time >= kTentacleBuild
		|| !BossFireEvery(1, 0.045f, dt)) return;

	const float u = std::min(1.0f, tentacle_time / kTentacleBuild);
	const int segment = static_cast<int>(u * 36.0f);
	for (int arm = 0; arm < 8; ++arm) {
		const float endpoint_angle = arm * 2.0f * kBPi / 8.0f;
		const float end_x = tentacle_target_x + cosf(endpoint_angle) * 108.0f;
		const float end_y = tentacle_target_y + sinf(endpoint_angle) * 74.0f;
		const float dx = end_x - x;
		const float dy = end_y - (y + 24.0f);
		const float length = std::max(sqrtf(dx * dx + dy * dy), 1.0f);
		const float bend = ((arm & 1) == 0 ? 1.0f : -1.0f)
			* (92.0f + (arm % 3) * 24.0f);
		const float control_x = (x + end_x) * 0.5f - dy / length * bend;
		const float control_y = (y + 24.0f + end_y) * 0.5f + dx / length * bend;
		const float one_minus_u = 1.0f - u;
		const float bullet_x = one_minus_u * one_minus_u * x
			+ 2.0f * one_minus_u * u * control_x + u * u * end_x;
		const float bullet_y = one_minus_u * one_minus_u * (y + 24.0f)
			+ 2.0f * one_minus_u * u * control_y + u * u * end_y;
		const float scatter_delay = std::max(
			0.05f, kTentacleBuild + kTentacleHold - tentacle_time);
		Danmaku_FireDelayedScatter(
			(segment % 7 == 0) ? KBulletMid : KBulletSmall,
			kStage3FurnaceColors[arm % 5],
			bullet_x, bullet_y, scatter_delay,
			35.0f, 58.0f, 0.46f, true);
	}
}

static const DialogueLine kStage3Opening[]{
	{ kSideLeft, 0, L"博麗霊夢", L"どんどん暑くなっていくわね……。" },
	{ kSideLeft, 0, L"博麗霊夢", L"ここって、元からこんな場所だったかしら？" },
};

static const DialogueScript kStage3OpeningScript{
	kReimuFiles, 2,
	kReimuFiles, 0,
	kStage3Opening,
	static_cast<int>(sizeof(kStage3Opening) / sizeof(kStage3Opening[0])),
};

// 第三面只有这一段非符，之后连续进入六张符卡。
static const BossPhase kStage3BossPhases[]{
	{ nullptr,                 3000, 30.0f,      0, Stage3BossNonspell1 },
	{ L"散符「六芒星の散華」",       19000, 80.0f, 300000, Stage3BossSpell1 },
	{ L"呪符「地獄投影・特異型」",   15100, 70.0f, 340000, Stage3BossSpell2 },
	{ L"呪符「瑠璃光の回廊」",       13200, 70.0f, 380000, Stage3BossSpell3 },
	{ L"散符「虹彩の驟雨」",         13400, 70.0f, 420000, Stage3BossSpell4 },
	{ L"結界「凶鬼絞殺陣」",         13600, 55.0f, 460000, Stage3BossSpell5 },
	{ L"禁忌「命を熔かす炉心」",     13200, 55.0f, 600000, Stage3BossSpell6 },
};
static const wchar_t* kBoss3Files[]{
	L"Assets/Images/Character/3BOSS_Tsuzuruki/Tsuzuruki_Normal.png",
	L"Assets/Images/Character/3BOSS_Tsuzuruki/Tsuzuruki_Augry.png",
};
static const DialogueLine kStage3Pre[]{
	{ kSideRight, 0, L"？？？",    L"……。" },
	{ kSideLeft,  0, L"博麗霊夢", L"……。" },
	{ kSideRight, 0, L"？？？",    L"あっ。" },
	{ kSideRight, 0, L"？？？",    L"あなた、どうして……。" },
	{ kSideRight, 1, L"？？？",    L"どうして私のカードをそんなに持ってるの！" },
	{ kSideLeft,  0, L"博麗霊夢", L"あなたのカード？" },
	{ kSideLeft,  0, L"博麗霊夢", L"で、これはどういうことなの？" },
	{ kSideRight, 1, L"？？？",    L"だから、私のカードなの！" },
	{ kSideRight, 0, L"綴木",      L"私は綴木。ここの研究員よ！" },
	{ kSideLeft,  0, L"博麗霊夢", L"「ここ」？" },
	{ kSideLeft,  0, L"博麗霊夢", L"もうあんたたちの家になったの？" },
	{ kSideRight, 0, L"綴木",      L"駄目なの？　こんな辺鄙な場所なのに。" },
	{ kSideRight, 0, L"綴木",      L"私たちの家を作っているところよ。" },
	{ kSideLeft,  0, L"博麗霊夢", L"それ自体は別にいいけど。" },
	{ kSideLeft,  0, L"博麗霊夢", L"でも、この辺りはカードだらけよ。" },
	{ kSideRight, 0, L"綴木",      L"魔力が漏れたのかしら？" },
	{ kSideRight, 0, L"綴木",      L"だからカードに圧縮して保存してるのよ。" },
	{ kSideLeft,  1, L"博麗霊夢", L"でも、まだ漏れてるじゃない。" },
	{ kSideLeft,  0, L"博麗霊夢", L"みんな拾い集めてるわよ。" },
	{ kSideRight, 1, L"綴木",      L"それ、全部私たちの物じゃない！" },
	{ kSideLeft,  0, L"博麗霊夢", L"それだけなら、まあいいけど。" },
	{ kSideLeft,  1, L"博麗霊夢", L"でも暑いのよ。" },
	{ kSideLeft,  1, L"博麗霊夢", L"これは異変よ。みんな困ってるわ。" },
	{ kSideRight, 1, L"綴木",      L"あなたたちだって私のカードを取ったでしょ？" },
	{ kSideLeft,  1, L"博麗霊夢", L"それはあんたたちのせいでしょ。" },
	{ kSideLeft,  0, L"博麗霊夢", L"それとこれとは別の話よ～。" },
	{ kSideRight, 1, L"綴木",      L"うぅ……。" },
	{ kSideRight, 1, L"綴木",      L"カードを……。" },
	{ kSideRight, 1, L"綴木",      L"カードを返して！" },
};
static const DialogueLine kStage3Post[]{
	{ kSideRight, 1, L"綴木",      L"痛い……。" },
	{ kSideRight, 1, L"綴木",      L"実は私、けっこう強いと思ってたのに……。" },
	{ kSideLeft,  1, L"博麗霊夢", L"余計な話はいいわ。先に行くわよ。" },
	{ kSideLeft,  0, L"博麗霊夢", L"中にある物を壊せばいいのよね？" },
	{ kSideRight, 1, L"綴木",      L"やめてよ！　せっかく作ったのに。" },
	{ kSideLeft,  1, L"博麗霊夢", L"でも暑いのよ。" },
	{ kSideLeft,  1, L"博麗霊夢", L"夏でもこれはおかしいでしょ。" },
	{ kSideRight, 0, L"綴木",      L"仕方ないじゃない……。" },
	{ kSideRight, 0, L"綴木",      L"「混沌」は熱いんだから……。" },
	{ kSideLeft,  0, L"博麗霊夢", L"じゃあ、壊しましょ～♪" },
	{ kSideRight, 1, L"綴木",      L"それに……それに……。" },
	{ kSideRight, 0, L"綴木",      L"暑いのも悪くないでしょ？" },
	{ kSideRight, 0, L"綴木",      L"毎日水遊びもできるし、海にも行ける。" },
	{ kSideRight, 0, L"綴木",      L"楽しくスイカ割りもできる。" },
	{ kSideRight, 0, L"綴木",      L"ずっと夏休みでいられるのよ！" },
	{ kSideLeft,  1, L"博麗霊夢", L"話が長いわ。" },
	{ kSideLeft,  0, L"博麗霊夢", L"無視しましょ～。" },
};
static const DialogueScript kStage3PreScript{
	kReimuFiles, 2, kBoss3Files, 2, kStage3Pre,
	static_cast<int>(sizeof(kStage3Pre) / sizeof(kStage3Pre[0]))
};
static const DialogueScript kStage3PostScript{
	kReimuFiles, 2, kBoss3Files, 2, kStage3Post,
	static_cast<int>(sizeof(kStage3Post) / sizeof(kStage3Post[0]))
};

static const BossDef kStage3Boss{
	L"綴木",                                      // 名字
	L"Assets/Images/Character/Boss3/boss_neutral.png", // 中立战斗小图
	L"Assets/Images/Character/Boss3/boss_left.png",    // 左飞战斗小图
	L"Assets/Images/Character/Boss3/boss_right.png",   // 右飞战斗小图
	L"Assets/Images/Character/3BOSS_Tsuzuruki/Tsuzuruki_Augry.png", // 符卡大立绘
	128.0f,                                        // 战斗小图显示高度
	kStage3BossPhases,
	static_cast<int>(sizeof(kStage3BossPhases) / sizeof(kStage3BossPhases[0])),
	&kStage3PreScript, &kStage3PostScript,
	1,												// 掉1张卡
	true,											// 第三面 BOSS 固定位置
};

//============================ 第四面 ============================
// 第四面：道中之后，由“胎动→孵化→脐带→无穷→重组→诞生”组成最终战。
static const DialogueLine kStage4Opening[]{
	{ kSideLeft, 0, L"博麗霊夢", L"ここが源ね？" },
	{ kSideLeft, 0, L"博麗霊夢", L"やっぱり、あ～つ～い～！" },
	{ kSideLeft, 0, L"博麗霊夢", L"エネルギーもどんどん大きくなってる。" },
	{ kSideLeft, 0, L"博麗霊夢", L"これでやっと片付きそうね。" },
};
static const DialogueScript kStage4OpeningScript{
	kReimuFiles, 2, kReimuFiles, 0, kStage4Opening,
	static_cast<int>(sizeof(kStage4Opening) / sizeof(kStage4Opening[0]))
};

static const wchar_t* kBoss4Files[]{
	L"Assets/Images/Character/4DBOSS_konton/konton.png",
};
static const DialogueLine kStage4Pre[]{
	{ kSideRight, 0, L"混沌の温床", L"……。" },
	{ kSideLeft,  0, L"博麗霊夢",   L"これが……。" },
	{ kSideLeft,  0, L"博麗霊夢",   L"混沌の温床なのね。" },
	{ kSideLeft,  1, L"博麗霊夢",   L"こんなものをここで作っていたなんて。" },
	{ kSideLeft,  1, L"博麗霊夢",   L"まったく……。" },
	{ kSideLeft,  1, L"博麗霊夢",   L"少しは他人のことも考えなさいよ。" },
};
static const DialogueScript kStage4PreScript{
	kReimuFiles, 2, kBoss4Files, 1, kStage4Pre,
	static_cast<int>(sizeof(kStage4Pre) / sizeof(kStage4Pre[0]))
};

static const BossPhase kStage4BossPhases[]{
	{ L"胎符「灼熱の鼓動」",                 14000, 78.0f,  600000, Stage4BossSpell1, kBossAuraHeartbeat },
	{ L"卵符「万象を孕む器」",               17000, 70.0f,  700000, Stage4BossSpell2, kBossAuraPrismatic },
	{ L"禁忌「六道の臍帯」",                 24000, 72.0f,  800000, Stage4BossSpell3, kBossAuraUmbilical },
	{ L"零界「infinite;0」",                20000, 65.0f,  900000, Stage4BossSpell4, kBossAuraInfinity },
	{ L"混沌「五つの未生」",                99999, 80.0f, 1100000, Stage4BossSpell5, kBossAuraInverted },
	{ L"「混沌の温床　-万魔誕生-」",             1, 100.0f, 1500000, Stage4BossSpell6, kBossAuraApocalypse, true },
};
static const BossDef kStage4Boss{
	L"混沌の温床",
	L"Assets/Images/Character/4DBOSS_konton/konton.png",
	L"Assets/Images/Character/4DBOSS_konton/konton.png",
	L"Assets/Images/Character/4DBOSS_konton/konton.png",
	L"Assets/Images/Character/4DBOSS_konton/konton.png",
	384.0f, // 第四面温床：战斗图与碰撞范围均为普通 BOSS 的 3 倍
	kStage4BossPhases,
	static_cast<int>(sizeof(kStage4BossPhases) / sizeof(kStage4BossPhases[0])),
	&kStage4PreScript,
	nullptr,
	0,
	true,
};

//============================ 数据包出口 Stage 关卡配置音乐 名字 ============================
static const StageInfo kStages[kStageCount]{
	{ L"Stage 1", L"天外よりの異客 ～ Stranger in Violet",
	  L"Assets/Images/bg_stage1.png", L"Assets/Images/bg_cloud.png",
	  60.0f, 180.0f,
		{
		 L"Assets/Sounds/Stage1/bgm_stage1_Road.wav",
		 L"光剣とアリス",
		 L"EigHt"  
		},
		{ 
		L"Assets/Sounds/Stage1/bgm_stage1_Boss.wav",
		L"嘆きのダークローズ", 
		L"EigHt" 
		},
		&kStage1OpeningScript, 
		&kStage1Boss
	},

	{
		L"Stage 2",
		L"忘れられた炎 ～ Forgotten Flame",
		L"Assets/Images/bg_stage2.png",
		L"Assets/Images/bg_cloud.png",
		90.0f, 240.0f,
		{
			L"Assets/Sounds/Stage2/bgm_stage2_Road.wav",
			L"剣舞双乱",
			L"EigHt"
		},
		{
			L"Assets/Sounds/Stage2/bgm_stage2_Boss.wav",
			L"Misfortune\"PUPPET SHOW\"",
			L"EigHt"
		},
		nullptr, 
		&kStage2Boss
	},
	{ 
		L"Stage 3",
		L"囚われた悪魔 ～ Samsara Demon",
		L"Assets/Images/bg_stage3.png", 
		L"Assets/Images/bg_cloud_stage3.png",
		140.0f, 280.0f, 
		{	
			L"Assets/Sounds/Stage3/bgm_stage3_Road.wav",
			L"不幸な人形劇", 
			L"EigHt"
		},
		{ 
			L"Assets/Sounds/Stage3/bgm_stage3_Boss.wav", 
			L"輪廻転生",
			L"EigHt" 
		},
		&kStage3OpeningScript,
		&kStage3Boss 
	},
	{
		L"Last Stage",
		L"混沌の温床 ～ Cradle of Chaos",
		L"Assets/Images/bg_stage4.png",
		L"Assets/Images/bg_cloud_stage3.png",
		140.0f, 280.0f,
		{
			L"Assets/Sounds/Stage4/bgm_stage4_Road.wav",
			L"デルフィニウムの雫",
			L"EigHt"
		},
		{
			L"Assets/Sounds/Stage4/bgm_stage4_Boss.wav",
			L"infinite;0",
			L"EigHt"
		},
		&kStage4OpeningScript,
		&kStage4Boss
	},
};//每关的 bgm、对话与 boss

const StageInfo* StageData_Get(int stage_number)
{
	if (stage_number < 1 || stage_number > kStageCount) stage_number = 1;  // 越界兜底
	return &kStages[stage_number - 1];
}
