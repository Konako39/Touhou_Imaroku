#pragma once


//-----------------------------------
//道具列表
// P 得分 B 1Up card
//-----------------------------------

enum ItemType
{
	kItemPowerSmall,
	kItemPowerBig,
	kItemPoint,
	kItemBomb,
	kItemLife,
	kItemCard,

	kItemTypeMax,
};

void GameItem_Initialize();
void GameItem_Finalize();
void GameItem_Update(float delta_time);
void GameItem_Draw();

//在(x,y)生成一个道具
void GameItem_Create(ItemType type, float x, float y);

//一次生成count个 随机散开
void GameItem_CreateScatter(ItemType type, float x,float y, int count);

// 清弹点
void GameItem_CreateClearPoint(float x, float y, float delay, int score_units = 1);
