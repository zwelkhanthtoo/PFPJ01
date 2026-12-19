// Makes the glow: first keeps only the bright parts, then blurs them.

cbuffer HallGlow : register(b7)
{
    float4 Target;      // width, height, 1 = keep the bright parts, unused
    float4 Step;        // blur step in uv
};

Texture2D g_Source : register(t0);
SamplerState g_Linear : register(s0);

float4 main(float4 pixel : SV_POSITION) : SV_Target
{
    float2 uv = pixel.xy / Target.xy;
    if (Target.z > 0.5f)
    {
        float3 sum = float3(0.0f, 0.0f, 0.0f);
        [unroll]
        for (int i = 0; i < 4; ++i)
        {
            float2 at = uv + (float2(i & 1, i >> 1) - 0.5f) / Target.xy;
            float3 c = g_Source.SampleLevel(g_Linear, at, 0).rgb;
            float top = max(c.r, max(c.g, c.b));
            sum += c * smoothstep(0.80f, 1.0f, top);
        }
        return float4(pow(max(sum * 0.25f, 0.0f), 2.2f), 1.0f);
    }
    static const float weight[5] = { 0.2270f, 0.1946f, 0.1216f, 0.0541f, 0.0162f };
    float3 c = g_Source.SampleLevel(g_Linear, uv, 0).rgb * weight[0];
    [unroll]
    for (int k = 1; k < 5; ++k)
    {
        c += g_Source.SampleLevel(g_Linear, uv + Step.xy * k, 0).rgb * weight[k];
        c += g_Source.SampleLevel(g_Linear, uv - Step.xy * k, 0).rgb * weight[k];
    }
    return float4(c, 1.0f);
}
