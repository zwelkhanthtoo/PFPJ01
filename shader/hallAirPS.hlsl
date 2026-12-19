#include "common.hlsl"
#include "hallLight.hlsli"

// Light hanging in the air of the hall: moonbeams, the lantern's beam and a haze near the lamps.
// Drawn at half size. rgb = light, a = distance to what is behind it.

cbuffer HallAir : register(b7)
{
    matrix InverseViewProj;
    float4 Eye;         // xyz, time in seconds
    float4 Target;      // width, height, pixels of the full picture per pixel here, unused
};

Texture2D g_WindowLight : register(t1);
SamplerState g_WindowSampler : register(s1);
Texture2D g_Depth : register(t3);

static const int kSteps = 16;

// Sixteen start points in a 4x4 tile. The composite averages the same tile, so no grain is left.
static const float kTile[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };

float MoonReaches(float3 p)
{
    float4 clip = mul(float4(p, 1.0f), LightVP);
    float2 uv = clip.xy / clip.w * float2(0.5f, -0.5f) + 0.5f;
    if (any(uv < 0.0f) || any(uv > 1.0f))
    {
        return 0.0f;
    }
    float caster = g_WindowLight.SampleLevel(g_WindowSampler, uv, 0).a;
    return (caster < 0.999f && clip.z / clip.w > caster + 0.0035f) ? 0.0f : 1.0f;
}

float LanternReaches(float3 p)
{
    if (LocalDepth[2].z < 0.5f)
    {
        return 1.0f;
    }
    float4 clip = mul(float4(p, 1.0f), LocalVP[2]);
    if (clip.w < 0.15f)
    {
        return 1.0f;
    }
    float2 uv = clip.xy / clip.w * float2(0.5f, -0.5f) + 0.5f;
    if (any(uv < 0.0f) || any(uv > 1.0f))
    {
        return 1.0f;
    }
    float depth = LocalDepth[2].x + LocalDepth[2].y / max(clip.w - 0.05f, 0.1f);
    return g_LocalShadow.SampleCmpLevelZero(g_LocalSampler, float3(uv, 2), depth);
}

// How much light a lamp leaves along the ray, with no shadow.
float Haze(float3 from, float3 dir, float3 lamp, float len)
{
    float3 q = from - lamp;
    float b = dot(dir, q);
    float s = 1.0f / sqrt(max(dot(q, q) - b * b, 0.03f));
    return s * (atan((len + b) * s) - atan(b * s));
}

float4 main(float4 pixel : SV_POSITION) : SV_Target
{
    float depth = g_Depth.Load(int3(pixel.xy * Target.z, 0)).r;
    float2 ndc = pixel.xy / Target.xy * float2(2.0f, -2.0f) + float2(-1.0f, 1.0f);
    float4 world = mul(float4(ndc, depth, 1.0f), InverseViewProj);
    float3 ray = world.xyz / world.w - Eye.xyz;
    float len = length(ray);
    ray /= len;

    // Only the part of the ray inside the hall.
    float first = (-4.5f - Eye.z) / max(ray.z, 0.001f);
    float last = min(len, (4.2f - Eye.z) / max(ray.z, 0.001f));
    float startY = Eye.y + ray.y * first;
    float endY = Eye.y + ray.y * last;
    if (last <= first || max(startY, endY) < 0.0f || min(startY, endY) > 8.2f)
    {
        return float4(0.0f, 0.0f, 0.0f, len);
    }

    float3 moon = ToLight(Light.Diffuse.rgb) * kMoonTint;
    float3 flame = ToLight(LanternColor.rgb);
    float3 air = float3(0.0f, 0.0f, 0.0f);
    float stride = (last - first) / kSteps;
    uint2 tile = uint2(pixel.xy) & 3;
    float start = (kTile[tile.y * 4 + tile.x] + 0.5f) / 16.0f;
    [loop]
    for (int i = 0; i < kSteps; ++i)
    {
        float3 p = Eye.xyz + ray * (first + stride * (i + start));
        if (p.y < 0.0f || p.y > 8.2f || abs(p.x) > 23.8f)
        {
            continue;
        }
        // Slow, uneven smoke.
        float smoke = 0.85f
            + 0.25f * sin(p.x * 1.3f + p.y * 0.9f + Eye.w * 0.22f) * sin(p.z * 1.1f - p.y * 1.7f + Eye.w * 0.17f);
        if (p.x < MoonPool.x + 7.0f)
        {
            air += moon * (0.013f * stride * smoke * MoonReaches(p));
        }
        float beam = LanternBeam(p);
        if (beam > 0.002f)
        {
            air += flame * (beam * LanternPos.w * 0.040f * stride * smoke * LanternReaches(p));
        }
    }

    // The haze near a lamp stays in the hall too.
    float inside = smoothstep(-0.6f, 0.1f, endY) * (1.0f - smoothstep(8.0f, 8.3f, endY));
    [unroll]
    for (int lamp = 0; lamp < 2; ++lamp)
    {
        float3 fire = ToLight(LampColorRange[lamp].rgb) * kFireTint * min(LampPosIntensity[lamp].w, 12.0f);
        air += fire * Haze(Eye.xyz, ray, LampPosIntensity[lamp].xyz, last) * 0.0011f * inside;
    }
    if (LanternPos.w > 0.0f)
    {
        air += flame * LanternPos.w * Haze(Eye.xyz, ray, LanternPos.xyz, last) * 0.0025f * inside;
    }
    return float4(air, len);
}
