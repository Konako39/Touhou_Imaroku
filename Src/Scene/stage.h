
//-----------------------------
//脚本执行器 按时刻生成敌人
//-----------------------------
#pragma once


void Stage_Start(int stage_number);//引入某一关的脚本并重置计时
void Stage_Update(float delta_time);
bool Stage_AllSpawned();			//时刻表结束了？
int Stage_GetNumber();
float Stage_GetTime();				//本关已进行秒数
