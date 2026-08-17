#include "score.h"

static long long g_Score{ 0 }; //64位整数 longlong
static int g_Graze{ 0 };


void Score_Reset() { g_Score = 0;g_Graze = 0;}
void Score_Add(long long v) { g_Score += v; }
long long Score_Get() { return g_Score; }


void Score_AddGraze(int n) { g_Graze += n; }
int  Score_GetGraze() { return g_Graze; }