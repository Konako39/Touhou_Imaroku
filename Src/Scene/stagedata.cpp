//=============================================================================
// 关卡的全部内容数据（剧本/BOSS/弹幕设计都在这里）
//=============================================================================
#include "stagedata.h"
#include "danmaku.h"
#include "playfield.h"
#include <cmath>
#include "pattern.h"

extern bool BossFireEvery(int slot, float interval, float dt);  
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
// 符卡 2：减速开花弹 + 2-way 自机狙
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

	if (BossFireEvery(1, 0.5f, dt)) {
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
	{ nullptr,                 2200, 30.0f,      0, Stage1BossNonspell1 },
	{ L"夜符「星屑のロンド」",   2800, 45.0f, 100000, Stage1BossSpell1    },
	{ L"散符「満天の星の葬列」", 3200, 50.0f, 150000, Stage1BossSpell2    },
};

// ---- 战前/战后对话（复用第 8 章的立绘差分表 kReimuFiles）----
static const wchar_t* kBoss1Files[]{
	L"Assets/Images/Character/1DBOSS_EMO/emo_Normal.png",
	L"Assets/Images/Character/1DBOSS_EMO/emo_Agury.png",
};

static const DialogueLine kStage1PreTalk[]{
	{ kSideRight, 0, L"???",      L"止まれ～～！" },
	{ kSideLeft,  0, L"博麗霊夢", L"？" },
	{ kSideRight, 0, L"???",      L"これ以上、先へ飛んじゃ駄目だよ？" },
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
	L"夜雀",                                      // 名字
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
	if (BossFireEvery(0, 0.7f, dt)) {
		Danmaku_FireNWay(KBulletSmall, { 0.4f, 1.0f, 0.6f, 1.0f },   // 绿弹，换个色调
			x, y, Danmaku_AngleToPlayer(x, y), 8.0f * kBPi / 180.0f, 7, 340.0f);
	}
}

static void Stage2BossSpell1(float x, float y, float t, float dt)
{
	// 「波与粒」：左右交替的斜向弹墙 + 中央自机狙
	if (BossFireEvery(0, 0.25f, dt)) {
		const float side = (fmodf(t, 2.0f) < 1.0f) ? 1.0f : -1.0f;  // 每秒换边（fmod 又立功）
		Danmaku_FireNWay(KBulletMid, { 0.3f, 0.8f, 1.0f, 1.0f },
			x + side * 180.0f, y, kBPi * 0.5f, 6.0f * kBPi / 180.0f, 9, 260.0f);
		//  ↑发射点左右偏移       ↑π/2=朝下发
	}
	if (BossFireEvery(1, 1.1f, dt)) {
		Danmaku_Fire(KBulletLarge, { 1.0f, 0.4f, 0.4f, 1.0f },
			x, y, Danmaku_AngleToPlayer(x, y), 320.0f);
	}
}

static void Stage2BossSpell2(float x, float y, float t, float dt)
{
	// 「回転木馬」：四臂螺旋【逐渐加速】
	if (BossFireEvery(0, 0.06f, dt)) {
		Danmaku_FireRing(KBulletSmall, { 1.0f, 0.7f, 0.2f, 1.0f },
			x, y, t * (1.5f + t * 0.05f), 4, 250.0f, 20.0f, 0.15f);
		//         ↑旋转角速度自己也在增大 → 越转越快，越来越晕
	}
}

static const BossPhase kStage2BossPhases[]{
	{ nullptr,                       2600, 30.0f,      0, Stage2BossNonspell1 },
	{ L"水符「波と粒の境界」",         3200, 45.0f, 200000, Stage2BossSpell1 },
	{ L"旋符「狂乱のメリーゴーランド」", 3600, 50.0f, 250000, Stage2BossSpell2 },
};
static const wchar_t* kBoss2Files[]{
	L"Assets/Images/Character/1DBOSS_EMO/emo_Normal.png",
	L"Assets/Images/Character/1DBOSS_EMO/emo_Agury.png",
};
static const DialogueLine kStage2Pre[]{
	{ kSideRight, 0, L"湖の精",   L"この先は霧の湖。巫女もここで止まりなさい。" },
	{ kSideLeft,  0, L"博麗霊夢", L"どきなさい。どかないなら、どくまで叩くだけ。" },
};
static const DialogueLine kStage2Post[]{
	{ kSideRight, 1, L"湖の精",   L"うわーん！覚えてなさい紅白ぅ！" },
};
static const DialogueScript kStage2PreScript{ kReimuFiles, 2, kBoss2Files, 2, kStage2Pre,  2 };
static const DialogueScript kStage2PostScript{ kReimuFiles, 2, kBoss2Files, 2, kStage2Post, 1 };

static const BossDef kStage2Boss{
	L"夜雀",                                      // 名字
	L"Assets/Images/Character/Boss1/boss_neutral.png", // 中立战斗小图
	L"Assets/Images/Character/Boss1/boss_left.png",    // 左飞战斗小图
	L"Assets/Images/Character/Boss1/boss_right.png",   // 右飞战斗小图
	L"Assets/Images/Character/1DBOSS_EMO/emo_Normal.png", // 符卡大立绘
	128.0f,                                        // 战斗小图显示高度
	kStage1BossPhases, 3,                          // 阶段表与数量
	& kStage1PreScript,& kStage1PostScript,         // 对话脚本
	1,												// 掉1张卡
};

