#include "sfx.h"
#include "sound.h"

static int g_Ids[kSfxIdMax];

void Sfx_LoadAll()
{
	g_Ids[kSfxShot] = Sound_LoadSE(L"Assets/Sounds/se_shot.wav");
	g_Ids[kSfxEnemyDie] = Sound_LoadSE(L"Assets/Sounds/se_enemydie.wav");
	g_Ids[kSfxPlayerDie] = Sound_LoadSE(L"Assets/Sounds/se_playerdie.wav");
	g_Ids[kSfxBomb] = Sound_LoadSE(L"Assets/Sounds/se_bomb.wav");
	g_Ids[kSfxItem] = Sound_LoadSE(L"Assets/Sounds/se_item.wav");
	g_Ids[kSfxGraze] = Sound_LoadSE(L"Assets/Sounds/se_graze.wav");
	g_Ids[kSfxSpell] = Sound_LoadSE(L"Assets/Sounds/se_spell.wav");
	g_Ids[kSfxOk] = Sound_LoadSE(L"Assets/Sounds/se_ok.wav");
	g_Ids[kSfxHakkero] = Sound_LoadSE(L"Assets/Sounds/se_Hakkero.wav");
	g_Ids[kSfxBreak] = Sound_LoadSE(L"Assets/Sounds/se_breaking.wav");
}

void Sfx_Play(SfxId id, float volume)
{
	Sound_PlaySE(g_Ids[id], volume);
}