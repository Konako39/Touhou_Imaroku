//============================
//敌弹引擎
//============================


#include "playfield.h"
#include "danmaku.h"
#include "sprite.h"
#include "textureManager.h"
#include "player.h"
#include <cmath>

using namespace DirectX;

//一发敌弹存“角度+速率”
//turn和accel就可以每帧微调做出螺旋，加减速等变化弹

struct EnemyBullet {
	float x{}, y{};
	float angle{};//弧度 也就是飞行方向
	float speed{};
	float accel{};//每秒速度变化量 加速减速弹
	float turn{};//每秒角度变化量 螺旋弹那种
	float age{};//已经存活秒数
	bool grazed{};//是否已被擦弹
	BulletKind kind{}; //弹种 大小和判定半径
	XMFLOAT4 color{1,1,1,1};
};

static constexpr int kBulletMax{ 4096 };
//不算多 只要内存分配合理 连续 这里constexpr是编译期就分配完的连续内存
static EnemyBullet g_Bullets[kBulletMax]{};
static int g_Count{};
static int g_TextureId{ TEXTURE_INVALID_ID };

//每个弹种的显示直径/判定直径
struct KindInfo { float size;float radius;int tx, ty, tw, th; };
static constexpr KindInfo kkind[KBulletKindMax]{
	{18.0f,5.0f,	0,16,16,16},//显示18 判定只有5
	{28.0f,8.0f,	0,32,16,16},
	{52.0f,18.0f,	1216,0,64,64},
};

void Danmaku_Initialize()
{
	g_TextureId = Texture_Load(L"Assets/Images/Danmaku/shot_01.png");
	g_Count = 0;
}
void Danmaku_Finalize() {
	Texture_Release(g_TextureId);
	g_TextureId = TEXTURE_INVALID_ID;
	g_Count = 0;
}
void Danmaku_ClearAll() {
	g_Count = 0;
}

void Danmaku_Fire(BulletKind kind, const XMFLOAT4& color,
	float x, float y, float angle, float speed, float accel, float turn) {
	if (g_Count >= kBulletMax)
	{
#ifdef _DEBUG
		static bool s_warned = false; // 只警告一次
		if (!s_warned) {
			OutputDebugStringA("!!! 弹池满了 (4096) !!!\n");
			s_warned = true;
		}
#endif
		return;
	}
	EnemyBullet& b = g_Bullets[g_Count++];
	b.grazed = false;
	b.x = x;
	b.y = y;
	b.angle = angle;
	b.speed = speed;
	b.accel = accel;
	b.turn = turn;
	b.age = 0.0f; 
	b.kind = kind;
	b.color = color;
}

//-------------------------------------------
//----------------弹幕-----------------------

//------------自机狙-------------
float Danmaku_AngleToPlayer(float x, float y) {
	const XMFLOAT2 p = GamePlayer_GetCenter();
	return atan2f(p.y - y, p.x - x);//先y后x
	//传入俩距离 返回一个弧度
}


//-------N-Way扇形排开弹---------
void Danmaku_FireNWay(BulletKind kind, const XMFLOAT4& color,
	float x, float y, float center_angle, float step_rad, int n, float speed,
	float accel, float turn) {
	for (int i = 0;i < n;++i) {
	//第一发=中心+（i-(n-1)/2）x 间隔
		const float a = center_angle + (i - (n - 1) * 0.5f) * step_rad;
		//canter_angle表示中心角度 每一个弹幕应该朝两边展开多少单位
		Danmaku_Fire(kind, color, x, y, a, speed, accel, turn);
	}

}

//--------全方位360°弹----------

void Danmaku_FireRing(BulletKind kind, const XMFLOAT4& color,
	float x, float y, float offset_rad, int n, float speed,
	float accel, float turn) {
	const float step = 6.28318530f / n;   // 2π / n。整圈均分成 n 份
	for (int i = 0 ; i < n; ++i) {
		Danmaku_Fire(kind, color, x, y, offset_rad + step * i, speed, accel, turn);
	}

}

//--------------------------------
//弹幕更新
//--------------------------------
void Danmaku_Update(float delta_time) {
	for (int i=0;i < g_Count;++i) {
		EnemyBullet& b = g_Bullets[i];
		b.angle += b.turn * delta_time;//先改方向
		b.speed += b.accel * delta_time;//再改速率
		b.x += cosf(b.angle) * b.speed * delta_time;
		b.y += sinf(b.angle) * b.speed * delta_time; //用新的角度和速率移动
		b.age += delta_time;                 //  记录活了多久
	}
	//出弹幕区边距回收
	for (int i = g_Count - 1;i >= 0;--i) {
		const EnemyBullet& b = g_Bullets[i];
		if(b.x<PLAYFIELD_LEFT - PLAYFIELD_MARGIN ||
			b.x > PLAYFIELD_RIGHT + PLAYFIELD_MARGIN ||
			b.y < PLAYFIELD_TOP - PLAYFIELD_MARGIN ||
			b.y > PLAYFIELD_BOTTOM + PLAYFIELD_MARGIN)
			g_Bullets[i] = g_Bullets[--g_Count];   // 交换删除
		}
}

//-----画出弹幕-----
void Danmaku_Draw() {
	for (int i = 0;i < g_Count;++i) {
		const EnemyBullet& b = g_Bullets[i];
		const KindInfo& k = kkind[b.kind];
		Sprite_Draw(g_TextureId,
			b.x - k.size * 0.5f, b.y - k.size * 0.5f,
			k.size, k.size,
			k.tx, k.ty, k.tw, k.th,
			b.color);   // 白色子图 x 原有 color
	}
}


int Danmaku_ActiveCount(){ return g_Count;}

CollisionCircle Danmaku_GetCollision(int index) {
	const EnemyBullet& b = g_Bullets[index];
	return {b.x,b.y,kkind[b.kind].radius};
}

//擦弹
int Danmaku_CheckGraze(const CollisionCircle& graze_circle)
{
	int count = 0;
	for (int i = 0; i < g_Count; ++i) {
		EnemyBullet& b = g_Bullets[i];
		if (b.grazed) continue;// 擦过了，跳过

		const CollisionCircle c{ b.x, b.y, kkind[b.kind].radius };

		if (Collision_isOverlap(graze_circle, c)) {
			b.grazed = true;// 设置为已擦过
			++count;
		}
	}
	return count;
}