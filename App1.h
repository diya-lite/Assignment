// Application.h
#ifndef _APP1_H
#define _APP1_H

// Includes
#include "DXF.h"
#include "LightShader.h"
#include "DepthShader.h"
#include "BloomShader.h"



class App1 : public BaseApplication
{
public:

	App1();
	~App1();
	void init(HINSTANCE hinstance, HWND hwnd, int screenWidth, int screenHeight, Input* in, bool VSYNC, bool FULL_SCREEN);

	bool frame();

protected:
	bool render();
	void depthPass();
	void firstPass();
	void finalPass();
	void gui();

private:
	SphereMesh* sphere;
	AModel* cube;
	LightShader* shader;
	DepthShader* depthShader;
	ShadowMap* shadowMaps[3];

	RenderTexture* renderTexture;
	OrthoMesh* orthoMesh;
	BloomShader* bloom;

	Light* lights[3];
	
	float cutoffs[3] ;
	
	int sWidth=2048;
	int sHeight=2048;
};

#endif