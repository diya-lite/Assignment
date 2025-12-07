// Lab1.cpp
// Lab 1 example, simple coloured triangle mesh
#include "App1.h"
#include<string>

//Global Variable
//Shadow Cone Size


App1::App1()
{
	sphere = nullptr;
	cube = nullptr;
	shader = nullptr;
	depthShader = nullptr;

	renderTexture = nullptr;
	orthoMesh = nullptr;
	bloom = nullptr;

	//Initialize arrays to null
	for (int i = 0; i < 3; i++)
	{
		lights[i] = nullptr;
		shadowMaps[i] = nullptr;
	}

}

void App1::init(HINSTANCE hinstance, HWND hwnd, int screenWidth, int screenHeight, Input *in, bool VSYNC, bool FULL_SCREEN)
{
	// Call super/parent init function (required!)
	BaseApplication::init(hinstance, hwnd, screenWidth, screenHeight, in, VSYNC, FULL_SCREEN);

	// Initalise scene variables.

	//Load texture
	textureMgr->loadTexture(L"Room", L"res/Room.png");
	textureMgr->loadTexture(L"wood", L"res/wood.png");
	textureMgr->loadTexture(L"Wall", L"res/Wall.jpg");
	textureMgr->loadTexture(L"Noise", L"res/noise.png");
	
	//Create Mesh object,Shader object and ShadowMap 
	sphere = new SphereMesh(renderer->getDevice(), renderer->getDeviceContext());
	cube = new AModel(renderer->getDevice(), "res/room.obj");
	
	//initialize shader
	shader = new LightShader(renderer->getDevice(), hwnd);
	depthShader = new DepthShader(renderer->getDevice(), hwnd);

	renderTexture = new RenderTexture(renderer->getDevice(), screenWidth, screenHeight, SCREEN_NEAR, SCREEN_DEPTH);
	orthoMesh = new OrthoMesh(renderer->getDevice(), renderer->getDeviceContext(), screenWidth, screenHeight);

	bloom = new BloomShader(renderer->getDevice(), hwnd);

	//Camera position and rotation
	camera->setPosition(0.f, 20.f, -40.f);
	camera->setRotation(10.f, 0.f, 0.f);

	sWidth = screenWidth;
	sHeight = screenHeight;

	//Position for 3 spot lights
	float pos[3][3] = {
		{  12.0f, 9.0f, -5.0f },  // Right Corner 
		{ -12.0f, 9.0f, -5.0f },  // Left Corner 
		{   0.0f, 11.0f, 0.0f }   // Top Centre 
	};

	//Colors (Red,Green,Blue spotlights )
	float cols[3][4] = {
		{ 0.3f, 1.5f, 1.5f, 1.f }, // Bright Cyan
		{ 1.5f, 0.3f, 1.5f, 1.f }, // Bright Pink
		{ 0.3f, 0.3f, 0.3f, 1.f }  // Dim White
	};


	for (int i = 0; i < 3; i++)
	{
		//create Shadow Map
		shadowMaps[i] = new ShadowMap(renderer->getDevice(), sWidth, sHeight);
		
		//Create Lights
		lights[i] = new Light();
		lights[i]->setAmbientColour(0.3f, 0.3f, 0.3f, 1.0f);
		lights[i]->setDiffuseColour(cols[i][0], cols[i][1], cols[i][2], cols[i][3]);
		lights[i]->setPosition(pos[i][0], pos[i][1], pos[i][2]);
		
		//point light at the centre of the room 
		XMFLOAT3 target = XMFLOAT3(0.0f, 5.0f, 0.0f);
		XMFLOAT3 direction = XMFLOAT3(target.x - pos[i][0], target.y - pos[i][1], target.z - pos[i][2]);

		//Normalize
		XMVECTOR dirVec = XMLoadFloat3(&direction);
		dirVec = XMVector3Normalize(dirVec);
		XMStoreFloat3(&direction, dirVec);

		lights[i]->setDirection(direction.x, direction.y, direction.z);


		//Generate Projection matrix for the light
		lights[i]->generateProjectionMatrix(1.0f, 100.0f);

		cutoffs[i] = 0.95f;
	}

	
}


App1::~App1()
{
	// Run base application deconstructor
	BaseApplication::~BaseApplication();

	// Release the Direct3D object.
	if (sphere)
	{
		delete sphere;
		sphere = 0;
	}
	if (cube)
	{
		delete cube;
		cube = 0;
	}
	if (shader)
	{
		delete shader;
		shader = 0;
	}
	if (depthShader)
	{
		delete depthShader;
		depthShader = 0;
	}
	if (renderTexture)
	{
		delete renderTexture;
		renderTexture = 0;
	}
	if (orthoMesh)
	{
		delete orthoMesh;
		orthoMesh = 0;
	}
	if (bloom)
	{
		delete bloom;
		bloom = 0;
	}

	//Delete Arrays
	for (int i = 0; i < 3; i++)
	{
		if (lights[i])
		{
			delete lights[i];
			lights[i] = 0;
		}
		if (shadowMaps[i])
		{
			delete shadowMaps[i];
			shadowMaps[i] = 0;
		}
	}
	
}


