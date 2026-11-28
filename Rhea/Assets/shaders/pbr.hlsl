// Light types.
#define DIRECTIONAL_LIGHT 0
#define POINT_LIGHT 1
#define SPOT_LIGHT 2
    
struct Light
{
    float3 Direction;
    float Type;
    float4 Position;
    float4 Color;
    float4 Diffuse;
    float4 Specular;
    
    float SpotAngle;
    float ConstantAttenuation;
    float LinearAttenuation;
    float QuadraticAttenuation;
};

cbuffer cbPerFrame : register(b0)
{
    float4x4 V;
    float4x4 P;
    float4x4 VP;
    float4 cameraPosition;
    float4 frameTime;
};

cbuffer cbPerObject : register(b1)
{
    float4x4 worldMatrix;
    float4x4 invModel;
};

cbuffer cbLight : register(b2)
{
    Light lights[8];
    float4 ambient;
    float lightCount;
};

cbuffer cbMaterial : register(b3)
{
    float4 mat_diffuse;
    float4 mat_ambient;
    float4 mat_specular;
    float4 mat_emissive;
    float mat_shininess;
    float has_normal_map;
    int num_textures;
    float double_sided;
    float4 mat_pbr;
};

Texture2D BaseColorTexture : register(t0);
Texture2D NormalMap : register(t1);
Texture2D EmissiveTexture : register(t2);
Texture2D MetallicRoughnessTexture : register(t3);
TextureCube EnvironmentMap : register(t4);
Texture2D BrdfLut : register(t5);
SamplerState ObjSamplerState : register(s0);
SamplerState BrdfSampler : register(s1);

struct VS_OUTPUT
{
    float4 position : SV_POSITION;
    float3 normal : NORMAL;
    float2 tex : TEXCOORD;
    float4 positionWS : TEXCOORD1;
    float3 tangent : TANGENT;
    float3 bitangent : BITANGENT;
};

VS_OUTPUT VShader(float4 position : POSITION, float3 normal : NORMAL, float2 tex : TEXCOORD, float4 tangent : TANGENT)
{
    VS_OUTPUT output;

    float3 worldPos = mul(position, worldMatrix);
    // The CPU supplies the inverse-transpose normal matrix.
    output.normal = normalize(mul(normal, (float3x3) invModel));
    output.position = mul(float4(worldPos, 1.0), VP);
    output.tex = tex;
    output.positionWS = float4(worldPos, 1.0);
    
    float3 T = mul(tangent.xyz, (float3x3) worldMatrix);
    output.tangent = dot(T, T) > 0.0f ? normalize(T) : float3(0.0f, 0.0f, 0.0f);
    output.bitangent = cross(output.normal, output.tangent) * tangent.w;
    
    return output;
}

float3 DoPbrDirectionalLight(float3 baseColor, float3 N, float3 L, float3 V, float3 lightRGB, float2 roughnessMetallic)
{
    const float PI = 3.14159265f;
    const float roughness = max(roughnessMetallic.x, 0.045f);

    float NdotL = saturate(dot(N, L));
    float NdotV = saturate(dot(N, V));
    if (NdotL <= 0.0f || NdotV <= 0.0f)
        return float3(0.0f, 0.0f, 0.0f);

    float3 H = normalize(L + V);
    float NdotH = saturate(dot(N, H));
    float VdotH = saturate(dot(V, H));

    // GGX: microfacet distribution.
    float alpha = roughness * roughness;
    float alphaSquared = alpha * alpha;
    float d = NdotH * NdotH * (alphaSquared - 1.0f) + 1.0f;
    float distribution = alphaSquared / (PI * d * d);

    // Smith: microfacet visibility from light and view direction.
    float visibilityL = NdotL + sqrt(alphaSquared + (1.0f - alphaSquared) * NdotL * NdotL);
    float visibilityV = NdotV + sqrt(alphaSquared + (1.0f - alphaSquared) * NdotV * NdotV);
    float visibility = 1.0f / (visibilityL * visibilityV);

    // Schlick Fresnel for a non-metal with F0 = 0.04.
    float metallic = saturate(roughnessMetallic.y);
    float3 f0 = lerp(float3(0.04f, 0.04f, 0.04f), baseColor, metallic);
    float3 fresnel = f0 + (1.0f - f0) * pow(1.0f - VdotH, 5.0f);

    float3 diffuse = (1.0f - fresnel) * baseColor * (1.0f - metallic) / PI;
    float3 specular = fresnel * distribution * visibility;

    return (diffuse + specular) * lightRGB * NdotL;
}

