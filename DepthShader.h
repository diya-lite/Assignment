#pragma once

#include "DXF.h"

using namespace std;
using namespace DirectX;

class DepthShader :public BaseShader
{
private:
	struct MatrixBufferType
	{
		XMMATRIX world;
		XMMATRIX view;
		XMMATRIX projection;
		float displacementScale;
		XMFLOAT3 padding;
	};
public:
	DepthShader(ID3D11Device* device, HWND hwnd);
	~DepthShader();

	void setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& world, const XMMATRIX& view, XMMATRIX& projection,ID3D11ShaderResourceView* displacementMap,float heightScale);
	void render(ID3D11DeviceContext* deviceContext, int intdexCount);
private:
	void initShader(const wchar_t* vs, const wchar_t* ps);

private:
	ID3D11Buffer* matrixBuffer;
	ID3D11InputLayout* layout;

	ID3D11SamplerState* sampleState;
};