#version 330 core

#define DIRECTIONAL_LIGHT 0
#define POINT_LIGHT 1
#define SPOT_LIGHT 2

struct Light
{
    vec4 DirectionType;   // xyz = direction, w = type
    vec4 Position;
    vec4 Color;
    vec4 Diffuse;
    vec4 Specular;
    vec4 SpotParams;      // x = SpotAngle, y = Constant, z = Linear, w = Quadratic
};

layout(std140) uniform cbPerFrame
{
    mat4 V;
    mat4 P;
    mat4 VP;
    vec4 cameraPosition;
    vec4 frameTime;
};

layout(std140) uniform cbLight
{
    Light lights[8];
    vec4 ambient;
    float lightCount;
    // std140 places a vec3 at the next 16-byte boundary.
    float _cbLightPad0;
    float _cbLightPad1;
    float _cbLightPad2;
};

layout(std140) uniform cbMaterial
{
    vec4 mat_diffuse;
    vec4 mat_ambient;
    vec4 mat_specular;
    vec4 mat_emissive;
    float mat_shininess;
    float has_normal_map;
    int num_textures;
    float double_sided;
    vec4 mat_pbr;
};

uniform sampler2D BaseColorTexture;
uniform sampler2D NormalMap;
uniform sampler2D EmissiveTexture;
uniform sampler2D MetallicRoughnessTexture;
uniform samplerCube EnvironmentMap;
uniform sampler2D BrdfLut;

in vec3 v_normal;
in vec2 v_tex;
in vec4 v_positionWS;
in vec3 v_tangent;
in vec3 v_bitangent;

out vec4 FragColor;

vec3 DoPbrDirectionalLight(vec3 baseColor, vec3 N, vec3 L, vec3 V, vec3 lightRGB, vec2 roughnessMetallic)
{
    const float PI = 3.14159265;
    float roughness = max(roughnessMetallic.x, 0.045);

    float NdotL = clamp(dot(N, L), 0.0, 1.0);
    float NdotV = clamp(dot(N, V), 0.0, 1.0);
    if (NdotL <= 0.0 || NdotV <= 0.0)
        return vec3(0.0);

    vec3 H = normalize(L + V);
    float NdotH = clamp(dot(N, H), 0.0, 1.0);
    float VdotH = clamp(dot(V, H), 0.0, 1.0);

    // GGX distribution
    float alpha = roughness * roughness;
    float alphaSquared = alpha * alpha;
    float d = NdotH * NdotH * (alphaSquared - 1.0) + 1.0;
    float distribution = alphaSquared / (PI * d * d);

    // Smith visibility
    float visibilityL = NdotL + sqrt(
        alphaSquared + (1.0 - alphaSquared) * NdotL * NdotL);
    float visibilityV = NdotV + sqrt(
        alphaSquared + (1.0 - alphaSquared) * NdotV * NdotV);
    float visibility = 1.0 / (visibilityL * visibilityV);

    // Schlick Fresnel for a non-metal
    float metallic = clamp(roughnessMetallic.y, 0.0, 1.0);
    vec3 f0 = mix(vec3(0.04), baseColor, metallic);
    vec3 fresnel = f0 + (vec3(1.0) - f0) * pow(1.0 - VdotH, 5.0);

    vec3 diffuse = (vec3(1.0) - fresnel) * baseColor * (1.0 - metallic) / PI;
    vec3 specular = fresnel * distribution * visibility;

    return (diffuse + specular) * lightRGB * NdotL;
}

vec3 ComputePbrLighting(vec4 P, vec3 N, vec3 baseColor, vec2 roughnessMetallic)
{
    vec3 View = normalize((cameraPosition - P).xyz);
    vec3 result = vec3(0.0);

    for (int i = 0; i < int(lightCount); ++i)
    {
        int type = int(lights[i].DirectionType.w);

        if (type == DIRECTIONAL_LIGHT) {
            vec3 L = normalize(-lights[i].DirectionType.xyz);
            result += DoPbrDirectionalLight(baseColor, N, L, View, lights[i].Color.rgb, roughnessMetallic);
        }
//        else if (type == POINT_LIGHT)
           // singleResult = DoPointLight(lights[i], View, P, N);
 //       else if (type == SPOT_LIGHT)
           // singleResult = DoSpotLight(lights[i], View, P, N);
    }

    return result;
}

float linearToSrgb(float value)
{
    value = clamp(value, 0.0, 1.0);
    return value <= 0.0031308
        ? 12.92 * value
        : 1.055 * pow(value, 1.0 / 2.4) - 0.055;
}

vec3 linearToSrgb(vec3 color)
{
    return vec3(
        linearToSrgb(color.r),
        linearToSrgb(color.g),
        linearToSrgb(color.b));
}

void main()
{
    vec3 finalNormal = normalize(v_normal);

    vec4 diffuseSample = texture(BaseColorTexture, v_tex);
    
    vec3 emissive = mat_emissive.rgb * texture(EmissiveTexture, v_tex).rgb;

    if (has_normal_map > 0.0 && dot(v_bitangent, v_bitangent) > 1e-8)
    {
        vec3 normalMapSample = texture(NormalMap, v_tex).xyz * 2.0 - 1.0;
        mat3 TBN = mat3(v_tangent, v_bitangent, v_normal);
        vec3 normalMapSampleTangentSpace = TBN *normalMapSample;
        finalNormal = normalize(normalMapSampleTangentSpace);
    }

    if (double_sided > 0.0 && !gl_FrontFacing)
        finalNormal = -finalNormal;

    vec3 baseColor = mat_diffuse.rgb * diffuseSample.rgb;
    float alpha = mat_diffuse.a * diffuseSample.a;
    if (mat_pbr.z == 1.0 && alpha < mat_pbr.w) discard;
    // glTF packs roughness in green and metallic in blue.
    vec2 roughnessMetallic = mat_pbr.xy * texture(MetallicRoughnessTexture, v_tex).gb;
    vec3 finalColor = ComputePbrLighting(v_positionWS, finalNormal, baseColor, roughnessMetallic);

    float metallic = clamp(roughnessMetallic.y, 0.0, 1.0);
    vec3 f0 = mix(vec3(0.04), baseColor, metallic);
    finalColor += f0 * (0.9 * ambient.rgb);
    finalColor += 0.2 * ambient.rgb * baseColor * (1.0 - metallic);
    finalColor += emissive;

    vec3 V = normalize(cameraPosition.xyz - v_positionWS.xyz);
    vec3 R = reflect(-V, normalize(finalNormal));

    float NdotV = clamp(dot(finalNormal, V), 0.0, 1.0);
    const float maxEnvironmentLod = 6.0;
    float roughness = clamp(roughnessMetallic.x, 0.0, 1.0);
    float lod = roughness * maxEnvironmentLod;

    vec3 environment = textureLod(EnvironmentMap, R, lod).rgb;
    vec2 brdf = textureLod(BrdfLut, vec2(NdotV, roughness), 0.0).rg;
    finalColor += (f0 * brdf.x + brdf.y) * environment;
    
    float outputAlpha = mat_pbr.z == 2.0 ? alpha : 1.0;
    FragColor = vec4(linearToSrgb(finalColor), outputAlpha);    
}