float3 ComputePbrLighting(float4 P, float3 N, float3 baseColor, float2 roughnessMetallic)
{
    float3 View = normalize(cameraPosition - P).xyz;   
    float3 result = float3(0.0f, 0.0f, 0.0f);
    
    for (int i = 0; i < lightCount; i++)
    {
        switch (lights[i].Type)
        {
            case DIRECTIONAL_LIGHT:
                float3 L = normalize(-lights[i].Direction.xyz);
                float3 lightRGB = lights[i].Color.rgb;

            result += DoPbrDirectionalLight(baseColor, N, L, View, lightRGB, roughnessMetallic);
                break;
            case POINT_LIGHT:
                //single_result = DoPointLight(lights[i], View, P, N);
                break;
            case SPOT_LIGHT:
                //single_result = DoSpotLight(lights[i], View, P, N);
                break;
        }
    }
    
    return result;
}

float LinearToSrgb(float value)
{
    value = saturate(value);
    return value <= 0.0031308f
        ? 12.92f * value
        : 1.055f * pow(value, 1.0f / 2.4f) - 0.055f;
}

float SrgbToLinear(float value)
{
    return value <= 0.04045f
        ? value / 12.92f
        : pow((value + 0.055f) / 1.055f, 2.4f);
}

float3 SrgbToLinear(float3 color)
{
    return float3(
        SrgbToLinear(color.r),
        SrgbToLinear(color.g),
        SrgbToLinear(color.b));
}

float4 PShader(VS_OUTPUT input, bool is_front_face : SV_IsFrontFace) : SV_TARGET
{
    float3 finalNormal = normalize(input.normal);
    float4 diffuseSample = BaseColorTexture.Sample(ObjSamplerState, input.tex);
    
    if (has_normal_map > 0.0f && dot(input.bitangent, input.bitangent) > 1e-8f)
    {
       // Sample normal map
        float3 normalMapSample = NormalMap.Sample(ObjSamplerState, input.tex).xyz * 2.0f - 1.0f;

        // Transform normal map sample to tangent space
        float3x3 TBN = float3x3(input.tangent, input.bitangent, input.normal);
        float3 normalMapSampleTangentSpace = mul(normalMapSample, TBN);

        // Apply normal map to interpolated normal
        finalNormal = normalize(normalMapSampleTangentSpace);
    }
    if (double_sided > 0.0f && !is_front_face)
        finalNormal = -finalNormal;
    
    //float3 baseColor = mat_diffuse.rgb * SrgbToLinear(diffuseSample.rgb);
    float3 baseColor = mat_diffuse.rgb * diffuseSample.rgb;
    float alpha = mat_diffuse.a * diffuseSample.a;
    if (mat_pbr.z == 1.0f)
        clip(alpha - mat_pbr.w);
    // glTF packs roughness in green and metallic in blue.
    float2 roughnessMetallic = mat_pbr.xy * MetallicRoughnessTexture.Sample(ObjSamplerState, input.tex).gb;
    float3 finalColor = ComputePbrLighting(input.positionWS, finalNormal, baseColor, roughnessMetallic);
    
    float metallic = saturate(roughnessMetallic.y);
    float3 f0 = lerp(float3(0.04f, 0.04f, 0.04f), baseColor, metallic);
    finalColor += 0.2 * ambient.rgb * baseColor * (1.0 - metallic);
    finalColor += f0 * (0.9f * ambient.rgb);
    float3 emissiveSample = EmissiveTexture.Sample(ObjSamplerState, input.tex).rgb;
    //finalColor += mat_emissive.rgb * SrgbToLinear(emissiveSample);
    finalColor += mat_emissive.rgb * emissiveSample;
    
    float3 N = normalize(finalNormal);
    float3 V = normalize(cameraPosition.xyz - input.positionWS.xyz);
    float3 R = reflect(-V, N);

    float NdotV = saturate(dot(N, V));
    const float maxEnvironmentLod = 6.0f;
    float roughness = saturate(roughnessMetallic.x);
    float lod = roughness * maxEnvironmentLod;

    float3 environment = EnvironmentMap.SampleLevel(ObjSamplerState, R, lod).rgb;
    float2 brdf = BrdfLut.SampleLevel(BrdfSampler, float2(NdotV, roughness), 0.0f).rg;
    finalColor += environment * (f0 * brdf.x + brdf.y);
        
    float outputAlpha = mat_pbr.z == 2.0f ? alpha : 1.0f;
    return float4(
    LinearToSrgb(finalColor.r),
    LinearToSrgb(finalColor.g),
    LinearToSrgb(finalColor.b),
    outputAlpha);
}
