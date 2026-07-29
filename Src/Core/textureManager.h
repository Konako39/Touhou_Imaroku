#pragma once
#ifndef TEXTURE_MANAGER_H
#define TEXTURE_MANAGER_H

#include <d3d11.h>
#include <DirectXMath.h>

//=============================================================================
// 纹理管理：加载 png → 得到 texture_id，Sprite 用 id 绑到像素着色器
//=============================================================================

void Texture_Initialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext);
void Texture_Finalize();

// 加载图片；同一路径只加载一次，返回 id。失败返回 TEXTURE_INVALID_ID
int Texture_Load(const wchar_t* pFileName, bool bMipMap = true);
// 把 外部创建好的 纹理登记进管理器，返回 texture_id（font 模块等用）
// 登记后所有权归管理器：用 Texture_Release 统一释放
int Texture_AddExternal(ID3D11Resource* pTexture,
	ID3D11ShaderResourceView* pView,
	unsigned int width, unsigned int height);


static constexpr int TEXTURE_INVALID_ID = -1;

void Texture_Release(int texture_id);
void Texture_Release(const int* pTextureIDs, int count);
void Texture_AllRelease();

// 把这张图绑到像素着色器 t0（Sprite_Draw 内部会调）
void Texture_SetTexture(int texture_id);

DirectX::XMUINT2 Texture_GetSize(int texture_id);
unsigned int Texture_GetWidth(int texture_id);
unsigned int Texture_GetHeight(int texture_id);

#endif
