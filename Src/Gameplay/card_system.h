#pragma once
#include "collision.h"
#include <DirectXMath.h>

enum CardId
{
	kCardHoming,             // 1 追踪
	kCardBarrier,            // 2 结界防御
	kCardFreeBomb,           // 3 免费炸弹
	kCardMagicShield,        // 4 魔法护盾
	kCardDanmakuEnergy,      // 5 弹幕能量
	kCardMindsEye,           // 6 心眼
	kCardFocusPower,         // 7 聚精会神
	kCardSpellEnergy,        // 8 符卡能量
	kCardCloseMagician,      // 9 近战魔法使
	kCardLuckyBalloon,       // 10 招财气球
	kCardTimeStop,           // 11 时间暂停
	kCardMiniHakkero,        // 12 迷你八卦炉
	kCardWrongAnswer,        // 13 错误答案
	kCardLuckyCharm,         // 14 好运护符
	kCardShuttle,            // 15 穿梭机
	kCardYasha,              // 16 夜叉形态
	kCardSuperBomb,          // 17 超级炸弹
	kCardSuperFirepower,     // 18 超级火力：Power 上限增加 200
	kCardExorcismBell,       // 19 破魔铃：决死窗口大幅放宽
	kCardZakoBuster,         // 20 杂鱼退散：非 BOSS 伤害增加 30%
	kCardGoldenFantasy,      // 21 金色幻想：满 Power 拾取计数换 Boom
	kCardTide,               // 22 潮汐：Bomb 后全屏敌弹减速
	kCardCount,              // 卡片总数
	kCardNone = -1,          // 空槽使用 -1，避免误认成第 0 张卡
};


struct CardDefinition // 只描述卡片，不保存本局状态
{
	const wchar_t* name;        // 名字
	const wchar_t* description; // 说明
	const wchar_t* texture_file;// 卡片素材规格：512×768
	bool has_progress;          // 是否需要进度条
};

void Card_Initialize();
void Card_Finalize();                   // 退出 Game 时成对释放全部卡面
void Card_ResetRun();                   // 从标题开始新的一局时清空全部卡片
void Card_BeginStage();                 // 每关开头重置每关一次的状态
void Card_AddPending(int count);        // 玩家拾取卡片道具后增加未激活数量
int Card_GetPendingCount();             // HUD 查询还有几次抽卡机会
bool Card_Has(CardId id);               // 通过这里查询能力
void Card_Grant(CardId id);             // 三选一确认后激活一张卡

const CardDefinition& Card_GetDefinition(CardId id); // UI 查询名字和说明
int Card_GetTextureId(CardId id);                    // 三选一画面查询对应卡面纹理

void Card_BeginChoice();             // 从未拥有的卡池随机发出最多三张
void Card_UpdateChoice(float dt);    // 只推进卡片升起动画
void Card_MoveChoice(int direction); // -1 向左，+1 向右，并循环光标

bool Card_ConfirmChoice();           // 激活当前卡；返回 true 表示全部抽完
CardId Card_GetChoice(int slot);     // 读取 0~2 号候选 也就是一共3张
int Card_GetChoiceCount();           // 当前实际候选数，最后可能不足三个
int Card_GetChoiceCursor();          // UI 查询当前高亮槽
float Card_GetChoiceAnimation();     // 返回 0~1 的入场进度


void Card_UpdateAbilities(float dt);
// 每帧推进能力计时器

int Card_ApplyOutgoingDamage(         // 所有自机弹命中都从这里结算倍率
	int base_damage,                   // 子弹原始整数伤害
	float target_x, float target_y,    // 目标中心，用于近战距离
	bool target_is_boss);              // 杂鱼不吃“距离 BOSS”加成

float Card_GetProgress(CardId id);
// HUD 统一查询 0~1 的进度


bool Card_BarrierBlocks(const CollisionCircle& bullet);
// 两颗阴阳玉是否碰到这发弹
float Card_GetEnemyBulletMoveScale(float x, float y);
// 心眼返回 1.0 或 0.75

bool Card_TryPreventPlayerHit();
// 护盾准备好时消费护盾并拦截被击
bool Card_TryUseFreeBomb(); 
// 返回 true 表示本次不扣 Bomb 且不毁收卡
float Card_ConsumeBombDuration(float base_seconds); 
// 消费“本关第一枚”并给出总时长
void Card_OnSpellCaptured(); 
// BOSS 的一次性事件在 Game 层转交到这里
void Card_DrawWorld(); 
// 在自机附近绘制阴阳玉、护盾与心眼圈

void Card_OnGraze(int count);
// 一帧擦弹结算完成后统一累计
bool Card_ShouldConvertGraze();
// 好运护符为当前这发弹掷一次概率

bool Card_IsHakkeroFiring();
// Game 查询光炮是否正在演出
DirectX::XMFLOAT2 Card_GetShakeOffset();
// 返回本帧全屏震动偏移
int Card_GetHakkeroFrameBaseDamage();
// 本帧每个命中目标应收到的基础伤害；没发射时为 0
bool Card_HakkeroHits(const CollisionCircle& target);
// 目标圆是否与玩家正前方的矩形相交


bool Card_IsTimeStopped();
// Game 查询当前是否应冻结世界
void Card_OnWrongAnswerHit();
// 标记弹命中后统一发分与清屏
void Card_DrawScreenOverlay();
// 绘制时间暂停的黑白感覆盖层

int Card_GetPowerMaxBonus();
// 查询 Power 上限要额外增加多少
float Card_GetDeathbombWindow(float base_time); 
// 玩家模块把原决死窗口交给卡片修正
void Card_OnPowerItemCollected();
// Power拾取时通知一次
void Card_OnBombStarted()
;// Bomb 真正成功启动时通知一次