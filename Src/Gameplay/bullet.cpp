//=============================================================================
// bullet.cpp 玩家子弹池（角度 + 速度驱动）
//=============================================================================
#include "bullet.h"
#include "playfield.h"
#include "direct3d.h"
#include "sprite.h"
#include "textureManager.h"
#include <DirectXMath.h>   // XMFLOAT4（染色用）
#include <cmath>           // cosf / sinf
#include "enemy.h"
#include <algorithm>
#include "boss.h"			//主要是追踪弹要用
#include "card_system.h"	//追踪卡要用
using namespace DirectX;


//-----------------------------------------------------------------------------
// 池里一发子弹的全部数据
//-----------------------------------------------------------------------------
struct Bullet
{
	float x{};       // 子弹【中心】X。子弹坐标一律指"中心"，不是左上角
	float y{};       // 子弹【中心】Y
	float vx{};      // 速度向量 X（像素/秒），Create 时由角度算好，之后不再碰三角函数
	float vy{};      // 速度向量 Y（像素/秒），正 = 向下
	int   damage{};  // 命中一次扣多少血

	bool homing;     // 这发是否会追踪
	float angle;     // 当前飞行角，追踪时会逐步改变
	float speed;     // 当前标量速度
	float turn_rate; // 每秒最多转多少弧度
};

static constexpr float kBulletW{ 20.0f };    // 显示宽（细）
static constexpr float kBulletH{ 44.0f };    // 显示高（长）
static constexpr int   kBulletMax{ 256 };    // 池容量。自机弹不用很多，256 够了

static int    g_TextureId{ TEXTURE_INVALID_ID };
static Bullet g_Bullets[kBulletMax]{};       // 对象池本体
static int    g_Count{};                     // 前 g_Count 个有效

void GamePlayerBullet_Initialize()
{
	g_TextureId = Texture_Load(L"Assets/Images/bullet.png");
	g_Count = 0; // 重开一局时把池清空
}

void GamePlayerBullet_Finalize()
{
	Texture_Release(g_TextureId);
	g_TextureId = TEXTURE_INVALID_ID;
	g_Count = 0;
}

//-----------------------------------------------------------------------------
// 创建：角度 → 速度向量的换算 只在这里发生一次
// 分别是普通弹和追踪弹
//-----------------------------------------------------------------------------
void GamePlayerBullet_Create(float x, float y, float angle, float speed, int damage)
{
	if (g_Count >= kBulletMax) return;       // 池满保护，一行都不能少

	Bullet& b = g_Bullets[g_Count++];        // 取引用（不是复制拷贝！），同时计数 +1
	b.x = x;                                 // 中心位置
	b.y = y;
	b.vx = cosf(angle) * speed;              // 角度 → 水平分速度。cos = "往右多少"
	//角度为0代表完全向右 vx=1*speed vx=speed,如果是1，那就是完全向上vx=0
	b.vy = sinf(angle) * speed;              // 角度 → 垂直分速度。sin = "往下多少"
	//角度为1代表vy=speed,vx=0，朝右移动0
	//总的来说就是每秒朝x移动多少 朝y移动多少
	b.damage = damage;

	//普通弹
	b.homing = false;
	b.turn_rate = 0.0f;

	b.angle = angle; // 追踪需要知道当前朝向，普通弹保存也没有副作用
	b.speed = speed; // 追踪时每帧要用标量速度重算 vx/vy
	b.homing = Card_Has(kCardHoming); // 有卡时，所有从普通入口出生的弹都追踪
	b.turn_rate = b.homing ? 5.2f : 0.0f; // 每秒最多转 5.2 弧度

}
void GamePlayerBullet_CreateHoming(float x, float y, float angle, float speed, int damage, float turn_rate) {
	if (g_Count >= kBulletMax)
		return;

	Bullet& b = g_Bullets[g_Count++];
	b.x = x;
	b.y = y;			// 初始方向
	b.angle = angle;	// 标量速度
	b.speed = speed;	// 初始速度向量

	b.vx = cosf(angle) * speed;
	b.vy = sinf(angle) * speed;

	b.damage = damage;	// 这是追踪弹
	b.homing = true;	// 每秒最多转多少弧度
	b.turn_rate = turn_rate;
}



void GamePlayerBullet_Destroy(int index)
{
	if (index < 0 || index >= g_Count) return;   // 下标合法性防御
	g_Bullets[index] = g_Bullets[--g_Count];     // 交换删除：最后一个搬过来盖掉它
}