bool App1::frame()
{
	bool result;

	result = BaseApplication::frame();
	if (!result)
	{
		return false;
	}
	
	// Render the graphics.
	result = render();
	if (!result)
	{
		return false;
	}

	return true;
}

bool App1::render()
{
	
	//Generate the shadow map
	depthPass();

	//Rebder Scene to First pass now
	firstPass();

	//Render the scene with shadow
	finalPass();
	

	// Render GUI
	gui();

	// Present the rendered scene to the screen.
	renderer->endScene();

	return true;
}

void App1::depthPass()
{
	ID3D11ShaderResourceView* noiseTex = textureMgr->getTexture(L"Noise");
	
	//Loop through all 3 lights
	for(int i=0;i<3;i++)
	{
		// Set the render target to be the render to texture.
		shadowMaps[i]->BindDsvAndSetNullRenderTarget(renderer->getDeviceContext());

		//Generate matrices for this Light
		lights[i]->generateViewMatrix();
		XMMATRIX lightViewMatrix = lights[i]->getViewMatrix();
		XMMATRIX lightProjectionMatrix = lights[i]->getProjectionMatrix();

		//render Objects
		//Sphere
		XMMATRIX worldMatrix = renderer->getWorldMatrix();
		XMMATRIX sphereMatrix = worldMatrix;
		sphereMatrix = XMMatrixMultiply(XMMatrixTranslation(0.0, 2.f, 0.f), XMMatrixScaling(3, 3, 3));
		

		//Render Sphere and cube using the Depth Shader
		sphere->sendData(renderer->getDeviceContext());
		depthShader->setShaderParameters(renderer->getDeviceContext(),sphereMatrix , lightViewMatrix,lightProjectionMatrix,noiseTex,0.5);
		depthShader->render(renderer->getDeviceContext(), sphere->getIndexCount());

		//Cube
		XMMATRIX cubeMatrix = worldMatrix;
		XMMATRIX roomScale = XMMatrixScaling(12.0f, 12.0f, 12.0f);
		XMMATRIX roomTrans = XMMatrixTranslation(0.0f, -2.0f, 0.0f);
		cubeMatrix = XMMatrixMultiply(roomScale, roomTrans);

		cube->sendData(renderer->getDeviceContext());
		depthShader->setShaderParameters(renderer->getDeviceContext(), cubeMatrix, lightViewMatrix, lightProjectionMatrix,noiseTex,0.0f);
		depthShader->render(renderer->getDeviceContext(), cube->getIndexCount());

	}
	
	//Set back buffer as render target and reser view port
	renderer->setBackBufferRenderTarget();
	renderer->resetViewport();
}

void App1::firstPass()
{
	//Render Target to Screen
	renderTexture->setRenderTarget(renderer->getDeviceContext());

	//Clear the texture
	renderTexture->clearRenderTarget(renderer->getDeviceContext(), 0.0f, 0.0f, 0.0f, 1.0f);

	//Camera and Matrices update
	camera->update();
	XMMATRIX worldMatrix = renderer->getWorldMatrix();
	XMMATRIX viewMatrix = camera->getViewMatrix();
	XMMATRIX projectionMatrix = renderer->getProjectionMatrix();

	//Send Shadow Maps into an array to send to shader
	ID3D11ShaderResourceView* shadowResources[3] = {
		shadowMaps[0]->getDepthMapSRV(),
		shadowMaps[1]->getDepthMapSRV(),
		shadowMaps[2]->getDepthMapSRV()
	};

	XMFLOAT3 cameraPos = camera->getPosition();
	ID3D11ShaderResourceView* noiseTex = textureMgr->getTexture(L"Noise");

	//Render Sphere
	XMMATRIX sphereMatrix = XMMatrixMultiply(XMMatrixTranslation(0.0, 2.f, 0.0), XMMatrixScaling(3, 3, 3));
	sphere->sendData(renderer->getDeviceContext());

	shader->setShaderParameter(renderer->getDeviceContext(), sphereMatrix, viewMatrix, projectionMatrix, textureMgr->getTexture(L"Room"), shadowResources, lights, cameraPos, cutoffs, noiseTex, 0.5f);
	shader->render(renderer->getDeviceContext(), sphere->getIndexCount());

	//Render cube
	XMMATRIX cubeMatrix = worldMatrix;
	XMMATRIX roomScale = XMMatrixScaling(12.0f, 12.0f, 12.0f);
	XMMATRIX roomTrans = XMMatrixTranslation(0.0f, -2.0f, 0.0f);
	cubeMatrix = XMMatrixMultiply(roomScale, roomTrans);

	cube->sendData(renderer->getDeviceContext());

	shader->setShaderParameter(renderer->getDeviceContext(), cubeMatrix, viewMatrix, projectionMatrix, textureMgr->getTexture(L"wood"), shadowResources, lights, cameraPos, cutoffs, noiseTex, 0.0f);
	shader->render(renderer->getDeviceContext(), cube->getIndexCount());

	//Reset Render Target
	renderer->setBackBufferRenderTarget();
}

