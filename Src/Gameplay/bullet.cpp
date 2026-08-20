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
}

void GamePlayerBullet_Destroy(int index)
{
	if (index < 0 || index >= g_Count) return;   // 下标合法性防御
	g_Bullets[index] = g_Bullets[--g_Count];     // 交换删除：最后一个搬过来盖掉它
}

void GamePlayerBullet_Update(float delta_time)
{
	// ---- 第一遍：全体按各自的速度向量移动 ----
	for (int i = 0; i < g_Count; ++i) {
		g_Bullets[i].x += g_Bullets[i].vx * delta_time; 
		g_Bullets[i].y += g_Bullets[i].vy * delta_time;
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