//=============================================================================
// DEBUG.cpp —— Debug 下把碰撞圆画出来，方便肉眼看击中没有
// 调用链：Game_Initialize → CollisionDebug_Initialize；Game_Draw 里可选 Draw
//=============================================================================
#include "DEBUG.h"

#include <cmath>
#include "direct3d.h"
#include "shader.h"
#include <DirectXmath.h>
#include <d3d11.h>
#include "textureManager.h"
using namespace DirectX;


static ID3D11Buffer* g_pVertexBuffer = nullptr;
static ID3D11SamplerState* g_pSamplerState_Point{ nullptr };
static ID3D11RasterizerState* g_pRasterizerState{ nullptr };

static ID3D11BlendState* g_pBlendState{ nullptr };
static ID3D11DepthStencilState* g_pDepthStencilState{ nullptr };

static ID3D11Buffer* g_pTestBuffer{ nullptr };

struct DebugVertex
{
	XMFLOAT3 position;
	XMFLOAT4 color;
	XMFLOAT2 texooord;
};
static_assert(sizeof(DebugVertex) == 36, "Vertex stride must match shader InputLayout (36 bytes)");

static constexpr int DEBUG_CIRCLE_COUNT_MAX{100};
static constexpr int NUM_VERTEX{ 9 * DEBUG_CIRCLE_COUNT_MAX };
static int g_WhiteTextureId{ -1 };
static bool g_IsReady{ false }; //初始化成功后才会绘制


bool CollisionDebug_Initialize()
{
	// vertex buffer
	D3D11_BUFFER_DESC bd{};
	bd.ByteWidth = sizeof(DebugVertex) * NUM_VERTEX;
	bd.Usage = D3D11_USAGE_DYNAMIC;
	bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	//顶点buffer的数据
	static DebugVertex v[9]{};

	constexpr float angle = XM_2PI / 8.0f;
	for (int i = 0; i < 9; i++)
	{
		v[i].position = { cosf(angle * i) * 0.5f, sinf(angle * i) * 0.5f, 0.0f };
		// 画一个圆形的顶点坐标，半径为0.5f
		v[i].texooord = { 0.0f, 0.0f };
	}


	HRESULT hr = Direct3D_GetDevice()->CreateBuffer(&bd, NULL, &g_pVertexBuffer);
	if (FAILED(hr)) {
		return false;
	}

	D3D11_BUFFER_DESC cb_desc{};
	cb_desc.ByteWidth = sizeof(XMFLOAT4);
	cb_desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	hr = Direct3D_GetDevice()->CreateBuffer(&cb_desc, nullptr, &g_pTestBuffer);
	if (FAILED(hr))
	{
		MessageBoxA(nullptr, "Constant buffer create failed", "Error", MB_OK);
		return false;
	}

	//这里采样器设置，防止模糊
	D3D11_SAMPLER_DESC sampler_desc{};
	sampler_desc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
	sampler_desc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
	sampler_desc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
	sampler_desc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
	sampler_desc.ComparisonFunc = D3D11_COMPARISON_NEVER;
	//sampler_desc.MaxAnisotropy = 16;

	sampler_desc.MinLOD = 0;
	sampler_desc.MaxLOD = D3D11_FLOAT32_MAX;
	hr = Direct3D_GetDevice()->CreateSamplerState(&sampler_desc, &g_pSamplerState_Point);
	if (FAILED(hr)) {
		return false;
	}

	// blend state（调试线需要看见，所以开启半透明混合）
	D3D11_BLEND_DESC blend_desc{};
	blend_desc.RenderTarget[0].BlendEnable = TRUE;
	blend_desc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
	blend_desc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
	blend_desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
	blend_desc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
	blend_desc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
	blend_desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
	blend_desc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
	// alpha blend: src * a + dest * (1-a) blend这里都是半透明混合
	hr = Direct3D_GetDevice()->CreateBlendState(&blend_desc, &g_pBlendState);
	if (FAILED(hr)) {
		return false;
	}

	// depth stencil
	D3D11_DEPTH_STENCIL_DESC depth_stencil_desc{};
	depth_stencil_desc.DepthEnable = FALSE;
	//深度测试关闭 不前后判定
	hr = Direct3D_GetDevice()->CreateDepthStencilState(&depth_stencil_desc, &g_pDepthStencilState);
	if (FAILED(hr)) {
		return false;
	}

	//白色纹理来绘制碰撞箱
	g_WhiteTextureId = Texture_Load(L"Assets/Images/white.png", FALSE);
	if (g_WhiteTextureId < 0) {
		return false;
	}

	g_IsReady = true;
	return true;
}