static bool FindNearestTarget(float x,float y,XMFLOAT2& out_center)
{
	bool found = false;
	float best_d2 = FLT_MAX;
	// 找最近杂鱼

	DirectX::XMFLOAT2 enemy_target{};
	if (GameEnemy_FindNearest(x, y, enemy_target))
	{
		const float dx = enemy_target.x - x;
		const float dy = enemy_target.y - y;
		const float d2 = dx * dx + dy * dy;
		best_d2 = d2;
		out_center = enemy_target;
		found = true;
	}
	// 检查 BOSS
	if (Boss_InBattle())
	{
		const CollisionCircle boss = Boss_GetCollision();
		const float dx = boss.x - x;
		const float dy = boss.y - y;
		const float d2 = dx * dx + dy * dy;

		// BOSS 比当前最近杂鱼还近 也锁BOSS
		if (d2 < best_d2)
		{
			best_d2 = d2;
			out_center = { boss.x, boss.y};
			found = true;
		}
	}
	return found;
}


void GamePlayerBullet_Update(float delta_time)
{
	// ---- 第一遍：全体按各自的速度向量移动 ----

	// 开始判断是否为追踪，如果是，重算向量
	for (int i = 0; i < g_Count; ++i) {
		Bullet& b = g_Bullets[i];

		//追踪弹转向 寻找最近的杂鱼和boss
		if (b.homing) {
			XMFLOAT2 target{};
			if (FindNearestTarget(b.x, b.y, target)) {
				const float desired = atan2f(target.y - b.y,target.x - b.x);
				// 当前方向和目标方向差多少
				// remainder 可以把角度差压到 -π ~ +π
				const float delta =remainderf(desired - b.angle,6.28318530f);
				// 这一帧最多允许转这么多 缓慢转过去
				const float max_turn = b.turn_rate * delta_time;

				// 朝敌人方向转
				b.angle += std::clamp(delta ,- max_turn , max_turn);
			}
			// 根据新的角度重新生成速度向量
			b.vx = cosf(b.angle) * b.speed;
			b.vy = sinf(b.angle) * b.speed;
		}

		//最后移动
		b.x += b.vx * delta_time;
		b.y += b.vy * delta_time;
	}


	// ---- 第二遍：离开弹幕区（含 64px 宽容边距）就回收 ----
	for (int i = g_Count - 1; i >= 0; --i) {              // 倒序 要删元素
		const Bullet& b = g_Bullets[i];                   // const& 只读引用，不拷贝
		if (b.x < PLAYFIELD_LEFT - PLAYFIELD_MARGIN ||  // 飞出左边
			b.x > PLAYFIELD_RIGHT + PLAYFIELD_MARGIN ||  // 飞出右边
			b.y < PLAYFIELD_TOP - PLAYFIELD_MARGIN ||  // 飞出上边
			b.y > PLAYFIELD_BOTTOM + PLAYFIELD_MARGIN) {  // 飞出下边
			GamePlayerBullet_Destroy(i);
		}
	}
}

void GamePlayerBullet_Draw()
{
	/////////////atan2f(vy, vx) 从速度向量反算出飞行角///////////////

	for (int i = 0; i < g_Count; ++i) {
		// 贴图默认朝上 飞行角减去它，就是贴图需要转多少
		const float rot = atan2f(g_Bullets[i].vy, g_Bullets[i].vx) + 3.14159265f * 0.5f;
		//                ↑用速度向量反算飞行角
		Sprite_DrawRotated(g_TextureId,
			g_Bullets[i].x, g_Bullets[i].y, kBulletW, kBulletH, rot,
			DirectX::XMFLOAT4{ 1.0f, 1.0f, 1.0f, 0.7f });
	}
}

int GamePlayerBullet_ActiveCount() { return g_Count; }

CollisionCircle GamePlayerBullet_GetCollision(int index)
{
	// 坐标就是中心，直接当圆心用 —— 这就是"中心坐标约定"的好处
	return { g_Bullets[index].x, g_Bullets[index].y, 12.0f };  // 12 = 判定半径，比贴图略小
}

int GamePlayerBullet_GetDamage(int index)
{
	if (index < 0 || index >= g_Count) return 0;   // 越界返回 0 伤害
	return g_Bullets[index].damage;
}

void GamePlayerBullet_Overlap(int index)
{
	GamePlayerBullet_Destroy(index);   // 撞到后销毁
}