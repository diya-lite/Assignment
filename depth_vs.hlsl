//Depth Vertex shader

Texture2D displacementMap : register(t0);
SamplerState sampleType : register(s0);

cbuffer MatrixBuffer : register(b0)
{
    matrix worldMatrix;
    matrix viewMatrix;
    matrix projectionMatrix;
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
    float4 position : SV_Position;
    float4 depthPosition : TEXCOORD0;
};

OutputType main(InputType input)
{
    OutputType output;
    
    //Calculate displacement
    float height = displacementMap.SampleLevel(sampleType, input.tex, 0).r;
    input.position.xyz += input.normal * height * displacementScale;
    
    
    
    

    // Calculate the position of the vertex against the world, view, and projection matrices.
    float4 worldPos = mul(float4(input.position.xyz, 1.0f), worldMatrix);
    output.position = mul(worldPos, viewMatrix);
    output.position = mul(output.position, projectionMatrix);

    // Store the position value in a second input value for depth value calculations.
    output.depthPosition = output.position;
	
    return output;
}