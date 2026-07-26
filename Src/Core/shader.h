#pragma once
#ifndef SHADER_H
#define SHADER_H

#include <d3d11.h>
#include <DirectXMath.h>

//=============================================================================
// 2D 着色器：Sprite_Draw 每次画之前会 Begin + SetMatrix
//=============================================================================

bool Shader_Initialize(ID3D11Device* pDevice, ID3D11DeviceContext* pContext);
void Shader_Finalize();

// 把世界/投影矩阵上传给顶点着色器常量缓冲 b0
void Shader_SetMatrix(const DirectX::XMMATRIX& matrix);

// 把 VS/PS/输入布局/常量缓冲绑到 GPU 管线
void Shader_Begin();

#endif // SHADER_H
