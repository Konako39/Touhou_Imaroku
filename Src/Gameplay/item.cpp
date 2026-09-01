#include "item.h"
#include "playfield.h"
#include "player.h"
#include "score.h"
#include "sprite.h"
#include "textureManager.h"
#include <DirectXMath.h>
#include <cmath>
#include <cstdlib>
#include "sfx.h"
#include "card_system.h"
#include <algorithm>

using namespace DirectX;

struct Item
{
	ItemType type{};
	float x{}, y{};		//中心坐标
	float vy{};			//重力 垂直速度
	float vx{};			//水平速度 出生 爆发出去的时候给一次
	bool magnet{};		//进入飞向自机状态
	bool force_magnet{};   // 清弹点不依赖回收线，等待结束后必定吸取
	float magnet_delay{};  // 大于 0 时停在原位置，倒计时结束后才开始磁吸
	int point_score_units{ 1 }; // 合并后的清弹点代表多发弹，总分不变
};

static constexpr int kItemMax{ 4096 + 256 };
// 这里4096是弹幕转化为奖励的上限 后面用于道具
static Item g_Items[kItemMax]{};
static int g_Count{};
static int g_TexPowerItem{ TEXTURE_INVALID_ID };
static int g_TexPointItem{ TEXTURE_INVALID_ID };
static int g_TexBombItem{ TEXTURE_INVALID_ID };
static int g_TexLifeItem{ TEXTURE_INVALID_ID };
static int g_TexCardItem{ TEXTURE_INVALID_ID };

static constexpr float kGravity{ 600.0f };		//重力
static constexpr float kFallMax{ 250.0f };		//最大掉落速度
static constexpr float kJumpVy{ -250.0f };		//出生向上速度
static constexpr float kMagnetSpeed{ 1100.0f };	//磁吸飞行速度
static constexpr float kMagnetRange{ 100.0f };	//近距离自动吸的半径
static constexpr float kCollectRange{ 44.0f };	//入手判定半径

static constexpr float kPocY{ PLAYFIELD_TOP + PLAYFIELD_HEIGHT * 0.25f };
//Poc线


// 每种道具只保留屏幕显示尺寸；图案已拆成独立透明纹理。
struct ItemVisual { float size; };
static const ItemVisual kVisual[kItemTypeMax]{
	{ 30.0f },  // 小 P：红色正方形 P
	{ 46.0f },  // 大 P：同图放大，一眼分出价值
	{ 30.0f },  // 得分点：蓝色正方形「点」
	{ 34.0f },  // Bomb：绿色正方形 b
	{ 34.0f },  // 1up：红色正方形「命」
	{ 54.0f },  // Card：斜置红色卡片
};

static int ItemTexture(ItemType type)
{
	switch (type) {
	case kItemPowerSmall:
	case kItemPowerBig: return g_TexPowerItem;
	case kItemPoint:    return g_TexPointItem;
	case kItemBomb:     return g_TexBombItem;
	case kItemLife:     return g_TexLifeItem;
	case kItemCard:     return g_TexCardItem;
	default:            return TEXTURE_INVALID_ID;
	}
}

void GameItem_Initialize() {
	g_TexPowerItem = Texture_Load(L"Assets/Images/item/item_power.png");
	g_TexPointItem = Texture_Load(L"Assets/Images/item/item_point.png");
	g_TexBombItem = Texture_Load(L"Assets/Images/item/item_bomb.png");
	g_TexLifeItem = Texture_Load(L"Assets/Images/item/item_life.png");
	g_TexCardItem = Texture_Load(L"Assets/Images/card/card_item.png");
	g_Count = 0;
}

void GameItem_Finalize() {
	Texture_Release(g_TexPowerItem);
	Texture_Release(g_TexPointItem);
	Texture_Release(g_TexBombItem);
	Texture_Release(g_TexLifeItem);
	Texture_Release(g_TexCardItem);
	g_TexPowerItem = TEXTURE_INVALID_ID;
	g_TexPointItem = TEXTURE_INVALID_ID;
	g_TexBombItem = TEXTURE_INVALID_ID;
	g_TexLifeItem = TEXTURE_INVALID_ID;
	g_TexCardItem = TEXTURE_INVALID_ID;
	g_Count = 0;
}

void GameItem_Create(ItemType type, float x, float y)
{
	if (g_Count >= kItemMax) return;

	Item& it = g_Items[g_Count++];
	it.type = type;
	it.x = x;
	it.y = y;
	it.vy = kJumpVy;
	it.vx = 0.0f;
	it.magnet = false;
	it.force_magnet = false;
	it.magnet_delay = 0.0f;
	it.point_score_units = 1;
}

void GameItem_CreateScatter(ItemType type, float x, float y, int count) {
	for (int i = 0;i < count;++i) {
		if (g_Count >= kItemMax) return;
		GameItem_Create(type, x, y);

		//给随机水平漂移和高度差
		Item& it = g_Items[g_Count - 1];
		it.vx = static_cast<float>(std::rand() % 201 - 100); //-100 ~ +100
		it.vy = kJumpVy - static_cast<float>(std::rand() % 120);//-250 ~ -370
	}
}

