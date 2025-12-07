//Bloom Post Processing Pixel Shader

Texture2D sceneTexture : register(t0);
SamplerState sampler0 : register(s0);

cbuffer ScreenBuffer : register(b0)
{
    float threshold;
    float intensity;
    float screenWidth;
    float screenHeight;
    
    float blurSpread;
    float range;
    float2 padding1;
    
    float3 lumVector;
    float padding2;
};

struct InputType
{
    float4 position : SV_POSITION;
    float2 tex : TEXCOORD0;
};

float4 main(InputType input):SV_TARGET
{
    float2 uv = input.tex;
    float2 pixelSize = float2(1.0f / screenWidth, 1.0 / screenHeight);
    
    //Sample Base
    float4 baseColour = sceneTexture.Sample(sampler0, uv);
    
    float4 bloomColour = float4(0, 0, 0, 0);
    int bloomRange = (int) range;
    
    //Dynamic Bloom Loop
    for (int x = -bloomRange; x <= bloomRange;x++)
    {
        for (int y = -bloomRange; y <= bloomRange;y++)
        {
            float2 offset = float2(x, y) * pixelSize * blurSpread;
            float4 neighbour = sceneTexture.Sample(sampler0, uv + offset);
            
            float brighness = dot(neighbour.rgb, lumVector);
            
            if(brighness>threshold)
            {
                bloomColour += neighbour;
            }
        }

    }

    //Dynamic Normalization calculation
    float kernelWidth = (range * 2.0f + 1.0f);
    float totalSamples = kernelWidth * kernelWidth;
    
    bloomColour /= totalSamples;
    
    float4 finalcolour = baseColour + (bloomColour * intensity);
    return saturate(finalcolour);
}