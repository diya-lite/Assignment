#pragma once

#include "DXF.h"

using namespace std;
using namespace DirectX;

class  LightShader:public BaseShader
{
private:
	struct MatrixBufferType
	{
		XMMATRIX world;
		XMMATRIX view;
		XMMATRIX projection;
		XMMATRIX lightView[3];
		XMMATRIX lightProjection[3];
		float displacementScale;
		XMFLOAT3 padding;
	};

	struct LightBufferType
	{
		XMFLOAT4 ambient;
		XMFLOAT4 diffuse[3];
		XMFLOAT4 direction[3];
		XMFLOAT4 lightPos[3];
	};

public:

	LightShader(ID3D11Device* device, HWND hwnd);
	~LightShader();

	void setShaderParameter(ID3D11DeviceContext* deviceContext, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection, ID3D11ShaderResourceView* texture, ID3D11ShaderResourceView* shadowMaps[3], Light* lights[3],XMFLOAT3 cameraPos,float spotCutoffs[3],ID3D11ShaderResourceView* displacementMap,float heightScale);


private:
	void initShader(const wchar_t* vs, const wchar_t* ps);

private:
	ID3D11Buffer* matrixBuffer;
	ID3D11Buffer* lightBuffer;
	ID3D11SamplerState* sampleState;
	ID3D11SamplerState* sampleStateShadow;
};

