// The light of the hall, shared by the surfaces (vertexLightingPS) and the air (hallAirPS).
#ifndef HALL_LIGHT_HLSLI
#define HALL_LIGHT_HLSLI

cbuffer RoomLamps : register(b8)
{
    float4 LampPosIntensity[2];
    float4 LampColorRange[2];
    float ShojiShadow;
    float Mood;             // 0 = plain light, 1 = the hall's light, 2 = it also edges the guard, 3 = the player
    float2 MoonPool;        // x, z of the moonlight on the floor
    float4 Figure[2];       // x, z, radius and strength of the dark touch under each figure
    float4 CameraPos;       // camera position
};

cbuffer LightViewProjBuffer : register(b9)
{
    matrix LightVP;
};

// The light a guard carries. See LANTERN in renderer.h.
cbuffer Lantern : register(b10)
{
    float4 LanternEye;
    float4 LanternPos;
    float4 LanternColor;
    float4 LanternShape;
    float4 LanternReach[16];
};

// Shadows of the lamps (0, 1) and the lantern (2). See LOCAL_SHADOWS in renderer.h.
cbuffer LocalShadows : register(b11)
{
    matrix LocalVP[3];
    float4 LocalDepth[3];
};
Texture2DArray g_LocalShadow : register(t2);
SamplerComparisonState g_LocalSampler : register(s2);

// ---- The hall's light (Mood) ----
// Colours are worked out as real brightness, then fitted to the screen in ToScreen.
static const float3 kMoonTint = float3(0.30f, 0.50f, 0.90f);
static const float3 kFireTint = float3(1.0f, 1.12f, 1.9f);

float3 ToLight(float3 c)
{
    return pow(max(c, 0.0f), 2.2f);
}

float3 ToScreen(float3 c)
{
    c *= 1.15f;
    c = saturate(c * (2.51f * c + 0.03f) / (c * (2.43f * c + 0.59f) + 0.14f));
    return pow(c, 1.0f / 2.2f);
}

float PixelTurn(float2 pixel)
{
    return 6.2831853f * frac(52.9829189f * frac(dot(pixel, float2(0.06711056f, 0.00583715f))));
}

float LanternReachAt(int ray)
{
    uint index = (uint)clamp(ray, 0, 63);
    return LanternReach[index / 4][index % 4];
}

// The lantern's beam at a point, 0 to 1. Walls cut it where they cut the guard's sight.
float LanternBeam(float3 p)
{
    if (LanternPos.w <= 0.0f)
    {
        return 0.0f;
    }
    float2 away = p.xz - LanternEye.xz;
    float dist = length(away);
    float range = max(LanternColor.w, 0.001f);
    if (dist < 0.2f || dist >= range)
    {
        return 0.0f;
    }
    float ang = atan2(-away.y, away.x) - LanternEye.w;
    ang -= 6.2831853f * round(ang / 6.2831853f);
    float halfAngle = max(LanternShape.x, 0.001f);
    float off = abs(ang) / halfAngle;
    if (off >= 1.0f)
    {
        return 0.0f;
    }
    float ray = (ang / halfAngle * 0.5f + 0.5f) * 63.0f;
    int first = (int)floor(ray);
    if (dist > lerp(LanternReachAt(first), LanternReachAt(first + 1), ray - first))
    {
        return 0.0f;
    }
    float rise = (p.y - LanternPos.y) / max(length(LanternPos.xz - p.xz), 0.4f);
    return (1.0f - smoothstep(0.55f, 1.0f, off))
        * (1.0f - smoothstep(0.55f, 1.0f, dist / range))
        * (1.0f - smoothstep(0.15f, 0.60f, rise))
        * smoothstep(0.5f, 1.4f, dist) / (1.0f + dist * 0.35f);
}

#endif
