#pragma once

enum CgKind
{
	kCgOpening,
	kCgEnding,
};

void Cg_Request(CgKind kind); // 切场景前登记要播放哪一段
void Cg_Initialize();
void Cg_Finalize();
void Cg_Update(float delta_time);
void Cg_Draw();