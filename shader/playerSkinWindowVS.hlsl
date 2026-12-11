#include "common.hlsl"

struct WINDOW_VS_OUT
{
    float4 Position : SV_POSITION;
    float2 TexCoord : TEXCOORD0;
};

WINDOW_VS_OUT main(in VSONESKIN_IN In)
{
    WINDOW_VS_OUT Out;

    float4x4 comb = (float4x4)0;
    float wsum = 0.0;
    [unroll]
    for (int i = 0; i < 4; i++)
    {
        wsum += In.BoneWeight[i];
        comb += BoneMatrix[In.BoneIndex[i]] * In.BoneWeight[i];
    }

    float4 pos = float4(In.Position.xyz, 1.0);
    if (wsum >= 0.001)
    {
        pos = mul(pos, comb);
    }

    matrix wvp;
    wvp = mul(World, View);
    wvp = mul(wvp, Projection);
    Out.Position = mul(pos, wvp);
    Out.TexCoord = In.TexCoord;
    return Out;
}
