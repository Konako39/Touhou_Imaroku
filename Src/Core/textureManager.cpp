//=============================================================================
// textureManager.cpp —— 管理最多 1024 张纹理
// Title/Player/Enemy… 调 Texture_Load；Sprite_Draw 内部调 Texture_SetTexture
//=============================================================================
#include "textureManager.h"
#include"direct3d.h"
#include"WICTextureLoader11.h"

#include <string>
#include <DirectXMath.h>
using namespace DirectX;

static constexpr int TEXTURE_MAX = 1024; // 同时最多管这么多张图

struct Texture {
	std::wstring filename;
	unsigned int width = 0;
	unsigned int height = 0;
	ID3D11Resource* pTexture = nullptr; // 纹理本体（显存里的图）
	ID3D11ShaderResourceView* pTextureView = nullptr; // 着色器怎么“看”这张图
};

static Texture g_Textures[TEXTURE_MAX];

void Texture_Initialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext)
{
}

void Texture_Finalize()
{
	Texture_AllRelease();
}


int Texture_Load(const wchar_t* pFileName, bool bMipMap)
{
	if (!pFileName || pFileName[0] == L'\0') {
		return TEXTURE_INVALID_ID;
	}//安全检查 没有返回-1 h里定义了

	for (int i = 0; i < TEXTURE_MAX; i++) {
		if (!g_Textures[i].pTexture) continue;
		// 同じファイル名が見つかったら、そのIDを返す（新しく作らない）
		if (g_Textures[i].filename == pFileName) {
			return i;
		}
	}//找到了就返回，没找到continue	都没找到↓


	for (int i = 0; i < TEXTURE_MAX; i++) {
		// 空いている場所を探す
		if (g_Textures[i].pTexture) continue;
		HRESULT hr;
		// ミップマップの有無で読み込み関数を分ける mipmap是多级渐进纹理，就是放大缩小后该怎么取色
		//上课老师讲的黑白格子那个例子
		if (bMipMap) {
			hr = CreateWICTextureFromFile(Direct3D_GetDevice(), Direct3D_GetDeviceContext(), pFileName,
				&g_Textures[i].pTexture, &g_Textures[i].pTextureView);
		}
		else {
			hr = CreateWICTextureFromFile(Direct3D_GetDevice(), pFileName,
				&g_Textures[i].pTexture, &g_Textures[i].pTextureView);
		}
			//这里就是加个GetDeviceContext会自动生成Mipmap链的
		if (FAILED(hr)) {
			MessageBoxW(nullptr, L"テクスチャの読み込みに失敗しました、textureManagerテクスチャロードのところ", pFileName,
				MB_OK | MB_ICONERROR);
			break;
		}

		ID3D11Texture2D* pTexture = (ID3D11Texture2D*)g_Textures[i].pTexture;
		D3D11_TEXTURE2D_DESC t2desc;
		pTexture->GetDesc(&t2desc);
		g_Textures[i].width = t2desc.Width;
		g_Textures[i].height = t2desc.Height;
		g_Textures[i].filename = pFileName;
		return i;
		//找到后传给pTexture 然后拿到宽高和文件名，赋值给g_Textures[i]
	}

	return TEXTURE_INVALID_ID;
}


int Texture_AddExternal(ID3D11Resource* pTexture,
	ID3D11ShaderResourceView* pView,
	unsigned int width, unsigned int height)
{
	if (!pTexture || !pView) return TEXTURE_INVALID_ID;   //安全检查
	for (int i = 0; i < TEXTURE_MAX; i++) {
		if (g_Textures[i].pTexture) continue;   // 这一槽有人了，找下一个

		g_Textures[i].pTexture = pTexture;   // 接管所有权
		g_Textures[i].pTextureView = pView;
		g_Textures[i].width = width;
		g_Textures[i].height = height;
		g_Textures[i].filename = L"@external";   // 假路径，防止和真文件撞名
												//可以加个i解决
		return i;                                // 返回槽位下标 = texture_id
	}
	return TEXTURE_INVALID_ID;   // 满了


}




void Texture_Release(int texture_id)
{
	if (texture_id < 0 || texture_id >= TEXTURE_MAX) {
		return;
	}
	Texture& t = g_Textures[texture_id];
	SAFE_RELEASE(t.pTextureView);
	SAFE_RELEASE(t.pTexture);
	t.filename.clear();
	t.width = 0;
	t.height = 0;
}

void Texture_Release(const int* pTextureIDs, int count)
{
	if (!pTextureIDs || count <= 0) {
		return;
	}
	for (int i = 0; i < count; i++) {
		if (pTextureIDs[i] < 0 || pTextureIDs[i] >= TEXTURE_MAX) {
			continue;
		}
		Texture_Release(pTextureIDs[i]);
	}
}

void Texture_AllRelease()
{
	for (int i = 0; i < TEXTURE_MAX; i++) {
		Texture_Release(i);
	}
}

void Texture_SetTexture(int texture_id)
{
	if (texture_id < 0 || texture_id >= TEXTURE_MAX) {
		return;
	}
	if (!g_Textures[texture_id].pTextureView) {
		return;
	}
	ID3D11ShaderResourceView* pSRV = g_Textures[texture_id].pTextureView;
	Direct3D_GetDeviceContext()->PSSetShaderResources(0, 1, &pSRV);
	//把这张图的视图绑定到像素着色器的t0寄存器 0号槽开始第一个资源是pSRV
}

DirectX::XMUINT2 Texture_GetSize(int texture_id)
{
	if (texture_id < 0 || texture_id >= TEXTURE_MAX) {
		return { 0, 0 };
	}
	return { g_Textures[texture_id].width, g_Textures[texture_id].height };
}


unsigned int Texture_GetHeight(int texture_id)
{
	if (texture_id < 0 || texture_id >= TEXTURE_MAX) {
		return 0;
	}
	return g_Textures[texture_id].height;
}
unsigned int Texture_GetWidth(int texture_id)
{
	if (texture_id < 0 || texture_id >= TEXTURE_MAX) {
		return 0;
	}
	return g_Textures[texture_id].width;

}
