#include "common.hlsl"
#include "hallLight.hlsli"

// Lays the light in the air and the glow over the picture (screen blend).

cbuffer HallComposite : register(b7)
{
    float4 Target;      // width, height, width and height of the air picture
};

Texture2D g_Air : register(t0);
SamplerState g_Linear : register(s0);
Texture2D g_GlowNear : register(t3);
Texture2D g_GlowWide : register(t4);

float4 main(float4 pixel : SV_POSITION) : SV_Target
{
    float2 uv = pixel.xy / Target.xy;
    int2 size = int2(Target.zw);
    int2 here = int2(pixel.xy * Target.zw / Target.xy);
    float4 middle = g_Air.Load(int3(min(here, size - 1), 0));
    float behind = middle.a;

    // Smooths the grain, but not across the edge of something nearer.
    float3 air = float3(0.0f, 0.0f, 0.0f);
    float weight = 0.0001f;
    // Nothing hangs in the air outside the hall.
    [branch]
    if (middle.r + middle.g + middle.b > 0.0f)
    {
        [unroll]
        for (int y = -2; y <= 1; ++y)
        {
            [unroll]
            for (int x = -2; x <= 1; ++x)
            {
                float4 s = g_Air.Load(int3(clamp(here + int2(x, y), int2(0, 0), size - 1), 0));
                float w = 1.0f / (0.15f + abs(s.a - behind));
                air += s.rgb * w;
                weight += w;
            }
        }
    }
    air /= weight;

    float3 glow = g_GlowNear.SampleLevel(g_Linear, uv, 0).rgb * 0.16f
        + g_GlowWide.SampleLevel(g_Linear, uv, 0).rgb * 0.24f;
    float grain = (PixelTurn(pixel.xy) / 6.2831853f - 0.5f) / 255.0f;
    return float4(saturate(ToScreen(air + glow) + grain), 1.0f);
}
