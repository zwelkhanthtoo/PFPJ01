#include "common.hlsl"

struct LIT_PS_IN
{
    float4 Position : SV_POSITION;
    float4 Diffuse : COLOR0;
    float2 TexCoord : TEXCOORD0;
    float3 WorldNormal : TEXCOORD1;
    float3 WorldPos : TEXCOORD2;
};

cbuffer RoomLamps : register(b8)
{
    float4 LampPosIntensity[2];
    float4 LampColorRange[2];
    float ShojiShadow;
    float3 LampPad;
};

cbuffer LightViewProjBuffer : register(b9)
{
    matrix LightVP;
};

Texture2D g_Texture : register(t0);
SamplerState g_SamplerState : register(s0);
Texture2D g_WindowLight : register(t1);
SamplerState g_WindowSampler : register(s1);

float CasterShadow(float3 worldPos)
{
    float4 clip = mul(float4(worldPos, 1.0f), LightVP);
    float invW = 1.0f / max(clip.w, 0.0001f);
    float2 uv = clip.xy * invW * float2(0.5f, -0.5f) + 0.5f;
    float depth = clip.z * invW;
    float2 texel = float2(2.0f / 1024.0f, 2.0f / 1024.0f);
    float lit = 0.0f;
    float weight = 0.0f;
    [unroll]
    for (int y = -2; y <= 2; ++y)
    {
        [unroll]
        for (int x = -2; x <= 2; ++x)
        {
            float2 sampleUv = uv + float2(x, y) * texel;
            if (sampleUv.x < 0.0f || sampleUv.x > 1.0f || sampleUv.y < 0.0f || sampleUv.y > 1.0f)
            {
                continue;
            }
            float caster = g_WindowLight.SampleLevel(g_WindowSampler, sampleUv, 0).a;
            if (!(caster < 0.999f && depth > caster + 0.0035f))
            {
                lit += 1.0f;
            }
            weight += 1.0f;
        }
    }
    if (weight < 0.5f)
    {
        return 0.0f;
    }
    return lit / weight;
}

float3 WindowTransmit(float3 worldPos)
{
    return CasterShadow(worldPos);
}

float4 main(in LIT_PS_IN In) : SV_Target
{
    float2 uv = In.TexCoord;
    if (Material.Dummy.x > 0.5f)
    {
        float scale = max(Material.Dummy.y, 0.001f);
        float3 p = In.WorldPos * scale;
        float3 n = abs(normalize(In.WorldNormal));
        if (n.y >= n.x && n.y >= n.z)
        {
            uv = p.xz;
        }
        else if (n.x >= n.z)
        {
            uv = float2(p.z, p.y);
        }
        else
        {
            uv = float2(p.x, p.y);
        }
    }

    float4 albedo = In.Diffuse * Material.Diffuse;
    float3 ambientTint = In.Diffuse.rgb * Material.Ambient.rgb;
    if (Material.TextureEnable)
    {
        float4 tex = g_Texture.Sample(g_SamplerState, uv);
        albedo *= tex;
        ambientTint *= tex.rgb;
    }

    float3 N = normalize(In.WorldNormal);
    float3 lightDir = normalize(Light.Direction.xyz);
    float ndotl = saturate(dot(-lightDir, N));
    float ndl = saturate(ndotl * 0.80f + 0.20f);
    float3 transmit = float3(1.0f, 1.0f, 1.0f);
    if (ShojiShadow > 0.5f)
    {
        transmit = WindowTransmit(In.WorldPos);
        ndl = ndotl;
    }

    float3 color = albedo.rgb * (ndl * transmit * Light.Diffuse.rgb);
    color += ambientTint * Light.Ambient.rgb;
    if (ShojiShadow > 0.5f)
    {
        color += albedo.rgb * float3(0.045f, 0.050f, 0.065f);
    }

    [unroll]
    for (int i = 0; i < 2; ++i)
    {
        float3 toLamp = LampPosIntensity[i].xyz - In.WorldPos;
        float dist = length(toLamp);
        float3 L = toLamp / max(dist, 0.001f);
        float facing = saturate(dot(N, L));
        float range = max(LampColorRange[i].w, 0.001f);
        float atten = saturate(1.0f - dist / range);
        atten *= atten;
        color += albedo.rgb * LampColorRange[i].rgb * facing * atten * LampPosIntensity[i].w;
    }

    color += Material.Emission.rgb;
    return float4(color, albedo.a);
}