//============================ 第三面（最终面）============================
static void Stage3BossSpellFinal(float x, float y, float t, float dt)
{
	// 终符：全部原子的【合奏】—— 旋转弹环 + 减速开花 + 高频自机狙
	if (BossFireEvery(0, 0.9f, dt)) {                    // 第 0 路：减速开花大环
		Danmaku_FireRing(KBulletMid, { 1.0f, 0.3f, 0.5f, 1.0f },
			x, y, t * 1.3f, 30, 360.0f, -140.0f, 0.0f);
	}
	if (BossFireEvery(1, 0.05f, dt)) {                   // 第 1 路：反向细密螺旋
		Danmaku_FireRing(KBulletSmall, { 0.8f, 0.5f, 1.0f, 1.0f },
			x, y, -t * 2.8f, 3, 230.0f, 0.0f, -0.3f);
	}
	if (BossFireEvery(2, 0.65f, dt)) {                   // 第 2 路：自机狙提醒别站桩
		Danmaku_FireNWay(KBulletSmall, { 1.0f, 1.0f, 0.4f, 1.0f },
			x, y, Danmaku_AngleToPlayer(x, y), 20.0f * kBPi / 180.0f, 2, 380.0f);
	}
}

// （流程开发期可以先借用；交付前必须按第 15 章替换为第三关独立内容）
static const BossPhase kStage3BossPhases[]{
	{ nullptr,               3000, 30.0f,      0, Stage2BossNonspell1 },   // 先借用
	{ L"夢符「封魔陣」",       3600, 45.0f, 300000, Stage2BossSpell1 },     // 先借用
	{ L"「永夜返し -終-」",    4400, 60.0f, 500000, Stage3BossSpellFinal }, // 原创终符
};
static const wchar_t* kBoss3Files[]{
	L"Assets/Images/Character/1DBOSS_EMO/emo_Normal.png",
	L"Assets/Images/Character/1DBOSS_EMO/emo_Agury.png",
};
static const DialogueLine kStage3Pre[]{
	{ kSideRight, 0, L"異変の元凶", L"思ったより早かったわね、博麗の巫女。" },
	{ kSideLeft,  1, L"博麗霊夢",   L"夜を返しなさい。さもないと……" },
	{ kSideRight, 1, L"異変の元凶", L"さもないと？続きは弾幕に言わせなさい！" },
};
static const DialogueLine kStage3Post[]{
	{ kSideRight, 1, L"異変の元凶", L"完敗……夜は、返してあげるわ。" },
	{ kSideLeft,  0, L"博麗霊夢",   L"最初から素直にすればいいのに。帰ってお茶にしましょ。" },
};
static const DialogueScript kStage3PreScript{ kReimuFiles, 2, kBoss3Files, 2, kStage3Pre,  3 };
static const DialogueScript kStage3PostScript{ kReimuFiles, 2, kBoss3Files, 2, kStage3Post, 2 };

static const BossDef kStage3Boss{
	L"夜雀",                                      // 名字
	L"Assets/Images/Character/Boss1/boss_neutral.png", // 中立战斗小图
	L"Assets/Images/Character/Boss1/boss_left.png",    // 左飞战斗小图
	L"Assets/Images/Character/Boss1/boss_right.png",   // 右飞战斗小图
	L"Assets/Images/Character/1DBOSS_EMO/emo_Normal.png", // 符卡大立绘
	128.0f,                                        // 战斗小图显示高度
	kStage1BossPhases, 3,                          // 阶段表与数量
	& kStage1PreScript,& kStage1PostScript,         // 对话脚本
	1,												// 掉1张卡
};

//============================ 数据包出口 ============================
static const StageInfo kStages[kStageCount]{
	{ L"第一面", L"月夜の巡礼 ～ Night Bird",
	  L"Assets/Images/bg_stage1.png", L"Assets/Images/bg_cloud.png",
	  60.0f, 180.0f,
		{
		 L"Assets/Sounds/bgm_stage1.wav",
		 L"失楽園",
		 L"EigHt"  
		},
		{ 
		L"Assets/Sounds/bgm_stage1.wav",
		L"【第一面 BOSS 曲名】", 
		L"【作曲者名】" 
		},
		&kStage1OpeningScript, 
		&kStage1Boss
	},

	{
		L"第二面",
		L"霧の湖の封鎖線 ～ Lake Sider",
		L"Assets/Images/bg_stage2.png",
		L"Assets/Images/bg_cloud.png",
		90.0f, 240.0f,
		{
			L"Assets/Sounds/bgm_stage1.wav",
			L"【第二面道中曲名】",
			L"【作曲者名】"
		},
		{
			L"Assets/Sounds/bgm_stage1.wav",
			L"【第二面 BOSS 曲名】",
			L"【作曲者名】"
		},
		nullptr, 
		&kStage2Boss
	},
	{ 
		L"最終面",
		L"永夜の果て ～ Imperishable",
		L"Assets/Images/bg_stage3.png", 
		nullptr,
		140.0f, 0.0f, 
		{	
			L"Assets/Sounds/bgm_stage1.wav",
			L"【最終面道中曲名】", 
			L"【作曲者名】"
		},
		{ 
			L"Assets/Sounds/bgm_stage1.wav", 
			L"【最終 BOSS 曲名】",
			L"【作曲者名】" 
		},
		nullptr, 
		&kStage3Boss 
	},
};//最后3个 bgm 对话 boss

const StageInfo* StageData_Get(int stage_number)
{
	if (stage_number < 1 || stage_number > kStageCount) stage_number = 1;  // 越界兜底
	return &kStages[stage_number - 1];
}