#pragma once
#include "DXF.h"

using namespace std;
using namespace DirectX;

class BloomShader:public BaseShader
{
private:
	struct  ScreenBufferType
	{
		float threshold;
		float intensity;
		float screenWidth;
		float screenHeight;

		float blurSpread;
		float range;
		XMFLOAT2 padding1;

		XMFLOAT3 lumVector;
		float padding2;
	};
public:
	BloomShader(ID3D11Device* device, HWND hwnd);
	~BloomShader();

	void setShaderParameter(ID3D11DeviceContext* deviceContect, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection, ID3D11ShaderResourceView* texture, float thresh, float intens, float width, float height, float spread, float range, XMFLOAT3 lumi);
	void render(ID3D11DeviceContext* deviceContext, int indexCount);

private:
	void initShader(const wchar_t* vs, const wchar_t* ps);
	
private:
	ID3D11Buffer* matrixBuffer;
	ID3D11SamplerState* sampleState;
	ID3D11Buffer* screenBuffer;
};