void GameItem_CreateClearPoint(float x, float y, float delay, int score_units)
{
	const int safe_units = std::max(1, score_units);
	if (g_Count >= kItemMax) {
		Score_Add(1000LL * safe_units);
		// 极端情况，计数超过最大值的情况下直接结算
		return;
	}

	GameItem_Create(kItemPoint, x, y); // 继续复用蓝色得分点与原收集奖励
	Item& it = g_Items[g_Count - 1];
	it.vx = 0.0f;
	it.vy = 0.0f;
	it.force_magnet = true;
	it.magnet_delay = std::max(0.0f, delay);
	it.point_score_units = safe_units;
}

//----------入手结算 奖励发放------------
static void Collect(const Item& it) {
	switch (it.type) {
	case kItemPowerSmall: Card_OnPowerItemCollected();
		GamePlayer_AddPower(5);  Score_Add(10);    break;
	case kItemPowerBig:   Card_OnPowerItemCollected(); 
		GamePlayer_AddPower(50); Score_Add(100);   break;
		// 两个Power有卡片的对应事件判断
	case kItemPoint:      Score_Add(1000LL * it.point_score_units);  break;
	case kItemBomb:       GamePlayer_AddBomb(1);                     break;
	case kItemLife:       GamePlayer_AddLife(1);                     break;
	case kItemCard:		  Card_AddPending(1); Score_Add(5000); break;
	default: break;      //加了新类型忘了写case也至少不会崩
	}
}

void GameItem_Update(float delta_time) {
	const XMFLOAT2 pc = GamePlayer_GetCenter();
	bool collected_any = false;

	//---- 磁吸卡片判定 ----
	const bool global_collect = Card_Has(kCardLuckyBalloon); 
	// 卡片相当于把回收线拉到最下方
	const bool poc = GamePlayer_IsAlive() && (global_collect || pc.y < kPocY);

	//移动
	for (int i = 0;i < g_Count;++i) {
		Item& it = g_Items[i];

		//---是否被玩家吸入---

		const float dx = pc.x - it.x;//道具指向自机
		const float dy = pc.y - it.y;
		const float dist = sqrtf(dx * dx + dy * dy);
		if (GamePlayer_IsAlive() && (poc || dist < kMagnetRange)) {
			it.magnet = true;        //被吸模式
		}

		const bool card_item = it.type == kItemCard;
		// 卡片掉落物不要求玩家越过 POC 线 一旦有卡片道具就吸收
		if (GamePlayer_IsAlive() && (card_item || poc || dist < kMagnetRange)) {
			it.magnet = true;
		}

		if (it.force_magnet && it.magnet_delay > 0.0f) {
			it.magnet_delay = std::max(0.0f, it.magnet_delay - delta_time);
			continue; // 停在敌弹原位置，先让玩家看见 弹变成点
		}
		if (it.force_magnet) it.magnet = true; // 延迟结束后无条件飞向玩家

		if (it.magnet && GamePlayer_IsAlive()) {
			if (dist > 1.0f) {//>1.0很重要，距离太近就不要算了，不然可能会/0然后爆炸
				it.x += dx / dist * kMagnetSpeed * delta_time;
				it.y += dy / dist * kMagnetSpeed * delta_time;
				//照着dx dy这两个向量飞过去 归一化后的向量
			}
		}
		else {
		//---- 自由落体：上跳 减速 下落 。被吸到后就不走这了----
			it.vy += kGravity * delta_time;
			if (it.vy > kFallMax) it.vy = kFallMax;
			it.y += it.vy * delta_time;
			it.x += it.vx * delta_time;
			it.vx *= 1.0f - 2.0f * delta_time;
		}
	}

	//---- 入手 回收----
	for (int i = g_Count - 1; i >= 0; --i) {
		Item& it = g_Items[i];
		const float dx = pc.x - it.x;
		const float dy = pc.y - it.y;

		const bool got = GamePlayer_IsAlive() &&
			(dx * dx + dy * dy) < kCollectRange * kCollectRange;
		//距离小于半径 接到了

		const bool lost = it.y > PLAYFIELD_BOTTOM + PLAYFIELD_MARGIN;

		if (got) {
			Collect(it);
			collected_any = true;
		}
		else if (lost && it.force_magnet && it.type == kItemPoint) {
			// 玩家死亡期间也不让聚合后的清弹分数丢失。
			Score_Add(1000LL * it.point_score_units);
		}
		if (got || lost) {
			g_Items[i] = g_Items[--g_Count];
		}
	}
	if (collected_any) Sfx_Play(kSfxItem, 0.4f);
}

void GameItem_Draw() {
	for (int i = 0;i < g_Count;++i) {
		const Item& it = g_Items[i];
		const ItemVisual& v = kVisual[it.type];
		Sprite_Draw(ItemTexture(it.type),
			it.x - v.size * 0.5f, it.y - v.size * 0.5f,
			v.size, v.size);
	}
}