void App1::finalPass()
{

	//Clear the actual screen
	renderer->beginScene(0.0, 0.0, 0.0, 1.0);

	// Generate the view matrix based on the camera's position.
	renderer->setZBuffer(false);

	// Get the world, view, projection, and ortho matrices from the camera and Direct3D objects.
	XMMATRIX worldMatrix = renderer->getWorldMatrix();
	XMMATRIX orthoMatrix = renderer->getOrthoMatrix();
	XMMATRIX orthoViewMatrix = camera->getOrthoViewMatrix();

	//Send Quad Geometry
	orthoMesh->sendData(renderer->getDeviceContext());

	//Bloom Parameters
	float threshold = 0.6f;
	float intensity = 2.0f;
	float blurSpread = 1.2f;
	float range = 4.0f;
	XMFLOAT3 lumVec = XMFLOAT3(0.2126f, 0.7152f, 0.0722f);

	bloom->setShaderParameter(renderer->getDeviceContext(), worldMatrix, orthoViewMatrix,orthoMatrix,renderTexture->getShaderResourceView(),threshold,intensity,(float)sWidth,sHeight,blurSpread,range,lumVec);

	bloom->render(renderer->getDeviceContext(), orthoMesh->getIndexCount());

	renderer->setZBuffer(true);

}

void App1::gui()
{
	// Force turn off unnecessary shader stages.
	renderer->getDeviceContext()->GSSetShader(NULL, NULL, 0);
	renderer->getDeviceContext()->HSSetShader(NULL, NULL, 0);
	renderer->getDeviceContext()->DSSetShader(NULL, NULL, 0);

	// Build UI
	ImGui::Text("FPS: %.2f", timer->getFPS());
	ImGui::Checkbox("Wireframe mode", &wireframeToggle);
	ImGui::Separator();

	

	

	// Light position control
	for (int i = 0; i < 3; i++)
	{
		std::string label = "Light" + std::to_string(i);
		if (ImGui::CollapsingHeader(label.c_str()))
		{
			//Position control
			XMFLOAT3 pos = lights[i]->getPosition();
			float p[3] = { pos.x, pos.y, pos.z };
			if (ImGui::DragFloat3(("Position##" + std::to_string(i)).c_str(), p, 0.3f))
			{
				lights[i]->setPosition(p[0], p[1], p[2]);
			}
			
			//Color Picker
			XMFLOAT4 cols = lights[i]->getDiffuseColour();
			float c[4] = { cols.x,cols.y,cols.z,cols.w };
			if (ImGui::ColorEdit4(("Color##" + std::to_string(i)).c_str(), c))
			{
				lights[i]->setDiffuseColour(c[0], c[1], c[2], c[3]);
			}
		

			//Rotation control
			static float rotation[3][3] = {};
			std::string rLabel = "Rotation (Pitch/Yaw/Roll)##" + std::to_string(i);
			if (ImGui::DragFloat3(rLabel.c_str(), rotation[i], 1.0f))
			{
				float pitch = XMConvertToRadians(rotation[i][0]);
				float yaw = XMConvertToRadians(rotation[i][1]);
				float roll = XMConvertToRadians(rotation[i][2]);

				XMVECTOR baseDir = XMVectorSet(0, 0, 1, 0);
				XMMATRIX rotMat = XMMatrixRotationRollPitchYaw(pitch, yaw, roll);
				baseDir = XMVector3Transform(baseDir, rotMat);

				XMFLOAT3 dir;
				XMStoreFloat3(&dir, baseDir);
				lights[i]->setDirection(dir.x, dir.y, dir.z);
			}

			//Cutoff slider
			ImGui::SliderFloat(("Cutoff##" + std::to_string(i)).c_str(), &cutoffs[i], 0.0f, 1.0f);
		}
		
	}

	// Render UI
	ImGui::Render();
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

