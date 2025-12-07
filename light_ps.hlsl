//Light Pixel Shader

#define NUM_LIGHTS 3

Texture2D shaderTexture : register(t0);
Texture2D depthMapTexture[NUM_LIGHTS] : register(t1);

SamplerState diffuseSampler : register(s0);
SamplerState shadowSampler : register(s1);

cbuffer LightBuffer : register(b0)
{
    float4 ambientColor;
    float4 diffuseColor[NUM_LIGHTS];
    float4 lightDirection[NUM_LIGHTS];
    float4 lightPosition[NUM_LIGHTS];
}

struct InputType
{
    float4 position : SV_POSITION;
    float2 tex : TEXCOORD0;
    float3 normal : NORMAL;
    float3 worldPos : TEXCOORD1;
    float4 lightViewPos[NUM_LIGHTS] : TEXCOORD4;
};

// Calculate lighting intensity based on direction and normal. Combine with light colour.
float4 calculateLighting(float3 lightDirection, float3 normal, float4 diffuse)
{
    float intensity = saturate(dot(normal, lightDirection));
    float4 colour = saturate(diffuse * intensity);
    return colour;
}
//Is thegeometry in our shadowmap
bool hasDepthData(float2 uv)
{
    if (uv.x < 0.f || uv.x > 1.f || uv.y < 0.f || uv.y > 1.f)
    {
        return false;
    }
    return true;
}
bool isInShadow(Texture2D sMap, float2 uv, float4 lightViewPosition, float bias)
{
    // Sample the shadow map (get depth of geometry)
    float depthValue = sMap.Sample(shadowSampler, uv).r;
    
    //Calculate the depth from the light
    float lightDepthValue = lightViewPosition.z / lightViewPosition.w;
    lightDepthValue -= bias;
    
    //comapre the depth of the shadow map value and the depth of the light
    if (lightDepthValue < depthValue)
    {
        return false;
    }
    return true;
}

float2 getProjectiveCoords(float4 lightViewPosition)
{
    // Calculate the projected texture coordinates.
    float2 projTex = lightViewPosition.xy / lightViewPosition.w;
    projTex *= float2(0.5, -0.5);
    projTex += float2(0.5f, 0.5f);
    return projTex;
}
float4 main(InputType input) : SV_TARGET
{
    
    float shadowMapBias = 0.002f;
    float4 finalLightColour = float4(0.f, 0.f, 0.f, 0.f);
    float4 textureColour = shaderTexture.Sample(diffuseSampler, input.tex);
    
    //Normalize normal cone
    float3 inputNormal = normalize(input.normal);
    
    for (int i = 0; i < NUM_LIGHTS; ++i)
    {
        float4 lightColour = float4(0.f, 0.f, 0.f, 0.f);
        
        //Calculate Light view position for this specific light
        float4 currentLightPos = input.lightViewPos[i];

        //Calculate projected coords
        float2 pTexCoord = getProjectiveCoords(currentLightPos);
        
        //calcualte vector from pixel to light (Spotlight Direction)
        float3 lightDirVector = lightPosition[i].xyz - input.worldPos;
        float3 norLightDir = normalize(lightDirVector);
                
        //calculate spotlight
        float spotFactor = 1.0f;
        float surfaceRatio = dot(-norLightDir, normalize(lightDirection[i].xyz));
        
        if (surfaceRatio < lightDirection[i].w)
        {
            spotFactor = 0.0f;
        }
        
        if (spotFactor > 0.f)
        {
            bool isShadow = false;
                    
            //To check if it is or isn't in shadow
            if (hasDepthData(pTexCoord))
            {
               
                if (isInShadow(depthMapTexture[i], pTexCoord, currentLightPos, shadowMapBias))
                {
                    isShadow = true;
                }
            }
            
            if (!isShadow)
            {
                lightColour = calculateLighting(norLightDir, inputNormal, diffuseColor[i]);
                lightColour = lightColour * spotFactor;
            }
        }
        
        finalLightColour += lightColour;
    }
    
    finalLightColour = saturate(finalLightColour + ambientColor);
    
    return saturate(finalLightColour) * textureColour;
    
}
    