void CollisionDebug_Finalize()
{
	g_IsReady = false;
	if (g_WhiteTextureId >= 0) {
		Texture_Release(g_WhiteTextureId);
		g_WhiteTextureId = -1;
	}
	SAFE_RELEASE(g_pDepthStencilState);
	SAFE_RELEASE(g_pBlendState);
	SAFE_RELEASE(g_pSamplerState_Point);
	SAFE_RELEASE(g_pTestBuffer);
	SAFE_RELEASE(g_pVertexBuffer);
}

void CollisionDebug_Draw(const CollisionCircle& circle)
{
	if (!g_IsReady || g_WhiteTextureId < 0) {
		return;
	}
	if (!g_pVertexBuffer || !g_pTestBuffer || !g_pSamplerState_Point || !g_pBlendState || !g_pDepthStencilState) {
		return;
	}

	constexpr int kCircleVertexCount = 10;
	const float centerX = circle.x;
	const float centerY = circle.y;
	const float radius = circle.radius;

	XMFLOAT4 color{ 1.0f, 0.2f, 0.2f, 1.0f }; // 调试碰撞圆：亮红色，便于看见

	Shader_Begin(); // 绑定本项目共用的 2D 着色器管线

	XMFLOAT4 zeroPos{ 0.0f, 0.0f, 0.0f, 0.0f }; // 顶点着色器 b1 偏移量，这里不做额外偏移
	Direct3D_GetDeviceContext()->UpdateSubresource(g_pTestBuffer, 0, nullptr, &zeroPos, 0, 0); // 把偏移写入常量缓冲
	Direct3D_GetDeviceContext()->VSSetConstantBuffers(1, 1, &g_pTestBuffer); // 绑定到顶点着色器寄存器 b1

	Shader_SetMatrix(XMMatrixOrthographicOffCenterLH(0.0f, SCREEN_WIDTH, SCREEN_HEIGHT, 0.0f, 0.0f, 1.0f)); // 设置屏幕空间正交投影矩阵

	D3D11_MAPPED_SUBRESOURCE msr; // CPU 可写映射信息
	Direct3D_GetDeviceContext()->Map(g_pVertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr); // 锁定顶点缓冲准备写入

	DebugVertex* vert = reinterpret_cast<DebugVertex*>(msr.pData); // 取得顶点数组首地址

	vert[0].position = { centerX, centerY, 0.0f }; // 圆心
	for (int i = 0; i < 9; ++i)
	{
		const float angle = XM_2PI / 8.0f * static_cast<float>(i); // 每 45 度取一个圆周点
		vert[i + 1].position = { centerX + cosf(angle) * radius, centerY + sinf(angle) * radius, 0.0f }; // 圆周上的顶点
	}

	for (int i = 0; i < kCircleVertexCount; ++i)
	{
		vert[i].color = color; // 所有顶点使用同一调试颜色
		vert[i].texooord = { 0.0f, 0.0f }; // 白色纹理，采样左上角即可
	}

	Direct3D_GetDeviceContext()->Unmap(g_pVertexBuffer, 0); // 解锁顶点缓冲，提交到 GPU

	UINT stride = sizeof(DebugVertex); // 单个顶点占 36 字节
	UINT offset = 0; // 从缓冲起始位置读取

	Direct3D_GetDeviceContext()->IASetVertexBuffers(0, 1, &g_pVertexBuffer, &stride, &offset); 
	// 绑定顶点缓冲到输入装配阶段

	Direct3D_GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP); 
	// 用线条绘制圆的轮廓

	Direct3D_GetDeviceContext()->PSSetSamplers(0, 1, &g_pSamplerState_Point);
	// 绑定点采样器，避免纹理模糊

	Texture_SetTexture(g_WhiteTextureId); 
	// 绑定白色 1x1 纹理到像素着色器 t0

	Direct3D_GetDeviceContext()->OMSetBlendState(g_pBlendState, nullptr, 0xffffffff); 
	// 应用初始化时创建的混合状态

	Direct3D_GetDeviceContext()->OMSetDepthStencilState(g_pDepthStencilState, 0); 
	// 关闭深度测试

	Direct3D_GetDeviceContext()->Draw(kCircleVertexCount, 0); 
	// 开始绘制（圆心 + 9 个圆周点）

	Direct3D_GetDeviceContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
	// 恢复拓扑，避免影响后续 Sprite_Draw

}
