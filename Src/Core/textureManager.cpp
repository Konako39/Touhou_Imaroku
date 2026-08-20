//=============================================================================
// textureManager.cpp —— 管理最多 1024 张纹理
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
	unsigned int reference_count = 0; 
	// 有多少次成功 Load 尚未被对应 Release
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
			++g_Textures[i].reference_count; // 复用同一 GPU 资源，但新增一次持有
			return i;                        // 返回相同纹理槽编号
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
		//新纹理成功加载，写入
		g_Textures[i].reference_count = 1;
		// 首次成功加载，创建者持有第一份引用，之后一样的话是这个count+1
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
		g_Textures[i].reference_count = 1; 

		return i;                                // 返回槽位下标 = texture_id
	}
	return TEXTURE_INVALID_ID;   // 满了


}




void Texture_Release(int texture_id)
{
	if (texture_id < 0 || texture_id >= TEXTURE_MAX) {
		return;
	}
	Texture& texture = g_Textures[texture_id];

	if (!texture.pTexture) return;// 空槽不再重复释放

	if (texture.reference_count > 1) {// 有多个导入和持有
		--texture.reference_count;
		// 当前调用只归还自己的一份
		return;
		// GPU 资源继续存活 不放了
	}

	SAFE_RELEASE(texture.pTextureView);
	// 走到这里代表是最后一份引用，释放
	SAFE_RELEASE(texture.pTexture);
	texture.filename.clear();
	texture.width = 0;
	texture.height = 0;
	texture.reference_count = 0;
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
	for (int i = 0; i < TEXTURE_MAX; ++i) { 
		if (!g_Textures[i].pTexture) continue;
		g_Textures[i].reference_count = 1;
		//强制最后一份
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
