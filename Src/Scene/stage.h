
//-----------------------------
//脚本执行器 按时刻生成敌人
//-----------------------------
#pragma once


void Stage_Start(int stage_number);//引入某一关的脚本并重置计时
void Stage_Update(float delta_time);
bool Stage_AllSpawned();			//时刻表结束了？
bool Stage_TimeUp();               // 配置了固定道中长度时，是否已经到点
bool Stage_UsesFixedDuration();     // 固定长度关卡只在音乐落点结束，不因提前清场抢拍
float Stage_GetTitleDuration();    // 标题和刷怪保护共用同一个时长
int Stage_GetNumber();
float Stage_GetTime();				//本关已进行秒数
