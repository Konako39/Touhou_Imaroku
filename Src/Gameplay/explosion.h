#pragma once

enum ExplosionType
{
	kEnemyExplosion = 0,
	kPlayerExplosion = 1,
	kDanmakuSpawnExplosion = 2,
	kRedFX = 3,
	kExplosionMax = 4,
};

void GameExplosion_Initialize();
void GameExplosion_Finalize();
void GameExplosion_Create(ExplosionType type, float x, float y);
void GameExplosion_Update(float delta_time);
void GameExplosion_Draw();
int GameExplosion_ActiveCount();
