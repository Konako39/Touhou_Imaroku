#pragma once

//====================
// sfx 游戏音效注册表
//====================

enum SfxId
{
	kSfxShot,        // 射击
	kSfxEnemyDie,    // 敌人击破
	kSfxPlayerDie,   // biu
	kSfxBomb,        // Bomb
	kSfxItem,        // 吃道具
	kSfxGraze,       // 擦弹
	kSfxSpell,       // 符卡宣言
	kSfxOk,          // 对话推进/确认
	kSfxHakkero,     // P.mp3 玩家启动八卦炉魔炮
	kSfxBreak,       // breaking.mp3 护盾破碎与可见清弹
	kSfxIdMax
};

void Sfx_LoadAll();          // Application_Initialize 时调一次
void Sfx_Play(SfxId id, float volume = 1.0f);