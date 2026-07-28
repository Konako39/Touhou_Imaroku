#include "score.h"

static long long g_Score{ 0 }; //64位整数 longlong

void Score_Reset() { g_Score = 0; }
void Score_Add(long long v) { g_Score += v; }
long long Score_Get() { return g_Score; }