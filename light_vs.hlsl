//Light Vertex Shader
#define NUM_LIGHTS 3

Texture2D displacementMap : register(t0);
SamplerState sampleType : register(s0);

cbuffer MatrixBuffer : register(b0)
{
    matrix worldMatrix;
    matrix viewMatrix;
    matrix projectionMatrix;
    matrix lightViewMatrix[NUM_LIGHTS];
    matrix lightProjectionMatrix[NUM_LIGHTS];
    float displacementScale;
    float3 padding;
};

struct InputType
{
    float4 position : POSITION;
    float2 tex : TEXCOORD0;
    float3 normal : NORMAL;
};

struct OutputType
{
    float4 position : SV_POSITION;
    float2 tex : TEXCOORD0;
    float3 normal : NORMAL;
    float3 worldPos : TEXCOORD1;
    float4 lightViewPos[NUM_LIGHTS] : TEXCOORD4;
};


OutputType main(InputType input)
{
    OutputType output;
    float4 worldPosition;
    
    //Displacement Mapping
    float height = displacementMap.SampleLevel(sampleType, input.tex, 0).r;
    
    //Move the vertex along its normal
    input.position.xyz += input.normal * height * displacementScale;
    
    //Calculate world Position
    input.position.w = 1.0f;
    worldPosition = mul(input.position, worldMatrix);
    output.worldPos = worldPosition.xyz;
    
    //Calculate Clip Space position for rendering
    output.position = mul(worldPosition, viewMatrix);
    output.position = mul(output.position, projectionMatrix);
    
    //Pass Texture Coordinated and normal
    output.tex = input.tex;
    output.normal = mul(input.normal, (float3x3) worldMatrix);
    output.normal = normalize(output.normal); 
  
    for (int i = 0; i < NUM_LIGHTS; i++)
    {
        output.lightViewPos[i] = mul(worldPosition, lightViewMatrix[i]);
        output.lightViewPos[i] = mul(output.lightViewPos[i], lightProjectionMatrix[i]);
    }

    return output;
}